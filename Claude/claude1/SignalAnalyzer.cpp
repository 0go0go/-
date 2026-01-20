#include "SignalAnalyzer.h"
#include "qdebug.h"
#include <QFile>
#include <QTextStream>
#include <QDataStream>
#include <QtMath>
#include <QPointF>
#include <QtEndian>
//#include <algorithm>
#include <fftw3.h>
//#include "EthernetCommunication.h"
SignalAnalyzer::SignalAnalyzer(QObject *parent)
    : QObject(parent)
    , sampleRate(100000)
    , spectrumStartFreq(0.0)
    , spectrumStepFreq(100.0)
    , newDataAvailable(false)
    , newSpectrumAvailable(false)
    , triggerPosition(-1)          // 初始化为-1表示无触发
    , preTriggerSamples(0)
    , postTriggerSamples(0)
    , hasTriggerInfo(false)
{
}

SignalAnalyzer::~SignalAnalyzer()
{

}

void SignalAnalyzer::processAnalogData(const QByteArray& data)
{
    parseAnalogPacket(data);
}

// void SignalAnalyzer::processSpectrumData(const QByteArray& data)
// {
//     parseSpectrumPacket(data);
// }


// void SignalAnalyzer::parseAnalogPacket(const QByteArray& data)
// {
//     QMutexLocker locker(&dataMutex);

//     QDataStream stream(data);
//     stream.setByteOrder(QDataStream::LittleEndian);

//     quint32 sampleCount;
//     stream >> sampleCount;  // 获取采样点数量

//     analogData.clear();
//     analogData.reserve(sampleCount);
//     qDebug() << "sampleCount:"<<sampleCount;
//     // 假设数据是16位的ADC值
//     for (quint32 i = 0; i < sampleCount; ++i) {
//         quint16 sample;
//         stream >> sample;  // 读取每个采样点

//         // 将16位ADC值转换为电压，假设ADC范围为±10V
//         double voltage = (double)sample * 10.0 / (double)sampleCount ;//本来减了个10，不理解
//         analogData.append(voltage);
//     }

//     // 生成时间数据
//     timeData.clear();
//     timeData.reserve(analogData.size());
//     qDebug()<<"timeData:"<<analogData.size();
//      qDebug()<<"sampleRate"<<sampleRate;
//     for (int i = 0; i < analogData.size(); ++i) {
//         timeData.append((double)i / sampleCount);  // 假设采样率为sampleRate
//     }

//     newDataAvailable = true;
// }







// void SignalAnalyzer::parseAnalogPacket(const QByteArray& data)
// {
//     QMutexLocker locker(&dataMutex);

//     qDebug() << "=== Analog Packet Analysis ===";

//     QDataStream stream(data);
//     stream.setByteOrder(QDataStream::LittleEndian);

//     if (data.size() < 24) { // 扩展包头支持触发信息
//         qDebug() << "Packet too small for trigger header:" << data.size();
//         // 按原有逻辑处理
//     }

//     quint32 sampleCount=0;
//     quint32 fenpinxishu=0;
//     quint32 sampleRateFloat=0;
//   //  quint32 VPP;

//     // *** 新增: 读取触发信息 ***
//     // quint32 triggerPosRaw = 0;
//     // quint32 preTriggerRaw = 0;
//     // quint32 postTriggerRaw = 0;

//    // stream >> sampleCount >> sampleRateFloat >> VPP;
// stream >> sampleCount >> fenpinxishu;
//     sampleRateFloat=125000000/(fenpinxishu+1);
//     // 如果数据包足够大,读取触发信息
//     // if (data.size() >= 24) {
//     //     stream >> triggerPosRaw >> preTriggerRaw >> postTriggerRaw;

//     //     triggerPosition = static_cast<int>(triggerPosRaw);
//     //     preTriggerSamples = static_cast<int>(preTriggerRaw);
//     //     postTriggerSamples = static_cast<int>(postTriggerRaw);
//        // hasTriggerInfo = (triggerPosition >= 0);
// hasTriggerInfo = true;
//     //     qDebug() << "Trigger Info:";
//     //     qDebug() << "  Trigger Position:" << triggerPosition;
//     //     qDebug() << "  Pre-trigger Samples:" << preTriggerSamples;
//     //     qDebug() << "  Post-trigger Samples:" << postTriggerSamples;
//     // } else {
//     //     hasTriggerInfo = false;
//          triggerPosition = 1;
//     // }

//     qDebug() << "Parsed header:";
//     qDebug() << "  Sample count:" << sampleCount;
//     qDebug() << "  Sample rate:" << sampleRateFloat << "Hz";
//     //qDebug() << "  VPP:" << VPP;

//     // ... 原有的数据解析逻辑 ...

//     // 更新采样率
//     sampleRate = sampleRateFloat;

//     // 解析样本数据
//     chushiData.clear();
//     chushiData.reserve(sampleCount);

//     for (quint32 i = 0; i < sampleCount; ++i) {
//         if (stream.atEnd()) {
//             qDebug() << "Stream ended prematurely at sample" << i;
//             break;
//         }

//         quint16 sample;
//         stream >> sample;
//         chushiData.append(sample);
//     }

//     // 数据归一化处理
//     if (!chushiData.isEmpty()) {
//        // auto maxIt = std::max_element(chushiData.begin(), chushiData.end());
//        // quint16 maxValue = *maxIt;
//       //  quint16 maxValue = *maxIt;

