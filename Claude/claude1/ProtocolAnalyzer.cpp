#include "ProtocolAnalyzer.h"
#include <QDataStream>
#include <QDebug>
#include <QColor>
ProtocolAnalyzer::ProtocolAnalyzer(QObject *parent)
    : QObject(parent)
    , protocolType("SPI")
    , lastProtocolInfo("")
    , newDataAvailable(false)
    , sampleRate(1000000.0)
{
    setupChannelConfigs();
}
QList<QColor> colors = {
    QColor(Qt::blue),
    QColor(Qt::red),
    QColor(Qt::green),
    QColor(Qt::magenta),
    QColor(Qt::cyan),
    QColor(Qt::darkYellow),
    QColor(Qt::darkCyan),
    QColor(Qt::darkGray)
};
void ProtocolAnalyzer::setupChannelConfigs()
{
    channelConfigs.clear();

    if (protocolType == "SPI") {
        // SPI协议配置：CLK, MOSI, MISO, CS
        channelConfigs.append({"CLK",  0.0, 3.3, QColor(Qt::blue),      true, 0});
        channelConfigs.append({"MOSI", 4.0, 7.3, QColor(Qt::red),       true, 1});
        channelConfigs.append({"MISO", 8.0, 11.3, QColor(Qt::green),    true, 2});
        channelConfigs.append({"CS",   12.0, 15.3, QColor(Qt::magenta), true, 3});

    } else if (protocolType == "I2C") {
        // I2C协议配置：SCL, SDA
        channelConfigs.append({"SCL", 0.0, 3.3, QColor(Qt::blue),  true, 0});
        channelConfigs.append({"SDA", 4.0, 7.3, QColor(Qt::red),   true, 1});

    } else if (protocolType == "UART") {
        // UART协议配置：TX, RX, RTS, CTS
        channelConfigs.append({"RX",  0.0, 3.3, QColor(Qt::blue),      true, 0});
        channelConfigs.append({"TX",  4.0, 7.3, QColor(Qt::red),       true, 1});
        channelConfigs.append({"RTS", 8.0, 11.3, QColor(Qt::green),    true, 2});
        channelConfigs.append({"CTS", 12.0, 15.3, QColor(Qt::magenta), true, 3});

    } else if (protocolType == "Custom") {
        // 自定义协议：8个通道
        QStringList names = {"CH0", "CH1", "CH2", "CH3", "CH4", "CH5", "CH6", "CH7"};
        QList<QColor> colors = {Qt::blue, Qt::red, Qt::green, Qt::magenta,
                                Qt::cyan, Qt::darkYellow, Qt::darkCyan, Qt::darkGray};

        for (int i = 0; i < 8; ++i) {
            channelConfigs.append({names[i], i * 4.0, i * 4.0 + 3.3, colors[i], true, i});
        }
    }

    qDebug() << "设置" << protocolType << "协议通道配置，共" << channelConfigs.size() << "个通道";
}

void ProtocolAnalyzer::processDigitalData(const QByteArray& data)
{
    QMutexLocker locker(&dataMutex);

    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

  //  quint32 sampleCount = 0;
   // quint32 fre = 0;//caiyang频率1M



    quint32 sampleCount = 512;
   // stream >> sampleCount>>fre;

    digitalSamples.clear();
    digitalSamples.reserve(sampleCount);

    for (quint32 i = 0; i < sampleCount; ++i) {
        quint8 sample;
        stream >> sample;

        DigitalSample ds;
        ds.timestamp = (double)i / sampleRate;
        ds.value = sample;
        digitalSamples.append(ds);
    }

    // 更新多通道显示数据
    updateChannelDisplay();

    // 根据协议类型进行分析
    if (protocolType == "SPI") {
        analyzeSPI();
    } else if (protocolType == "I2C") {
        analyzeI2C();
    } else if (protocolType == "UART") {
        analyzeUART();
    } else {
        analyzeCustom();
    }

    newDataAvailable = true;
    qDebug() << "处理数字数据完成：" << sampleCount << "个样本，协议：" << protocolType;
}

void ProtocolAnalyzer::updateChannelDisplay()
{
    multiChannelDisplayData.clear();
    multiChannelDisplayData.resize(channelConfigs.size());

    // 为每个通道准备数据
    for (int ch = 0; ch < channelConfigs.size(); ++ch) {
        const ChannelDisplayConfig& config = channelConfigs[ch];
        if (!config.enabled) continue;

        QVector<double>& channelData = multiChannelDisplayData[ch];
        channelData.reserve(digitalSamples.size());

        for (const DigitalSample& sample : digitalSamples) {
            // 提取该通道的位值
            bool bitValue = (sample.value >> config.bitIndex) & 0x01;

            // 转换为显示电平
            double displayVoltage = bitValue ? config.highVoltage : config.baseVoltage;
            channelData.append(displayVoltage);
        }

        qDebug() << "通道" << config.name << "数据准备完成，共" << channelData.size() << "个点";
    }
}

