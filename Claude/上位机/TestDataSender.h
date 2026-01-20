#ifndef TESTDATASENDER_H
#define TESTDATASENDER_H

#include <QObject>
#include <QUdpSocket>
#include <QTimer>
#include <QVector>
#include <QDebug>
#include <QtMath>

class TestDataSender : public QObject
{
    Q_OBJECT

public:
    explicit TestDataSender(QObject *parent = nullptr);
    ~TestDataSender();

    void startSending(const QString& targetIP, int targetPort);
    void stopSending();

    void sendAnalogPacket();
    void sendSpectrumPacket();
    void sendDigitalPacket();

private slots:
    void onTimerTimeout();

private:
    QByteArray generateAnalogData(int sampleCount = 1024, double frequency = 1000.0, double amplitude = 5.0);
    QByteArray generateSpectrumData(int points = 512, double signalFreq = 1000.0);
    QByteArray generateDigitalData(int sampleCount = 256);

    QUdpSocket *udpSocket;
    QTimer *sendTimer;
    QString targetIP;
    int targetPort;
    int packetCounter;
    bool sending;
};

#endif // TESTDATASENDER_H