//         analogData.clear();
//         analogData.reserve(sampleCount);
//          qDebug() << "长度"<<chushiData.size();
//         for (int i = 0; i < chushiData.size(); ++i) {
//             double voltage = 2.3-(chushiData[i]/65536) *4.6;
//             analogData.append(voltage);
//         }
//     }

//     // 生成时间轴
//     timeData.clear();
//     timeData.reserve(analogData.size());

//     if (sampleRate > 0) {
//         double timeStep = 1.0/ sampleRate;
//         for (int i = 0; i < analogData.size(); ++i) {
//             timeData.append(i * timeStep);
//         }
//     }






//     if (!analogData.isEmpty() && sampleRate > 0) {
//         computeSpectrum(analogData, sampleRate);
//     }






//     newDataAvailable = true;
//     qDebug() << "=== Packet parsing completed successfully ===";
// }

void SignalAnalyzer::parseAnalogPacket(const QByteArray& data)
{
    QMutexLocker locker(&dataMutex);

    qDebug() << "=== CH1 Analog Packet Analysis ===";

    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

    // 按第二段逻辑：仅判断数据包大小，不直接return（兼容小包场景）
    if (data.size() < 24) {
        qDebug() << "Packet too small for trigger header:" << data.size();
        // 按原有逻辑处理（不终止函数，继续执行后续解析）
    }

    quint32 sampleCount = 0;
    quint32 fenpinxishu = 0;
    quint32 sampleRateFloat = 0;
    // quint32 xcount =xshensuoValue ;
    // 移除第二段中注释的无用参数（如VPP），保留第一段必要命名
    quint32 feiwu1 = 0;
    quint32 feiwu2 = 0;
    quint32 feiwu3 = 0;
    quint8 feiwu4 = 0;
   // quint8 feiwu5 = 0;

    // 按第二段逻辑：仅读取sampleCount和fenpinxishu，不读取动态触发参数
    stream >> sampleCount >> fenpinxishu;
    stream >>  feiwu1 >> feiwu2>> feiwu3>> feiwu4;

    for (int i = 0; i <8; ++i) {
       quint8 val;
        stream >> val;  // 从stream逐个读取元素

    }
   //  stream >>  feiwu1 >> feiwu2>> feiwu3>> feiwu4>> feiwu5;
     //  stream >>  feiwu1 >> feiwu2>> feiwu3;
    // stream >>  feiwu1 >> feiwu2>> feiwu3>> feiwu4;
    if(fenpinxishu == 0 ){ sampleRateFloat = 125000000.0 ;}
    else{ sampleRateFloat = 125000000.0 /(2* (fenpinxishu+1)) ;}
    // 更新采样率（保留第一段命名）
    sampleRate = sampleRateFloat;

    // 按第二段逻辑：写死触发信息，不依赖动态读取
    hasTriggerInfo = true;          // 强制标记有触发信息
    triggerPosition = 1;            // 固定触发位置为1
    // 第一段中的preTriggerSamples/postTriggerSamples无需动态计算，可保持默认或赋值
    preTriggerSamples = 0;          // 若需显示，可根据实际场景赋值（此处按第二段无动态值处理）
    postTriggerSamples = 0;

    qDebug() << "Parsed CH1 header:";
    qDebug() << "  Sample count:" << sampleCount;
    qDebug() << "  分频系数:" << fenpinxishu;  // 新增分频系数打印（与第二段一致）
    qDebug() << "  Sample rate:" << sampleRateFloat << "Hz";
    // 移除动态触发参数打印（与第二段一致，不打印triggerPosRaw/preTriggerRaw）

    // 解析CH1样本数据（完全保留第一段逻辑和命名）
    chushiData.clear();
    chushiData.reserve(sampleCount);

    for (quint32 i = 0; i < sampleCount; ++i) {
        if (stream.atEnd()) {
            qDebug() << "Stream ended prematurely at sample" << i;
            break;
        }

        quint16 sample;
        stream >> sample;
        chushiData.append(sample);
    }

    // CH1数据归一化处理（完全保留第一段逻辑和命名：analogData + ch1VoltageData）
    if (!chushiData.isEmpty()) {
        analogData.clear();
        ch1VoltageData.clear();
        analogData.reserve(sampleCount);
        ch1VoltageData.reserve(sampleCount);

        qDebug() << "CH1原始数据长度:" << chushiData.size();  // 新增数据长度打印（与第二段一致）
        for (int i = 0; i < chushiData.size(); ++i) {
            // 保留第一段电压转换公式（与第二段一致，无需修改）
            double voltage = 2.3 - (chushiData[i] / 65536.0) * 4.6;
            analogData.append(voltage);
            ch1VoltageData.append(voltage);
        }
    }

    // 生成CH1时间轴（完全保留第一段逻辑和命名：timeData + ch1TimeData）
    timeData.clear();
    ch1TimeData.clear();
    timeData.reserve(analogData.size());
    ch1TimeData.reserve(analogData.size());

    if (sampleRate > 0) {
       // qDebug() << "Time data range: 0 to" ;
        double timeStep = 1.0/ sampleRate;
       qDebug() << "Time data range: 0 to"<<analogData.size();
        for (int i = 0; i < analogData.size(); ++i) {
            double t = i * timeStep;
            timeData.append(t);
            ch1TimeData.append(t);
        }
    }
qDebug() << "Time data range: 0 to" << ch1TimeData.last() << "seconds";
    // 计算CH1频谱（完全保留第一段逻辑）
    if (!analogData.isEmpty() && sampleRate > 0) {
        computeSpectrum(analogData, sampleRate);
    }

    newDataAvailable = true;
    qDebug() << "=== CH1 Packet parsing completed ===";
}
void SignalAnalyzer::processCh2AnalogData(const QByteArray& data)
{
    QMutexLocker locker(&dataMutex);

    qDebug() << "=== CH2 Analog Packet Analysis ===";

    QDataStream stream(data);

    stream.setByteOrder(QDataStream::LittleEndian);

    // CH2包只有数据，没有参数（参数跟随CH1）
    if (ch1TimeData.isEmpty()) {
        qDebug() << "Warning: CH2 data received but CH1 not ready, buffering";
        // 先缓存CH2数据，等CH1到达后再处理
        return;
    }



    int expectedSamples = ch1TimeData.size();
    qDebug() << "Expected CH2 samples:" << expectedSamples;

    // 解析CH2原始数据
    QVector<quint16> ch2Raw;
    ch2Raw.reserve(expectedSamples);
    // quint32 sampleCount = 0;
    // quint32 fenpinxishu = 0;
    // stream >> sampleCount >> fenpinxishu;
    for (int i = 0; i < expectedSamples; ++i) {
        if (stream.atEnd()) {
            qDebug() << "CH2 stream ended at sample" << i;
            break;
        }

        quint16 sample;
        stream >> sample;
        ch2Raw.append(sample);
    }

    // CH2数据归一化处理（与CH1相同）
    ch2VoltageData.clear();
    ch2VoltageData.reserve(ch2Raw.size());

    for (int i = 0; i < ch2Raw.size(); ++i) {
        double voltage = 2.3 - (ch2Raw[i] / 65536.0) * 4.6;
        ch2VoltageData.append(voltage);
    }

    // CH2使用CH1的时间轴
    ch2TimeData = ch1TimeData;

    qDebug() << "CH2 samples parsed:" << ch2VoltageData.size();
    qDebug() << "=== CH2 Packet parsing completed ===";
}
// void SignalAnalyzer::parseAnalogPacket(const QByteArray& data)
// {
//     QMutexLocker locker(&dataMutex);