QVector<double> ProtocolAnalyzer::getTimeData() const
{
    QMutexLocker locker(&dataMutex);
    QVector<double> timeData;
    timeData.reserve(digitalSamples.size());

    for (const DigitalSample& sample : digitalSamples) {
        timeData.append(sample.timestamp);
    }
    return timeData;
}

QVector<QVector<double>> ProtocolAnalyzer::getMultiChannelData() const
{
    QMutexLocker locker(&dataMutex);
    return multiChannelDisplayData;
}

QVector<ChannelDisplayConfig> ProtocolAnalyzer::getChannelConfigs() const
{
    return channelConfigs;
}

QString ProtocolAnalyzer::getProtocolInfo() const
{
    return lastProtocolInfo;
}

void ProtocolAnalyzer::setProtocolType(const QString& type)
{
    if (protocolType != type) {
        protocolType = type;
        setupChannelConfigs();
        qDebug() << "协议类型已更改为：" << type;
    }
}

void ProtocolAnalyzer::analyzeSPI()
{
    QString analysis = "SPI 协议分析:\n";
    bool lastClk = false;
    bool inFrame = false;
    int bitCount = 0;
    int dataValue = 0;

    for (int i = 0; i < digitalSamples.size(); ++i) {
        int sample = digitalSamples[i].value;
        bool clk = sample & 0x01;   // CLK = bit 0
        bool mosi = (sample & 0x02) >> 1;  // MOSI = bit 1
        bool miso = (sample & 0x04) >> 2;  // MISO = bit 2
        bool cs = (sample & 0x08) >> 3;    // CS = bit 3
        qDebug()<<"miso"<<miso;
        // CS低电平开始帧
        if (!cs && !inFrame) {
            inFrame = true;
            bitCount = 0;
            dataValue = 0;
            analysis += QString("帧开始于 %1s (CS↓)\n").arg(digitalSamples[i].timestamp, 0, 'f', 6);
        }

        // 时钟上升沿采样数据
        if (clk && !lastClk && inFrame) {
            dataValue = (dataValue << 1) | (mosi ? 1 : 0);
            bitCount++;

            if (bitCount == 8) {
                analysis += QString("MOSI数据: 0x%1 (%2)\n")
                                .arg(dataValue, 2, 16, QChar('0')).arg(dataValue);
                bitCount = 0;
                dataValue = 0;
            }
        }

        // CS高电平结束帧
        if (cs && inFrame) {
            inFrame = false;
            analysis += "帧结束 (CS↑)\n\n";
        }

        lastClk = clk;
    }

    lastProtocolInfo = analysis;
    emit protocolAnalyzed(analysis);
}

void ProtocolAnalyzer::analyzeI2C()
{
    QString analysis = "I2C 协议分析:\n";

    bool lastScl = true, lastSda = true;
    bool inTransfer = false;
    int bitCount = 0;
    int currentByte = 0;

    for (int i = 1; i < digitalSamples.size(); ++i) {
        int sample = digitalSamples[i].value;
        bool scl = sample & 0x01;      // SCL = bit 0
        bool sda = (sample & 0x02) >> 1;  // SDA = bit 1


        // START条件检测：SCL高时SDA下降
        if (scl && lastScl && !sda && lastSda) {
            analysis += QString("START条件于 %1s\n").arg(digitalSamples[i].timestamp, 0, 'f', 6);
            inTransfer = true;
            bitCount = 0;
            currentByte = 0;
        }

        // STOP条件检测：SCL高时SDA上升
        if (scl && lastScl && sda && !lastSda) {
            analysis += QString("STOP条件于 %1s\n\n").arg(digitalSamples[i].timestamp, 0, 'f', 6);
            inTransfer = false;
        }

        // 时钟上升沿采样数据
        if (scl && !lastScl && inTransfer) {
            if (bitCount < 8) {
                currentByte = (currentByte << 1) | (sda ? 1 : 0);
                bitCount++;

                if (bitCount == 8) {
                    analysis += QString("数据字节: 0x%1 (%2)\n")
                                    .arg(currentByte, 2, 16, QChar('0')).arg(currentByte);
                }
            } else if (bitCount == 8) {
                // ACK/NACK位
                analysis += QString("ACK: %1\n").arg(sda ? "NACK" : "ACK");
                bitCount = 0;
                currentByte = 0;
            }
        }

        lastScl = scl;
        lastSda = sda;
    }

    lastProtocolInfo = analysis;
    emit protocolAnalyzed(analysis);
}

