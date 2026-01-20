// MainWindow.h - 完整的头文件，包含多通道数字信号显示功能

#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QEvent>
#include <QMainWindow>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QCheckBox>
#include <QTextEdit>
#include <QTimer>
#include <QMutex>
#include <QScrollArea>
#include <QSplitter>
#include <QMessageBox>
//#include "USB3Interface.h"
#include "qcustomplot.h"
#include "EthernetCommunication.h"
#include "SignalAnalyzer.h"
#include "WaveformGenerator.h"
#include "ProtocolAnalyzer.h"
#include "FFTWorker.h"
#include <QSet>  // 必须包含这个头文件
class QCustomPlot;
class SignalAnalyzer;
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE
class StreamProcessThread : public QThread {
    Q_OBJECT
public:
    explicit StreamProcessThread(QObject* parent = nullptr);
    ~StreamProcessThread();

    void submitPacket(const QByteArray& packet);
    void stop();
    //bool isRunning() const { return isRunning.load(); }  // 关键：提供外部访问接口
  //  std::atomic<bool> isRunning;
    bool isThreadRunning() const { return m_isRunning.load(); }  // 改名避免混淆

signals:
    void dataReady(QVector<double> timeData, QVector<double> voltageData);
    void bufferStatus(int receivedSamples, int totalSamples, double lossRate);

protected:
    void run() override;

private:
    struct StreamBuffer {
        static const int BUFFER_SIZE = 500 ; // 固定缓冲区：1000个包 = 512K样本
        static const int SAMPLES_PER_PACKET = 500;

        QVector<quint16> rawData;
        int writePos = 0;
        int totalReceived = 0;
        QSet<int> receivedIndices; // 仅用于统计丢包率

        StreamBuffer() {
            rawData.resize(BUFFER_SIZE);
            rawData.fill(1280); // 默认中间值
        }

        void reset() {
            writePos = 0;
            totalReceived = 0;
            receivedIndices.clear();
        }

        bool isFull() const {
            return writePos >= BUFFER_SIZE;
        }
    };

    QQueue<QByteArray> packetQueue;
    QMutex queueMutex;
    QWaitCondition queueCondition;
   // std::atomic<bool> isRunning;
  std::atomic<bool> m_isRunning;  // 改名为m_isRunning，避免与成员函数冲突
    StreamBuffer buffer;

    void processPacket(const QByteArray& data);
    void flushBuffer();
    double calculateLossRate() const;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 连接控制
    void connectToFPGA();
    void disconnectFromFPGA();

    // 模拟信号采集控制
    bool startAcquisition();
  //  void stopAcquisition();
    void yasuo();
    void lashen();
    void XStretch();

    // 数字信号采集控制
    void startDigitalAcquisition();
    void stopDigitalAcquisition();
    void onProtocolTypeChanged(const QString& newProtocol);
    void onChannelVisibilityChanged();

    // 数据接收和显示
    void onDataReceived(const QByteArray& data);
    void updateDisplay();
    void updateTriggerStatusUI(const QString& status);
    void updateTriggerLevelIndicator();
    void onTriggerSettingsChanged();
    void testTriggerSettings();
    void onDisplaySettingsChanged();

    // 波形生成控制
    void uploadWaveformToFPGA(const QVector<double>& waveform);
    void startWaveformGeneration();
    void stopWaveformGeneration();

    // 文件操作
    //void saveData();
    void loadFromFile(const QString& fileName);
    void exportDataToCSV();  // CSV导出槽函数

    // 状态响应处理
    void handleStatusResponse(const QByteArray& data);
    void handleUploadConfirmation(const QByteArray& data);
    //void handleTriggerStatusResponse(const QByteArray& data);


    void onAcquisitionModeChanged(const QString &mode);
    // void startUSB3StreamMode();
   //  void startBufferMode();
    void updateStatusBar();



    // 显示预触发波形
    void displayPreTriggerWaveform();




 void onFFTCompleted(QVector<double> freqData, QVector<double> magnitudeDB);