//     qDebug() << "=== Analog Analog Packet Analysis ===";

//     QDataStream stream(data);
//     stream.setByteOrder(QDataStream::LittleEndian);

//     // 扩展包头支持触发信息检查，调整为与单通道版本一致的判断逻辑
//     if (data.size() < 24) {
//         qDebug() << "Packet too small for trigger header:" << data.size();
//         // 按原有逻辑处理，不直接return
//     }

//     quint32 sampleCount = 0;
//     quint32 fenpinxishu = 0;  // 分频系数
//     quint32 sampleRateFloat = 0;

//     // 读取包头信息，使用分频系数计算采样率（与单通道版本一致）
//     stream >> sampleCount >> fenpinxishu;
//     sampleRateFloat = 125000000 / (fenpinxishu + 1);  // 计算采样率

//     // 设置触发信息（与单通道版本一致的写死逻辑）
//     hasTriggerInfo = true;
//     triggerPosition = 1;  // 固定值

//     qDebug() << "Parsed header:";
//     qDebug() << "  Sample count:" << sampleCount;
//     qDebug() << "  分频系数:" << fenpinxishu;
//     qDebug() << "  Sample rate:" << sampleRateFloat << "Hz";

//     // 更新采样率
//     sampleRate = sampleRateFloat;

//     // 解析双通道数据
//     QVector<quint16> ch1Raw, ch2Raw;
//     ch1Raw.reserve(sampleCount);
//     ch2Raw.reserve(sampleCount);

//     // 读取CH1数据
//     for (quint32 i = 0; i < sampleCount; ++i) {
//         if (stream.atEnd()) {
//             qDebug() << "Stream ended at CH1 sample" << i;
//             break;
//         }
//         quint16 sample;
//         stream >> sample;
//         ch1Raw.append(sample);
//     }

//     // 读取CH2数据
//     for (quint32 i = 0; i < sampleCount; ++i) {
//         if (stream.atEnd()) {
//             qDebug() << "Stream ended at CH2 sample" << i;
//             break;
//         }
//         quint16 sample;
//         stream >> sample;
//         ch2Raw.append(sample);
//     }

//     // 转换为电压值（保持原有计算公式）
//     ch1VoltageData.clear();
//     ch2VoltageData.clear();
//     ch1VoltageData.reserve(sampleCount);
//     ch2VoltageData.reserve(sampleCount);

//     for (int i = 0; i < ch1Raw.size(); ++i) {
//         double voltage = 2.3 - (ch1Raw[i] / 65536.0) * 4.6;
//         ch1VoltageData.append(voltage);
//     }

//     for (int i = 0; i < ch2Raw.size(); ++i) {
//         double voltage = 2.3 - (ch2Raw[i] / 65536.0) * 4.6;
//         ch2VoltageData.append(voltage);
//     }

//     // 生成时间轴（两通道共用）
//     ch1TimeData.clear();
//     ch2TimeData.clear();
//     ch1TimeData.reserve(sampleCount);
//     ch2TimeData.reserve(sampleCount);