// void ProtocolAnalyzer::analyzeUART()
// {
//     QString analysis = "UART 协议分析:\n";

//     // 简化的UART分析 - 检测TX线的数据
//     bool lastTx = true;
//     int bitCount = 0;
//     int currentByte = 0;
//     bool inByte = false;

//     //     int sampleSkipCounter = 0; // 采样点间隔计数器
//     for (int i = 1; i < digitalSamples.size(); ++i) {
//         int sample = digitalSamples[i].value;
//         bool tx = sample & 0x01;  // TX = bit 0

//         // 起始位检测：TX从高到低
//         if (!tx && lastTx && !inByte) {
//             analysis += QString("起始位于 %1s\n").arg(digitalSamples[i].timestamp, 0, 'f', 6);
//             inByte = true;
//             bitCount = 0;
//             currentByte = 0;
//         }

//         // 在字节传输过程中采样数据位
//         if (inByte && bitCount >= 1 && bitCount <= 8) {
//             currentByte |= (tx ? 1 : 0) << (bitCount - 1);

//             if (bitCount == 8) {
//                 analysis += QString("数据字节: 0x%1 (%2) '%3'\n")
//                                 .arg(currentByte, 2, 16, QChar('0'))
//                                 .arg(currentByte)
//                                 .arg(QChar(currentByte).isPrint() ? QChar(currentByte) : '?');
//                 inByte = false;
//             }
//         }

//         if (inByte) bitCount++;
//         lastTx = tx;
//     }

//     lastProtocolInfo = analysis;
//     emit protocolAnalyzed(analysis);
// }












void ProtocolAnalyzer::analyzeUART()
{
    QString analysis = "UART 协议分析:\n";
    int baudRate = 9600; // 默认波特率

    // 计算采样间隔: 每个位对应的采样点数 = 采样率 / 波特率
   // int sampleInterval = static_cast<int>(sampleRate / baudRate);
    int sampleInterval = 12 ;
    // ====== 关键修正: 明确RX/TX的实际物理含义 ======
    // 实际硬件连接情况:
    // - bit0 (标记为TX) 实际连接的是 **接收数据线** (外部设备的TX -> FPGA的RX)
    // - bit1 (标记为RX) 实际连接的是 **发送数据线** (FPGA的TX -> 外部设备的RX)
    // 因此解析时应该从 bit0 读取接收到的数据

    analysis += "=== 接收数据解析 (RX线,实际对应bit0) ===\n";

    bool lastRxBit = true;      // 上一个RX位状态
    int bitCount = 0;           // 当前位序号(0=起始位, 1-8=数据位)
    int currentByte = 0;        // 正在解析的字节
    bool inByte = false;        // 是否处于字节解析状态
    int sampleSkipCounter = 0;  // 采样点间隔计数器

    for (int i = 1; i < digitalSamples.size(); ++i) {
        int sample = digitalSamples[i].value;

        // *** 核心修正: 从bit0提取RX数据 (接收线) ***
        bool rxBit = sample & 0x01;  // bit0 = 实际的RX接收数据

        // 起始位检测: RX从高到低跳变 (UART起始位为0)
        if (!rxBit && lastRxBit && !inByte) {
            analysis += QString("📥 起始位于 %1s\n")
                            .arg(digitalSamples[i].timestamp, 0, 'f', 6);

            inByte = true;
            bitCount = 0;
            currentByte = 0;
            sampleSkipCounter = 0;
        }

        // 字节解析状态
        if (inByte) {
            sampleSkipCounter++;

            // 每隔sampleInterval个采样点读取一位数据
            if (sampleSkipCounter >= sampleInterval) {
                bitCount++;
                sampleSkipCounter = 0;

                // 读取数据位 (1-8位, LSB先传输)
                if (bitCount >= 1 && bitCount <= 8) {
                    currentByte |= (rxBit ? 1 : 0) << (bitCount - 1);

                    // 8位数据接收完成
                    if (bitCount == 8) {
                        char asciiChar = (currentByte >= 32 && currentByte <= 126)
                        ? static_cast<char>(currentByte) : '?';

                        analysis += QString("   数据: 0x%1 (%2) '%3'\n")
                                        .arg(currentByte, 2, 16, QChar('0'))  // 十六进制
                                        .arg(currentByte)                     // 十进制
                                        .arg(asciiChar);                      // ASCII字符

                        inByte = false;
                    }
                }
            }
        }

        lastRxBit = rxBit;
    }

    // 如果解析到一半结束，添加未完成提示
    // if (inByte) {
    //     analysis += "警告：检测到未完成的字节传输\n";
    // }

    lastProtocolInfo = analysis;
    emit protocolAnalyzed(analysis);
}
// void ProtocolAnalyzer::analyzeUART()
// {
//     QString analysis = "UART 协议分析:\n";
//     int baudRate = 9600; // 默认波特率设为9600
//     int sampleInterval = 8; // 采样点间隔，初始值为8