 void setupDigitalMeasurementTab();        // 设置数字测量标签页
 //void startDigitalMeasurement();           // 开始数字信号测量
 //void stopDigitalMeasurement();            // 停止测量
 void updateDigitalMeasurement(const QByteArray& data);  // 更新测量数据
 void uploadSequenceToFPGA();              // 上传序列
 //void startSequenceOutput();               // 开始序列输出
// void stopSequenceOutput();                // 停止序列输出
 void validateSequenceInput();             // 验证序列输入


 // void popoutTab(int index);  // 弹出标签页
 // void returnTab(QWidget* widget, const QString& title, int originalIndex);  // 返回标签页

  void sendBaudRateToFPGA();  // 发送波特率到FPGA
 // ========== 新增槽函数声明 ==========
 void sendCommModePacket();
private:
    // UI初始化
      Ui::MainWindow *ui;
    void setupUI();
    void setupConnectionTab();
    void setupAnalogTab();
    void setupDigitalTab();
    void setupGeneratorTab();
    void setupCANTab();
    void setupConnections();

    // 数字信号多通道显示相关
    void setupChannelControlPanel(QVBoxLayout* parentLayout);
    void updateChannelDisplay();
    void updateAnalogPlotAxis(const QVector<double>& timeData, const QVector<double>& analogData);




    // *** 新增：处理UDP流模式数据包 ***
 //   void handleStreamPacket(const QByteArray& data);

   //     void processCompleteStreamData();

    bool startUDPStreamMode();
    StreamProcessThread* streamThread = nullptr;

    // 流模式统计信息
    struct StreamStats {
        int totalPackets = 0;
        int lostPackets = 0;
        double lossRate = 0.0;
        QTime lastUpdateTime;
    } streamStats;

    // struct PopoutWindow {
    //     QWidget* window;
    //     QWidget* content;
    //     QString title;
    //     int originalIndex;
    // };
    // QMap<QWidget*, PopoutWindow> popoutWindows;  // 管理弹出窗口
    // void showTabContextMenu(const QPoint& pos);

    // Main UI components
    QTabWidget *tabWidget;

    // Connection tab
    QWidget *connectionTab;
    QLineEdit *ipAddressEdit;
    QSpinBox *portSpinBox;
    QPushButton *connectButton;
    QPushButton *disconnectButton;
    QLabel *connectionStatusLabel;

    // ========== 新增成员变量声明 ==========
    QComboBox *commModeCombo;
    QPushButton *sendPacketButton;
   // bool isConnected = false; // 连接状态标记（需确保已声明）
   // EthernetCommunication *ethComm; // 以太网通信实例（需确保已声明）
    // Analog signals tab
    QWidget *analogTab;
    QCustomPlot *analogPlot;
    QCustomPlot *spectrumPlot;
    QComboBox *acquisitionModeCombo;
    QComboBox *triggerModeCombo;
    QDoubleSpinBox *triggerLevelSpinBox;
    QSpinBox *sampleRateSpinBox;
    QSpinBox *bufferSizeSpinBox;
    QPushButton *startAnalogButton;
   // QPushButton *stopAnalogButton;
    QPushButton *yasuoButton;
    QPushButton *lashenButton;

    QPushButton *XStretchButton;
    QLabel *triggerStatusLabel;

    // Digital signals tab
    QWidget *digitalTab;
    QCustomPlot *digitalPlot;
    QTextEdit *protocolAnalysisText;
    QComboBox *protocolTypeCombo;
    QPushButton *startDigitalButton;
    QPushButton *stopDigitalButton;

    // 数字信号多通道显示组件
    QVector<QCPGraph*> digitalGraphs;      // 多个数字信号图形对象
    QCheckBox* channelCheckBoxes[8];       // 通道使能复选框
    QLabel* channelLabels[8];              // 通道名称标签
    QWidget* channelControlPanel;          // 通道控制面板

    // Signal generator tab
    QWidget *generatorTab;
    QCustomPlot *generatorPlot;
    QComboBox *channelCombo;
    QComboBox *waveformTypeCombo;
    QSpinBox *frequencySpinBox;
    QDoubleSpinBox *amplitudeSpinBox;
    QPushButton *generateButton;
    QPushButton *drawModeButton;
    QPushButton *uploadWaveformButton;
    QSpinBox* dutyCycleSpinBox;         // 占空比设置（方波/三角波）
    QDoubleSpinBox* harmonicSpinBoxes[10];    // 谐波幅值设置（正弦波，H1-H10）

