#include "WaveformGenerator.h"
#include <QtMath>
//#include "EthernetCommunication.h"
// 定义 DEFAULT_SAMPLES，这里假设设置为 1000，你可以根据实际需求修改
const int WaveformGenerator::DEFAULT_SAMPLES = 512;
// 定义 DEFAULT_SAMPLE_RATE，这里假设设置为 1000.0，你可以根据实际需求修改
const double WaveformGenerator::DEFAULT_SAMPLE_RATE = 100.0;
WaveformGenerator::WaveformGenerator(QObject *parent)
    : QObject(parent)
    , targetPlot(nullptr)
    , drawModeEnabled(false)
    , isDrawing(false)
{
}

// void WaveformGenerator::generateWaveform(const QString& type, double frequency, double amplitude)
// {
//     if (type == "Sine") {
//         currentWaveform = generateSine(frequency, amplitude, DEFAULT_SAMPLES);
//     } else if (type == "Square") {
//         currentWaveform = generateSquare(frequency, amplitude, DEFAULT_SAMPLES);
//     } else if (type == "Triangle") {
//         currentWaveform = generateTriangle(frequency, amplitude, DEFAULT_SAMPLES);
//     } else if (type == "Sawtooth") {
//         currentWaveform = generateSawtooth(frequency, amplitude, DEFAULT_SAMPLES);
//     }

//     emit waveformGenerated(currentWaveform);
// }

// QVector<double> WaveformGenerator::generateSine(double frequency, double amplitude, int samples)
// {
//     QVector<double> waveform;
//     waveform.reserve(samples);

//     for (int i = 0; i < samples; ++i) {
//         double t = (double)i / DEFAULT_SAMPLE_RATE;
//         double value = amplitude * sin(2.0 * M_PI * frequency * t);
//         waveform.append(value);
//     }

//     return waveform;
// }

// QVector<double> WaveformGenerator::generateSquare(double frequency, double amplitude, int samples)
// {
//     QVector<double> waveform;
//     waveform.reserve(samples);

//     for (int i = 0; i < samples; ++i) {
//         double t = (double)i / DEFAULT_SAMPLE_RATE;
//         double phase = fmod(frequency * t, 1.0);
//         double value = (phase < 0.5) ? amplitude : -amplitude;
//         waveform.append(value);
//     }

//     return waveform;
// }

// QVector<double> WaveformGenerator::generateTriangle(double frequency, double amplitude, int samples)
// {
//     QVector<double> waveform;
//     waveform.reserve(samples);

//     for (int i = 0; i < samples; ++i) {
//         double t = (double)i / DEFAULT_SAMPLE_RATE;
//         double phase = fmod(frequency * t, 1.0);
//         double value;

//         if (phase < 0.25) {
//             value = amplitude * 4.0 * phase;
//         } else if (phase < 0.75) {
//             value = amplitude * (2.0 - 4.0 * phase);
//         } else {
//             value = amplitude * (4.0 * phase - 4.0);
//         }

//         waveform.append(value);
//     }

//     return waveform;
// }

// QVector<double> WaveformGenerator::generateSawtooth(double frequency, double amplitude, int samples)
// {
//     QVector<double> waveform;
//     waveform.reserve(samples);

//     for (int i = 0; i < samples; ++i) {
//         double t = (double)i / DEFAULT_SAMPLE_RATE;
//         double phase = fmod(frequency * t, 1.0);
//         double value = amplitude * (2.0 * phase - 1.0);
//         waveform.append(value);
//     }

//     return waveform;
// }

void WaveformGenerator::generateWaveform(const QString& type,
                                         double frequency,
                                         double amplitude,
                                         double dutyCycle,
                                         const QVector<double>& harmonics)
{
    if (type == "Sine") {
        currentWaveform = generateSineWithHarmonics(frequency, amplitude, harmonics, DEFAULT_SAMPLES);
    } else if (type == "Square") {
        currentWaveform = generateSquare(frequency, amplitude, dutyCycle, DEFAULT_SAMPLES);
    } else if (type == "Triangle") {
        currentWaveform = generateTriangle(frequency, amplitude, DEFAULT_SAMPLES);
    } else {
        currentWaveform.clear();
    }

    // 更新图表显示
    emit waveformGenerated(currentWaveform);
}

/**
 * @brief 基本正弦波 + 谐波叠加
 */
QVector<double> WaveformGenerator::generateSineWithHarmonics(double frequency,
                                                             double amplitude,
                                                             const QVector<double>& harmonics,
                                                             int samples)
{
    QVector<double> waveform(samples, 0.0);

    for (int i = 0; i < samples; ++i) {
        double t = static_cast<double>(i) / DEFAULT_SAMPLE_RATE;
        double value = amplitude * sin(2.0 * M_PI * frequency * t);

        // 谐波叠加
        for (int h = 0; h < harmonics.size(); ++h) {
            if (harmonics[h] > 0.0) {
                double harmonicAmp = harmonics[h];
                int harmonicOrder = h + 1;
                value += harmonicAmp * sin(2.0 * M_PI * frequency * harmonicOrder * t);
            }
        }
        waveform[i] = value;
    }

    return waveform;
}