//     if (sampleRate > 0) {
//         double timeStep = 1.0 / sampleRate;
//         for (quint32 i = 0; i < sampleCount; ++i) {
//             double t = i * timeStep;
//             ch1TimeData.append(t);
//             ch2TimeData.append(t);
//         }
//     }

//     // 为兼容单通道接口，复制CH1数据
//     timeData = ch1TimeData;
//     analogData = ch1VoltageData;

//     // 计算CH1频谱
//     if (!ch1VoltageData.isEmpty() && sampleRate > 0) {
//         computeSpectrum(ch1VoltageData, sampleRate);
//     }

//     newDataAvailable = true;
//     qDebug() << "=== UDP Dual Channel Packet Parsed Successfully ===";
//     qDebug() << "CH1 samples:" << ch1VoltageData.size();
//     qDebug() << "CH2 samples:" << ch2VoltageData.size();
// }




























int SignalAnalyzer::getTriggerPosition() const
{
    QMutexLocker locker(&dataMutex);
    return triggerPosition;
}

int SignalAnalyzer::getPreTriggerSamples() const
{
    QMutexLocker locker(&dataMutex);
    return preTriggerSamples;
}

int SignalAnalyzer::getPostTriggerSamples() const
{
    QMutexLocker locker(&dataMutex);
    return postTriggerSamples;
}

bool SignalAnalyzer::hasTrigger() const
{
    QMutexLocker locker(&dataMutex);
    return hasTriggerInfo && triggerPosition >= 0;
}

// double SignalAnalyzer::hammingWindow(int n, int N)
// {
//     // 汉明窗公式：w(n) = 0.54 - 0.46 * cos(2πn/(N-1))
//     return 0.54 - 0.46 * cos(2.0 * M_PI * n / (N - 1));
// }

void SignalAnalyzer::parseSpectrumPacket(const QByteArray& data)
{
    QMutexLocker locker(&dataMutex);

    // Parse FFT spectrum data packet from FPGA
    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);//

    quint32 spectrumPoints, startFreq, stepFreq;
    stream >> spectrumPoints >> startFreq >> stepFreq;

    spectrumStartFreq = startFreq;
    spectrumStepFreq = stepFreq;
    qDebug() <<"点数"<<  spectrumPoints;
    qDebug() <<"起点"<< spectrumStartFreq;
    qDebug() <<"步进"<<  spectrumStepFreq;


    // Clear and prepare data vectors
    spectrumData.clear();
    frequencyData.clear();
    spectrumData.reserve(spectrumPoints);
    frequencyData.reserve(spectrumPoints);

    // Read spectrum magnitude data (already in dB from FPGA)
    for (quint32 i = 0; i < spectrumPoints; ++i) {
        quint32 m;
        stream >> m;
        double magnitude = m/100;
        qDebug()<<"dB"<<m;
        spectrumData.append(magnitude);//DB
        frequencyData.append(spectrumStartFreq + i * spectrumStepFreq);//Hz
    }

    newSpectrumAvailable = true;
}

QVector<double> SignalAnalyzer::getchushiData() const
{
    QMutexLocker locker(&dataMutex);
    return chushiData;
}
QVector<double> SignalAnalyzer::getTimeData() const
{
    QMutexLocker locker(&dataMutex);

    return timeData;
}

QVector<double> SignalAnalyzer::getAnalogData() const
{
    QMutexLocker locker(&dataMutex);
    return analogData;
}

QVector<double> SignalAnalyzer::getSpectrumData() const
{
    QMutexLocker locker(&dataMutex);
    return spectrumData;
}

QVector<double> SignalAnalyzer::getFrequencyData() const
{   QMutexLocker locker(&dataMutex); // 新增锁
    return frequencyData; // This doesn't change, no need to lock
}

void SignalAnalyzer::saveToFile(const QString& fileName)
{
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);

        QMutexLocker locker(&dataMutex);

        // Save time domain data
        out << "Time Domain Data\n";
        out << "Time,Amplitude\n";
        for (int i = 0; i < qMin(timeData.size(), analogData.size()); ++i) {
            out << timeData[i] << "," << analogData[i] << "\n";
        }

        // Save spectrum data
        out << "\nSpectrum Data\n";
        out << "Frequency,Magnitude\n";
        for (int i = 0; i < qMin(frequencyData.size(), spectrumData.size()); ++i) {
            out << frequencyData[i] << "," << spectrumData[i] << "\n";
        }
    }
}

void SignalAnalyzer::loadFromFile(const QString& fileName)
{
    QFile file(fileName);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);

        QMutexLocker locker(&dataMutex);
        timeData.clear();
        analogData.clear();
        frequencyData.clear();
        spectrumData.clear();

        QString line;
        bool readingTimeDomain = false;
        bool readingSpectrum = false;

        while (!in.atEnd()) {
            line = in.readLine().trimmed();

            if (line == "Time Domain Data") {
                readingTimeDomain = true;
                readingSpectrum = false;
                continue;
            } else if (line == "Spectrum Data") {
                readingTimeDomain = false;
                readingSpectrum = true;
                continue;
            } else if (line.startsWith("Time,") || line.startsWith("Frequency,")) {
                // Skip header lines
                continue;
            }

            if (readingTimeDomain && !line.isEmpty()) {
                QStringList parts = line.split(',');
                if (parts.size() >= 2) {
                    timeData.append(parts[0].toDouble());
                    analogData.append(parts[1].toDouble());
                }
            } else if (readingSpectrum && !line.isEmpty()) {
                QStringList parts = line.split(',');
                if (parts.size() >= 2) {
                    frequencyData.append(parts[0].toDouble());
                    spectrumData.append(parts[1].toDouble());
                }
            }
        }

        newDataAvailable = true;
        newSpectrumAvailable = true;
    }
}