    QGroupBox* harmonicGroup;                  // 谐波设置组（正弦波显示）
    QGroupBox* dutyCycleGroup;                 // 占空比设置组（方波/三角波显示）

    QPushButton *startGenButton;
    QPushButton *stopGenButton;

    QVector<QDoubleSpinBox*> harmonicSpins;


    QPushButton *exportCSVButton;  // CSV导出按钮(新增成员变量)





    // 私有方法
    void uploadParameterizedWaveform();
    // CAN interface tab
    QWidget *canTab;
    QTextEdit *canMessagesText;
    QLineEdit *canIdEdit;
    QLineEdit *canDataEdit;
    QPushButton *sendCANButton;
    QComboBox *canBaudrateCombo;

    // Core functionality classes
    EthernetCommunication *ethComm;

  //  EthernetCommunication *myslef;


    SignalAnalyzer *signalAnalyzer;
    WaveformGenerator *waveformGenerator;
    ProtocolAnalyzer *protocolAnalyzer;

    // Utility components
    QTimer *updateTimer;
    QMutex dataMutex;

    // State variables
    bool isConnected;
    bool isAcquiring;
    bool isDrawingMode;
    int stretchCount = 10;
  //  int sCount = 10;
    int XStretchCount = 1;
    int flag = 0;











    // 双通道相关

    QCPItemLine *ch1Cursor;
    QCPItemLine *ch2Cursor;
    QCPItemLine *timeCursor1;
    QCPItemLine *timeCursor2;
// QLabel *ch1CursorLabel;
   // QLabel *ch2CursorLabel;
    QLabel *timeDeltaLabel;
    QLabel *voltageDeltaLabel;

    QSpinBox *ch1OffsetSpinBox;    QSpinBox *ch2OffsetSpinBox;
    QDoubleSpinBox *ch1ScaleSpinBox;
    QDoubleSpinBox *ch2ScaleSpinBox;

    QCheckBox *ch1EnableCheckBox;
    QCheckBox *ch2EnableCheckBox;

    // USB3.0接口
  //  USB3Interface *usb3Interface;
  //  bool isUSB3Mode;
    struct UDPStreamBuffer {
        QVector<quint16> ch1RawData;
        QVector<quint16> ch2RawData;
        int expectedPackets;
        int receivedPackets;
        quint32 sequenceNumber;
        bool isComplete;

        void reset() {
            ch1RawData.clear();
            ch2RawData.clear();
            receivedPackets = 0;
            isComplete = false;
        }
    };

  //  UDPStreamBuffer streamBuffer;
    QMutex streamMutex;
    // 光标状态
    bool cursorMode;
    QPointF lastMousePos;
    int activeCursor; // 0:无, 1:ch1电压, 2:ch2电压, 3:时间1, 4:时间2
QCustomPlot *dualChannelPlot;
    // 数据缓冲
    QVector<double> ch1TimeData;
    QVector<double> ch1VoltageData;
    QVector<double> ch2TimeData;
    QVector<double> ch2VoltageData;

    void setupDualChannelDisplay();
    void updateDualChannelPlot();
    void setupCursors();
    void setupDualChannelControls(QVBoxLayout *parentLayout);
    void updateCursorReadings();
    void onMouseMove(QMouseEvent *event);
    void onMousePress(QMouseEvent *event);
    void onMouseRelease(QMouseEvent *event);
    void updateSpectrumPlot(const QVector<double>& freqData,
                                        const QVector<double>& spectrumData,
                                        const QColor& barColor);

    int preTriggerSamples;
    int postTriggerSamples;


    // 新增函数声明
    bool startUSB3StreamMode();
    bool startBufferMode();
   // void exportDataToCSV();



    // 1. 声明触发配置结构体（存储触发相关参数）
    struct TriggerConfig {
        QString mode;          // 触发模式（Free Run/Rising Edge等）
       double level;          // 触发电平（V）
        int preTriggerPercent; // 预触发百分比（0~90%）
        int channel;           // 触发通道（0=CH1，1=CH2）
    };

