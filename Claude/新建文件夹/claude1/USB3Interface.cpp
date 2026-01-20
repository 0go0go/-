#include "USB3Interface.h"
#include <QDebug>
#include <cstring>
#include <QDateTime>

USB3Interface::USB3Interface(QObject *parent)
    : QObject(parent)
    , deviceHandle(nullptr)
    , usbContext(nullptr)
    , isRunning(false)
    , deviceConnected(false)
    , currentSampleRate(0)  // 100K样本滑动窗口
    , acquisitionThread(nullptr)
    , ch1StreamBuffer(102400)
    , ch2StreamBuffer(102400)
    , displayWindowSize(10240)
    , triggerEnabled(false)
    , triggerDetected(false)
    , triggerPosition(0)
    , triggerLevel(0.0)
    , triggerChannel(0)
    , preTriggerSamples(0)
    , postTriggerSamples(0)
    , postTriggerCounter(0)
    , lastSample(0)
{
    for (int i = 0; i < NUM_TRANSFERS; ++i) {
        transfers[i] = nullptr;
    }
}

USB3Interface::~USB3Interface()
{
    closeUSB3();  // 析构时确保资源释放
}

// 初始化USB3接口
bool USB3Interface::initUSB3()
{
    // 如果已连接则先关闭
    if (deviceConnected) {
        closeUSB3();
    }

    qDebug() << "=== Initializing USB3.0 Interface ===";

    // 初始化libusb
    int ret = libusb_init(&usbContext);
    if (ret < 0) {
        QString error = QString("Failed to initialize libusb: %1").arg(libusb_error_name(ret));
        qDebug() << error;
        emit errorOccurred(error);
        return false;
    }

    // 设置调试级别
    libusb_set_option(usbContext, LIBUSB_OPTION_LOG_LEVEL, LIBUSB_LOG_LEVEL_WARNING);

    // 打开设备
    deviceHandle = libusb_open_device_with_vid_pid(usbContext, VID, PID);
    if (!deviceHandle) {
        QString error = "Failed to open USB device (VID:0x0403, PID:0x601F). Check connection.";
        qDebug() << error;
        emit errorOccurred(error);
        libusb_exit(usbContext);
        usbContext = nullptr;
        return false;
    }

    qDebug() << "USB device opened successfully";

    // 检查内核驱动并分离
    if (libusb_kernel_driver_active(deviceHandle, 0) == 1) {
        qDebug() << "Kernel driver active, detaching...";
        if (libusb_detach_kernel_driver(deviceHandle, 0) != 0) {
            qDebug() << "Warning: Could not detach kernel driver";
        }
    }

    // 声明接口
    ret = libusb_claim_interface(deviceHandle, 0);
    if (ret < 0) {
        QString error = QString("Failed to claim interface: %1").arg(libusb_error_name(ret));
        qDebug() << error;
        emit errorOccurred(error);
        libusb_close(deviceHandle);
        libusb_exit(usbContext);
        deviceHandle = nullptr;
        usbContext = nullptr;
        return false;
    }

    qDebug() << "USB interface claimed successfully";

    // 设置接口配置
    ret = libusb_set_interface_alt_setting(deviceHandle, 0, 0);
    if (ret < 0) {
        qDebug() << "Warning: Failed to set alt setting:" << libusb_error_name(ret);
    }

    deviceConnected = true;
    emit connectionChanged(true);

    qDebug() << "USB3.0 interface initialized successfully";
    return true;
}

// 关闭USB3接口
void USB3Interface::closeUSB3()
{
    if (!deviceConnected) return;

    qDebug() << "Closing USB3.0 interface...";

    stopAcquisition();  // 确保采集已停止

    if (deviceHandle) {
        libusb_release_interface(deviceHandle, 0);
        libusb_close(deviceHandle);
        deviceHandle = nullptr;
    }

    if (usbContext) {
        libusb_exit(usbContext);
        usbContext = nullptr;
    }

    deviceConnected = false;
    emit connectionChanged(false);
    qDebug() << "USB3.0 interface closed";
}

// 简化启动:FPGA只需连续发送数据
bool USB3Interface::startContinuousAcquisition(int sampleRate, int bufferSize)
{
    if (!deviceConnected || isRunning) return false;

    currentSampleRate = sampleRate;
    displayWindowSize = bufferSize;

    qDebug() << "=== Starting USB3.0 Streaming Mode (Continuous) ===";
    qDebug() << "Sample Rate:" << sampleRate << "Hz";
    qDebug() << "Display Window:" << bufferSize << "samples";

    // 清空缓冲区
    ch1StreamBuffer.clear();
    ch2StreamBuffer.clear();
    triggerDetected = false;
    triggerPosition = -1;

    // 发送简化的启动命令(无触发参数)
    uint8_t startCmd[16] = {0};
    startCmd[0] = 0x01;  // 启动连续采样
    startCmd[1] = 0x02;  // 双通道模式
    *reinterpret_cast<uint32_t*>(&startCmd[4]) = sampleRate;

    int transferred;
    int ret = libusb_bulk_transfer(deviceHandle, EP_OUT, startCmd, 16, &transferred, 1000);
    if (ret < 0) {
        emit errorOccurred(QString("Failed to start: %1").arg(libusb_error_name(ret)));
        return false;
    }

    // 创建异步传输
    for (int i = 0; i < NUM_TRANSFERS; ++i) {
        transfers[i] = libusb_alloc_transfer(0);
        uint8_t *buffer = new uint8_t[TRANSFER_SIZE];

        libusb_fill_bulk_transfer(
            transfers[i], deviceHandle, EP_IN, buffer, TRANSFER_SIZE,
            transferCallback, this, 5000
            );

        libusb_submit_transfer(transfers[i]);
    }

    isRunning = true;
    emit acquisitionStateChanged(true);

    // 启动事件线程
    acquisitionThread = QThread::create([this]() {
        while (isRunning) {
            struct timeval tv = {0, 20000};  // 20ms超时
            libusb_handle_events_timeout(usbContext, &tv);
        }
    });
    acquisitionThread->start();

    qDebug() << "USB3.0 streaming started (FPGA sends continuous data)";
    return true;
}

