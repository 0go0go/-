#ifndef USB3INTERFACE_H
#define USB3INTERFACE_H

#include <QObject>
#include <QMutex>
#include <QThread>
#include <QVector>
#include <QString>
#include <libusb.h>

// 常量定义
#define NUM_TRANSFERS 4          // 异步传输数量
#define TRANSFER_SIZE 65536      // 单次USB传输字节数（64KB）
#define EP_OUT 0x01              // USB输出端点（发送命令到FPGA）
#define EP_IN 0x81               // USB输入端点（接收FPGA数据）
#define VID 0x0403               // USB设备厂商ID
#define PID 0x601F               // USB设备产品ID

// 双通道数据结构体（用于存储波形数据及时序信息）
struct DualChannelData
{
    qint64 timestamp;                  // 数据时间戳（毫秒级）
    int triggerPosition;               // 触发位置（样本索引，-1表示无触发）
    QVector<double> ch1Data;           // 通道1电压数据（单位：V）
    QVector<double> ch2Data;           // 通道2电压数据（单位：V）
    QVector<double> ch1Time;           // 通道1时间轴（单位：ms）
    QVector<double> ch2Time;           // 通道2时间轴（单位：ms）
};

// 循环缓冲区模板类（用于存储流式数据，支持滑动窗口）
template <typename T>
class CircularBuffer
{
public:
    explicit CircularBuffer(size_t capacity)
        : m_capacity(capacity), m_size(0), m_head(0), m_buffer(new T[capacity]) {}

    ~CircularBuffer() { delete[] m_buffer; }

    // 写入数据（满时覆盖 oldest 数据）
    void push(const T& data)
    {
        m_buffer[m_head] = data;
        m_head = (m_head + 1) % m_capacity;
        if (m_size < m_capacity)
            m_size++;
    }

    // 获取最近N个数据（从最新到次新）
    QVector<T> getLast(size_t count)
    {
        QVector<T> result;
        if (count == 0 || m_size == 0)
            return result;

        count = qMin(count, m_size);
        result.reserve(count);

        size_t start = (m_head == 0 ? m_capacity - 1 : m_head - 1);
        for (size_t i = 0; i < count; ++i)
        {
            result.append(m_buffer[start]);
            start = (start == 0 ? m_capacity - 1 : start - 1);
        }

        return result;
    }

    // 获取指定范围数据（startPos：起始位置，count：数据长度）
    QVector<T> getRange(int startPos, size_t count)
    {
        QVector<T> result;
        if (count == 0 || m_size == 0)
            return result;

        // 处理起始位置为负的情况（向前偏移）
        if (startPos < 0)
            startPos += m_capacity;

        result.reserve(count);
        for (size_t i = 0; i < count; ++i)
        {
            size_t pos = (startPos + i) % m_capacity;
            result.append(m_buffer[pos]);
        }

        return result;
    }

    // 清空缓冲区
    void clear()
    {
        m_size = 0;
        m_head = 0;
        memset(m_buffer, 0, m_capacity * sizeof(T));
    }

    // 获取缓冲区当前大小
    size_t size() const { return m_size; }

    // 获取缓冲区容量
    size_t capacity() const { return m_capacity; }

private:
    size_t m_capacity;  // 缓冲区最大容量
    size_t m_size;      // 当前数据量
    size_t m_head;      // 下一个写入位置
    T* m_buffer;        // 数据存储数组
};

class USB3Interface : public QObject
{
    Q_OBJECT

public:
    explicit USB3Interface(QObject *parent = nullptr);
    ~USB3Interface() override;

    // 设备初始化
    bool initUSB3();
    // 关闭设备
    void closeUSB3();
    // 连续采集启动
    bool startContinuousAcquisition(int sampleRate, int bufferSize);
    // 停止采集
    void stopAcquisition();
    // 触发配置
    void setTriggerConfig(const QString& mode, double level, int channel, int preTriggerPercent);
    // 获取实时流式数据
    DualChannelData getStreamingData(int windowSize);
    // 获取触发后数据
    DualChannelData getTriggeredData();
    // 设备连接状态查询
    bool isDeviceConnected() const { return deviceConnected; }
    // 采集运行状态查询
    bool isAcquisitionRunning() const { return isRunning; }
    // 获取最新数据（新增方法）
    DualChannelData getLatestData();
    // 频谱相关方法（新增方法，空实现可根据需求扩展）
    QVector<double> getSpectrumData();
    QVector<double> getFrequencyData();
    int getSpectrumChannel();

signals:
    // 错误信息通知
    void errorOccurred(const QString& errorMsg);
    // 实时数据就绪通知（高频触发）
    void streamDataReady();
    // 触发事件通知
    void triggerOccurred(int triggerPos);
    // 采集状态变化通知
    void acquisitionStateChanged(bool isRunning);
    // 连接状态变化通知
    void connectionChanged(bool connected);

private slots:
    // 释放USB传输资源
    void releaseTransfers();

private:
    // USB传输回调函数
    static void transferCallback(libusb_transfer* transfer);
    // 处理流式数据
    void processStreamData(uint8_t *data, int size);
    // 触发条件检测
    bool checkTriggerCondition(uint16_t currentSample);
    // ADC转电压
    inline double adcToVoltage(uint16_t adcValue)
    {
        return (static_cast<double>(adcValue) / 65535.0) * 20.0 - 10.0;
    }

private:
    // USB相关成员
    libusb_device_handle* deviceHandle;  // USB设备句柄
    libusb_context* usbContext;          // libusb上下文
    libusb_transfer* transfers[NUM_TRANSFERS];  // 异步传输对象数组

    // 采集状态相关
    bool isRunning;              // 采集运行标志
    bool deviceConnected;        // 设备连接标志
    int currentSampleRate;       // 当前采样率（Hz）
    QThread* acquisitionThread;  // 采集事件处理线程
    QMutex dataMutex;            // 数据访问互斥锁

    // 数据缓冲区相关
    CircularBuffer<uint16_t> ch1StreamBuffer;  // 通道1流式数据缓冲区
    CircularBuffer<uint16_t> ch2StreamBuffer;  // 通道2流式数据缓冲区
    int displayWindowSize;                     // 显示窗口大小（样本数）

    // 触发相关
    bool triggerEnabled;         // 触发使能标志
    bool triggerDetected;        // 触发检测标志
    int triggerPosition;         // 触发位置（样本索引）
    QString triggerMode;         // 触发模式
    double triggerLevel;         // 触发电平（V）
    int triggerChannel;          // 触发通道（0=CH1，1=CH2）
    int preTriggerSamples;       // 预触发样本数
    int postTriggerSamples;      // 后触发样本数
    int postTriggerCounter;      // 后触发样本计数器
    uint16_t lastSample;         // 上一个样本值（用于边沿检测）
};

#endif // USB3INTERFACE_H