    // 2. 声明触发配置变量
    TriggerConfig currentTriggerConfig;

    QSpinBox *preTriggerPercent;
    QComboBox *triggerChannelCombo;


    void updateSpectrum();

    void displayStreamingTriggerMarker(int triggerPos);

    void displayBufferPreTriggerWaveform();
 //   void updateDigitalSignalPlot();
    void handleSequenceConfirmation(const QByteArray& data);
    bool enableSpectrumCalc;  // 频谱计算开关
    QPushButton* toggleSpectrumButton;  // 频谱开关按钮
    QTimer* spectrumUpdateTimer;  // 频谱更新定时器(低频率)




    // FFT计算线程相关
    QThread* fftThread;
    FFTWorker* fftWorker;


    bool ch1HasData = false; // 标记CH1是否有0x01包数据
    bool ch2HasData = false; // 标记CH2是否有0x02包数据

    // 数字信号测量相关
    QWidget *digitalMeasurementTab;           // 数字信号测量标签页
    QLabel *freqLabel;                        // 频率显示标签
    QLabel *dutyLabel;                        // 占空比显示标签
    QLabel *highTimeLabel;                    // 高电平时间标签
    QLabel *lowTimeLabel;                     // 低电平时间标签
    QLabel *periodLabel;                      // 周期显示标签
  //  QPushButton *startMeasureButton;          // 开始测量按钮
    //QPushButton *stopMeasureButton;           // 停止测量按钮
    QComboBox *measureChannelCombo;           // 选择测量通道
    QCustomPlot *digitalWaveformPlot;         // 数字波形实时显示

    // 序列输出相关
    QLineEdit *ch1SequenceEdit;               // 通道1序列输入框(8位二进制)
    QLineEdit *ch2SequenceEdit;               // 通道2序列输入框(8位二进制)
    QSpinBox *sequence1FreqSpinBox;
QSpinBox *sequence2FreqSpinBox;     // 序列频率设置
    QPushButton *uploadSequenceButton;        // 上传序列到FPGA
   // QPushButton *startSequenceOutputButton;   // 开始序列输出
    //QPushButton *stopSequenceOutputButton;    // 停止序列输出
    QLabel *sequenceStatusLabel;              // 序列输出状态

    bool isMeasuring;                         // 是否正在测量

    QLabel *bitSequenceLabel; // 声明bitSequenceLabel
    QVBoxLayout *resultLayout; // 假设resultLayout也需要声明

    // *** 新增: 光标标签 ***
    QCPItemText *ch1CursorLabel;        // CH1电压光标标签
    QCPItemText *ch2CursorLabel;        // CH2电压光标标签
    QCPItemText *timeCursor1Label;      // 时间光标1标签
    QCPItemText *timeCursor2Label;      // 时间光标2标签
    QCPItemText *deltaTimeCursorLabel;  // ΔT差值标签
    QCPItemText *deltaVoltageCursorLabel; // ΔV差值标签
    // 流数据缓冲区(用于拼包，仅CH1)
    struct StreamBuffer {
        quint16 sequenceNumber = 0;
        int expectedPackets = 0x10000; // 固定65536个包
        int receivedPackets = 0;
        QVector<quint16> ch1RawData;
        QSet<int> receivedIndices; // 记录已接收的包索引

        void reset() {
            receivedPackets = 0;
            ch1RawData.clear();
            receivedIndices.clear();
        }
    };
 StreamBuffer streamBuffer;  // 确保是StreamBuffer类型，而非其他类型
    void handleStreamPacket(const QByteArray& data);
 //   void handleLostPackets(int samplesPerPacket);
  //  void processCompleteStreamData();
    void onStreamDataReady(QVector<double> timeData, QVector<double> voltageData);
    void processPartialStreamData();
    void onStreamBufferStatus(int receivedSamples, int totalSamples, double lossRate);








private:
    QSpinBox *baudRateSpinBox;  // 波特率输入框






protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;




};

#endif // MAINWINDOW_H