/**
 * @brief 方波（支持占空比）
 */
QVector<double> WaveformGenerator::generateSquare(double frequency,
                                                  double amplitude,
                                                  double dutyCycle,
                                                  int samples)
{
    QVector<double> waveform(samples);
    double duty = dutyCycle / 100.0;

    for (int i = 0; i < samples; ++i) {
        double t = static_cast<double>(i) / DEFAULT_SAMPLE_RATE;
        double phase = fmod(frequency * t, 1.0);
        waveform[i] = (phase < duty) ? amplitude : -amplitude;
    }

    return waveform;
}

/**
 * @brief 三角波
 */
QVector<double> WaveformGenerator::generateTriangle(double frequency, double amplitude, int samples)
{
    QVector<double> waveform(samples);

    for (int i = 0; i < samples; ++i) {
        double t = static_cast<double>(i) / DEFAULT_SAMPLE_RATE;
        double phase = fmod(frequency * t, 1.0);
        double value;

        if (phase < 0.25)
            value = amplitude * 4.0 * phase;
        else if (phase < 0.75)
            value = amplitude * (2.0 - 4.0 * phase);
        else
            value = amplitude * (4.0 * phase - 4.0);

        waveform[i] = value;
    }

    return waveform;
}

void WaveformGenerator::enableDrawMode(QCustomPlot* plot)
{
    if (plot == nullptr) return;

    targetPlot = plot;
    drawModeEnabled = true;

    // 连接QCustomPlot的鼠标信号
    connect(plot, &QCustomPlot::mousePress, this, &WaveformGenerator::onPlotMousePress);
    connect(plot, &QCustomPlot::mouseMove, this, &WaveformGenerator::onPlotMouseMove);
    connect(plot, &QCustomPlot::mouseRelease, this, &WaveformGenerator::onPlotMouseRelease);

    // 设置交互模式，仅允许选择图表元素，禁用拖拽和缩放
    plot->setInteractions(QCP::iSelectPlottables);

    // 固定坐标轴范围和属性，禁止用户修改
    setupFixedAxes();
}

void WaveformGenerator::disableDrawMode()
{
    if (targetPlot != nullptr) {
        disconnect(targetPlot, &QCustomPlot::mousePress, this, &WaveformGenerator::onPlotMousePress);
        disconnect(targetPlot, &QCustomPlot::mouseMove, this, &WaveformGenerator::onPlotMouseMove);
        disconnect(targetPlot, &QCustomPlot::mouseRelease, this, &WaveformGenerator::onPlotMouseRelease);

        // 禁用所有交互，保持坐标轴固定
        targetPlot->setInteractions(QCP::iNone);
        targetPlot = nullptr;
    }
    drawModeEnabled = false;
    isDrawing = false;
}

// 新增：设置固定的坐标轴范围和属性
void WaveformGenerator::setupFixedAxes()
{
    if (!targetPlot) return;


    targetPlot->yAxis->setRange(0.0, 2.2);
    targetPlot->yAxis->setLabel("Voltage (V)");

    // 固定X轴范围，这里假设DEFAULT_SAMPLES是波形点数
    // 设置为0到DEFAULT_SAMPLES-1，可根据需要调整
    targetPlot->xAxis->setRange(0, DEFAULT_SAMPLES - 1);
    targetPlot->xAxis->setLabel("Samples");

    // 禁用坐标轴的手动调整
    targetPlot->yAxis->setScaleType(QCPAxis::stLinear);
    targetPlot->xAxis->setScaleType(QCPAxis::stLinear);

    // 确保坐标轴不会被自动调整
    targetPlot->setAutoAddPlottableToLegend(false);
    targetPlot->axisRect()->setAutoMargins(QCP::msNone);
    targetPlot->axisRect()->setMargins(QMargins(50, 30, 20, 50));

    targetPlot->replot();
}

void WaveformGenerator::onPlotMousePress(QMouseEvent* event)
{
    if (!drawModeEnabled || !targetPlot || event == nullptr) return;

    if (event->button() == Qt::LeftButton) {
        isDrawing = true;
        currentWaveform.clear();

        // 将屏幕坐标转换为图表坐标
        double y = targetPlot->yAxis->pixelToCoord(event->pos().y());

        y = qBound(0.0, y, 2.2);
        currentWaveform.append(y);

        // 开始绘制第一个点
        QVector<double> xData;
        xData.append(0.0);

        if (targetPlot->graphCount() > 0) {
            targetPlot->graph(0)->setData(xData, currentWaveform);
            targetPlot->replot();
        }
    }
}

