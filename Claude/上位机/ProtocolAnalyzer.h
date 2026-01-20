#ifndef PROTOCOLANALYZER_H
#define PROTOCOLANALYZER_H

#include <QObject>
#include <QVector>
#include <QMutex>
#include <QString>
#include <QDebug>
#include <QColor>
struct DigitalSample {
    double timestamp;
    quint8 value;  // 8位数字值，每位代表一个通道
};

struct ChannelDisplayConfig {
    QString name;
    double baseVoltage;     // 基础电平 (V)
    double highVoltage;     // 高电平 (V)
   QColor color;           // 显示颜色
    bool enabled;           // 是否显示
    int bitIndex;           // 在数据字节中的位索引
};

class ProtocolAnalyzer : public QObject
{
    Q_OBJECT

public:
    explicit ProtocolAnalyzer(QObject *parent = nullptr);

    // 处理数字数据
    void processDigitalData(const QByteArray& data);

    // 获取显示数据
    QVector<double> getTimeData() const;
    QVector<QVector<double>> getMultiChannelData() const;  // 多通道数据
    QVector<ChannelDisplayConfig> getChannelConfigs() const;
    QString getProtocolInfo() const;

    // 设置协议类型
    void setProtocolType(const QString& type);
    bool hasNewData() const { return newDataAvailable; }
    void clearNewDataFlag() { newDataAvailable = false; }

private slots:
    void analyzeSPI();
    void analyzeI2C();
    void analyzeUART();
    void analyzeCustom();
signals:
    void protocolAnalyzed(const QString& analysisResult);
    void newDataProcessed();




private:
    void setupChannelConfigs();
    void updateChannelDisplay();

    QVector<DigitalSample> digitalSamples;
    QVector<ChannelDisplayConfig> channelConfigs;
    QVector<QVector<double>> multiChannelDisplayData;  // 每个通道的显示数据

    mutable QMutex dataMutex;
    QString protocolType;
    QString lastProtocolInfo;
    bool newDataAvailable;
    double sampleRate;
};

#endif // PROTOCOLANALYZER_H
