// #include <QObject>
// #include <QVector>
// #include <QMouseEvent> // 包含 QMouseEvent 头文件
// #include "QCustomPlot.h"

// class WaveformGenerator : public QObject
// {
//     Q_OBJECT
// public:
//     //explicit WaveformGenerator( QObject *parent = nullptr);
//     explicit WaveformGenerator(QObject *parent = nullptr);

//     void generateWaveform(const QString& type, double frequency, double amplitude);
//     void setCustomWaveform(const QVector<double>& waveform);
//     QVector<double> getCurrentWaveform() const { return currentWaveform; }
//     void enableDrawMode(QCustomPlot* plot);
//     void disableDrawMode();
//     void setupFixedAxes();
// signals:
//     void waveformGenerated(const QVector<double>& waveform);

// private slots:
//     void onPlotMousePress(QMouseEvent* event);
//     void onPlotMouseMove(QMouseEvent* event);
//     void onPlotMouseRelease(QMouseEvent* event);
// private:
//     QVector<double> generateSine(double frequency, double amplitude, int samples);
//     QVector<double> generateSquare(double frequency, double amplitude, int samples);
//     QVector<double> generateTriangle(double frequency, double amplitude, int samples);
//     QVector<double> generateSawtooth(double frequency, double amplitude, int samples);

//     QVector<double> currentWaveform;
//     QCustomPlot* targetPlot;

//     bool drawModeEnabled;
//     bool isDrawing;

//     static const int DEFAULT_SAMPLES; // 仅声明
//     static const double DEFAULT_SAMPLE_RATE; // 仅声明

// };
#pragma once
#include <QObject>
#include <QVector>
#include <QCustomPlot.h>

class WaveformGenerator : public QObject
{
    Q_OBJECT
public:
    explicit WaveformGenerator(QObject *parent = nullptr);

    static const int DEFAULT_SAMPLES;
    static const double DEFAULT_SAMPLE_RATE;

    void generateWaveform(const QString& type,
                          double frequency,
                          double amplitude,
                          double dutyCycle,
                          const QVector<double>& harmonics);

    QVector<double> getCurrentWaveform() const { return currentWaveform; }

    void enableDrawMode(QCustomPlot* plot);
    void disableDrawMode();
    void setCustomWaveform(const QVector<double>& waveform);

signals:
    void waveformGenerated(const QVector<double>& waveform);

private:
    QVector<double> generateSineWithHarmonics(double frequency,
                                              double amplitude,
                                              const QVector<double>& harmonics,
                                              int samples);
    QVector<double> generateSquare(double frequency,
                                   double amplitude,
                                   double dutyCycle,
                                   int samples);
    QVector<double> generateTriangle(double frequency,
                                     double amplitude,
                                     int samples);

    void setupFixedAxes();

    // 绘图相关
    void onPlotMousePress(QMouseEvent* event);
    void onPlotMouseMove(QMouseEvent* event);
    void onPlotMouseRelease(QMouseEvent* event);

    QVector<double> currentWaveform;
    QCustomPlot* targetPlot;
    bool drawModeEnabled;
    bool isDrawing;
};
