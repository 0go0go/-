#include "EthernetCommunication.h"
#include <QHostAddress>
#include <QDataStream>
#include <QThread>
#include <QNetworkInterface>
EthernetCommunication::EthernetCommunication(QObject *parent)
    : QObject(parent)
    , udpSocket(nullptr)
    //,tcpSocket(nullptr)
    , fpgaIP("")
    , fpgaPort()
    , connected(false)
   , xButtonCounter(0)
{
    udpSocket = new QUdpSocket(this);
   // tcpSocket = new QTcpSocket(this);
   // connect(udpSocket, &QUdpSocket::readyRead,
    //        this, &EthernetCommunication::onUdpDataReceived);
    connect(udpSocket, &QUdpSocket::errorOccurred, this, &EthernetCommunication::onSocketError);
   // connect(tcpSocket, &QTcpSocket::readyRead,
      //      this, &EthernetCommunication::onTcpDataReceived);
    //connect(tcpSocket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
       //     this, &EthernetCommunication::onConnectionError);
}


EthernetCommunication::~EthernetCommunication()
{
    disconnect();
}

bool EthernetCommunication::connectToFPGA(const QString& ip, int port)
{
    fpgaIP = ip;
    fpgaPort = port;
    qDebug() << "Binding UDP socket...";
    //qDebug() << "Local address options:" << QNetworkInterface::allAddresses();



    // 绑定UDP端口用于接收数据
    if (udpSocket->bind(QHostAddress("192.168.0.3"),6102)) {
        connected = true;
        emit connectionChanged(true);
        // connect(udpSocket, &QUdpSocket::readyRead,
        //         this, &EthernetCommunication::onUdpDataReceived);
        bool isConnected = connect(udpSocket, &QUdpSocket::readyRead,
                                   this, &EthernetCommunication::onUdpDataReceived);
        qDebug() << "信号关联是否成功：" << isConnected;
        qDebug() << "信号关联是否成功：" << isConnected;
         qDebug() << "上位机监听端口：" << udpSocket->localPort();
        // 发送连接请求到FPGA
      //  QVariantMap connectParams;
       // connectParams["client_port"] = port;
       // QByteArray connectPacket = createCommandPacket("8", connectParams);
     // QByteArray connectPacket = createCommandPacket("8",QVariantMap() );
        // 向FPGA发送连接请求
      //  udpSocket->writeDatagram(connectPacket, QHostAddress(ip), port);
        //if (bindSuccess) {
            qDebug() << "UDP socket successfully bound to port:" << udpSocket->localPort();
            qDebug() << "Local address:" << udpSocket->localAddress().toString();
       // }
        return true;
    }

    return false;
}

void EthernetCommunication::disconnect()
{
    if (connected) {
        // 发送断开连接命令
     //   QByteArray disconnectPacket = createCommandPacket("5", QVariantMap());
      //  udpSocket->writeDatagram(disconnectPacket, QHostAddress(fpgaIP), fpgaPort);
    }

    if (udpSocket->state() == QAbstractSocket::BoundState) {
        udpSocket->close();
    }

    connected = false;
    emit connectionChanged(false);
}










bool EthernetCommunication::startDigitalAcquisition(const QVariantMap& config)
{

    if (!connected) return false;
    mshujv.moshi=1;

    qDebug() << "ceshi" << mshujv.moshi;
    QByteArray packet = createDigitalAcquisitionPacket(config);
    QByteArray startD = shuJVToByteArray(mshujv);


    for(int i=0;i<30;i++){

    QThread::msleep(10);
    sendCommand(startD);


    }

  return 1;
}

void EthernetCommunication::stopDigitalAcquisition()
{
    QVariantMap stopConfig;
    stopConfig["command"] = "STOP_DIGITAL";
    mshujv.moshi=2;
    QByteArray stopPacket = createCommandPacket("STOP_DIGITAL", stopConfig);
 QByteArray stopD = shuJVToByteArray(mshujv);


 for(int i=0;i<30;i++){

    QThread::msleep(10);
 sendCommand(stopD );
 }
}

QByteArray EthernetCommunication::createDigitalAcquisitionPacket(const QVariantMap& config)
{
    QByteArray packet;
    QDataStream stream(&packet, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);

    // 包头
    stream << (quint32)0x10; // 数字采集命令

    // 参数
    stream << config["sampleRate"].toInt();
    stream << config["bufferSize"].toInt();

    QString protocol = config["protocol"].toString();
    quint8 protocolCode = 0;
    if (protocol == "SPI") protocolCode = 1;
    else if (protocol == "I2C") protocolCode = 2;
    else if (protocol == "UART") protocolCode = 3;
    else if (protocol == "CAN") protocolCode = 4;

    stream << protocolCode;

    return packet;
}













