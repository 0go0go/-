#include "FFTWorker.h"
#include <QDebug>
#include <QThread>
#include <algorithm>

FFTWorker::FFTWorker(QObject *parent)
    : QObject(parent)
    , stopRequested(false)
    , hasTask(false)
    , sampleRate(100000)
{
}

FFTWorker::~FFTWorker()
{
    stop();
}

void FFTWorker::submitFFTTask(const QVector<double>& data, int SampleRate)
{
    QMutexLocker locker(&taskMutex);

    // 如果上一个任务还未完成,跳过本次(避免任务堆积)
    if (hasTask) {
        qDebug() << "[FFT Worker] Task skipped: previous task still running";
        return;
    }

    inputData = data;
    sampleRate = SampleRate;
    hasTask = true;

    taskCondition.wakeOne();  // 唤醒工作线程
}

void FFTWorker::stop()
{
    QMutexLocker locker(&taskMutex);
    stopRequested = true;
    taskCondition.wakeOne();
}

void FFTWorker::processFFT()
{
    qDebug() << "[FFT Worker] Thread started, ID:" << QThread::currentThreadId();

    while (true) {
        QVector<double> localInput;
        int localSampleRate;

        // 等待任务
        {
            QMutexLocker locker(&taskMutex);

            while (!hasTask && !stopRequested) {
                taskCondition.wait(&taskMutex);
            }

            if (stopRequested) {
                qDebug() << "[FFT Worker] Thread stopping...";
                break;
            }

            // 复制任务数据到局部变量(最小化锁时间)
            localInput = inputData;
            localSampleRate = sampleRate;
            hasTask = false;
        }

        // 执行FFT计算(无锁,避免阻塞主线程)
        QVector<double> freqData, magnitudeDB;

        try {
            performFFT(localInput, localSampleRate, freqData, magnitudeDB);

            // 发射完成信号
            emit fftCompleted(freqData, magnitudeDB);

        } catch (const std::exception& e) {
            emit errorOccurred(QString("FFT calculation error: %1").arg(e.what()));
        } catch (...) {
            emit errorOccurred("Unknown FFT calculation error");
        }
    }

    qDebug() << "[FFT Worker] Thread exited";
}

void FFTWorker::performFFT(const QVector<double>& input,
                           int sampleRate,
                           QVector<double>& freqData,
                           QVector<double>& magnitudeDB)
{
    freqData.clear();
    magnitudeDB.clear();

    int inputSize = input.size();

    // 限制最大输入(避免超大FFT)
    const int MAX_INPUT_SIZE = 2048;
    if (inputSize > MAX_INPUT_SIZE) {
        qDebug() << "[FFT Worker] Input truncated from" << inputSize << "to" << MAX_INPUT_SIZE;
        inputSize = MAX_INPUT_SIZE;
    }

    if (inputSize <= 1) {
        qDebug() << "[FFT Worker] Input size too small:" << inputSize;
        return;
    }

    // 计算FFT长度(2的幂)
    int fftSize = 1;
    const int MAX_FFT_SIZE = 4096;
    while (fftSize < inputSize && fftSize < MAX_FFT_SIZE) {
        fftSize <<= 1;
    }

    // 分配FFTW内存
    double* in = static_cast<double*>(fftw_malloc(sizeof(double) * fftSize));
    fftw_complex* out = static_cast<fftw_complex*>(
        fftw_malloc(sizeof(fftw_complex) * (fftSize / 2 + 1)));//复数对于 fftSize 点的实数 FFT，正频率的范围是 0 到 fftSize/2（包含 fftSize/2）；

    if (!in || !out) {
        qDebug() << "[FFT Worker] Memory allocation failed";
        if (in) fftw_free(in);
        if (out) fftw_free(out);
        throw std::runtime_error("FFTW memory allocation failed");
    }

    // 填充输入数据(应用汉明窗)
    memset(in, 0, sizeof(double) * fftSize);
    for (int i = 0; i < inputSize; ++i) {
        in[i] = input[i] * hammingWindow(i, inputSize);
    }

    // 创建并执行FFT计划
    fftw_plan plan = fftw_plan_dft_r2c_1d(fftSize, in, out,FFTW_MEASURE);
    if (!plan) {
        qDebug() << "[FFT Worker] Plan creation failed";
        fftw_free(in);
        fftw_free(out);
        throw std::runtime_error("FFTW plan creation failed");
    }

    fftw_execute(plan);

    // 计算幅度谱
    int halfSize = fftSize / 2;
    magnitudeDB.resize(halfSize);
    const double scale = 2.0 / fftSize;

    for (int i = 0; i < halfSize; ++i) {
        double re = out[i][0];
        double im = out[i][1];
        double magnitude = sqrt(re * re + im * im) * scale;
        magnitudeDB[i] = 20.0 * log10(magnitude + 1e-10);
    }

    // 生成频率轴
    double freqStep = static_cast<double>(sampleRate) / (2.0 * halfSize);
    freqData.resize(halfSize);
    for (int i = 0; i < halfSize; ++i) {
        freqData[i] = i * freqStep;
    }

    // 释放资源
    fftw_destroy_plan(plan);
    fftw_free(in);
    fftw_free(out);

    qDebug() << "[FFT Worker] Completed: input=" << inputSize
             << ", FFT size=" << fftSize << ", points=" << halfSize;
}

double FFTWorker::hammingWindow(int n, int N)
{
    return 0.54 - 0.46 * cos(2.0 * M_PI * n / (N - 1));
}