// 上位机触发配置
void USB3Interface::setTriggerConfig(
    const QString& mode,
    double level,
    int channel,
    int preTriggerPercent)
{
    QMutexLocker locker(&dataMutex);

    triggerMode = mode;
    triggerLevel = level;
    triggerChannel = channel;
    triggerEnabled = (mode != "Free Run");

    // 计算预触发样本数
    preTriggerSamples = (displayWindowSize * preTriggerPercent) / 100;
    postTriggerSamples = displayWindowSize - preTriggerSamples;

    // 重置触发状态
    triggerDetected = false;
    triggerPosition = -1;
    postTriggerCounter = 0;

    qDebug() << "Trigger config updated:";
    qDebug() << "  Mode:" << mode << "| Level:" << level << "V";
    qDebug() << "  Channel:" << (channel == 0 ? "CH1" : "CH2");
    qDebug() << "  Pre-trigger:" << preTriggerSamples << "samples";
}

// 处理流式数据(关键:上位机触发检测)
void USB3Interface::processStreamData(uint8_t *data, int size)
{
    QMutexLocker locker(&dataMutex);

    // 数据格式: [CH1_LSB, CH1_MSB, CH2_LSB, CH2_MSB, ...]
    int numSamples = size / 4;
    const uint16_t *samples = reinterpret_cast<const uint16_t*>(data);

    for (int i = 0; i < numSamples; ++i) {
        uint16_t ch1Sample = samples[i * 2];
        uint16_t ch2Sample = samples[i * 2 + 1];

        // 写入循环缓冲区
        ch1StreamBuffer.push(ch1Sample);
        ch2StreamBuffer.push(ch2Sample);

        // 上位机触发检测
        if (triggerEnabled && !triggerDetected) {
            uint16_t triggerSample = (triggerChannel == 0) ? ch1Sample : ch2Sample;

            if (checkTriggerCondition(triggerSample)) {
                triggerDetected = true;
                triggerPosition = ch1StreamBuffer.size() - 1;  // 记录触发位置
                postTriggerCounter = 0;

                emit triggerOccurred(triggerPosition);
                qDebug() << "Trigger detected at position" << triggerPosition;
            }
        }

        // 触发后计数
        if (triggerDetected) {
            postTriggerCounter++;
        }

        lastSample = (triggerChannel == 0) ? ch1Sample : ch2Sample;
    }

    // 高频发射实时数据信号(每次收到数据包都发射)
    emit streamDataReady();
}

// 触发条件检测
bool USB3Interface::checkTriggerCondition(uint16_t currentSample)
{
    // 转换为电压(-10V ~ +10V)
    double currentVoltage = (currentSample / 65535.0) * 20.0 - 10.0;
    double lastVoltage = (lastSample / 65535.0) * 20.0 - 10.0;

    if (triggerMode == "Rising Edge") {
        return (currentVoltage > triggerLevel && lastVoltage <= triggerLevel);
    } else if (triggerMode == "Falling Edge") {
        return (currentVoltage < triggerLevel && lastVoltage >= triggerLevel);
    } else if (triggerMode == "Level") {
        return (currentVoltage > triggerLevel);
    }

    return false;  // Free Run不触发
}

// 获取实时流式数据(固定窗口)
DualChannelData USB3Interface::getStreamingData(int windowSize)
{
    QMutexLocker locker(&dataMutex);

    DualChannelData result;
    result.timestamp = QDateTime::currentMSecsSinceEpoch();
    result.triggerPosition = triggerDetected ? triggerPosition : -1;

    // 从循环缓冲区获取最近N个样本
    auto ch1Samples = ch1StreamBuffer.getLast(windowSize);
    auto ch2Samples = ch2StreamBuffer.getLast(windowSize);

    int dataSize = qMin(ch1Samples.size(), ch2Samples.size());
    if (dataSize == 0) return result;

    result.ch1Data.reserve(dataSize);
    result.ch2Data.reserve(dataSize);
    result.ch1Time.reserve(dataSize);
    result.ch2Time.reserve(dataSize);

    double timeStep = 1.0 / currentSampleRate;

    for (int i = 0; i < dataSize; ++i) {
        double time = i * timeStep * 1000.0;  // ms

        result.ch1Time.append(time);
        result.ch1Data.append(adcToVoltage(ch1Samples[i]));

        result.ch2Time.append(time);
        result.ch2Data.append(adcToVoltage(ch2Samples[i]));
    }

    return result;
}