//fft
// void SignalAnalyzer::computeSpectrum(const QVector<double>& voltageData, int sampleRate)
// {
//     if (voltageData.isEmpty() || sampleRate <= 0) {
//         qDebug() << "Invalid input for spectrum computation";
//         return;
//     }

//     QMutexLocker locker(&dataMutex);

//     qDebug() << "=== Computing Spectrum with FFTW ===";
//     qDebug() << "Input samples:" << voltageData.size();
//     qDebug() << "Sample rate:" << sampleRate << "Hz";

//     this->sampleRate = sampleRate;

//     QVector<double> magnitudeDB;
//     performFFT(voltageData, magnitudeDB);  // 调用FFTW实现的FFT

//     if (magnitudeDB.isEmpty()) {
//         qDebug() << "FFT computation failed";
//         return;
//     }

//     // 生成频率轴
//     int spectrumPoints = magnitudeDB.size();
//     double freqStep = static_cast<double>(sampleRate) / (2.0 * spectrumPoints);

//     spectrumData = magnitudeDB;
//     frequencyData.clear();
//     frequencyData.reserve(spectrumPoints);
//     for (int i = 0; i < spectrumPoints; ++i) {
//         frequencyData.append(i * freqStep);
//     }

//     spectrumStartFreq = 0.0;
//     spectrumStepFreq = freqStep;
//     newSpectrumAvailable = true;

//     qDebug() << "Spectrum computed successfully (FFTW)";
//     qDebug() << "  Frequency range: 0 to" << frequencyData.last() << "Hz";
//     qDebug() << "  Frequency resolution:" << freqStep << "Hz";
//     qDebug() << "  Spectrum points:" << spectrumPoints;
// }// void SignalAnalyzer::performFFT(const QVector<double>& input, QVector<double>& magnitudeDB)
// {
//     int N = input.size();
//     if (N <= 1) return;

//     // 找到最接近的2的幂次方（FFTW对2的幂优化最好）
//     int fftSize = 1;
//     while (fftSize < N) {
//         fftSize <<= 1;
//     }

//     // 分配FFTW输入/输出内存
//     double* in = (double*)fftw_malloc(sizeof(double) * fftSize);
//     fftw_complex* out = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * (fftSize / 2 + 1));

//     // 填充输入数据（应用汉明窗）
//     for (int i = 0; i < N; ++i) {
//         in[i] = input[i] * hammingWindow(i, N);
//     }
//     // 剩余部分补0
//     for (int i = N; i < fftSize; ++i) {
//         in[i] = 0.0;
//     }

//     // 创建FFT计划（FFTW_ESTIMATE适合一次性计算，追求速度用FFTW_MEASURE）
//     fftw_plan plan = fftw_plan_dft_r2c_1d(fftSize, in, out, FFTW_ESTIMATE);
//     fftw_execute(plan);  // 执行FFT

//     // 计算幅度谱（只取前半部分，FFT结果对称）
//     int halfSize = fftSize / 2;
//     magnitudeDB.resize(halfSize);
//     for (int i = 0; i < halfSize; ++i) {
//         double re = out[i][0];
//         double im = out[i][1];
//         double magnitude = sqrt(re * re + im * im);
//         // 归一化 + 转dB（参考值为1，避免log(0)加小量）
//         magnitude = magnitude * 2.0 / N;
//         double db = 20.0 * log10(magnitude + 1e-10);
//         magnitudeDB[i] = db;
//     }

//     // 释放FFTW资源
//     fftw_destroy_plan(plan);
//     fftw_free(in);
//     fftw_free(out);
// }








// void SignalAnalyzer::performFFT(const QVector<double>& input, QVector<double>& magnitudeDB)
// {
//     int N = input.size();

//     // 找到最接近的2的幂次方
//     int fftSize = 1;
//     while (fftSize < N) {
//         fftSize <<= 1;
//     }

//     qDebug() << "FFT size:" << fftSize << "(padded from" << N << ")";

//     // 准备输入数据(应用汉明窗)
//     QVector<std::complex<double>> fftInput(fftSize);
//     for (int i = 0; i < N; ++i) {
//         double window = hammingWindow(i, N);
//         fftInput[i] = std::complex<double>(input[i] * window, 0.0);
//     }
//     // 填充零
//     for (int i = N; i < fftSize; ++i) {
//         fftInput[i] = std::complex<double>(0.0, 0.0);
//     }

//     // 简化的Cooley-Tukey FFT算法(仅用于演示,生产环境建议用FFTW库)
//     QVector<std::complex<double>> fftOutput = cooleyTukeyFFT(fftInput);

//     // 计算幅度谱(只取前半部分,因为FFT结果对称)
//     int halfSize = fftSize / 2;
//     magnitudeDB.clear();
//     magnitudeDB.reserve(halfSize);

//     for (int i = 0; i < halfSize; ++i) {
//         double magnitude = std::abs(fftOutput[i]);