bool EthernetCommunication::startAcquisition(const QVariantMap& config)
{
    if (!connected) return false;
 mshujv.moshi=0;
    QByteArray packet = createCommandPacket("START_ACQ", config);
  //  return sendCommand(packet);
    QByteArray startA = shuJVToByteArray(mshujv);
    for(int i=0;i<30;i++){    QThread::msleep(10);
        sendCommand(startA);}
   return 1;
}

void EthernetCommunication::stopAcquisition()
{
    if (!connected) return;
 mshujv.moshi=2;
    QByteArray packet = createCommandPacket("STOP_ACQ", QVariantMap());
   //  sendCommand(packet);
    QByteArray stopA = shuJVToByteArray(mshujv);
    for(int i=0;i<30;i++){     QThread::msleep(10);
        sendCommand(stopA );}
}

bool EthernetCommunication::sendCommand(const QByteArray& command)
{
    if (!connected || udpSocket->state() != QAbstractSocket::BoundState) {
        return false;
    }

    qint64 bytesWritten = udpSocket->writeDatagram(command, QHostAddress(fpgaIP), fpgaPort);

    return (bytesWritten == command.size());
}

// void EthernetCommunication::onUdpDataReceived()
// {
//     while (udpSocket->hasPendingDatagrams()) {
//         QByteArray buffer;
//         buffer.resize(udpSocket->pendingDatagramSize());

//         QHostAddress sender;
//         quint16 senderPort;

//         udpSocket->readDatagram(buffer.data(), buffer.size(), &sender, &senderPort);
//         emit dataReceived(buffer);
//     }
// }
void EthernetCommunication::onUdpDataReceived()
{
    qDebug() << "onUdpDataReceived";
    // 在绑定端口后添加

    while (udpSocket->hasPendingDatagrams()) {
        QByteArray buffer;
        buffer.resize(udpSocket->pendingDatagramSize());

        QHostAddress sender;
        quint16 senderPort;

        // 读取数据包
        udpSocket->readDatagram(buffer.data(), buffer.size(), &sender, &senderPort);
        QString senderIp = sender.toString();
        // 移除 IPv4 映射的 IPv6 前缀
        if (senderIp.startsWith("::ffff:")) {
            senderIp = senderIp.mid(7); // 从第 7 个字符开始截取
        }
        if (senderIp != fpgaIP) {
            qDebug() << "忽略来自无效设备的数据：" << senderIp << ":" << senderPort;
            continue;
        }
        // 输出接收到的原始数据（十六进制）
        qDebug() << "Received Data:" << buffer.toHex();

        // 发射接收到数据的信号
        emit dataReceived(buffer);
    }
}

void EthernetCommunication::onSocketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    connected = false;
    emit connectionChanged(false);
}

QByteArray EthernetCommunication::createCommandPacket(const QString& command, const QVariantMap& params)
{
    QByteArray packet;
    QDataStream stream(&packet, QIODevice::WriteOnly);
    // Protocol header
    stream << quint32(0xDEADBEEF); // 魔数
    stream << quint16(0); // 协议版本
    stream << command;//命令字符串
    stream << params;//参数
    return packet;
}



