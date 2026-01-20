#ifndef SIGNALANALYZER_H
#define SIGNALANALYZER_H

#include <QObject>
#include <QVector>
#include <QMutex>
class SignalAnalyzer : public QObject
{
    Q_OBJECT

public:
    explicit SignalAnalyzer(QObject *parent = nullptr);
    ~SignalAnalyzer();
    void parseAnalogPacket(const QByteArray& data);
   void processAnalogData(const QByteArray& data);
    void processSpectrumData(const QByteArray& data);
    bool hasNewData() const { return newDataAvailable; }
 void processCh2AnalogData(const QByteArray& data); // 新增：处理通道二数据
    QVector<double> getTimeData() const;
        QVector<double> getchushiData() const;
    QVector<double> getAnalogData() const;
    QVector<double> getSpectrumData() const;
    QVector<double> getFrequencyData() const;
   // QVector<QPointF> getCombinedData() const;//
    void saveToFile(const QString& fileName);
    void loadFromFile(const QString& fileName);
    void parseAnalogPacket();

    // *** 新增:请求FPGA计算频谱 ***
    //void requestSpectrumFromFPGA(int channel = 0);


    int getTriggerPosition() const;
    int getPreTriggerSamples() const;
    int getPostTriggerSamples() const;
    bool hasTrigger() const;



    void computeSpectrum(const QVector<double>& voltageData, int sampleRate);

    void processUSBDualChannelData(
        const QVector<double>& ch1Time,
        const QVector<double>& ch1Data,
        const QVector<double>& ch2Time,
        const QVector<double>& ch2Data,
        int triggerPos = -1,
        int preTrigger = 0,
        int postTrigger = 0
        );

    // 获取双通道数据
    QVector<double> getCh1TimeData() const;
    QVector<double> getCh1VoltageData() const;
    QVector<double> getCh2TimeData() const;
    QVector<double> getCh2VoltageData() const;

int sampleRate;//采样率设置

private:
 QByteArray m_receivedData; // 声明接收数据的成员变量
    void parseSpectrumPacket(const QByteArray& data);
    // 通道二原始数据
    QVector<quint16> ch2RawData;
     //QVector<QPointF> combinedData; //
   mutable QMutex dataMutex;
    QVector<double> timeData;
    QVector<double> analogData;
    QVector<double> chushiData;
    QVector<double> spectrumData;
    QVector<double> frequencyData;


    double spectrumStartFreq;
    double spectrumStepFreq;

    bool newDataAvailable;
    bool newSpectrumAvailable;



    void performFFT(const QVector<double>& input, QVector<double>& magnitudeDB);
    double hammingWindow(int n, int N);
    int triggerPosition;        // 触发点在数据中的索引位置
    int preTriggerSamples;      // 预触发样本数
    int postTriggerSamples;     // 后触发样本数
    bool hasTriggerInfo;        // 是否包含触发信息
    // // 新增: 获取触发位置
    // int getTriggerPosition() ;
    // int getPreTriggerSamples() ;
    // int getPostTriggerSamples();
    // bool hasTrigger();
    QVector<double> ch1TimeData;
    QVector<double> ch1VoltageData;
    QVector<double> ch2TimeData;
    QVector<double> ch2VoltageData;


};

#endif // SIGNALANALYZER_H