//         // 归一化
//         magnitude = magnitude * 2.0 / N;

//         // 转换为dB (参考1V)
//         double db = 20.0 * log10(magnitude + 1e-10); // 加小量避免log(0)
//         magnitudeDB.append(db);
//     }
// }

// double SignalAnalyzer::hammingWindow(int n, int N)
// {
//     // 汉明窗函数: w(n) = 0.54 - 0.46 * cos(2πn/(N-1))
//     return 0.54 - 0.46 * cos(2.0 * M_PI * n / (N - 1));
// }

// // Cooley-Tukey FFT实现(递归版本)
// QVector<std::complex<double>> SignalAnalyzer::cooleyTukeyFFT(const QVector<std::complex<double>>& x)
// {
//     int N = x.size();

//     // 基本情况
//     if (N <= 1) return x;

//     // 分成偶数和奇数索引
//     QVector<std::complex<double>> even(N/2), odd(N/2);
//     for (int i = 0; i < N/2; ++i) {
//         even[i] = x[i * 2];
//         odd[i] = x[i * 2 + 1];
//     }

//     // 递归计算
//     QVector<std::complex<double>> evenFFT = cooleyTukeyFFT(even);
//     QVector<std::complex<double>> oddFFT = cooleyTukeyFFT(odd);

//     // 合并结果
//     QVector<std::complex<double>> result(N);
//     for (int k = 0; k < N/2; ++k) {
//         std::complex<double> t = std::polar(1.0, -2.0 * M_PI * k / N) * oddFFT[k];
//         result[k] = evenFFT[k] + t;
//         result[k + N/2] = evenFFT[k] - t;
//     }

//     return result;
// }
// ===== 更高效的实现方案(推荐) =====
// 如果Qt版本支持,可以使用Qt自带的快速算法
// 或者集成第三方库如FFTW

// #ifdef USE_FFTW  // 需要在.pro文件中添加 LIBS += -lfftw3
// #include <fftw3.h>

// void SignalAnalyzer::performFFT_FFTW(const QVector<double>& input, QVector<double>& magnitudeDB)
// {
//     int N = input.size();
//     int fftSize = 1;
//     while (fftSize < N) fftSize <<= 1;

//     // 分配FFTW数组
//     double *in = (double*) fftw_malloc(sizeof(double) * fftSize);
//     fftw_complex *out = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * (fftSize/2 + 1));

//     // 填充输入(应用窗函数)
//     for (int i = 0; i < N; ++i) {
//         in[i] = input[i] * hammingWindow(i, N);
//     }
//     for (int i = N; i < fftSize; ++i) {
//         in[i] = 0.0;
//     }

//     // 创建并执行FFT计划
//     fftw_plan plan = fftw_plan_dft_r2c_1d(fftSize, in, out, FFTW_ESTIMATE);
//     fftw_execute(plan);

//     // 提取幅度谱
//     magnitudeDB.clear();
//     magnitudeDB.reserve(fftSize/2);

//     for (int i = 0; i < fftSize/2; ++i) {
//         double re = out[i][0];
//         double im = out[i][1];
//         double magnitude = sqrt(re*re + im*im) * 2.0 / N;
//         double db = 20.0 * log10(magnitude + 1e-10);
//         magnitudeDB.append(db);
//     }

//     // 清理
//     fftw_destroy_plan(plan);
//     fftw_free(in);
//     fftw_free(out);

//     qDebug() << "FFT computed using FFTW (optimized)";
// }
// #endif

// // ===== 使用示例(在MainWindow.cpp中) =====
// /*
// void MainWindow::updateDisplay()
// {
//     if (!isConnected) return;

//     if (isUSB3Mode && usb3Interface) {
//         auto usbData = usb3Interface->getLatestData();

//         if (!usbData.ch1Data.isEmpty()) {
//             ch1TimeData = usbData.ch1Time;
//             ch1VoltageData = usbData.ch1Data;
//             ch2TimeData = usbData.ch2Time;
//             ch2VoltageData = usbData.ch2Data;

//             updateDualChannelPlot();

//             // *** 计算并显示频谱(仅CH1) ***
//             if (signalAnalyzer) {
//                 int sampleRate = sampleRateSpinBox->value();
//                 signalAnalyzer->computeSpectrum(ch1VoltageData, sampleRate);

//                 auto spectrumData = signalAnalyzer->getSpectrumData();
//                 auto freqData = signalAnalyzer->getFrequencyData();

//                 if (!freqData.isEmpty() && !spectrumData.isEmpty()) {
//                     // 清除旧的柱状图
//                     for (int i = spectrumPlot->plottableCount() - 1; i >= 0; --i) {
//                         spectrumPlot->removePlottable(i);
//                     }

//                     // 创建新柱状图
//                     QCPBars *bars = new QCPBars(spectrumPlot->xAxis, spectrumPlot->yAxis);
//                     bars->setData(freqData, spectrumData);
//                     bars->setWidth(freqData.size() > 1 ? (freqData[1] - freqData[0]) * 0.8 : 1.0);
//                     bars->setPen(QPen(Qt::darkBlue, 1));
//                     bars->setBrush(QColor(0, 0, 255, 100));

//                     spectrumPlot->rescaleAxes();
//                     spectrumPlot->replot();