// 获取触发后的完整波形(含预触发)
DualChannelData USB3Interface::getTriggeredData()
{
    QMutexLocker locker(&dataMutex);

    DualChannelData result;

    if (!triggerDetected || triggerPosition < 0) {
        qDebug() << "No trigger event to retrieve";
        return result;
    }

    // 计算读取范围:[triggerPosition - preTriggerSamples, triggerPosition + postTriggerSamples]
    int startPos = triggerPosition - preTriggerSamples;
    int totalSamples = preTriggerSamples + postTriggerSamples;

    // 从循环缓冲区读取(自动处理边界)
    auto ch1Samples = ch1StreamBuffer.getRange(startPos, totalSamples);
    auto ch2Samples = ch2StreamBuffer.getRange(startPos, totalSamples);

    int dataSize = qMin(ch1Samples.size(), ch2Samples.size());
    if (dataSize == 0) return result;

    result.triggerPosition = preTriggerSamples;  // 触发点在预触发之后
    result.timestamp = QDateTime::currentMSecsSinceEpoch();

    result.ch1Data.reserve(dataSize);
    result.ch2Data.reserve(dataSize);
    result.ch1Time.reserve(dataSize);
    result.ch2Time.reserve(dataSize);

    double timeStep = 1.0 / currentSampleRate;

    for (int i = 0; i < dataSize; ++i) {
        double time = (i - preTriggerSamples) * timeStep * 1000.0;  // ms(触发点为0)

        result.ch1Time.append(time);
        result.ch1Data.append(adcToVoltage(ch1Samples[i]));

        result.ch2Time.append(time);
        result.ch2Data.append(adcToVoltage(ch2Samples[i]));
    }

    qDebug() << "Retrieved triggered data: Pre=" << preTriggerSamples
             << ", Post=" << postTriggerSamples;

    return result;
}

// 停止采集
void USB3Interface::stopAcquisition()
{
    if (!isRunning) return;

    qDebug() << "Stopping USB3.0 acquisition...";

    isRunning = false;
    emit acquisitionStateChanged(false);

    // 等待事件线程结束
    if (acquisitionThread && acquisitionThread->isRunning()) {
        acquisitionThread->quit();
        if (!acquisitionThread->wait(3000)) {
            qWarning() << "Acquisition thread did not terminate properly";
        }
        delete acquisitionThread;
        acquisitionThread = nullptr;
    }

    // 释放传输资源
    releaseTransfers();

    // 发送停止命令
    if (deviceHandle) {
        uint8_t stopCmd[4] = {0x02, 0x00, 0x00, 0x00}; // 停止命令
        int transferred;
        libusb_bulk_transfer(deviceHandle, EP_OUT, stopCmd, 4, &transferred, 1000);
    }

    qDebug() << "USB3.0 acquisition stopped";
}

// 释放USB传输资源
void USB3Interface::releaseTransfers()
{
    // 取消所有传输
    for (int i = 0; i < NUM_TRANSFERS; ++i) {
        if (transfers[i]) {
            libusb_cancel_transfer(transfers[i]);
        }
    }

    // 等待传输完成
    QThread::msleep(100);

    // 释放传输资源
    for (int i = 0; i < NUM_TRANSFERS; ++i) {
        if (transfers[i]) {
            if (transfers[i]->buffer) {
                delete[] transfers[i]->buffer;
            }
            libusb_free_transfer(transfers[i]);
            transfers[i] = nullptr;
        }
    }
}

// USB传输回调函数
void USB3Interface::transferCallback(libusb_transfer* transfer)
{
    if (!transfer) return;

    USB3Interface* interface = static_cast<USB3Interface*>(transfer->user_data);
    if (!interface || !interface->isRunning) {
        return;
    }

    // 处理接收到的数据
    if (transfer->status == LIBUSB_TRANSFER_COMPLETED && transfer->actual_length > 0) {
        interface->processStreamData(transfer->buffer, transfer->actual_length);
    }
    // 处理错误
    else if (transfer->status != LIBUSB_TRANSFER_CANCELLED) {
        qWarning() << "Transfer error:" << libusb_error_name(transfer->status);
    }

    // 重新提交传输(如果仍在运行)
    if (interface->isRunning) {
        libusb_submit_transfer(transfer);
    }
}
// 获取最新数据
DualChannelData USB3Interface::getLatestData()
{
    return getStreamingData(displayWindowSize);
}

// 频谱相关方法（空实现，可根据需求扩展）
QVector<double> USB3Interface::getSpectrumData()
{
    return QVector<double>();
}

QVector<double> USB3Interface::getFrequencyData()
{
    return QVector<double>();
}

int USB3Interface::getSpectrumChannel()
{
    return 0;
}