void WaveformGenerator::onPlotMouseMove(QMouseEvent* event)
{
    if (!drawModeEnabled || !targetPlot || !isDrawing || event == nullptr) return;

    // 将屏幕坐标转换为图表坐标
    double y = targetPlot->yAxis->pixelToCoord(event->pos().y());

    y = qBound(0.0, y, 2.2);

    currentWaveform.append(y);

    // 生成对应的X轴数据（0到当前点数-1）
    QVector<double> xData;
    for (int i = 0; i < currentWaveform.size(); ++i) {
        xData.append(static_cast<double>(i));
    }

    // 实时更新显示
    if (targetPlot->graphCount() > 0) {
        targetPlot->graph(0)->setData(xData, currentWaveform);
        targetPlot->replot();
    }
}

void WaveformGenerator::onPlotMouseRelease(QMouseEvent* event)
{
    if (!drawModeEnabled || !targetPlot || event == nullptr) return;

    if (event->button() == Qt::LeftButton && isDrawing) {
        isDrawing = false;

        // 如果波形太短，进行插值处理
        if (currentWaveform.size() < DEFAULT_SAMPLES && !currentWaveform.isEmpty()) {
            QVector<double> interpolatedWaveform;
            interpolatedWaveform.reserve(DEFAULT_SAMPLES);

            double step = static_cast<double>(currentWaveform.size() - 1) / (DEFAULT_SAMPLES - 1);

            for (int i = 0; i < DEFAULT_SAMPLES; ++i) {
                double pos = i * step;
                int index = static_cast<int>(pos);
                double frac = pos - index;

                if (index >= currentWaveform.size() - 1) {
                    interpolatedWaveform.append(currentWaveform.last());
                } else {
                    double interpolatedValue = currentWaveform[index] * (1.0 - frac) +
                                               currentWaveform[index + 1] * frac;
                    // 确保插值后的值仍在-2V到2V范围内
                    interpolatedValue = qBound(0.0, interpolatedValue, 2.0);
                    interpolatedWaveform.append(interpolatedValue);
                }
            }

            currentWaveform = interpolatedWaveform;
        }

        // 更新图表显示完整的波形（包括插值后的）
        if (targetPlot->graphCount() > 0) {
            QVector<double> xData;
            for (int i = 0; i < currentWaveform.size(); ++i) {
                xData.append(static_cast<double>(i));
            }
            targetPlot->graph(0)->setData(xData, currentWaveform);
            targetPlot->replot();
        }
        qDebug() << "总点数：" << currentWaveform.size();
        for (int i = 0; i < currentWaveform.size(); ++i) {
            // 每行打印10个点，便于查看
            if (i % 10 == 0) {
                qDebug() << "";  // 换行
            }
            // 格式：[索引]值(V)，用制表符对齐
            qDebug() << "[" << i << "]:" << qSetRealNumberPrecision(4) << currentWaveform[i] << "V" << "\t" << Qt::flush;
        }
        // 发射波形生成完成信号
        emit waveformGenerated(currentWaveform);
    }
}

void WaveformGenerator::setCustomWaveform(const QVector<double>& waveform)
{
    // currentWaveform.clear();
qDebug() << "["<< waveform ;

    // for (double value : waveform) {
    //     currentWaveform.append(qBound(0.0, value, 2.2));
    // }

    // // 如果需要，进行插值处理
    // if (currentWaveform.size() < DEFAULT_SAMPLES && !currentWaveform.isEmpty()) {
    //     QVector<double> interpolatedWaveform;
    //     interpolatedWaveform.reserve(DEFAULT_SAMPLES);

    //     double step = static_cast<double>(currentWaveform.size() - 1) / (DEFAULT_SAMPLES - 1);

    //     for (int i = 0; i < DEFAULT_SAMPLES; ++i) {
    //         double pos = i * step;
    //         int index = static_cast<int>(pos);
    //         double frac = pos - index;

    //         if (index >= currentWaveform.size() - 1) {
    //             interpolatedWaveform.append(currentWaveform.last());
    //         } else {
    //             double interpolatedValue = currentWaveform[index] * (1.0 - frac) +
    //                                        currentWaveform[index + 1] * frac;
    //             interpolatedValue = qBound(0.0, interpolatedValue, 2.0);
    //             interpolatedWaveform.append(interpolatedValue);
    //         }
    //     }

    //     currentWaveform = interpolatedWaveform;
  //  }

    // 更新图表显示
    // if (targetPlot && targetPlot->graphCount() > 0) {
    //     QVector<double> xData;
    //     for (int i = 0; i < currentWaveform.size(); ++i) {
    //         xData.append(static_cast<double>(i));
    //     }
    //     targetPlot->graph(0)->setData(xData, currentWaveform);
    //     targetPlot->replot();
    // }

    // emit waveformGenerated(currentWaveform);
}