//                     qDebug() << "Spectrum updated with" << freqData.size() << "points";
//                 }
//             }
//         }
void SignalAnalyzer::processUSBDualChannelData(
    const QVector<double>& ch1Time,
    const QVector<double>& ch1Data,
    const QVector<double>& ch2Time,
    const QVector<double>& ch2Data,
    int triggerPos,
    int preTrigger,
    int postTrigger)
{
    QMutexLocker locker(&dataMutex);

    qDebug() << "=== Processing USB Dual Channel Data ===";
    qDebug() << "CH1 samples:" << ch1Data.size();
    qDebug() << "CH2 samples:" << ch2Data.size();

    // 保存双通道数据
    ch1TimeData = ch1Time;
    ch1VoltageData = ch1Data;
    ch2TimeData = ch2Time;
    ch2VoltageData = ch2Data;

    // *** 保存触发信息 ***
    if (triggerPos >= 0) {
        triggerPosition = triggerPos;
        preTriggerSamples = preTrigger;
        postTriggerSamples = postTrigger;
        hasTriggerInfo = true;

        qDebug() << "USB Trigger Info:";
        qDebug() << "  Trigger Position:" << triggerPosition;
        qDebug() << "  Pre-trigger Samples:" << preTriggerSamples;
        qDebug() << "  Post-trigger Samples:" << postTriggerSamples;
    } else {
        hasTriggerInfo = false;
    }

    // *** 计算CH1的频谱(用于频谱显示) ***
    if (!ch1VoltageData.isEmpty() && sampleRate > 0) {
        computeSpectrum(ch1VoltageData, sampleRate);
    }
  //   if (!ch1Data.isEmpty() && sampleRate > 0) {
  //       QVector<double> magnitudeDB;
  //       performFFT(ch1Data, magnitudeDB);

  //       if (!magnitudeDB.isEmpty()) {
  //           int spectrumPoints = magnitudeDB.size();
  //           double freqStep = static_cast<double>(sampleRate) / (2.0 * spectrumPoints);

  //           spectrumData = magnitudeDB;
  //           frequencyData.clear();
  //           frequencyData.reserve(spectrumPoints);
  //           for (int i = 0; i < spectrumPoints; ++i) {
  //               frequencyData.append(i * freqStep);
  //           }

  //           spectrumStartFreq = 0.0;
  //           spectrumStepFreq = freqStep;
  //           newSpectrumAvailable = true;

  //           qDebug() << "USB mode spectrum computed, points:" << spectrumPoints;
  //       }
  //   }

    // 为了兼容单通道接口,将CH1数据复制到原有变量
    timeData = ch1TimeData;
    analogData = ch1VoltageData;

    newDataAvailable = true;
}

QVector<double> SignalAnalyzer::getCh1TimeData() const
{
    QMutexLocker locker(&dataMutex);
    return ch1TimeData;
}

QVector<double> SignalAnalyzer::getCh1VoltageData() const
{
    QMutexLocker locker(&dataMutex);
    return ch1VoltageData;
}

QVector<double> SignalAnalyzer::getCh2TimeData() const
{
    QMutexLocker locker(&dataMutex);
    return ch2TimeData;
}

QVector<double> SignalAnalyzer::getCh2VoltageData() const
{
    QMutexLocker locker(&dataMutex);
    return ch2VoltageData;
}
void SignalAnalyzer::processSpectrumData(const QByteArray& data)
{
    QMutexLocker locker(&dataMutex);

    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

    quint32 spectrumPoints, startFreq, stepFreq;
    stream >> spectrumPoints >> startFreq >> stepFreq;

    spectrumStartFreq = startFreq;
    spectrumStepFreq = stepFreq;

    qDebug() << "=== FPGA Spectrum Data Received ===";
    qDebug() << "  Spectrum points:" << spectrumPoints;
    qDebug() << "  Start frequency:" << spectrumStartFreq << "Hz";
    qDebug() << "  Frequency step:" << spectrumStepFreq << "Hz";

    spectrumData.clear();
    frequencyData.clear();
    spectrumData.reserve(spectrumPoints);
    frequencyData.reserve(spectrumPoints);

    // 读取FPGA计算好的频谱数据(dB值)
    for (quint32 i = 0; i < spectrumPoints; ++i) {
        if (stream.atEnd()) {
            qDebug() << "Warning: Stream ended at point" << i;
            break;
        }

        quint32 magnitudeInt;
        stream >> magnitudeInt;

        // FPGA发送的是放大100倍的dB值(避免浮点传输)
        double magnitude = magnitudeInt / 100.0;

        spectrumData.append(magnitude);
        frequencyData.append(spectrumStartFreq + i * spectrumStepFreq);
    }

    newSpectrumAvailable = true;
    qDebug() << "FPGA spectrum data parsed successfully";
}
// void SignalAnalyzer::processSpectrumData(const QByteArray& /*data*/)
// {
//     QMutexLocker locker(&dataMutex);
//     qDebug() << "=== Trigger Spectrum via FFT (Replace FPGA Data) ===";

//     // 优先用双通道CH1数据计算频谱，无则用单通道数据
//     if (!ch1VoltageData.isEmpty() && sampleRate > 0) {
//         computeSpectrum(ch1VoltageData, sampleRate);
//     } else if (!analogData.isEmpty() && sampleRate > 0) {
//         computeSpectrum(analogData, sampleRate);
//     } else {
//         qDebug() << "No valid time-domain data for FFT";
//     }
// }
// void SignalAnalyzer::computeSpectrum(const QVector<double>& voltageData, int sampleRate)
// {
//     if (voltageData.isEmpty() || sampleRate <= 0) {
//         qDebug() << "Invalid FFT input: empty data or invalid sample rate";
//         return;
//     }

