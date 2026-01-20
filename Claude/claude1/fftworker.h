#ifndef FFTWORKER_H
#define FFTWORKER_H

#include <QObject>
#include <QVector>
#include <QMutex>
#include <QWaitCondition>
#include <fftw3.h>
#include <QtMath>

// FFT计算工作线程类
class FFTWorker : public QObject
{
    Q_OBJECT

public:
    explicit FFTWorker(QObject *parent = nullptr);
    ~FFTWorker();

    // 提交FFT计算任务
    void submitFFTTask(const QVector<double>& inputData, int);

    // 停止工作线程
    void stop();

signals:
    // FFT计算完成信号
    void fftCompleted(QVector<double> freqData, QVector<double> magnitudeDB);

    // 错误信号
    void errorOccurred(QString error);

public slots:
    // 处理FFT计算(在子线程中运行)
    void processFFT();

private:
    // FFT计算实现
    void performFFT(const QVector<double>& input,
                    int sampleRate,
                    QVector<double>& freqData,
                    QVector<double>& magnitudeDB);

    // 汉明窗函数
    double hammingWindow(int n, int N);

    // 线程控制
    QMutex taskMutex;
    QWaitCondition taskCondition;
    bool stopRequested;
    bool hasTask;

    // 任务数据
    QVector<double> inputData;
    int sampleRate;
};

#endif // FFTWORKER_H
