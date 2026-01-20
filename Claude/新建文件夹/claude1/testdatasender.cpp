#include "TestDataSender.h"
#include <QDataStream>
#include <QRandomGenerator>

TestDataSender::TestDataSender(QObject *parent)
    : QObject(parent)
    , udpSocket(nullptr)
    , sendTimer(nullptr)
    , targetPort(0)
    , packetCounter(0)
    , sending(false)
{
    udpSocket = new QUdpSocket(this);
    sendTimer = new QTimer(this);
    connect(sendTimer, &QTimer::timeout, this, &TestDataSender::onTimerTimeout);
}

TestDataSender::~TestDataSender()
{
    stopSending();
}

void TestDataSender::startSending(const QString& targetIP, int targetPort)
{
    this->targetIP = targetIP;
    this->targetPort = targetPort;

    qDebug() << "Starting test data sender to" << targetIP << ":" << targetPort;

    sendTimer->start(1000); // 每秒发送一次
    sending = true;
}

void TestDataSender::stopSending()
{
    sendTimer->stop();
    sending = false;
    qDebug() << "Stopped test data sender";
}

void TestDataSender::onTimerTimeout()
{
    if (!sending) return;

    // 循环发送不同类型的数据包
    switch (packetCounter % 3) {
    case 0:
        sendAnalogPacket();
        break;
    case 1:
        sendSpectrumPacket();
        break;
    case 2:
        sendDigitalPacket();
        break;
    }

    packetCounter++;
}

void TestDataSender::sendAnalogPacket()
{
    QByteArray packet = generateAnalogData();
    qint64 sentBytes = udpSocket->writeDatagram(packet, QHostAddress(targetIP), targetPort);
    qDebug() << "Sent analog packet:" << sentBytes << "bytes";
}

void TestDataSender::sendSpectrumPacket()
{
    QByteArray packet = generateSpectrumData();
    qint64 sentBytes = udpSocket->writeDatagram(packet, QHostAddress(targetIP), targetPort);
    qDebug() << "Sent spectrum packet:" << sentBytes << "bytes";
}

void TestDataSender::sendDigitalPacket()
{
    QByteArray packet = generateDigitalData();
    qint64 sentBytes = udpSocket->writeDatagram(packet, QHostAddress(targetIP), targetPort);
    qDebug() << "Sent digital packet:" << sentBytes << "bytes";
}

QByteArray TestDataSender::generateAnalogData(int sampleCount, double frequency, double amplitude)
{
    QByteArray packet;
    QDataStream stream(&packet, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);

    // 包头：数据包类型 (0x01)
    stream << quint32(0x01);

    // 采样点数和采样率
    stream << quint32(sampleCount);
    stream << float(100000.0); // 100kHz采样率

    // 生成正弦波 + 噪声
    for (int i = 0; i < sampleCount; ++i) {
        double t = static_cast<double>(i) / 100000.0;
        double signal = amplitude * qSin(2.0 * M_PI * frequency * t);
        double noise = 0.1 * (QRandomGenerator::global()->bounded(2.0) - 1.0);
        double combined = signal + noise;

        // 转换为16位ADC值（±10V范围）
        double clamped = qBound(-10.0, combined, 10.0);
        quint16 adcValue = static_cast<quint16>((clamped + 10.0) * 65535.0 / 20.0);
        stream << adcValue;
    }

    return packet;
}

QByteArray TestDataSender::generateSpectrumData(int points, double signalFreq)
{
    QByteArray packet;
    QDataStream stream(&packet, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);

    // 包头：数据包类型 (0x02)
    stream << quint32(0x02);

    // 频谱点数
    stream << quint32(points);

    // 起始频率和频率步进
    stream << float(0.0);           // 起始频率
    stream << float(195.31);        // 频率步进 (100000/512)

    // 生成频谱数据
    for (int i = 0; i < points; ++i) {
        double freq = i * 195.31;
        float magnitude_db;

        // 在信号频率附近产生峰值
        if (qAbs(freq - signalFreq) < 100.0) {
            magnitude_db = -6.0 + QRandomGenerator::global()->bounded(2.0); // 峰值
        } else {
            magnitude_db = -80.0 + QRandomGenerator::global()->bounded(10.0); // 噪声底
        }

        stream << magnitude_db;
    }

    return packet;
}

QByteArray TestDataSender::generateDigitalData(int sampleCount)
{
    QByteArray packet;
    QDataStream stream(&packet, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);

    // 包头：数据包类型 (0x03)
    stream << quint32(0x03);

    // 采样点数
    stream << quint32(sampleCount);

    // 生成SPI通信数据
    quint8 spiData = 0xA5; // 要发送的数据

    for (int i = 0; i < sampleCount; ++i) {
        quint8 digitalVal = 0x00;

        if (i < 20) {
            // 空闲状态：CS=1
            digitalVal = 0x08;
        } else if (i < 40) {
            // 开始传输：CS=0
            digitalVal = 0x00;
        } else if (i < 200) {
            // 数据传输阶段
            int bitIndex = ((i - 40) / 10) % 8;
            bool clkPhase = ((i - 40) % 10) < 5;

            quint8 clk = clkPhase ? 1 : 0;
            quint8 mosi = (spiData >> (7 - bitIndex)) & 1;
            quint8 miso = mosi; // 回环
            quint8 cs = 0;

            digitalVal = (cs << 3) | (miso << 2) | (mosi << 1) | clk;
        } else {
            // 结束：CS=1
            digitalVal = 0x08;
        }

        stream << digitalVal;
    }

    return packet;
}