//     // 每个位的时间是 1.0 / baudRate 秒，每个采样点的时间是 1.0 / sampleRate 秒
//     // 所以每个位对应的采样点数量约为 sampleRate / baudRate
//     sampleInterval = static_cast<int>(sampleRate / baudRate);

//     // UART分析 - 检测RX线的数据（从bit1提取RX线状态）
//     bool lastRx = true;
//     int bitCount = 0;          // 当前解析的位序号（0-8，0为起始位）
//     int currentByte = 0;       // 正在解析的字节
//     bool inByte = false;       // 是否处于字节解析状态
//     int sampleSkipCounter = 0; // 采样点间隔计数器

//     for (int i = 1; i < digitalSamples.size(); ++i) {
//         int sample = digitalSamples[i].value;
//         bool rx = (sample & 0x02) >> 1;  // RX = bit 1（从bit1提取RX线状态）

//         // 起始位检测：RX从高到低跳变，且不在字节解析状态
//         if (!rx && lastRx && !inByte) {
//             analysis += QString("起始位于 %1s\n").arg(digitalSamples[i].timestamp, 0, 'f', 6);
//             inByte = true;
//             bitCount = 0;         // 起始位为第0位
//             currentByte = 0;
//             sampleSkipCounter = 0; // 重置间隔计数器
//         }

//         // 处于字节解析状态时处理
//         if (inByte) {
//             // 间隔计数器累加（每过一个采样点+1）
//             sampleSkipCounter++;

//             // 当间隔达到设定的采样间隔时，读取当前位（跳过起始位，处理1-8位数据位）
//             if (sampleSkipCounter >= sampleInterval) {
//                 bitCount++;               // 位序号递增
//                 sampleSkipCounter = 0;    // 重置间隔计数器

//                 // 处理数据位（1-8位）
//                 if (bitCount >= 1 && bitCount <= 8) {
//                     // 将当前RX状态存入字节（低位在前）
//                     currentByte |= (rx ? 1 : 0) << (bitCount - 1);

//                     // 8位数据位解析完成
//                     if (bitCount == 8) {
//                         analysis += QString("数据字节: 0x%1 (%2) '%3'\n")
//                                         .arg(currentByte, 2, 16, QChar('0')) // 十六进制
//                                         .arg(currentByte)                     // 十进制
//                                         .arg(QChar(currentByte).isPrint() ? QChar(currentByte) : '?'); // ASCII字符
//                         inByte = false; // 结束当前字节解析
//                     }
//                 }
//             }
//         }

//         lastRx = rx; // 更新上一个采样点的RX状态
//     }

//     // 如果解析到一半结束，添加未完成提示
//     // if (inByte) {
//     //     analysis += "警告：检测到未完成的字节传输\n";
//     // }

//     lastProtocolInfo = analysis;
//     emit protocolAnalyzed(analysis);
// }
void ProtocolAnalyzer::analyzeCustom()
{
    QString analysis = "自定义协议分析:\n";
    analysis += QString("样本数量: %1\n").arg(digitalSamples.size());
    analysis += QString("持续时间: %1s\n").arg(
        digitalSamples.isEmpty() ? 0.0 : digitalSamples.last().timestamp, 0, 'f', 6);

    // 统计每个通道的跳变次数
    QVector<int> transitionCounts(8, 0);

    if (!digitalSamples.isEmpty()) {
        quint8 lastValue = digitalSamples[0].value;

        for (int i = 1; i < digitalSamples.size(); ++i) {
            quint8 currentValue = digitalSamples[i].value;
            quint8 changedBits = lastValue ^ currentValue;

            for (int bit = 0; bit < 8; ++bit) {
                if (changedBits & (1 << bit)) {
                    transitionCounts[bit]++;
                }
            }

            lastValue = currentValue;
        }

        analysis += "各通道跳变统计:\n";
        for (int i = 0; i < channelConfigs.size() && i < 8; ++i) {
            analysis += QString("  %1: %2次跳变\n")
                            .arg(channelConfigs[i].name).arg(transitionCounts[i]);
        }
    }

    lastProtocolInfo = analysis;
    emit protocolAnalyzed(analysis);
}
