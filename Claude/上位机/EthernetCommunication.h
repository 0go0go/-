#ifndef ETHERNETCOMMUNICATION_H
#define ETHERNETCOMMUNICATION_H

#include <QObject>
#include <QUdpSocket>
#include <QTcpSocket>
#include <QTimer>
#include <QVariantMap>
#include <QTcpSocket>
#include <QObject>
#include <QUdpSocket>
class EthernetCommunication : public QObject
{
    Q_OBJECT

public:
    explicit EthernetCommunication(QObject *parent = nullptr);
    ~EthernetCommunication();

    bool connectToFPGA(const QString& ip, int port);
    void disconnect();
    bool startAcquisition(const QVariantMap& config);
    void stopAcquisition();
    bool sendCommand(const QByteArray& command);
    bool sendWaveformData(int channel, const QVector<double>& waveform, double frequency, double amplitude);
QByteArray createCommandPacket(const QString& command, const QVariantMap& params);

  void sendNumberOnXPress();
bool startDigitalAcquisition(const QVariantMap& config);
void stopDigitalAcquisition();
struct SHUJV {
    quint8 xieyi = 0 ;
    quint8 caiyanglv = 0 ;
    quint8 moshi = 2;
    quint16 xshensuo = 1;//分频
    quint16 chufadianping = 1;

    quint8 CH1 = 0;
    quint8 weishu1 = 1;
    quint8 CH2 = 0;
      quint8 weishu2 = 1;
    quint32 xuliepinlv1 = 10;

  quint32 xuliepinlv2 = 10;

    // ===== 新增：DAC波形参数 =====
    quint8  dacMode = 0;           // DAC模式：1=正弦 2=方波 3=三角 0=手绘
    quint32 dacFrequency = 1000;   // 频率(Hz)
    quint8  dacDutyCycle = 50;     // 占空比(1-99)
    quint16 dacAmplitude = 0;      // 基波幅值(ADC码值 0-65535)
    quint16 dacHarmonic[9] = {1}; // 谐波幅值数组(H1-H10)

    QVector<quint8> shouhuiboxing; // 手绘波形数据

};
  SHUJV mshujv;
QByteArray shuJVToByteArray(const SHUJV& shuJV) {
    QByteArray byteArray;
    QDataStream stream(&byteArray, QIODevice::WriteOnly);

    stream << quint16  (0x00AD) ;  // 包头
    stream << shuJV.xieyi;
   stream << shuJV.caiyanglv  ;
    stream << shuJV.moshi;      // 魔数
    stream << shuJV.xshensuo;   // 分频
    quint16 ccff = 65535-shuJV.chufadianping;
    stream << ccff ;


    stream << shuJV.CH1;
    stream <<   shuJV.weishu1 ;
     stream << shuJV.xuliepinlv1;

     stream << shuJV.CH2 ;
    stream <<   shuJV.weishu2 ;
     stream << shuJV.xuliepinlv2;






    // 新增 DAC 波形参数
    stream << shuJV.dacMode;
    stream << shuJV.dacFrequency;
    stream << shuJV.dacDutyCycle;
    stream << shuJV.dacAmplitude;
    for (int i = 0; i < 9; ++i) {
        stream << shuJV.dacHarmonic[i];
    }

    // 手绘波形数据（仅dacMode=0时发送）
    if (shuJV.dacMode == 0 && !shuJV.shouhuiboxing.isEmpty()) {
//   stream << quint32(shuJV.shouhuiboxing.size());
        for (quint8 val : shuJV.shouhuiboxing) {
            stream << val;


        }
        qDebug() << "手绘波形点数" << shuJV.shouhuiboxing.size();
    } else {
      //  stream << quint32(0);
        for (int i = 0; i <538; ++i) {
            stream << quint8(0);
        }// 无手绘数据
    }

    stream <<quint16  ( 0xBEEF);  // 包尾
    return byteArray;
}



// 流数据缓冲区(用于拼包，仅CH1)
struct StreamBuffer {
    quint16 sequenceNumber = 0;
    int expectedPackets = 0;
    int receivedPackets = 0;
    QVector<quint16> ch1RawData;  // 只保留CH1

    void reset() {
        receivedPackets = 0;
        ch1RawData.clear();
    }
};
struct StreamPacket {
    quint16 sequenceNumber = 0;    // 序列号(0x0000-0xFFFF循环)
    quint32 totalPackets = 0x10000; // 固定65536个包
    quint32 packetIndex = 0;       // 当前包索引（等于sequenceNumber）
    quint32 samplesInPacket = 512;  // 固定512样本/包
    QVector<quint16> ch1Samples;    // CH1数据
    QVector<quint16> ch2Samples;    // CH2数据(流模式下为空)
};
StreamPacket parseStreamPacket(const QByteArray& data);



signals:
    void dataReceived(const QByteArray& data);
    void connectionChanged(bool connected);
    void xshensuoChanged(int value);

    // 其他成员...
private slots:
    void onUdpDataReceived();
   // void onTcpDataReceived();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    QUdpSocket *udpSocket;
     QByteArray createDigitalAcquisitionPacket(const QVariantMap& config);
 //   QTcpSocket *tcpSocket;
    QString fpgaIP;
    int fpgaPort;
    bool connected;
int xButtonCounter;

};

//     QByteArray shuJVToByteArray(const SHUJV& shuJV) {
//         QByteArray byteArray;
//         QDataStream stream(&byteArray, QIODevice::WriteOnly);
//         // 按照顺序写入结构体的各个成员
//        // stream <<
//        stream << quint32(0xDEAD);
//    stream << shuJV.moshi;        // 魔数
//          stream << shuJV.xshensuo;


//         stream << shuJV.chufadianping;
//         // 对于 QVector<double> 类型的 shouhuiboxing，需要逐个写入元素
//         // stream << static_cast<quint32>(512);
//         // for (  quint16 val : shuJV.shouhuiboxing) {
//         //     stream << val;
//         // }
//         stream <<quint32(0xBEEF);
//         return byteArray;
//     }
// };

#endif // ETHERNETCOMMUNICATION_H