bool EthernetCommunication::sendWaveformData(int channel, const QVector<double>& waveform, double frequency, double amplitude)
{
    if (!connected || waveform.isEmpty()) {
        return false;
    }
 //EthernetCommunication ethComm;
    // 创建波形数据包
    QByteArray waveformPacket;
    QDataStream stream(&waveformPacket, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    qDebug() << "手绘波形数据" ;
    // 包头：魔数和命令类型
    stream << quint32(0xDEADBEEF); // 魔数
    stream << quint32(0x10);       // 波形上传命令

    // 配置信息
    stream << quint32(channel);
    stream << quint32(waveform.size());
    stream << float(frequency);
    stream << float(amplitude);
    mshujv.shouhuiboxing.clear();
    // 波形数据：转换为16位整数
    for (double value : waveform) {
        // 限制幅度范围到±amplitude，转换为16位DAC值
        double clampedValue = qBound(-amplitude, value, amplitude);
        // 转换为0-65535范围的无符号整数
        quint16 dacValue = static_cast<quint16>((clampedValue + amplitude) * 65535.0 / (2.0 * amplitude));
        stream << dacValue;

        // 将dacValue转换为double并添加到shouhuiboxing中
        mshujv.shouhuiboxing.append(static_cast< quint16>(dacValue));

    }

    QByteArray SHOUHUI = shuJVToByteArray(mshujv);
    sendCommand(SHOUHUI);
    // // 分片发送大数据包（UDP有长度限制）
    // const int maxUdpSize = 1400; // 安全的UDP包大小
    // int totalSize = waveformPacket.size();
    // int offset = 0;
    // int packetIndex = 0;
    // int totalPackets = (totalSize + maxUdpSize - 1) / maxUdpSize;

    // while (offset < totalSize) {
    //     int chunkSize = qMin(maxUdpSize - 16, totalSize - offset); // 预留16字节包头

    //     QByteArray chunk;
    //     QDataStream chunkStream(&chunk, QIODevice::WriteOnly);
    //     chunkStream.setByteOrder(QDataStream::LittleEndian);

    //     // 分片包头
    //     chunkStream << quint32(0xFEEDFACE); // 分片包魔数
    //     chunkStream << quint32(packetIndex);
    //     chunkStream << quint32(totalPackets);
    //     chunkStream << quint32(chunkSize);

    //     // 数据
    //     chunk.append(waveformPacket.mid(offset, chunkSize));

    //     // 发送分片
    //     //qint64 bytesWritten = udpSocket->writeDatagram(chunk, QHostAddress(fpgaIP), fpgaPort);
    //     // if (bytesWritten != chunk.size()) {
    //     //     return false;
    //     // }

    //     offset += chunkSize;
    //     packetIndex++;

    //     // 小延时避免丢包
    //     QThread::msleep(1);
    // }

    return true;
}











// 其他已有的函数实现...

// 实现X按键发送数字功能
void EthernetCommunication::sendNumberOnXPress()
{
    // 检查是否已连接
    if (!connected) {
        qDebug() << "未连接到FPGA，无法发送数据";
        return;
    }

    // 创建发送数据包
   // QByteArray packet;
    //QDataStream stream(&packet, QIODevice::WriteOnly);
   // stream.setByteOrder(QDataStream::LittleEndian);

    // 包头：自定义命令类型，比如0x20表示X按键数据
   // stream << (quint32)0x20;
    // 发送当前计数器值
  //  stream << (quint8)xButtonCounter;

    qDebug() << "发送X按键数据:" << xButtonCounter;

  //   // 发送数据
  // //  sendCommand(packet);
  //   QByteArray Xshensuo = shuJVToByteArray(mshujv);
  //   for(int i=0;i<300;i++){



  //         QThread::msleep(20);



  //       sendCommand(Xshensuo);}





  //   // 更新计数器：0-10循环
  //   xButtonCounter++;
  //   if (xButtonCounter > 10) {
  //       xButtonCounter = 0;
  //   }
  //   mshujv.xshensuo = xButtonCounter;
  //    emit xshensuoChanged(mshujv.xshensuo);
}


EthernetCommunication::StreamPacket EthernetCommunication::parseStreamPacket(const QByteArray& data)
{
    StreamPacket packet;

    // 固定格式验证
    const int EXPECTED_SIZE = 1026; // 2字节序列号 + 1024字节数据(512样本*2)
    const int SAMPLES_PER_PACKET = 512;

    if (data.size() != EXPECTED_SIZE) {
        qDebug() << "Invalid stream packet size! Expected" << EXPECTED_SIZE
                 << "bytes, got" << data.size();
        return packet; // 返回空packet
    }

    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

    // 1. 解析包头（仅2字节序列号）
    stream >> packet.sequenceNumber;

    // 2. 设置固定参数
    packet.totalPackets = 0x10000;        // 固定65536个包
    packet.packetIndex = packet.sequenceNumber; // 序列号即包索引
    packet.samplesInPacket = SAMPLES_PER_PACKET; // 固定512样本/包

    qDebug() << "Stream Packet Parsed:"
             << "Seq=" << Qt::hex << packet.sequenceNumber << Qt::dec
             << "(" << packet.sequenceNumber << ")"
             << "Samples=" << packet.samplesInPacket;

    // 3. 解析CH1数据（固定512个样本）
    packet.ch1Samples.clear();
    packet.ch1Samples.reserve(SAMPLES_PER_PACKET);

    for (int i = 0; i < SAMPLES_PER_PACKET; ++i) {
        if (stream.atEnd()) {
            qDebug() << "Stream ended unexpectedly at sample" << i;
            break;
        }

        quint16 sample;
        stream >> sample;
        packet.ch1Samples.append(sample);
    }

    // 4. 验证解析结果
    if (packet.ch1Samples.size() != SAMPLES_PER_PACKET) {
        qDebug() << "Warning: Parsed" << packet.ch1Samples.size()
        << "samples, expected" << SAMPLES_PER_PACKET;
    }

    // 5. CH2数据为空（不再解析）
    packet.ch2Samples.clear();

    return packet;
}