//     QMutexLocker locker(&dataMutex);
//     qDebug() << "=== Computing Spectrum with FFTW ===";

//     // 先清空旧数据，避免内存累积
//     spectrumData.clear();
//     frequencyData.clear();

//     QVector<double> magnitudeDB;
//     performFFT(voltageData, magnitudeDB);
//     if (magnitudeDB.isEmpty()) {
//         qDebug() << "FFT computation failed";
//         return;
//     }

//     // 生成频率轴（逻辑不变）
//     int spectrumPoints = magnitudeDB.size();
//     spectrumStepFreq = static_cast<double>(sampleRate) / (2.0 * spectrumPoints);
//     spectrumStartFreq = 0.0;

//     spectrumData = magnitudeDB;
//     frequencyData.reserve(spectrumPoints);
//     for (int i = 0; i < spectrumPoints; ++i) {
//         frequencyData.append(spectrumStartFreq + i * spectrumStepFreq);
//     }

//     newSpectrumAvailable = true;
//     qDebug() << "FFT Result: Freq Range [0," << frequencyData.last() << "Hz], Step" << spectrumStepFreq << "Hz, Points" << spectrumPoints;
// }
void SignalAnalyzer::computeSpectrum(const QVector<double>& voltageData, int sampleRate)
{
    // 此函数不再使用,保留空实现以保持接口兼容
    Q_UNUSED(voltageData);
    Q_UNUSED(sampleRate);
    qDebug() << "[SignalAnalyzer] computeSpectrum called but FFT is now in worker thread";
}
// FFT实现（基于FFTW，应用汉明窗减少频谱泄漏）
// void SignalAnalyzer::performFFT(const QVector<double>& input, QVector<double>& magnitudeDB)
// {
//     magnitudeDB.clear();
//     int inputSize = input.size();

//     // *** 关键优化:限制最大FFT长度 ***
//     const int MAX_INPUT_SIZE = 2048;  // 限制最大2048点
//     if (inputSize > MAX_INPUT_SIZE) {
//         qDebug() << "FFT input truncated from" << inputSize << "to" << MAX_INPUT_SIZE;
//         inputSize = MAX_INPUT_SIZE;
//     }

//     if (inputSize <= 1) {
//         qDebug() << "FFT input size too small:" << inputSize;
//         return;
//     }

//     // 计算FFT长度(2的幂)
//     int fftSize = 1;
//     const int MAX_FFT_SIZE = 4096;  // 降低最大FFT长度
//     while (fftSize < inputSize && fftSize < MAX_FFT_SIZE) {
//         fftSize <<= 1;
//     }

//     // *** 关键优化:使用FFTW_ESTIMATE避免计划优化耗时 ***
//     double* in = static_cast<double*>(fftw_malloc(sizeof(double) * fftSize));
//     fftw_complex* out = static_cast<fftw_complex*>(
//         fftw_malloc(sizeof(fftw_complex) * (fftSize / 2 + 1)));

//     if (!in || !out) {
//         qDebug() << "FFTW memory allocation failed";
//         if (in) fftw_free(in);
//         if (out) fftw_free(out);
//         return;
//     }

//     // 填充输入数据(仅处理有效长度)
//     memset(in, 0, sizeof(double) * fftSize);
//     for (int i = 0; i < inputSize; ++i) {
//         in[i] = input[i] * hammingWindow(i, inputSize);
//     }

//     // 创建并执行FFT计划
//     fftw_plan plan = fftw_plan_dft_r2c_1d(fftSize, in, out, FFTW_ESTIMATE);
//     if (!plan) {
//         qDebug() << "FFTW plan creation failed";
//         fftw_free(in);
//         fftw_free(out);
//         return;
//     }
//     fftw_execute(plan);

//     // 计算幅度谱
//     int halfSize = fftSize / 2;
//     magnitudeDB.resize(halfSize);
//     const double scale = 2.0 / fftSize;

//     for (int i = 0; i < halfSize; ++i) {
//         double re = out[i][0];
//         double im = out[i][1];
//         double magnitude = sqrt(re * re + im * im) * scale;
//         magnitudeDB[i] = 20.0 * log10(magnitude + 1e-10);
//     }

//     // 立即释放资源
//     fftw_destroy_plan(plan);
//     fftw_free(in);
//     fftw_free(out);

//     qDebug() << "FFT completed: input=" << inputSize
//              << ", FFT size=" << fftSize
//              << ", spectrum points=" << halfSize;
// }
void SignalAnalyzer::performFFT(const QVector<double>& input, QVector<double>& magnitudeDB)
{
    // 此函数不再使用,保留空实现以保持接口兼容
    Q_UNUSED(input);
    magnitudeDB.clear();
    qDebug() << "[SignalAnalyzer] performFFT called but FFT is now in worker thread";
}
// 汉明窗函数（减少FFT频谱泄漏的关键）
double SignalAnalyzer::hammingWindow(int n, int N)
{
    return 0.54 - 0.46 * cos(2.0 * M_PI * n / (N - 1));
}
