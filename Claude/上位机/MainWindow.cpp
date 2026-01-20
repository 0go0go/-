#include "SignalAnalyzer.h"
#include <QVariantMap>
#include "MainWindow.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QSplitter>
#include "EthernetCommunication.h"
// #include <mutex>
// #include <atomic>
#include "FFTWorker.h"
#include <libusb.h>
#include <QRegularExpressionValidator>
#include <QRegularExpression>
//#include "CircularBuffer.h" // 假设头文件名为CircularBuffer.h
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)

    , tabWidget(nullptr)
    , connectionTab(nullptr)
    , ipAddressEdit(nullptr)
    , portSpinBox(nullptr)
    , connectButton(nullptr)
    , disconnectButton(nullptr)
    , connectionStatusLabel(nullptr)
    , analogTab(nullptr)
    , analogPlot(nullptr)
    , spectrumPlot(nullptr)
    , acquisitionModeCombo(nullptr)

    , triggerModeCombo(nullptr)
    , triggerLevelSpinBox(nullptr)
    , sampleRateSpinBox(nullptr)
    , bufferSizeSpinBox(nullptr)
    , startAnalogButton(nullptr)
   // , stopAnalogButton(nullptr)
     , triggerStatusLabel(nullptr) // 初始化触发状态标签
    , digitalTab(nullptr)
    , digitalPlot(nullptr)
    , protocolAnalysisText(nullptr)
    , protocolTypeCombo(nullptr)
    , startDigitalButton(nullptr)
    , stopDigitalButton(nullptr)
    , generatorTab(nullptr)
    , generatorPlot(nullptr)
    , channelCombo(nullptr)
    , waveformTypeCombo(nullptr)
    , frequencySpinBox(nullptr)
    , amplitudeSpinBox(nullptr)
    , generateButton(nullptr)
    , drawModeButton(nullptr)
    , uploadWaveformButton(nullptr)
    , canTab(nullptr)
    , canMessagesText(nullptr)
    , canIdEdit(nullptr)
    , canDataEdit(nullptr)
    , sendCANButton(nullptr)
    , canBaudrateCombo(nullptr)
    , ethComm(nullptr)
    , signalAnalyzer(nullptr)
    , waveformGenerator(nullptr)
    , protocolAnalyzer(nullptr)
    , updateTimer(nullptr)
    , isConnected(false)
    , isAcquiring(false)
    , isDrawingMode(false)
    , ch1Cursor(nullptr)
    , ch2Cursor(nullptr)
    , timeCursor1(nullptr)
    , timeCursor2(nullptr)
  /*  , usb3Interface(nullptr)

    , isUSB3Mode(false)*/
    , cursorMode(false)
    , activeCursor(0)
    , dualChannelPlot(nullptr)
    , enableSpectrumCalc(false)

    , fftThread(nullptr)
    , fftWorker(nullptr)
    , ch1HasData(false)
    , ch2HasData(false)
   , isMeasuring(false)

{
    // 先初始化功能模块
    ethComm = new EthernetCommunication(this);
   signalAnalyzer = new SignalAnalyzer(this);
    waveformGenerator = new WaveformGenerator(this);
    protocolAnalyzer = new ProtocolAnalyzer(this);

    // 再建立界面
    setupUI();

    // 最后连接信号（确保所有对象都已创建）
    setupConnections();



    fftThread = new QThread(this);
    fftWorker = new FFTWorker();
    fftWorker->moveToThread(fftThread);

    // 连接FFT信号
   // 连接FFT相关信号（集中放置，便于维护）
            connect(fftThread, &QThread::started, fftWorker, &FFTWorker::processFFT);
    // 此处添加fftCompleted信号连接
    connect(fftWorker, &FFTWorker::fftCompleted,
            this, &MainWindow::onFFTCompleted, Qt::QueuedConnection);
    // 其他FFT相关信号（如错误处理）也可放在这里
    connect(fftWorker, &FFTWorker::errorOccurred,
            this, [](const QString& error) {
                qDebug() << "FFT Error:" << error;
            });

    // 启动FFT线程
    fftThread->start();






    // Setup update timer
    updateTimer = new QTimer(this);
    connect(updateTimer, &QTimer::timeout, this, &MainWindow::updateDisplay);
    updateTimer->start(50); // 20Hz update rate
    // 新增频谱专用定时器(500ms更新一次,降低计算频率)
    spectrumUpdateTimer = new QTimer(this);
    connect(spectrumUpdateTimer, &QTimer::timeout, this, &MainWindow::updateSpectrum);
    spectrumUpdateTimer->start(500);  // 0.5秒更新一次频谱





    // 状态栏定时更新
    QTimer *statusTimer = new QTimer(this);
    connect(statusTimer, &QTimer::timeout, this, &MainWindow::updateStatusBar);
    statusTimer->start(500); // 每500ms更新一次状态栏


    streamThread = new StreamProcessThread(this);
       connect(streamThread, &StreamProcessThread::dataReady,
               this, &MainWindow::onStreamDataReady, Qt::QueuedConnection);
       connect(streamThread, &StreamProcessThread::bufferStatus,
               this, &MainWindow::onStreamBufferStatus, Qt::QueuedConnection);

       streamThread->start();








}

void MainWindow::setupConnections()
{
    // 连接网络通信信号
    if (ethComm) {
        connect(ethComm, &EthernetCommunication::dataReceived,
                this, &MainWindow::onDataReceived);
        connect(ethComm, &EthernetCommunication::connectionChanged,
                this, [this](bool connected) {
                    isConnected = connected;
                    connectButton->setEnabled(!connected);
                    disconnectButton->setEnabled(connected);

                    if (connected) {
                        connectionStatusLabel->setText("Status: Connected");
                        connectionStatusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; }");
                    } else {
                        connectionStatusLabel->setText("Status: Disconnected");
                        connectionStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");
                    }
                });
       /* connect(usb3Interface, &USB3Interface::streamDataReady,
                this, [this]() {
                    if (!isAcquiring || !isUSB3Mode) return;

                    // 获取实时流式数据(固定窗口)
                    auto streamData = usb3Interface->getStreamingData(bufferSizeSpinBox->value());

                    if (!streamData.ch1Data.isEmpty()) {
                        // 更新成员变量
                        ch1TimeData = streamData.ch1Time;
                        ch1VoltageData = streamData.ch1Data;
                        ch2TimeData = streamData.ch2Time;
                        ch2VoltageData = streamData.ch2Data;

                        // *** 实时刷新波形(产生"流动"效果) ***
                        updateDualChannelPlot();

                        // 触发标记(如果有触发)
                        if (streamData.triggerPosition >= 0) {
                            displayStreamingTriggerMarker(streamData.triggerPosition);
                        }
                    }
                });
        connect(usb3Interface, &USB3Interface::triggerOccurred,
                this, [this](int position) {
             qDebug() << "Trigger occurred at position:" << position; // 使用position参数，消除警告
                    updateTriggerStatusUI("TRIGGERED");
                    triggerStatusLabel->setStyleSheet("color: green; font-weight: bold; border: 2px solid green;");

                    // 可选:触发后暂停显示,显示完整触发波形
                    // auto triggeredData = usb3Interface->getTriggeredData();
                    // displayTriggeredWaveform(triggeredData);
                });*/
    }

    // 连接波形生成信号
    if (waveformGenerator && generatorPlot) {
        connect(waveformGenerator, &WaveformGenerator::waveformGenerated,
                this, [this](const QVector<double>& waveform) {

                    qDebug() << "Waveform generated signal received, size:" << waveform.size();

                    if (waveform.isEmpty()) {
                        qDebug() << "Empty waveform received";
                        return;
                    }

                    // 生成X轴数据 (时间或采样点)
                    QVector<double> xData;
                    xData.reserve(waveform.size());

                    // 使用时间作为X轴更直观
                    double sampleRate = 100000.0; // 100kHz
                    double timeStep = 1.0 / sampleRate;

                    for (int i = 0; i < waveform.size(); ++i) {
                        xData.append(i * timeStep * 1000.0); // 转换为毫秒
                    }

                    if (generatorPlot && generatorPlot->graphCount() > 0) {
                        generatorPlot->graph(0)->setData(xData, waveform);

                        // 设置合适的显示范围
                        double minY = *std::min_element(waveform.begin(), waveform.end());
                        double maxY = *std::max_element(waveform.begin(), waveform.end());
                        double yMargin = (maxY - minY) * 0.1;

                        generatorPlot->xAxis->setRange(0, xData.last());
                        generatorPlot->xAxis->setLabel("Time (ms)");
                        generatorPlot->yAxis->setRange(minY - yMargin, maxY + yMargin);
                        generatorPlot->replot();

                        qDebug() << "Plot updated - X range: 0 to" << xData.last() << "ms";
                        qDebug() << "Y range:" << (minY - yMargin) << "to" << (maxY + yMargin) << "V";

                        // 更新统计信息
                        QLabel* statsLabel = findChild<QLabel*>("statsLabel");
                        if (statsLabel) {
                            QString stats = QString(
                                                "Samples: %1  |  Duration: %2 ms  |  Range: %3V to %4V  |  RMS: %5V"
                                                ).arg(waveform.size())
                                                .arg(xData.last(), 0, 'f', 2)
                                                .arg(minY, 0, 'f', 3)
                                                .arg(maxY, 0, 'f', 3);
                                                //.arg(calculateRMS(waveform), 0, 'f', 3);

                            statsLabel->setText("Waveform Statistics: " + stats);
                        }
                    } else {
                        qDebug() << "Generator plot or graph not available";
                    }
                });

       }



       if (protocolAnalyzer) {
           // 连接协议分析器的信号 - 当有新的协议分析结果时更新界面
           connect(protocolAnalyzer, &ProtocolAnalyzer::protocolAnalyzed,
                   this, [this](const QString& analysis) {
                       if (protocolAnalysisText) {
                           protocolAnalysisText->append(analysis);
                           protocolAnalysisText->moveCursor(QTextCursor::End);
                       }
                   });
       }

       // 数字信号采集按钮连接
       if (startDigitalButton && stopDigitalButton) {
           connect(startDigitalButton, &QPushButton::clicked,
                   this, &MainWindow::startDigitalAcquisition);
           connect(stopDigitalButton, &QPushButton::clicked,
                   this, &MainWindow::stopDigitalAcquisition);
       }

       // 协议类型变更连接
       if (protocolTypeCombo) {
           connect(protocolTypeCombo, static_cast<void (QComboBox::*)(const QString&)>(&QComboBox::currentTextChanged),
                   this, &MainWindow::onProtocolTypeChanged);
       }

       // if (startAnalogButton) {
       //        connect(startAnalogButton, &QPushButton::clicked, this, &MainWindow::startAcquisition);
       //    }


       connect(triggerLevelSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
               this, &MainWindow::updateTriggerLevelIndicator);
       connect(triggerModeCombo, &QComboBox::currentTextChanged,
               this, &MainWindow::updateTriggerLevelIndicator);

       // 初始化触发线
       updateTriggerLevelIndicator();

}


MainWindow::~MainWindow()
{
    if (fftWorker) {
        fftWorker->stop();
    }

    if (fftThread) {
        fftThread->quit();
        if (!fftThread->wait(3000)) {
            qDebug() << "FFT thread did not exit cleanly, forcing termination";
            fftThread->terminate();
            fftThread->wait();
        }
    }

    if (ethComm) {
        ethComm->disconnect();
    }
    if (streamThread) {
          streamThread->stop();
          streamThread->deleteLater();
      }
}

void MainWindow::setupUI()
{
    setWindowTitle("FPGA Signal Acquisition and Analysis System");
    setMinimumSize(1200, 800);

    tabWidget = new QTabWidget(this);
    setCentralWidget(tabWidget);

    setupConnectionTab();
    setupAnalogTab();
    setupDigitalTab();
    setupGeneratorTab();
     setupDigitalMeasurementTab();  // *** 新增标签页 ***
    //setupCANTab();
}
// void MainWindow::setupUI()
// {
//         setWindowTitle("FPGA Signal Acquisition and Analysis System");
//         setMinimumSize(1200, 800);

//         tabWidget = new QTabWidget(this);
//         setCentralWidget(tabWidget);

//         setupConnectionTab();
//         setupAnalogTab();
//         setupDigitalTab();
//         setupGeneratorTab();
//          setupDigitalMeasurementTab();  // *** 新增标签页 ***
//         setupCANTab();
//     // *** 新增: 启用Tab页右键菜单 ***
//     tabWidget->setContextMenuPolicy(Qt::CustomContextMenu);
//     connect(tabWidget, &QTabWidget::customContextMenuRequested,
//             this, &MainWindow::showTabContextMenu);

//     // setupConnectionTab();
//     // setupAnalogTab();
//     // setupDigitalTab();
//     // setupGeneratorTab();
//     // setupDigitalMeasurementTab();
//     // setupCANTab();
// }

// void MainWindow::setupConnectionTab()
// {
//     connectionTab = new QWidget();
//     tabWidget->addTab(connectionTab, "Connection");

//     QVBoxLayout *layout = new QVBoxLayout(connectionTab);

//     // Connection settings
//     QGroupBox *settingsGroup = new QGroupBox("FPGA Connection Settings");
//     QGridLayout *settingsLayout = new QGridLayout(settingsGroup);

//     settingsLayout->addWidget(new QLabel("IP Address:"), 0, 0);
//     ipAddressEdit = new QLineEdit("192.168.0.2", settingsGroup);
//     settingsLayout->addWidget(ipAddressEdit, 0, 1);

//     settingsLayout->addWidget(new QLabel("Port:"), 1, 0);
//     portSpinBox = new QSpinBox(this);
//     portSpinBox->setRange(1000, 65535);
//     portSpinBox->setValue(5000);
//     portSpinBox->setParent(settingsGroup);
//     settingsLayout->addWidget(portSpinBox, 1, 1);

//     connectButton = new QPushButton("Connect", settingsGroup);
//     disconnectButton = new QPushButton("Disconnect", settingsGroup);
//     disconnectButton->setEnabled(false);

//     connect(connectButton, &QPushButton::clicked, this, &MainWindow::connectToFPGA);
//     connect(disconnectButton, &QPushButton::clicked, this, &MainWindow::disconnectFromFPGA);

//     QHBoxLayout *buttonLayout = new QHBoxLayout();
//     buttonLayout->addWidget(connectButton);
//     buttonLayout->addWidget(disconnectButton);
//     buttonLayout->addStretch();

//     settingsLayout->addLayout(buttonLayout, 2, 0, 1, 2);

//     // Status display
//     connectionStatusLabel = new QLabel("Status: Disconnected", connectionTab);
//     connectionStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");

//     layout->addWidget(settingsGroup);
//     layout->addWidget(connectionStatusLabel);
//     layout->addStretch();
// }

void MainWindow::setupConnectionTab()
{
    connectionTab = new QWidget();
    tabWidget->addTab(connectionTab, "Connection");

    // 主布局（垂直排列两个分组）
    QVBoxLayout *mainLayout = new QVBoxLayout(connectionTab);

    // ========== 第一组：连接控制（IP、端口、连接/断开按钮） ==========
    QGroupBox *connectionGroup = new QGroupBox("FPGA 连接控制");
    QGridLayout *connectionLayout = new QGridLayout(connectionGroup);

    // IP地址
    connectionLayout->addWidget(new QLabel("IP 地址:"), 0, 0);
    ipAddressEdit = new QLineEdit("192.168.0.2", connectionGroup);
    connectionLayout->addWidget(ipAddressEdit, 0, 1);

    // 端口
    connectionLayout->addWidget(new QLabel("端口:"), 1, 0);
    portSpinBox = new QSpinBox(this);
    portSpinBox->setRange(1000, 65535);
    portSpinBox->setValue(5000);
    portSpinBox->setParent(connectionGroup);
    connectionLayout->addWidget(portSpinBox, 1, 1);

    // 连接/断开按钮
    QHBoxLayout *connectButtonLayout = new QHBoxLayout();
    connectButton = new QPushButton("Connect", connectionGroup);
    disconnectButton = new QPushButton("Disconnect", connectionGroup);
    disconnectButton->setEnabled(false);
    connectButtonLayout->addWidget(connectButton);
    connectButtonLayout->addWidget(disconnectButton);
    connectionLayout->addLayout(connectButtonLayout, 2, 0, 1, 2); // 跨两列显示

    // ========== 第二组：通信模式与发送（模式选择、发送按钮） ==========
    QGroupBox *commGroup = new QGroupBox("通信模式设置");
    QGridLayout *commLayout = new QGridLayout(commGroup);

    // 通信模式选择
    commLayout->addWidget(new QLabel("通信模式:"), 0, 0);
    commModeCombo = new QComboBox(commGroup);
    commModeCombo->addItems({"SPI1", "SPI2", "SPI3", "SPI4", "UART", "I2C"});
    commLayout->addWidget(commModeCombo, 0, 1);

    // 发送数据包按钮
    sendPacketButton = new QPushButton("发送数据包", commGroup);
    sendPacketButton->setEnabled(false); // 未连接时禁用
    commLayout->addWidget(sendPacketButton, 1, 0, 1, 2); // 跨两列居中显示

    // ========== 状态显示与布局组合 ==========
    connectionStatusLabel = new QLabel("Status: Disconnected", connectionTab);
    connectionStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");

    // 将分组添加到主布局
    mainLayout->addWidget(connectionGroup);    // 连接控制组
    mainLayout->addWidget(commGroup);          // 通信模式组
    mainLayout->addWidget(connectionStatusLabel); // 状态标签
    mainLayout->addStretch();                  // 底部留白

    // 信号连接（保持不变）
    connect(connectButton, &QPushButton::clicked, this, &MainWindow::connectToFPGA);
    connect(disconnectButton, &QPushButton::clicked, this, &MainWindow::disconnectFromFPGA);
    connect(sendPacketButton, &QPushButton::clicked, this, &MainWindow::sendCommModePacket);
}
// ========== 新增：发送通信模式数据包的槽函数 ==========
void MainWindow::sendCommModePacket()
{
    if (!isConnected) {
        QMessageBox::warning(this, "Error", "Not connected to FPGA!");
        return;
    }

    // 获取选中的通信模式并映射为quint8（0-5对应SPI1-SPI2-SPI3-SPI4-I2C-UART）
    quint8 protocolType = commModeCombo->currentIndex();

    qDebug() << "=== 发送通信模式数据包 ===";
    qDebug() << "通信模式:" << commModeCombo->currentText() << "(映射值:" << protocolType << ")";

    EthernetCommunication::SHUJV& data = ethComm->mshujv;

    // 写入协议类型到shuJV.xieyi
    data.xieyi = protocolType;
    // 可根据需求设置其他默认参数（如模式、速率等）
    data.moshi = 0; // 示例默认值，可根据场景调整
    data.xshensuo = 0;

    QByteArray packet = ethComm->shuJVToByteArray(data);
    ethComm->sendCommand(packet);

    // 可选：重复发送多次确保FPGA接收（如发送50次，每次间隔20ms）
    for(int i=0; i<50; i++){
        QThread::msleep(20);
        ethComm->sendCommand(packet);
    }

    connectionStatusLabel->setText("Status: 通信模式数据包已发送");
    connectionStatusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; }");
}

























void MainWindow::setupDigitalTab()
{
    digitalTab = new QWidget();
    tabWidget->addTab(digitalTab, "Digital Signals");

    QHBoxLayout *mainLayout = new QHBoxLayout(digitalTab);

    // Left panel - Controls (扩展控制面板)
    QWidget *controlPanel = new QWidget();
    controlPanel->setMaximumWidth(350);  // 增加宽度以容纳更多控制
    controlPanel->setMinimumWidth(300);
    QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);

    // 协议设置组
    QGroupBox *digitalGroup = new QGroupBox("Digital Acquisition");
    QGridLayout *digitalLayout = new QGridLayout(digitalGroup);

    digitalLayout->addWidget(new QLabel("Protocol:"), 0, 0);
    protocolTypeCombo = new QComboBox(digitalGroup);
    protocolTypeCombo->addItems(QStringList() << "SPI" << "I2C" << "UART" << "Custom");
    digitalLayout->addWidget(protocolTypeCombo, 0, 1);
    // *** 新增：波特率显示（只读） ***
    digitalLayout->addWidget(new QLabel("分频系数:"), 1, 0);
       baudRateSpinBox = new QSpinBox(digitalGroup);
       baudRateSpinBox->setRange(1, 255);  // caiyanglv是quint8,范围0-255
       baudRateSpinBox->setValue(2);      // 默认值96对应9600Hz
       baudRateSpinBox->setSuffix(" ");  // 提示单位
    //   baudRateSpinBox->setToolTip("波特率 = 值 × 100Hz (例如: 96 → 9600Hz)");
       digitalLayout->addWidget(baudRateSpinBox, 1, 1);


    startDigitalButton = new QPushButton("Start", digitalGroup);
    stopDigitalButton = new QPushButton("Stop", digitalGroup);
    stopDigitalButton->setEnabled(false);

    digitalLayout->addWidget(startDigitalButton, 2, 0);
    digitalLayout->addWidget(stopDigitalButton, 2, 1);
    // *** 新增:波特率发送按钮 ***
      QPushButton *sendBaudRateButton = new QPushButton("发送", digitalGroup);
   //   sendBaudRateButton->setToolTip("将波特率参数发送到FPGA (快捷键: Ctrl+B)");
      digitalLayout->addWidget(sendBaudRateButton, 3, 0, 1, 2);

    // 连接协议变更信号
    connect(protocolTypeCombo, &QComboBox::currentTextChanged,
            this, &MainWindow::onProtocolTypeChanged);
    connect(sendBaudRateButton, &QPushButton::clicked,
               this, &MainWindow::sendBaudRateToFPGA);


    controlLayout->addWidget(digitalGroup);

    // **新增：通道控制面板**
    setupChannelControlPanel(controlLayout);

    // Protocol analysis results
    QGroupBox *analysisGroup = new QGroupBox("Protocol Analysis", controlPanel);
    QVBoxLayout *analysisLayout = new QVBoxLayout(analysisGroup);

    protocolAnalysisText = new QTextEdit(analysisGroup);
    protocolAnalysisText->setMaximumHeight(200);
    protocolAnalysisText->setFont(QFont("Consolas", 9));
    analysisLayout->addWidget(protocolAnalysisText);

    controlLayout->addWidget(analysisGroup);
    controlLayout->addStretch();

    mainLayout->addWidget(controlPanel);

    // **修改：数字信号图表支持多通道**
    digitalPlot = new QCustomPlot(digitalTab);

    // 初始化多个图形对象（最多8个通道）
    digitalGraphs.clear();
    for (int i = 0; i < 8; ++i) {
        QCPGraph* graph = digitalPlot->addGraph();
        graph->setLineStyle(QCPGraph::lsStepLeft);  // 数字信号使用阶梯线
        graph->setScatterStyle(QCPScatterStyle::ssNone);
        digitalGraphs.append(graph);
    }

    digitalPlot->xAxis->setLabel("Time (s)");
    digitalPlot->yAxis->setLabel("Signal Level (V)");

    // 添加标题
    digitalPlot->plotLayout()->insertRow(0);
    QCPTextElement *digitalTitleElement = new QCPTextElement(digitalPlot, "Digital Signal Capture");
    digitalTitleElement->setFont(QFont("Arial", 12, QFont::Bold));
    digitalPlot->plotLayout()->addElement(0, 0, digitalTitleElement);

    // 设置Y轴范围以容纳多通道显示
    digitalPlot->yAxis->setRange(-1, 32);  // 足够显示8个通道（每个通道4V间隔）

    mainLayout->addWidget(digitalPlot);

    // 初始化通道显示配置
    updateChannelDisplay();
}


void MainWindow::sendBaudRateToFPGA()
{
    if (!isConnected) {
        QMessageBox::warning(this, "Error", "Not connected to FPGA!");
        return;
    }

    if (!baudRateSpinBox) {
        qDebug() << "baudRateSpinBox is null";
        return;
    }

    // 1. 获取用户输入的波特率值
    quint8 baudRateValue = static_cast<quint8>(baudRateSpinBox->value());

    qDebug() << "=== 发送波特率参数 ===";
    qDebug() << "用户输入值:" << baudRateValue << "(对应波特率:" << baudRateValue << "Hz)";

    // 2. 关键:将波特率值写入shuJV.caiyanglv
    if (ethComm) {
        EthernetCommunication::SHUJV& data = ethComm->mshujv;
        data.caiyanglv = baudRateValue;  // 写入采样率参数

        qDebug() << "波特率参数已写入: shuJV.caiyanglv =" << static_cast<int>(data.caiyanglv);

        // 3. 复用XStretch的发送逻辑:结构体转数据包+多次发送
        QByteArray packet = ethComm->shuJVToByteArray(data);

        // 3.1 多次发送确保FPGA接收(与XStretch一致,20次间隔10ms)
        for (int i = 0; i < 20; ++i) {
            QThread::msleep(10);  // 10ms间隔,降低FPGA接收压力
            ethComm->sendCommand(packet);
        }

        // 3.2 发送成功反馈(可选,提升用户体验)
        // QString message = QString("波特率参数已发送!\n"
        //                           "设置值: %1\n"
        //                           "实际波特率: %2 Hz\n\n"
        //                           "提示: 已发送20次确保接收")
        //                      .arg(baudRateValue)
        //                      .arg(baudRateValue * 100);

        // QMessageBox::information(this, "波特率设置成功", message);

        qDebug() << "波特率数据包已发送(共20次,间隔10ms)";
    } else {
        QMessageBox::warning(this, "Error", "EthernetCommunication not initialized!");
    }}
// 在setupAnalogTab函数中添加triggerStatusLabel到布局
// void MainWindow::setupAnalogTab()
// {
//     analogTab = new QWidget();
//     tabWidget->addTab(analogTab, "Analog Signals");

//     QHBoxLayout *mainLayout = new QHBoxLayout(analogTab);

//     // Left panel - Controls
//     QWidget *controlPanel = new QWidget();
//     controlPanel->setMaximumWidth(300);
//     controlPanel->setMinimumWidth(250);
//     QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);

//     // Acquisition settings
//     QGroupBox *acqGroup = new QGroupBox("Acquisition Settings");
//     QGridLayout *acqLayout = new QGridLayout(acqGroup);

//     acqLayout->addWidget(new QLabel("Mode:"), 0, 0);
//     acquisitionModeCombo = new QComboBox(acqGroup);
//     acquisitionModeCombo->addItems(QStringList() << "Buffer" << "Stream");
//     acqLayout->addWidget(acquisitionModeCombo, 0, 1);

//     acqLayout->addWidget(new QLabel("Sample Rate:", acqGroup), 1, 0);
//     sampleRateSpinBox = new QSpinBox(acqGroup);
//     sampleRateSpinBox->setRange(1000, 1000000);
//     sampleRateSpinBox->setValue(100000);
//     sampleRateSpinBox->setSuffix(" Hz");
//     acqLayout->addWidget(sampleRateSpinBox, 1, 1);

//     acqLayout->addWidget(new QLabel("Buffer Size:", acqGroup), 2, 0);
//     bufferSizeSpinBox = new QSpinBox(acqGroup);
//     bufferSizeSpinBox->setRange(1024, 1048576);
//     bufferSizeSpinBox->setValue(4096);
//     acqLayout->addWidget(bufferSizeSpinBox, 2, 1);

//     controlLayout->addWidget(acqGroup);

//     // Trigger settings
//     QGroupBox *triggerGroup = new QGroupBox("Trigger Settings", controlPanel);
//     QGridLayout *triggerLayout = new QGridLayout(triggerGroup);

//     triggerLayout->addWidget(new QLabel("Mode:", triggerGroup), 0, 0);
//     triggerModeCombo = new QComboBox(triggerGroup);
//     triggerModeCombo->addItems(QStringList() << "Free Run" << "Rising Edge" << "Falling Edge" << "Level");
//     triggerLayout->addWidget(triggerModeCombo, 0, 1);

//     triggerLayout->addWidget(new QLabel("Level:", triggerGroup), 1, 0);
//     // 替换为自定义的反转步进控件
//     triggerLevelSpinBox = new QDoubleSpinBox(triggerGroup);
//     triggerLevelSpinBox->setRange(-3.0, 3.0);
//     triggerLevelSpinBox->setValue(0.0);

//     triggerLevelSpinBox->setSuffix(" V");
//     triggerLayout->addWidget(triggerLevelSpinBox, 1, 1);
//     triggerLevelSpinBox->setSingleStep(0.1); // 设置步进为 0.1，可根据需要修改该值


//     // 添加触发状态标签到触发设置组
//     QLabel* statusLabel = new QLabel("初始状态", triggerGroup);  // 父对象设为triggerGroup
//     statusLabel->setObjectName("triggerStatusLabel");  // 设置objectName
//     triggerLayout->addWidget(statusLabel, 2, 0, 1, 2);  // 第2行，跨两列显示

//     controlLayout->addWidget(triggerGroup);

//     // Control buttons
//     startAnalogButton = new QPushButton("Start Acquisition", controlPanel);
//     stopAnalogButton = new QPushButton("Stop Acquisition", controlPanel);
//     stopAnalogButton->setEnabled(false);
//     yasuoButton = new QPushButton("Y", controlPanel);
//     XStretchButton = new QPushButton("X", controlPanel);
//     connect(startAnalogButton, &QPushButton::clicked, this, &MainWindow::startAcquisition);
//     connect(stopAnalogButton, &QPushButton::clicked, this, &MainWindow::stopAcquisition);
//     connect(yasuoButton, &QPushButton::clicked, this, &MainWindow::yasuo);
//     connect(XStretchButton, &QPushButton::clicked,
//             this, [this]() {
//                 // 每次点击X按键时发送数字
//                 if (ethComm) {
//                     ethComm->sendNumberOnXPress();
//                 }

//                 // 保留原有的计数逻辑
//                 XStretchCount++;
//                 if (XStretchCount >= 10) {
//                     XStretchCount = 0;
//                 }
//             });

//     controlLayout->addWidget(startAnalogButton);
//     controlLayout->addWidget(stopAnalogButton);
//     controlLayout->addWidget(XStretchButton);
//     controlLayout->addWidget(yasuoButton);
//     controlLayout->addStretch();

//     mainLayout->addWidget(controlPanel);

//     // Right panel - Plots
//     QSplitter *plotSplitter = new QSplitter(Qt::Vertical);

//     // Time domain plot
//     analogPlot = new QCustomPlot(plotSplitter);
//     analogPlot->setMinimumHeight(300);
//     analogPlot->addGraph();
//     analogPlot->graph(0)->setPen(QPen(Qt::blue));
//     analogPlot->xAxis->setLabel("Time (s)");
//     analogPlot->yAxis->setLabel("Amplitude (V)");

//     // 添加标题
//     analogPlot->plotLayout()->insertRow(0);
//     QCPTextElement *titleElement = new QCPTextElement(analogPlot, "Time Domain Waveform");
//     titleElement->setFont(QFont("Arial", 12, QFont::Bold));
//     analogPlot->plotLayout()->addElement(0, 0, titleElement);

//     // Frequency domain plot
//     spectrumPlot = new QCustomPlot(plotSplitter);
//     spectrumPlot->setMinimumHeight(300);
//    // spectrumPlot->addGraph();
//    // spectrumPlot->graph(0)->setPen(QPen(Qt::red));
//     spectrumPlot->xAxis->setLabel("Frequency (Hz)");
//     spectrumPlot->yAxis->setLabel("Magnitude (dB)");

//     // 添加标题
//     spectrumPlot->plotLayout()->insertRow(0);
//     QCPTextElement *spectrumTitleElement = new QCPTextElement(spectrumPlot, "Frequency Spectrum");
//     spectrumTitleElement->setFont(QFont("Arial", 12, QFont::Bold));
//     spectrumPlot->plotLayout()->addElement(0, 0, spectrumTitleElement);

//     plotSplitter->addWidget(analogPlot);
//     plotSplitter->addWidget(spectrumPlot);



//     // 在setupAnalogTab中添加预触发设置
//     QGroupBox *preTriggerGroup = new QGroupBox("Pre-Trigger Settings");
//     QGridLayout *preTriggerLayout = new QGridLayout(preTriggerGroup);

//     preTriggerLayout->addWidget(new QLabel("Pre-Trigger:"), 0, 0);
//     QSpinBox *preTriggerPercent = new QSpinBox();
//     preTriggerPercent->setRange(0, 90);
//     preTriggerPercent->setValue(10);
//     preTriggerPercent->setSuffix(" %");
//     preTriggerLayout->addWidget(preTriggerPercent, 0, 1);

//     QLabel *preTriggerInfo = new QLabel("Capture 10% of samples before trigger event");
//     preTriggerInfo->setWordWrap(true);
//     preTriggerInfo->setStyleSheet("color: gray; font-size: 9pt;");
//     preTriggerLayout->addWidget(preTriggerInfo, 1, 0, 1, 2);



//     mainLayout->addWidget(plotSplitter);
// }





  void MainWindow::setupAnalogTab()
{
    analogTab = new QWidget();
    tabWidget->addTab(analogTab, "Analog Signals");

    QHBoxLayout *mainLayout = new QHBoxLayout(analogTab);

    // ==================== 左侧控制面板 ====================
    QWidget *controlPanel = new QWidget();
    controlPanel->setMaximumWidth(350);
    QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);

    // 1. 采集模式
    QGroupBox *modeGroup = new QGroupBox("传输模式");
    QVBoxLayout *modeLayout = new QVBoxLayout(modeGroup);
    acquisitionModeCombo = new QComboBox();
    acquisitionModeCombo->addItems({"BUFFER", "STREAM"}); // 保留原模式选项，仅统一显示双通道
    modeLayout->addWidget(acquisitionModeCombo);
    controlLayout->addWidget(modeGroup);

    // 2. 基础参数
    QGroupBox *acqGroup = new QGroupBox("Acquisition Settings");
    QGridLayout *acqLayout = new QGridLayout(acqGroup);

    acqLayout->addWidget(new QLabel("Sample Rate:"), 0, 0);
    sampleRateSpinBox = new QSpinBox();
    sampleRateSpinBox->setRange(1000, 10000000);
    sampleRateSpinBox->setValue(100000); // 默认值后续会按模式调整
    sampleRateSpinBox->setSuffix(" Hz");
  //  acqLayout->addWidget(sampleRateSpinBox, 0, 1);

    acqLayout->addWidget(new QLabel("Buffer Size:"), 1, 0);
    bufferSizeSpinBox = new QSpinBox();
    bufferSizeSpinBox->setRange(1024, 1048576);
    bufferSizeSpinBox->setValue(4096); // 默认值后续会按模式调整
 //   acqLayout->addWidget(bufferSizeSpinBox, 1, 1);

  //  controlLayout->addWidget(acqGroup);

    // 3. 触发设置
    QGroupBox *triggerGroup = new QGroupBox("触发设置");
    QGridLayout *triggerLayout = new QGridLayout(triggerGroup);

    triggerLayout->addWidget(new QLabel("模式:"), 0, 0);
    triggerModeCombo = new QComboBox();
    triggerModeCombo->addItems({"自动",  "电平触发"});
    triggerLayout->addWidget(triggerModeCombo, 0, 1);

    triggerLayout->addWidget(new QLabel("触发电平:"), 1, 0);
    triggerLevelSpinBox = new QDoubleSpinBox();
    triggerLevelSpinBox->setRange(-5.0, 5.0);
    triggerLevelSpinBox->setValue(0.0);
    triggerLevelSpinBox->setSuffix(" V");
    triggerLevelSpinBox->setSingleStep(0.1);
    triggerLayout->addWidget(triggerLevelSpinBox, 1, 1);

    // 触发通道选择（两种模式均启用，因已统一为双通道）
    triggerLayout->addWidget(new QLabel("触发通道：CH1"), 2, 0);
    triggerChannelCombo = new QComboBox();
    triggerChannelCombo->addItems({"CH1", "CH2"});
    triggerChannelCombo->setEnabled(true); // 不再仅USB模式启用，双通道默认支持
//   triggerLayout->addWidget(triggerChannelCombo, 2, 1);

    // 触发状态标签
    triggerStatusLabel = new QLabel("Ready");
    triggerStatusLabel->setObjectName("triggerStatusLabel");
    triggerStatusLabel->setStyleSheet("color: blue; font-weight: bold; padding: 4px; border: 1px solid blue;");
    triggerLayout->addWidget(triggerStatusLabel, 3, 0, 1, 2);

    controlLayout->addWidget(triggerGroup);

    // 4. 预触发设置
     QGroupBox *preTriggerGroup = new QGroupBox("预触发");
     QGridLayout *preTriggerLayout = new QGridLayout(preTriggerGroup);
     preTriggerLayout->addWidget(new QLabel("预触发:50% "), 0, 0);
     preTriggerPercent = new QSpinBox();
     preTriggerPercent->setRange(0, 90);
     preTriggerPercent->setValue(50);
     preTriggerPercent->setSuffix(" %");
    // preTriggerLayout->addWidget(preTriggerPercent, 0, 1);

    // QLabel *preTriggerInfo = new QLabel("Capture N% samples before trigger (all modes)");
     //preTriggerInfo->setWordWrap(true);
     //preTriggerInfo->setStyleSheet("color: gray; font-size: 9pt;");
     //preTriggerLayout->addWidget(preTriggerInfo, 1, 0, 1, 2);
    // preTriggerPercent = new QSpinBox();
    // preTriggerPercent->setRange(0, 90);
    // preTriggerPercent->setValue(50);
    // preTriggerPercent->setSuffix(" %");
    // preTriggerLayout->addWidget(preTriggerPercent, 0, 1);

    // QLabel *preTriggerInfo = new QLabel("Capture N% samples before trigger (all modes)");
    // preTriggerInfo->setWordWrap(true);
    // preTriggerInfo->setStyleSheet("color: gray; font-size: 9pt;");
    // preTriggerLayout->addWidget(preTriggerInfo, 1, 0, 1, 2);

     controlLayout->addWidget(preTriggerGroup);

    // 5. 双通道控制（两种模式均启用，因已统一为双通道）
    setupDualChannelControls(controlLayout);

    // 6. 功能按钮
    startAnalogButton = new QPushButton("开始");
    // stopAnalogButton = new QPushButton("Stop Acquisition");
    // stopAnalogButton->setEnabled(false);
    yasuoButton = new QPushButton("Y 压缩");
     lashenButton = new QPushButton("Y 拉伸");
    XStretchButton = new QPushButton("X 伸缩");
    toggleSpectrumButton = new QPushButton("显示频谱", controlPanel);
    toggleSpectrumButton->setCheckable(true);
    toggleSpectrumButton->setChecked(false);
    exportCSVButton = new QPushButton("导出 CSV", controlPanel);
    exportCSVButton->setIcon(QIcon(":/icons/save.png")); // 可选:添加图标
    exportCSVButton->setToolTip("Export waveform data to CSV (Shortcut: Ctrl+S)");
    exportCSVButton->setEnabled(false);  // 初始禁用,有数据后启用

    // 按钮连接（保留核心功能）
    // 按钮布局
    controlLayout->addWidget(startAnalogButton);
   // controlLayout->addWidget(stopAnalogButton);
    controlLayout->addWidget(toggleSpectrumButton);
    controlLayout->addWidget(XStretchButton);
    controlLayout->addWidget(yasuoButton);
    controlLayout->addWidget(lashenButton);
    controlLayout->addWidget(exportCSVButton);  // 添加到布局
    controlLayout->addStretch();

    mainLayout->addWidget(controlPanel);
    // 连接信号
    connect(exportCSVButton, &QPushButton::clicked, this, &MainWindow::exportDataToCSV);


    connect(startAnalogButton, &QPushButton::clicked, this, &MainWindow::startAcquisition);
  //  connect(stopAnalogButton, &QPushButton::clicked, this, &MainWindow::stopAcquisition);
    connect(yasuoButton, &QPushButton::clicked, this, &MainWindow::yasuo);
      connect(lashenButton, &QPushButton::clicked, this, &MainWindow::lashen);
      connect(XStretchButton, &QPushButton::clicked,
              this, [this]() {
                  // 移除重复计数逻辑，统一由 XStretch() 处理
                  this->XStretch();
                  // 保留原 sendNumberOnXPress（若该逻辑需保留，否则可删除）
                  if (ethComm) {
                      ethComm->sendNumberOnXPress();
                  }
              });
    connect(toggleSpectrumButton, &QPushButton::toggled, [this](bool checked) {
        enableSpectrumCalc = checked;
        toggleSpectrumButton->setText(checked ? "关闭频谱" : "显示频谱");
        if (!checked) {
            // 清空频谱图
            for (int i = spectrumPlot->plottableCount() - 1; i >= 0; --i) {
                spectrumPlot->removePlottable(i);
            }
            spectrumPlot->replot();
        }
    });



    // ==================== 右侧波形显示区（仅保留双通道+频谱） ====================
    QSplitter *plotSplitter = new QSplitter(Qt::Vertical);

    // 初始化双通道波形（两种模式共用，删除原单通道analogPlot）
    setupDualChannelDisplay(); // 确保双通道波形初始化完成
    QCPTextElement *dualTitle = new QCPTextElement(dualChannelPlot, "Dual Channel Waveform");
    dualTitle->setFont(QFont("Arial", 12, QFont::Bold));
    dualChannelPlot->plotLayout()->insertRow(0);
    dualChannelPlot->plotLayout()->addElement(0, 0, dualTitle);
    dualChannelPlot->setMinimumHeight(300); // 确保双通道波形有足够显示高度

    // 频谱图（通用保留）
    spectrumPlot = new QCustomPlot();
    spectrumPlot->setMinimumHeight(300);
    spectrumPlot->xAxis->setLabel("频率 (Hz)");
    spectrumPlot->yAxis->setLabel("幅度 (dB)");
    // QCPTextElement *spectrumTitle = new QCPTextElement(spectrumPlot, "Dual Channel Frequency Spectrum");
    // spectrumTitle->setFont(QFont("Arial", 12, QFont::Bold));
    // spectrumPlot->plotLayout()->insertRow(0);
    // spectrumPlot->plotLayout()->addElement(0, 0, spectrumTitle);

    // 固定布局：双通道波形 + 频谱图（两种模式统一）
    plotSplitter->addWidget(dualChannelPlot);
    plotSplitter->addWidget(spectrumPlot);
    plotSplitter->setStretchFactor(0, 2); // 波形区占2/3高度
    plotSplitter->setStretchFactor(1, 1); // 频谱区占1/3高度

    mainLayout->addWidget(plotSplitter);

    // ==================== 核心：模式切换联动（仅调整参数，不切换波形显示） ====================
    // 在setupAnalogTab()中，修改模式切换联动部分：
    connect(acquisitionModeCombo, &QComboBox::currentTextChanged,
        this, [this](const QString& mode) {
           bool isBuffer = mode.contains("BUFFER");
           bool isStream = mode.contains("STREAM");

            qDebug() << "moshigailellllll" << isBuffer ;

            // 两种模式都是UDP，统一为双通道
            if (ch1EnableCheckBox && ch2EnableCheckBox) {
                ch1EnableCheckBox->setEnabled(true);
                ch2EnableCheckBox->setEnabled(true);
            }

            // 触发通道始终启用
            triggerChannelCombo->setEnabled(true);

        //
            /*  根据模式调整默认参数
            if (isBuffer) {
                sampleRateSpinBox->setValue(100000);   // 100kHz
                bufferSizeSpinBox->setValue(1024);
            } else if (isStream) {
                sampleRateSpinBox->setValue(1000000);  // 1MHz（流模式更高采样率）
                bufferSizeSpinBox->setValue(10240);    // 更大缓冲区
            }*/

            updateTriggerLevelIndicator();
if( triggerModeCombo->currentText() == "自动")
          { currentTriggerConfig.mode = "Free Run";}
if( triggerModeCombo->currentText() == "电平触发")
              { currentTriggerConfig.mode = "Level";}
            currentTriggerConfig.level = triggerLevelSpinBox->value();
            //currentTriggerConfig.preTriggerPercent = preTriggerPercent->value();
            currentTriggerConfig.preTriggerPercent = 50;
            currentTriggerConfig.channel = 0;


            // ========== 新增：流模式下设置并发送模式数据包 ==========
                   if (isStream) {
                       qDebug() << "=== 流模式触发，设置并发送模式数据包 ===";
                       EthernetCommunication::SHUJV& data = ethComm->mshujv;
                       data.moshi = 0x03; // 设置模式为03

                       QByteArray packet = ethComm->shuJVToByteArray(data);
                       // 多次发送确保FPGA接收
                       for (int i = 0; i < 20; ++i) {
                           QThread::msleep(10);
                           ethComm->sendCommand(packet);
                       }
                   }





    });









    // 触发参数变化联动（适配双通道）
    // 1. 触发模式下拉框变化
    connect(triggerModeCombo, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        if (text == "自动") {
            currentTriggerConfig.mode = "Free Run"; // 统一自由运行模式字符串
        } else if (text == "电平触发") {
            currentTriggerConfig.mode = "Level";    // 统一电平触发模式字符串
        }
        updateTriggerLevelIndicator(); // 无论哪种模式，都更新指示器
    });

    // 2. 触发电平旋钮变化
    connect(triggerLevelSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double val) {
        currentTriggerConfig.level = val;
        updateTriggerLevelIndicator();
        // 优化：若需要立即生效，可保留；否则建议改为手动触发（如通过按钮）
        this->startAcquisition();
    });






    connect(triggerLevelSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double val) {
                currentTriggerConfig.level = val;
                updateTriggerLevelIndicator();
                 this->startAcquisition();
            });
    // connect(preTriggerPercent, QOverload<int>::of(&QSpinBox::valueChanged),
    //         this, [this](int val) {
    //             currentTriggerConfig.preTriggerPercent = val;
    //         });
    connect(triggerChannelCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                currentTriggerConfig.channel = idx;
                updateTriggerLevelIndicator(); // 切换触发通道时更新电平线
            });

    // 初始化触发配置（适配双通道）
    currentTriggerConfig.mode = "Free Run";
    currentTriggerConfig.level = 0.0;
    currentTriggerConfig.preTriggerPercent = 10;
    currentTriggerConfig.channel = 0; // 默认触发CH1

    // 初始模式联动（默认Buffer模式，参数自动适配）
    acquisitionModeCombo->setCurrentIndex(0);
    onAcquisitionModeChanged(acquisitionModeCombo->currentText());
}
void MainWindow::setupDualChannelControls(QVBoxLayout *parentLayout)
{
    QGroupBox *channelGroup = new QGroupBox("通道设置");
    QGridLayout *channelLayout = new QGridLayout(channelGroup);

    // ===== 通道1控制（简化：只保留使能） =====
    ch1EnableCheckBox = new QCheckBox("CH1");
    ch1EnableCheckBox->setChecked(true);
    ch1EnableCheckBox->setStyleSheet("QCheckBox { color: blue; font-weight: bold; }");
    channelLayout->addWidget(ch1EnableCheckBox, 0, 0);

    // ===== 通道2控制（简化：只保留使能） =====
    ch2EnableCheckBox = new QCheckBox("CH2");
    ch2EnableCheckBox->setChecked(true);
    ch2EnableCheckBox->setStyleSheet("QCheckBox { color: green; font-weight: bold; }");
    channelLayout->addWidget(ch2EnableCheckBox, 1, 0);

    // ===== 光标控制 =====
    QPushButton *cursorButton = new QPushButton("打开光标");
    cursorButton->setCheckable(true);
    cursorButton->setToolTip("显示/隐藏测量光标 (快捷键: Ctrl+C)");
    channelLayout->addWidget(cursorButton, 2, 0, 1, 2);

    // ===== 光标读数显示 =====
    QGroupBox *readingGroup = new QGroupBox("光标读数");
    QGridLayout *readingLayout = new QGridLayout(readingGroup);

    // ch1CursorLabel = new QLabel("CH1: ---");
    // ch1CursorLabel->setStyleSheet("color: blue; font-family: monospace;");
    // readingLayout->addWidget(ch1CursorLabel, 0, 0);

    // ch2CursorLabel = new QLabel("CH2: ---");
    // ch2CursorLabel->setStyleSheet("color: red; font-family: monospace;");
    // readingLayout->addWidget(ch2CursorLabel, 0, 1);

    timeDeltaLabel = new QLabel("Δf: ---");
    timeDeltaLabel->setStyleSheet("color: green; font-family: monospace;");
    timeDeltaLabel->setToolTip("时间差(两条垂直光标之间)");
    readingLayout->addWidget(timeDeltaLabel, 1, 0);

    voltageDeltaLabel = new QLabel("ΔV: ---");
    voltageDeltaLabel->setStyleSheet("color: magenta; font-family: monospace;");
    voltageDeltaLabel->setToolTip("电压差(CH1与CH2之间)");
    readingLayout->addWidget(voltageDeltaLabel, 1, 1);

    channelLayout->addWidget(readingGroup, 3, 0, 1, 2);

    parentLayout->addWidget(channelGroup);

    // ===== 连接信号 =====
    connect(cursorButton, &QPushButton::toggled, [this](bool checked) {
        cursorMode = checked;
        if (ch1Cursor) ch1Cursor->setVisible(checked);
        if (ch2Cursor) ch2Cursor->setVisible(checked);
        if (timeCursor1) timeCursor1->setVisible(checked);
        if (timeCursor2) timeCursor2->setVisible(checked);
        if (dualChannelPlot) dualChannelPlot->replot();
    });

    connect(ch1EnableCheckBox, &QCheckBox::toggled,
            this, &MainWindow::updateDualChannelPlot);
    connect(ch2EnableCheckBox, &QCheckBox::toggled,
            this, &MainWindow::updateDualChannelPlot);
}



































void MainWindow::setupChannelControlPanel(QVBoxLayout* parentLayout)
{
    QGroupBox *channelGroup = new QGroupBox("Channel Display", digitalTab);
    QVBoxLayout *channelLayout = new QVBoxLayout(channelGroup);

    // 创建滚动区域以容纳更多通道
    QScrollArea *scrollArea = new QScrollArea();
    channelControlPanel = new QWidget();
    QGridLayout *gridLayout = new QGridLayout(channelControlPanel);

    // 初始化通道控制（默认为SPI）
    for (int i = 0; i < 8; ++i) {
        // 使能复选框
        channelCheckBoxes[i] = new QCheckBox();
        channelCheckBoxes[i]->setChecked(i < 4);  // SPI默认只显示前4个通道

        // 通道标签
        channelLabels[i] = new QLabel(QString("CH%1").arg(i));
        channelLabels[i]->setMinimumWidth(80);


        // 颜色指示器
        QLabel *colorIndicator = new QLabel();
        colorIndicator->setFixedSize(20, 15);
        colorIndicator->setAutoFillBackground(true);

        // 设置默认颜色
        QColor channelColor;
        switch (i) {
        case 0: channelColor = Qt::blue; break;
        case 1: channelColor = Qt::red; break;
        case 2: channelColor = Qt::green; break;
        case 3: channelColor = Qt::magenta; break;
        case 4: channelColor = Qt::cyan; break;
        case 5: channelColor = Qt::darkYellow; break;
        case 6: channelColor = Qt::darkCyan; break;
        case 7: channelColor = Qt::darkGray; break;
        }

        QPalette palette = colorIndicator->palette();
        palette.setColor(QPalette::Window, channelColor);
        colorIndicator->setPalette(palette);

        // 布局
        gridLayout->addWidget(channelCheckBoxes[i], i, 0);
        gridLayout->addWidget(channelLabels[i], i, 1);
        gridLayout->addWidget(colorIndicator, i, 2);

        // 连接信号
        connect(channelCheckBoxes[i], &QCheckBox::toggled,
                this, &MainWindow::onChannelVisibilityChanged);
    }

    scrollArea->setWidget(channelControlPanel);
    scrollArea->setMaximumHeight(200);
    channelLayout->addWidget(scrollArea);

    // 添加全选/全不选按钮
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *selectAllBtn = new QPushButton("Select All");
    QPushButton *selectNoneBtn = new QPushButton("Select None");

    connect(selectAllBtn, &QPushButton::clicked, [this]() {
        for (int i = 0; i < 8; ++i) {
            if (channelCheckBoxes[i]->isEnabled()) {
                channelCheckBoxes[i]->setChecked(true);
            }
        }
    });

    connect(selectNoneBtn, &QPushButton::clicked, [this]() {
        for (int i = 0; i < 8; ++i) {
            channelCheckBoxes[i]->setChecked(false);
        }
    });

    buttonLayout->addWidget(selectAllBtn);
    buttonLayout->addWidget(selectNoneBtn);
    buttonLayout->addStretch();
    channelLayout->addLayout(buttonLayout);

    parentLayout->addWidget(channelGroup);
}

void MainWindow::onProtocolTypeChanged(const QString& newProtocol)
{
    qDebug() << "协议类型更改为：" << newProtocol;

    // 更新协议分析器
    if (protocolAnalyzer) {
        protocolAnalyzer->setProtocolType(newProtocol);
    }

    // 更新通道显示配置
    updateChannelDisplay();

    // 清空之前的分析结果
    if (protocolAnalysisText) {
        protocolAnalysisText->clear();
    }
}

void MainWindow::updateChannelDisplay()
{
    if (!protocolAnalyzer) return;

    // 获取当前协议的通道配置
    QVector<ChannelDisplayConfig> configs = protocolAnalyzer->getChannelConfigs();

    // 更新通道控制界面
    for (int i = 0; i < 8; ++i) {
        if (i < configs.size()) {
            // 有效通道
            channelLabels[i]->setText(configs[i].name);
            channelCheckBoxes[i]->setEnabled(true);
            channelCheckBoxes[i]->setChecked(configs[i].enabled);

            // 更新颜色指示器
            QLabel* colorIndicator = channelControlPanel->findChild<QLabel*>(
                QString(), Qt::FindChildrenRecursively);
            if (colorIndicator) {
                QPalette palette = colorIndicator->palette();
                palette.setColor(QPalette::Window, configs[i].color);
                colorIndicator->setPalette(palette);
            }

            // 更新图形颜色
            if (i < digitalGraphs.size()) {
                digitalGraphs[i]->setPen(QPen(configs[i].color, 2));
                digitalGraphs[i]->setVisible(configs[i].enabled);
            }

        } else {
            // 无效通道
            channelLabels[i]->setText(QString("CH%1").arg(i));
            channelCheckBoxes[i]->setEnabled(false);
            channelCheckBoxes[i]->setChecked(false);

            if (i < digitalGraphs.size()) {
                digitalGraphs[i]->setVisible(false);
            }
        }
    }

 //   qDebug() << "通道显示配置已更新，协议：" << protocolAnalyzer->getProtocolType();
}

void MainWindow::onChannelVisibilityChanged()
{
    // 更新图形可见性
    for (int i = 0; i < digitalGraphs.size() && i < 8; ++i) {
        if (channelCheckBoxes[i]->isEnabled()) {
            digitalGraphs[i]->setVisible(channelCheckBoxes[i]->isChecked());
        }
    }

    // 重绘图表
    if (digitalPlot) {
        digitalPlot->replot();
    }
}
void MainWindow::startDigitalAcquisition()
{
    if (!isConnected) {
        QMessageBox::warning(this, "Error", "Not connected to FPGA!");
        return;
    }

    // 获取当前协议设置
    QString protocol = protocolTypeCombo->currentText();

    qDebug() << "=== 开始数字信号采集 ===";
    qDebug() << "协议类型:" << protocol;

    // 创建数字采集配置
    QVariantMap digitalConfig;
    digitalConfig["mode"] = "digital";
    digitalConfig["protocol"] = protocol;
    digitalConfig["sampleRate"] = 10000000;  // 10MHz数字采样率
    digitalConfig["bufferSize"] = 8192;      // 8K样本缓冲区
    digitalConfig["channels"] = 8;           // 8路数字输入

    // 根据协议类型设置特定参数
    if (protocol == "SPI") {
        digitalConfig["clkChannel"] = 0;    // CLK = 通道0
        digitalConfig["mosiChannel"] = 1;   // MOSI = 通道1
        digitalConfig["misoChannel"] = 2;   // MISO = 通道2
        digitalConfig["csChannel"] = 3;     // CS = 通道3
          ethComm->mshujv.xieyi=0;
    } else if (protocol == "I2C") {
        digitalConfig["sclChannel"] = 0;    // SCL = 通道0
        digitalConfig["sdaChannel"] = 1;    // SDA = 通道1
      ethComm->mshujv.xieyi=5;
    } else if (protocol == "UART") {
        digitalConfig["txChannel"] = 0;     // TX = 通道0
        digitalConfig["rxChannel"] = 1;     // RX = 通道1
        digitalConfig["rtsChannel"] = 2;    // RTS = 通道2
        digitalConfig["ctsChannel"] = 3;    // CTS = 通道3
          ethComm->mshujv.xieyi=4;
    }
       // ethComm->mshujv.xieyi=1;
    if (ethComm->startDigitalAcquisition(digitalConfig)) {
        isAcquiring = true;
        //startDigitalButton->setEnabled(false);
        stopDigitalButton->setEnabled(true);

        // 清空之前的分析结果
        protocolAnalysisText->clear();

        qDebug() << "数字信号采集启动成功";

        // QMessageBox::information(this, "数字采集",
        //                          QString("已开始 %1 协议数字信号采集\n"
        //                                  "采样率: 10MHz\n"
        //                                  "缓冲区: 8192 样本")
        //                              .arg(protocol));
    } else {
        QMessageBox::warning(this, "Error", "Failed to start digital acquisition!");
        qDebug() << "数字信号采集启动失败";
    }
}

void MainWindow::stopDigitalAcquisition()
{
    if (!isConnected) return;

    qDebug() << "停止数字信号采集";

    ethComm->stopDigitalAcquisition();

    isAcquiring = false;
    startDigitalButton->setEnabled(true);
    stopDigitalButton->setEnabled(false);
}




void MainWindow::setupGeneratorTab()
{
    generatorTab = new QWidget();
    tabWidget->addTab(generatorTab, "Signal Generator");

    QHBoxLayout *mainLayout = new QHBoxLayout(generatorTab);

    // 左侧控制面板
    QWidget *controlPanel = new QWidget();
    controlPanel->setMaximumWidth(350);
 QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);

    // ===== 波形设置 =====
    QGroupBox *waveformGroup = new QGroupBox("Waveform Settings", controlPanel);
    QGridLayout *waveformLayout = new QGridLayout(waveformGroup);

    waveformLayout->addWidget(new QLabel("Type:"), 0, 0);
    waveformTypeCombo = new QComboBox(waveformGroup);
    waveformTypeCombo->addItems(QStringList() << "正弦" << "矩形波" << "三角波"<< "手绘波形");
    waveformLayout->addWidget(waveformTypeCombo, 0, 1);

    waveformLayout->addWidget(new QLabel("Frequency:"), 1, 0);
    frequencySpinBox = new QSpinBox(waveformGroup);
    frequencySpinBox->setRange(0, 30000000);
    frequencySpinBox->setValue(100);
    frequencySpinBox->setSingleStep(100);
    frequencySpinBox->setSuffix(" Hz");
    waveformLayout->addWidget(frequencySpinBox, 1, 1);

    waveformLayout->addWidget(new QLabel("VPP"), 2, 0);
    amplitudeSpinBox = new QDoubleSpinBox(waveformGroup);
    amplitudeSpinBox->setRange(0, 65535);
    amplitudeSpinBox->setValue(1.0);
    amplitudeSpinBox->setSuffix(" (V)");
    waveformLayout->addWidget(amplitudeSpinBox, 2, 1);

    waveformLayout->addWidget(new QLabel("占空比:"), 3, 0);
    dutyCycleSpinBox = new QSpinBox(waveformGroup);
    dutyCycleSpinBox->setRange(1, 99);
    dutyCycleSpinBox->setValue(50);
    dutyCycleSpinBox->setSuffix(" %");
    waveformLayout->addWidget(dutyCycleSpinBox, 3, 1);
    QGroupBox *harmonicGroup = new QGroupBox("谐波（仅正弦）");
    QGridLayout *harmonicLayout = new QGridLayout(harmonicGroup);
    for (int i = 0; i < 9; ++i) {
        QLabel *label = new QLabel(QString("H%1:").arg(i + 2));
        QDoubleSpinBox *spin = new QDoubleSpinBox();
        spin->setRange(0.0, 65535.0);
        spin->setValue(0.0);
        harmonicLayout->addWidget(label, i / 2, (i % 2) * 2);
        harmonicLayout->addWidget(spin, i / 2, (i % 2) * 2 + 1);
        harmonicSpins.append(spin);
    }

    controlLayout->addWidget(waveformGroup);
    controlLayout->addWidget(harmonicGroup);
    // ===== 手绘波形按钮 =====
    drawModeButton = new QPushButton("Enable Draw Mode");
  controlLayout->addWidget(drawModeButton);

    // ===== 按钮 =====
    uploadWaveformButton = new QPushButton("Upload to FPGA");
    startGenButton = new QPushButton("Start Generation");
    stopGenButton = new QPushButton("Stop Generation");

    controlLayout->addWidget(uploadWaveformButton);
   controlLayout->addWidget(startGenButton);
   controlLayout->addWidget(stopGenButton);
    // controlLayout->addStretch();

    mainLayout->addWidget(controlPanel);

    // ===== 波形显示区 =====
    generatorPlot = new QCustomPlot();
    generatorPlot->addGraph();
    generatorPlot->graph(0)->setPen(QPen(Qt::blue, 2));
    generatorPlot->xAxis->setLabel("Sample");
    generatorPlot->yAxis->setLabel("Amplitude (V)");
    generatorPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    mainLayout->addWidget(generatorPlot);

    // ===== 逻辑连接 =====
    // 启用/禁用手绘模式
    connect(drawModeButton, &QPushButton::clicked, [this]() {
        if (!waveformGenerator || !generatorPlot) return;

        isDrawingMode = !isDrawingMode;
        drawModeButton->setText(isDrawingMode ? "Disable Draw Mode" : "Enable Draw Mode");
        if (isDrawingMode) {
            waveformGenerator->enableDrawMode(generatorPlot);
        } else {
            waveformGenerator->disableDrawMode();
        }
    });

    // 上传到FPGA
    // 上传到FPGA
    // 上传到FPGA
    connect(startGenButton, &QPushButton::clicked, this, [this]() {
        if (!isConnected) {
            QMessageBox::warning(this, "Error", "Not connected to FPGA!");
            return;
        }

        // 获取EthernetCommunication的结构体引用，写入参数
        EthernetCommunication::SHUJV& data = ethComm->mshujv;

        // 基础配置
        data.moshi = 1;                  // 模式（按实际需求调整）
        data.xshensuo = 1;               // 分频
        data.chufadianping = 1;          // 触发点频

        // 波形类型与模式映射
        QString type = waveformTypeCombo->currentText();
        if (type == "正弦")
            data.dacMode = 1;
        else if (type == "矩形波")
            data.dacMode = 2;
        else if (type == "三角波")
            data.dacMode = 3;
        else if (type == "手绘波形") {
            data.dacMode = 0;
            // 手绘波形数据：从WaveformGenerator获取并转换为quint16
            // 波形数据：转换为16位整数
            // 手绘波形数据：从WaveformGenerator获取并转换为quint16（DAC码值）
            QVector<double> drawnWave = waveformGenerator->getCurrentWaveform();
            data.shouhuiboxing.clear();

            // 获取当前设置的幅值（用于映射转换）
            double amplitude = amplitudeSpinBox->value();

            // 处理特殊情况：如果幅值为0，避免除零错误
            if (amplitude <= 0) {
                amplitude = 1.0; // 临时设置一个默认幅值
            }

            for (double val : drawnWave) {
                // 1. 限制值在0.0到2.2V之间（根据WaveformGenerator的y轴范围）
               // double clampedValue = qBound(0.0, val, 2.2);
           //   double   clampedValue = qBound(0.0, val, 2.2);

                // 2. 将0.0-2.2V的电压值映射到0-65535的DAC码值
                // 映射公式：dacValue = (clampedValue / 2.2) * 65535.0
          //        quint16 triggerLevelADC =(triggerLevel +2.3)*65535/4.6;
                quint8 dacValue = static_cast<quint8>((val/ 2.2) *255.0);

                // 3. 确保最终值在0-65535范围内（防止计算误差）
                dacValue = qBound<quint8>(0, dacValue, 255);
       qDebug()<<"幅度"<<   dacValue;
                // 4. 添加到结构体中
                data.shouhuiboxing.append(dacValue);
            }
        }

        // 波形参数赋值
        data.dacFrequency = static_cast<quint32>(frequencySpinBox->value())/100;
        qDebug()<<"频率pinlv"<< data.dacFrequency;

        data.dacDutyCycle = static_cast<quint8>(dutyCycleSpinBox->value());
        //quint16 dacValue = static_cast<quint16>((clampedValue / 2.2) * 65535.0);
        quint16 dacV = amplitudeSpinBox->value();
        quint16 da = (dacV/ 9.0) * 65535;
        data.dacAmplitude = da;
        qDebug()<<"基波幅度"<< data.dacAmplitude;
        // 谐波数据（仅正弦波）
        if (data.dacMode == 1) {
            QVector<double> harmonics;

            for (auto spin : harmonicSpins)
                harmonics.append((spin->value()*65535)/4.6);
            for (int i = 0; i < 10 && i < harmonics.size(); ++i) {

                data.dacHarmonic[i] = static_cast<quint16>(harmonics[i]);
                 qDebug()<<"幅度"<< data.dacHarmonic[i];
            }
        }

        QMessageBox::information(this, "Success", "Waveform parameters saved to buffer! Click 'Upload to FPGA' to send.");
    });

    // 3. Upload按钮：从结构体读数据，生成数据包并发送（用sendCommand）
    connect(uploadWaveformButton, &QPushButton::clicked, this, [this]() {
        if (!isConnected) {
            QMessageBox::warning(this, "Error", "Not connected to FPGA!");
            return;
        }

        // 1. 从EthernetCommunication读取结构体数据
        EthernetCommunication::SHUJV& data = ethComm->mshujv;

        // 2. 生成数据包（调用shuJVToByteArray转换结构体为QByteArray）
        QByteArray packet = ethComm->shuJVToByteArray(data);

        // 3. 用sendCommand发送数据包
        for(int i=0;i<50;i++){

            QThread::msleep(20);
          ethComm-> sendCommand(packet);


        }
        if (ethComm->sendCommand(packet)) {
            QMessageBox::information(this, "Upload Success",
                                     QString("Data sent to FPGA!\n"
                                             "Waveform Type: %1\n"
                                             "Frequency: %2 Hz\n"
                                             "Amplitude: %3 (ADC)")
                                         .arg(waveformTypeCombo->currentText())
                                         .arg(data.dacFrequency*100)
                                         .arg(data.dacAmplitude));
        } else {
            QMessageBox::warning(this, "Upload Error", "Failed to send data to FPGA!");
        }
    });

    // 4. Stop按钮：停止波形生成（按实际需求补充停止参数）
    connect(stopGenButton, &QPushButton::clicked, this, [this]() {
        if (!isConnected) {
            QMessageBox::warning(this, "Error", "Not connected to FPGA!");
            return;
        }

        // 停止逻辑：设置模式为0（停止），生成停止数据包
        EthernetCommunication::SHUJV& data = ethComm->mshujv;

        data.moshi = 0;  // 停止模式（按FPGA协议定义）
        QByteArray stopPacket = ethComm->shuJVToByteArray(data);

        if (ethComm->sendCommand(stopPacket)) {
            QMessageBox::information(this, "Success", "Waveform generation stopped!");
        } else {
            QMessageBox::warning(this, "Error", "Failed to stop waveform generation!");
        }
    });

    // // 5. 手绘波形更新时同步到结构体（可选，确保手绘数据实时更新）
    // connect(waveformGenerator, &WaveformGenerator::waveformGenerated, this, [this](const QVector<double>& waveform) {
    //     if (isDrawingMode && waveformTypeCombo->currentText() == "手绘波形") {
    //         EthernetCommunication::SHUJV& data = ethComm->mshujv;
    //         data.shouhuiboxing.clear();
    //         for (double val : waveform) {
    //             data.shouhuiboxing.append(static_cast<quint16>(val));
    //         }
    //     }
    // });
    for (auto *spin : harmonicSpins)
        spin->setEnabled(true);
}

























// void MainWindow::setupGeneratorTab()
// {
//     generatorTab = new QWidget();
//     tabWidget->addTab(generatorTab, "Signal Generator");

//     QHBoxLayout *mainLayout = new QHBoxLayout(generatorTab);

//     // Left panel - Controls
//     QWidget *controlPanel = new QWidget();
//     controlPanel->setMaximumWidth(350);
//     QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);

//    // Channel selection;
//     QGroupBox *channelGroup = new QGroupBox("Channel Selection");
//     QGridLayout *channelLayout = new QGridLayout(channelGroup);
//     // QGroupBox *waveformGroup = new QGroupBox("Waveform Type", controlPanel);
//     // QVBoxLayout *waveformLayout = new QVBoxLayout(waveformGroup);
//     channelLayout->addWidget(new QLabel("Channel:"), 0, 0);
//     channelCombo = new QComboBox(channelGroup);
//     channelCombo->addItems(QStringList() << "Channel 1" << "Channel 2" << "Channel 3" << "Channel 4");
//     channelLayout->addWidget(channelCombo, 0, 1);

//     controlLayout->addWidget(channelGroup);
//     // waveformTypeCombo = new QComboBox(waveformGroup);
//     // waveformTypeCombo->addItems(QStringList() << "Sine Wave" << "Square Wave" << "Triangle Wave" << "Hand-Drawn");
//     // waveformLayout->addWidget(waveformTypeCombo);

//     // controlLayout->addWidget(waveformGroup);
//     // Waveform settings
//  QGroupBox *waveformGroup = new QGroupBox("Waveform Settings", controlPanel);
//    QGridLayout *waveformLayout = new QGridLayout(waveformGroup);

//     waveformLayout->addWidget(new QLabel("Type:", waveformGroup), 0, 0);
//     waveformTypeCombo = new QComboBox(waveformGroup);
//     waveformTypeCombo->addItems(QStringList() << "Sine" << "Square" << "Triangle" << "Sawtooth" << "Custom");
//     waveformLayout->addWidget(waveformTypeCombo, 0, 1);

//     waveformLayout->addWidget(new QLabel("Frequency:", waveformGroup), 1, 0);
//     frequencySpinBox = new QDoubleSpinBox(waveformGroup);
//     frequencySpinBox->setRange(0.1, 1000000.0);
//     frequencySpinBox->setValue(1000.0);
//     frequencySpinBox->setSuffix(" Hz");
//     waveformLayout->addWidget(frequencySpinBox, 1, 1);

//     waveformLayout->addWidget(new QLabel("Amplitude:", waveformGroup), 2, 0);
//     amplitudeSpinBox = new QDoubleSpinBox(waveformGroup);
//     amplitudeSpinBox->setRange(0.1, 10.0);
//     amplitudeSpinBox->setValue(1.0);
//     amplitudeSpinBox->setSuffix(" V");
//     waveformLayout->addWidget(amplitudeSpinBox, 2, 1);

//     controlLayout->addWidget(waveformGroup);

//     // Control buttons
//     uploadWaveformButton = new QPushButton("Upload to FPGA", controlPanel);
//     QPushButton *startGenButton = new QPushButton("Start Generation", controlPanel);
//     QPushButton *stopGenButton = new QPushButton("Stop Generation", controlPanel);

//     controlLayout->addWidget(generateButton);
//     controlLayout->addWidget(drawModeButton);
//     controlLayout->addWidget(uploadWaveformButton);
//     controlLayout->addWidget(startGenButton);
//     controlLayout->addWidget(stopGenButton);
//     controlLayout->addStretch();

//     mainLayout->addWidget(controlPanel);

//     // Waveform plot with drawing capability
//     generatorPlot = new QCustomPlot(generatorTab);;
//     amplitudeSpinBox->setValue(1.0);
//     amplitudeSpinBox->setSuffix(" V");
//     waveformLayout->addWidget(amplitudeSpinBox, 2, 1);

//     controlLayout->addWidget(waveformGroup);

//     // Control buttons
//     generateButton = new QPushButton("Generate Waveform");
//     drawModeButton = new QPushButton("Enable Draw Mode");
//     uploadWaveformButton = new QPushButton("Upload to FPGA");

//     controlLayout->addWidget(generateButton);
//     controlLayout->addWidget(drawModeButton);
//     controlLayout->addWidget(uploadWaveformButton);
//     controlLayout->addStretch();

//     mainLayout->addWidget(controlPanel);

//     // Waveform plot with drawing capability
//     generatorPlot = new QCustomPlot();
//     generatorPlot->addGraph();
//     generatorPlot->graph(0)->setPen(QPen(Qt::blue, 2));
//     generatorPlot->xAxis->setLabel("Sample");
//     generatorPlot->yAxis->setLabel("Amplitude (V)");
//     //generatorPlot->setLabel("Generated Waveform");

//     // Enable mouse interaction for drawing
//     generatorPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);

//     mainLayout->addWidget(generatorPlot);

//     // Connect signals
//     connect(generateButton, &QPushButton::clicked, [this]() {
//         waveformGenerator->generateWaveform(
//             waveformTypeCombo->currentText(),
//             frequencySpinBox->value(),
//             amplitudeSpinBox->value()
//                                                                   ) ;});
//     connect(uploadWaveformButton, &QPushButton::clicked, [this]() {
//         if (!waveformGenerator) {
//             QMessageBox::warning(this, "Error", "Waveform generator not initialized!");
//             return;
//         }

//         QVector<double> waveform = waveformGenerator->getCurrentWaveform();

//         if (waveform.isEmpty()) {
//             QMessageBox::warning(this, "Warning", "No waveform data to upload!");
//             return;
//         }

//         // 上传波形到FPGA
   //      uploadWaveformToFPGA(waveform);
//     });

//         connect(startGenButton, &QPushButton::clicked, this, [this]() {
//             this->startWaveformGeneration();
//         });
//         connect(stopGenButton, &QPushButton::clicked, this, [this]() {
//             this->stopWaveformGeneration();
//         });


//     // Connect waveform generated signal to plot update
//     connect(waveformGenerator, &WaveformGenerator::waveformGenerated,
//             [this](const QVector<double>& waveform) {
//         QVector<double> xData;
//         for (int i = 0; i < waveform.size(); ++i) {
//             xData.append(static_cast<double>(i));
//         }

//         if (generatorPlot->graphCount() > 0) {
//             generatorPlot->graph(0)->setData(xData, waveform);
//             generatorPlot->rescaleAxes();
//             generatorPlot->replot();
//         }
//     });

//     connect(generateButton, &QPushButton::clicked, [this]() {
//         waveformGenerator->generateWaveform(
//             waveformTypeCombo->currentText(),
//             frequencySpinBox->value(),
//             amplitudeSpinBox->value()
//         );
//     });

//     connect(drawModeButton, &QPushButton::clicked, [this]() {
//         if (!waveformGenerator || !generatorPlot) return;

//         isDrawingMode = !isDrawingMode;
//         drawModeButton->setText(isDrawingMode ? "Disable Draw Mode" : "Enable Draw Mode");
//         if (isDrawingMode) {
//             waveformGenerator->enableDrawMode(generatorPlot);
//         } else {
//             waveformGenerator->disableDrawMode();
//         }
//     });
// }

void MainWindow::setupCANTab ()
{
    canTab = new QWidget();
    tabWidget->addTab(canTab, "CAN Interface");

    QHBoxLayout *mainLayout = new QHBoxLayout(canTab);

    // Left panel - Controls
    QWidget *controlPanel = new QWidget();
    controlPanel->setMaximumWidth(300);
    QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);

    // CAN settings
    QGroupBox *canGroup = new QGroupBox("CAN Settings");
    QGridLayout *canLayout = new QGridLayout(canGroup);

    canLayout->addWidget(new QLabel("Baudrate:"), 0, 0);
    canBaudrateCombo = new QComboBox(canGroup);
    canBaudrateCombo->addItems(QStringList() << "125K" << "250K" << "500K" << "1M");
    canBaudrateCombo->setCurrentText("500K");
    canLayout->addWidget(canBaudrateCombo, 0, 1);

    controlLayout->addWidget(canGroup);

    // Message sending
    QGroupBox *sendGroup = new QGroupBox("Send CAN Message", controlPanel);
    QGridLayout *sendLayout = new QGridLayout(sendGroup);

    sendLayout->addWidget(new QLabel("ID:", sendGroup), 0, 0);
    canIdEdit = new QLineEdit("0x123", sendGroup);
    sendLayout->addWidget(canIdEdit, 0, 1);

    sendLayout->addWidget(new QLabel("Data:", sendGroup), 1, 0);
    canDataEdit = new QLineEdit("0x01 0x02 0x03", sendGroup);
    sendLayout->addWidget(canDataEdit, 1, 1);

    sendCANButton = new QPushButton("Send", sendGroup);
    sendLayout->addWidget(sendCANButton, 2, 0, 1, 2);

    controlLayout->addWidget(sendGroup);
    controlLayout->addStretch();

    mainLayout->addWidget(controlPanel);

    // CAN message display
    canMessagesText = new QTextEdit(canTab);
    canMessagesText->setReadOnly(true);
    canMessagesText->setFont(QFont("Consolas", 10));

    mainLayout->addWidget(canMessagesText);
}

void MainWindow::connectToFPGA()
{
    QString ip = ipAddressEdit->text();
    int port = portSpinBox->value();

    if (ethComm->connectToFPGA(ip, port)) {
        isConnected = true;
        connectButton->setEnabled(false);
        disconnectButton->setEnabled(true);
            sendPacketButton->setEnabled(true); // 连接成功后启用发送按钮
        connectionStatusLabel->setText("Status: Connected");
        connectionStatusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; }");
        QMessageBox::information(this, "Success", "Connected to FPGA successfully!");
    } else {
        QMessageBox::warning(this, "Error", "Failed to connect to FPGA!");
    }
}

void MainWindow::disconnectFromFPGA()
{
    ethComm->disconnect();
    isConnected = false;
    isAcquiring = false;

    connectButton->setEnabled(true);
    disconnectButton->setEnabled(false);
    startAnalogButton->setEnabled(true);
    sendPacketButton->setEnabled(false); // 断开后禁用发送按钮
 //   stopAnalogButton->setEnabled(false);
    connectionStatusLabel->setText("Status: Disconnected");
    connectionStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");
}
//int processWithSampleRate(int n) {













































bool MainWindow::startAcquisition()
{
    if (!isConnected) {
        QMessageBox::warning(this, "Error", "Not connected to FPGA!");
        return false;
    }

     QString mode = acquisitionModeCombo->currentText();

    // 清空频谱显示
    if (enableSpectrumCalc && spectrumPlot) {
        for (int i = spectrumPlot->plottableCount() - 1; i >= 0; --i) {
            spectrumPlot->removePlottable(i);
        }
        spectrumPlot->replot();
    }

    // 根据模式调用不同的启动函数
    if (mode.contains("STREAM")) {
       //return startUSB3StreamMode();
        return startUDPStreamMode();
     //  return  startBufferMode();
    } else {
    qDebug() << "=== Starting UDP BUFFER Mode ===";

        return
                startBufferMode();
        }
}
// *** 新增：UDP流模式启动函数 ***
bool MainWindow::startUDPStreamMode()
{
    qDebug() << "=== Starting UDP Stream Mode (Thread-based) ===";

    // 确保线程运行
   if (!streamThread || !streamThread->isThreadRunning()) {  // 使用新的访问方法
        if (streamThread) delete streamThread;

        streamThread = new StreamProcessThread(this);
        connect(streamThread, &StreamProcessThread::dataReady,
                this, &MainWindow::onStreamDataReady, Qt::QueuedConnection);
        connect(streamThread, &StreamProcessThread::bufferStatus,
                this, &MainWindow::onStreamBufferStatus, Qt::QueuedConnection);
        streamThread->start();
    }

    // 重置统计信息
    streamStats = StreamStats();
    streamStats.lastUpdateTime = QTime::currentTime();

    // 配置参数
    QVariantMap config;
    config["mode"] = "stream";
    config["sampleRate"] = 1000000; // 固定1MHz
    config["triggerMode"] = currentTriggerConfig.mode == "Free Run" ? 0 : 1;
    config["triggerLevel"] = (currentTriggerConfig.level + 2.3) * 65535 / 4.6;

    ethComm->mshujv.moshi = 0x03;

    if (ethComm->startAcquisition(config)) {
        isAcquiring = true;
        updateTriggerStatusUI("STREAMING");

        qDebug() << "UDP Stream Mode started (fixed buffer: 512K samples)";
        return true;
    }

    QMessageBox::warning(this, "Error", "Failed to start UDP Stream Mode!");
    return false;
}// bool MainWindow::startAcquisition()
// {
//     if (!isConnected) {
//         QMessageBox::warning(this, "Error", "Not connected to FPGA!");
//         return false;
//     }
//     QString mode = acquisitionModeCombo->currentText();

//     if (mode.contains("STREAM")) {
//         // USB3.0流模式
//         return startUSB3StreamMode();
//     } else {
//         // 传统Buffer模式(以太网)
//         return startBufferMode();
//     }
//     // 获取用户设置的所有参数
//     int userSampleRate = sampleRateSpinBox->value();
//     int bufferSize = bufferSizeSpinBox->value();
//     QString acquisitionMode = acquisitionModeCombo->currentText();

//     // *** 重要：获取触发设置 ***
//     QString triggerMode = triggerModeCombo->currentText();
//     double triggerLevel = triggerLevelSpinBox->value();

//     qDebug() << "=== Starting Acquisition with Trigger Settings ===";
//     qDebug() << "User settings:";
//     qDebug() << "  Sample Rate:" << userSampleRate << "Hz";
//     qDebug() << "  Buffer Size:" << bufferSize << "samples";
//     qDebug() << "  Acquisition Mode:" << acquisitionMode;
//     qDebug() << "*** TRIGGER SETTINGS ***";
//     qDebug() << "  Trigger Mode:" << triggerMode;
//     qDebug() << "  Trigger Level:" << triggerLevel << "V";

//     // 将触发电平转换为ADC码值（FPGA内部使用）
//     // 触发电平：-10V到+10V 对应 ADC码值：0到65535
//     quint16 triggerLevelADC = static_cast<quint16>((triggerLevel + 10.0) * 65535.0 / 20.0);

//     // 触发模式编码
//     quint8 triggerModeCode = 0;
//     if (triggerMode == "Free Run") {
//         triggerModeCode = 0;
//     } else if (triggerMode == "Rising Edge") {
//         triggerModeCode = 1;
//     } else if (triggerMode == "Falling Edge") {
//         triggerModeCode = 2;
//     } else if (triggerMode == "Level") {
//         triggerModeCode = 3;
//     }

//     qDebug() << "Converted trigger parameters:";
//     qDebug() << "  Trigger Level ADC:" << triggerLevelADC << "(for" << triggerLevel << "V)";
//     qDebug() << "  Trigger Mode Code:" << triggerModeCode;

//     // 计算预期的采集时间
//     double expectedTime = (double)bufferSize / userSampleRate;
//     qDebug() << "  Expected acquisition time:" << expectedTime << "seconds";

//     // *** 关键：包含完整的触发配置 ***
//     QVariantMap config;
//     config["mode"] = acquisitionMode;
//     config["sampleRate"] = userSampleRate;
//     config["bufferSize"] = bufferSize;

//     // 触发配置 - 这些参数必须发送给FPGA
//     config["triggerMode"] = triggerModeCode;                    // 触发模式代码
//     config["triggerLevel"] = triggerLevelADC;                   // 触发电平ADC码值
//     config["triggerChannel"] = 0;                               // 触发通道（通道1）
//     config["preTriggerSamples"] = bufferSize / 10;              // 触发前10%的样本
//     config["postTriggerSamples"] = bufferSize * 9 / 10;         // 触发后90%的样本
//     config["triggerTimeout"] = 5000;                            // 触发超时5秒（ms）

//     // 添加触发状态显示
//     updateTriggerStatusUI("CONFIGURING");

//     // 计算采集时间范围（用于界面预设）
//     double timeRange = (double)bufferSize / userSampleRate;
//     if (timeRange < 1e-3) {
//         analogPlot->xAxis->setLabel("Time (μs)");
//     } else if (timeRange < 1.0) {
//         analogPlot->xAxis->setLabel("Time (ms)");
//     } else {
//         analogPlot->xAxis->setLabel("Time (s)");
//     }

//     if (ethComm->startAcquisition(config)) {
//         isAcquiring = true;
//         startAnalogButton->setEnabled(false);
//         stopAnalogButton->setEnabled(true);

//         // 更新触发状态为等待
//         updateTriggerStatusUI("WAITING");

//         qDebug() << "Acquisition with trigger started successfully";
//         return true;
//     } else {
//         updateTriggerStatusUI("ERROR");
//         QMessageBox::warning(this, "Error", "Failed to start acquisition!");
//         qDebug() << "Failed to start acquisition";
//         return false;
//     }
// }

// void MainWindow::stopAcquisition()
// {
//     ethComm->stopAcquisition();
//     isAcquiring = false;
//     startAnalogButton->setEnabled(true);
//     stopAnalogButton->setEnabled(false);

// }

void MainWindow::yasuo()
{
    stretchCount++;
    flag = 1;
    if (stretchCount >= 20) {
        stretchCount = 10;
        flag = 0;
    }
 updateDualChannelPlot();
    // 1. 更新Y轴范围（原有逻辑）
    // if (dualChannelPlot) {
    //     double minVolt = -3.3 - stretchCount;
    //     double maxVolt = 3.3 + stretchCount;
    //     double yMargin = (maxVolt - minVolt) * 0.01;
    //     dualChannelPlot->yAxis->setRange(minVolt - yMargin, maxVolt + yMargin);
    // }

    // 2. 关键：同步重绘预触发线（基于新Y轴范围）
    displayPreTriggerWaveform();

    // 3. 重绘生效
    // if (dualChannelPlot) {
    //     dualChannelPlot->replot();
    // }
}
void MainWindow::lashen()
{
    stretchCount--;
      if (stretchCount <= 0) {
          stretchCount = 10;
      }
    // 立即重绘波形
      updateDualChannelPlot();
    // 1. 更新Y轴范围（原有逻辑）
    // if (dualChannelPlot) {
    //     double minVolt = -3.3 - sCount;
    //     double maxVolt = 3.3 + sCount;
    //     double yMargin = (maxVolt - minVolt) * 0.1;
    //     dualChannelPlot->yAxis->setRange(minVolt - yMargin, maxVolt + yMargin);
    // }

    // 2. 关键：同步重绘预触发线（基于新Y轴范围）
    displayPreTriggerWaveform();

    // 3. 重绘生效
    // if (dualChannelPlot) {
    //     dualChannelPlot->replot();
    // }
}
void MainWindow::XStretch()
{
    // 1. 计数更新：保留原循环逻辑（0-9）
    XStretchCount++;
    if (XStretchCount >= 10) {
        XStretchCount = 1;
    }

    // 2. 关键：将 XStretchCount 赋值给 shuJV.xshensuo（分频参数）
    if (ethComm) {
        // 确保 ethComm 已初始化，避免空指针
        EthernetCommunication::SHUJV& data = ethComm->mshujv;
        data.xshensuo = static_cast<quint8>(XStretchCount); // 类型适配：假设 xshensuo 是 quint8
        qDebug() << "XStretch: xshensuo assigned - XStretchCount=" << XStretchCount
                 << "| shuJV.xshensuo=" << static_cast<int>(data.xshensuo);

        // 3. 复用“结构体转数据包+发送”逻辑（与 uploadWaveformButton 一致）
        QByteArray packet = ethComm->shuJVToByteArray(data);
        // 3.1 多次发送确保FPGA接收（与波形上传逻辑一致，避免丢包）
        for (int i = 0; i < 20; ++i) {
            QThread::msleep(10); // 20ms间隔，降低FPGA接收压力
            ethComm->sendCommand(packet);
        }

        // // 3.2 发送成功反馈（可选，提升用户体验）
        // QMessageBox::information(this, "X Stretch Success",
        //                          QString("X Stretch parameter sent!\n"
        //                                  "Current xshensuo (Divider): %1\n"
        //                                  "XStretchCount: %2")
        //                              .arg(static_cast<int>(data.xshensuo))
        //                              .arg(XStretchCount));
    } else {
        // 异常处理：ethComm 未初始化时提示
        QMessageBox::warning(this, "Error", "EthernetCommunication not initialized!");
    }
}
void MainWindow::onDataReceived(const QByteArray& data)
{
    qDebug() << "MainWindow::onDataReceived() - Size:" << data.size() << "bytes";

    QMutexLocker locker(&dataMutex);

    // Parse received data based on packet type
    if (data.size() < 4) {
        qDebug() << "Packet too small, ignoring";
        return;
    }
    quint16 packetType = *reinterpret_cast<const quint32*>(data.constData() + 4);
   // quint32 packetType = *reinterpret_cast<const quint32*>(data.constData());
    qDebug() << "Packet type:" << Qt::hex << packetType;

    switch (packetType) {
    case 0x0001: // Analog time domain data packet
        qDebug() << "Processing analog data packet";
        if (signalAnalyzer) {
              qDebug() << "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF";
            signalAnalyzer->processAnalogData(data.mid(8));
            ch1HasData = true;
          //  ch2HasData = false;
            //ch2VoltageData.clear();
        }

     //   qDebug() << "Processing digital measurement packet";
      //  if (isMeasuring) {

        updateDigitalMeasurement(data.mid(16));
     //   }



        break;
    case 0x0002: // *** 修改：通道二模拟信号数据包 ***
        qDebug() << "Processing CH2 analog data packet";
        if (signalAnalyzer) {
            signalAnalyzer->processCh2AnalogData(data.mid(37));
            ch2HasData = true;
        }

        qDebug() << "Processing digital measurement packet";
      //  if (isMeasuring) {
            updateDigitalMeasurement(data.mid(16));
      //  }


        break;
    case 0x0003: // Digital data packet
        qDebug() << "Processing digital data packet";
        if (protocolAnalyzer) {
            protocolAnalyzer->processDigitalData(data.mid(37));
        }


        qDebug() << "Processing digital measurement packet";
     //   if (isMeasuring) {
            updateDigitalMeasurement(data.mid(16));
      //  }




        break;
    case 0x0004: // 流模式
        qDebug() << "Processing CAN message packet";
        //quint16 0003表示流模式 再一个quint16表示序列，从0000到FFFF用来拼包
        handleStreamPacket(data.mid(6));

        break;
    case 0x05: // 数字信号测量结果包
        // qDebug() << "Processing digital measurement packet";
        // if (isMeasuring) {
        //     updateDigitalMeasurement(data.mid(8));
        // }
        break;

    case 0x06: // 序列输出确认包
        qDebug() << "Sequence output confirmation received";
        handleSequenceConfirmation(data.mid(8));
        break;





    case 0x07: // *** 新增：Stream模式 - 分片数据包 ***
          qDebug() << "Processing Stream mode packet";
          handleStreamPacket(data.mid(8));
          break;








    case 0x80: // Status response packet
        qDebug() << "Processing status response packet";
        handleStatusResponse(data.mid(8));
        break;
    case 0x81: // Upload confirmation packet
        qDebug() << "Processing upload confirmation packet";
        handleUploadConfirmation(data.mid(8));
        break;
    default:
        qDebug() << "Unknown packet type:" << Qt::hex << packetType;
        qDebug() << "Raw data:" << data.toHex(' ');
        break;
    }
}

void MainWindow::handleStatusResponse(const QByteArray& data)
{
    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

    quint32 channel;
    quint32 status; // 0:停止, 1:运行, 2:错误
    quint32 sampleCount;
    float frequency;

    stream >> channel >> status >> sampleCount >> frequency;

    QString statusText;
    switch (status) {
    case 0: statusText = "Stopped"; break;
    case 1: statusText = "Running"; break;
    case 2: statusText = "Error"; break;
    default: statusText = "Unknown"; break;
    }

    qDebug() << QString("Channel %1 Status: %2, Samples: %3, Freq: %4 Hz")
                .arg(channel).arg(statusText).arg(sampleCount).arg(frequency);
}

void MainWindow::handleUploadConfirmation(const QByteArray& data)
{
    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

    quint32 channel;
    quint32 result; // 0:成功, 1:失败
    quint32 receivedSamples;

    stream >> channel >> result >> receivedSamples;

    if (result == 0) {
        QMessageBox::information(this, "Upload Confirmed",
            QString("FPGA confirmed waveform upload for Channel %1\n"
                   "Received %2 samples successfully")
            .arg(channel + 1).arg(receivedSamples));
    } else {
        QMessageBox::warning(this, "Upload Failed",
            QString("FPGA failed to receive waveform for Channel %1\n"
                   "Only %2 samples received")
            .arg(channel + 1).arg(receivedSamples));
    }
}

// void MainWindow::updateDisplay()
// {
//     if (!isConnected) return;

//     // 不需要加锁，因为get方法内部已经有锁了

//     // Update analog plots
//     if (signalAnalyzer && signalAnalyzer->hasNewData()) {
//         auto timeData = signalAnalyzer->getTimeData();
//         auto analogData = signalAnalyzer->getAnalogData();
//         auto spectrumData = signalAnalyzer->getSpectrumData();
//         auto freqData = signalAnalyzer->getFrequencyData();

//         qDebug() << "Updating display - Time points:" << timeData.size()
//                  << ", Analog points:" << analogData.size();

//         // Update time domain plot
//         if (!timeData.isEmpty() && !analogData.isEmpty() && timeData.size() == analogData.size()) {
//             analogPlot->graph(0)->setData(timeData, analogData);

//             // 设置合适的显示范围
//            // double minTime = *std::min_element(timeData.begin(), timeData.end());
//           //  double maxTime = *std::max_element(timeData.begin(), timeData.end());
//             // double minVolt = *std::min_element(analogData.begin(), analogData.end());
//             // double maxVolt = *std::max_element(analogData.begin(), analogData.end());
//             double minVolt =  -3.3-stretchCount;
//             double maxVolt =3.3+stretchCount;
//             double minTime = *std::min_element(timeData.begin(), timeData.end());
//             double time= *std::max_element(timeData.begin(), timeData.end());
//             double maxTime = time;
//             double minTimeSec = minTime;
//             double maxTimeSec = maxTime;

//             // 计算边距（基于秒单位的差值）
//             double timeMargin = (maxTimeSec - minTimeSec) * 0.00;

//             // 添加一些边距

//             double voltMargin = (maxVolt - minVolt) * 0.01;

//             analogPlot->xAxis->setRange(minTime - timeMargin, maxTime + timeMargin);
//             analogPlot->yAxis->setRange(minVolt - voltMargin, maxVolt + voltMargin);
//             analogPlot->replot();

//            // qDebug() << "Time range:" << minTime << "to" << maxTime  << "s";
//            // qDebug() << "Voltage range:" << minVolt << "to" << maxVolt << "V";
//         } else {
//             qDebug() << "Skipping analog plot update - data size mismatch";
//         }

//         // Update frequency domain plot
//         // Update frequency domain plot
//         if (!freqData.isEmpty() && !spectrumData.isEmpty() && freqData.size() == spectrumData.size()) {
//             // 清除之前的柱状图
//             // QList<QCPAbstractPlottable*> plottables = spectrumPlot->plottableList();
//             // for (QCPAbstractPlottable* plottable : plottables) {
//             //     if (qobject_cast<QCPBars*>(plottable)) {
//             //         spectrumPlot->removePlottable(plottable);
//             //         delete plottable;
//             //     }
//             // }

//             // 创建新的柱状图
//             QCPBars *spectrumBars = new QCPBars(spectrumPlot->xAxis, spectrumPlot->yAxis);

//             // 设置柱状图数据
//             spectrumBars->setData(freqData, spectrumData);

//             // 根据频率间隔设置柱子宽度（可根据实际数据调整）
//            // double freqInterval = (freqData.size() > 1) ? (freqData[1] - freqData[0]) * 0.8 : 1.0;
//             spectrumBars->setWidth(0.1);

//             // 设置柱子样式
//             spectrumBars->setPen(QPen(Qt::darkRed, 1));        // 边框
//             spectrumBars->setBrush(QBrush(Qt::red, Qt::SolidPattern)); // 填充

//             // 添加到图表
//            // spectrumPlot->addPlottable(spectrumBars);

//             // 调整坐标轴范围并重新绘制
//             spectrumPlot->rescaleAxes();
//             spectrumPlot->replot();
//             qDebug() << "Updated spectrum bar chart with" << freqData.size() << "bars";
//         }
//     }

//     // Update digital plots
//     if (protocolAnalyzer && protocolAnalyzer->hasNewData()) {
//         auto digitalTimeData = protocolAnalyzer->getTimeData();
//         auto multiChannelData = protocolAnalyzer->getMultiChannelData();
//         auto channelConfigs = protocolAnalyzer->getChannelConfigs();
//         auto protocolInfo = protocolAnalyzer->getProtocolInfo();

//         qDebug() << "更新数字显示 - 时间点:" << digitalTimeData.size()
//                  << ", 通道数:" << multiChannelData.size();

//         // 更新每个通道的数据
//         for (int ch = 0; ch < multiChannelData.size() && ch < digitalGraphs.size(); ++ch) {
//             if (ch < channelConfigs.size() && channelConfigs[ch].enabled &&
//                 channelCheckBoxes[ch]->isChecked()) {

//                 const QVector<double>& channelData = multiChannelData[ch];

//                 if (!digitalTimeData.isEmpty() && !channelData.isEmpty() &&
//                     digitalTimeData.size() == channelData.size()) {

//                     digitalGraphs[ch]->setData(digitalTimeData, channelData);
//                     digitalGraphs[ch]->setVisible(true);

//                     qDebug() << "通道" << channelConfigs[ch].name << "数据已更新："
//                              << channelData.size() << "个点";
//                 } else {
//                     qDebug() << "通道" << ch << "数据大小不匹配";
//                 }
//             } else {
//                 digitalGraphs[ch]->setVisible(false);
//             }
//         }

//         // 自动调整显示范围
//         if (!digitalTimeData.isEmpty()) {
//             double minTime = *std::min_element(digitalTimeData.begin(), digitalTimeData.end());
//             double maxTime = *std::max_element(digitalTimeData.begin(), digitalTimeData.end());
//             double timeMargin = (maxTime - minTime) * 0.02;

//             digitalPlot->xAxis->setRange(minTime - timeMargin, maxTime + timeMargin);

//             // Y轴范围根据显示的通道数自动调整
//             int visibleChannels = 0;
//             double maxVoltage = 0;
//             for (int i = 0; i < channelConfigs.size(); ++i) {
//                 if (channelCheckBoxes[i]->isChecked()) {
//                     visibleChannels++;
//                     maxVoltage = qMax(maxVoltage, channelConfigs[i].highVoltage);
//                 }
//             }

//             if (visibleChannels > 0) {
//                 digitalPlot->yAxis->setRange(-1, maxVoltage + 1);
//             }

//             digitalPlot->replot();

//             qDebug() << "数字信号图表已更新 - 时间范围:" << minTime << "到" << maxTime
//                      << "s, 显示通道:" << visibleChannels;
//         }

//         // 更新协议分析结果
//         if (!protocolInfo.isEmpty()) {
//             protocolAnalysisText->append(protocolInfo);

//             // 限制文本长度，避免内存占用过大
//             if (protocolAnalysisText->toPlainText().length() > 10000) {
//                 QString currentText = protocolAnalysisText->toPlainText();
//                 protocolAnalysisText->setPlainText(currentText.right(5000));
//                 protocolAnalysisText->append("\n--- 历史记录已清理 ---\n");
//             }

//             // 自动滚动到底部
//             protocolAnalysisText->moveCursor(QTextCursor::End);
//         }

//         // 清除新数据标志
//         protocolAnalyzer->clearNewDataFlag();
//     }
// }

void MainWindow::updateStatusBar()
{
    if (!statusBar()) return;

    QString status;

    if (isAcquiring) {
       /* if (isUSB3Mode && usb3Interface) {
            auto data = usb3Interface->getLatestData();
            double rate = sampleRateSpinBox ? sampleRateSpinBox->value() / 1000.0 : 0;
            status = QString("🔴 USB3.0 Stream | %1 kHz | CH1: %2 pts | CH2: %3 pts")
                         .arg(rate, 0, 'f', 1)
                         .arg(data.ch1Data.size())
                         .arg(data.ch2Data.size());
        } else {*/
            QString triggerMode = triggerModeCombo ? triggerModeCombo->currentText() : "N/A";
            status = QString("🔴 Buffer Mode | Acquiring | Trigger: %1").arg(triggerMode);
      //  }
    } /*else {
        if (isConnected) {
            QString mode = isUSB3Mode ? "USB3.0 Stream" : "Buffer (Ethernet)";
            status = QString("⚫ Ready | Mode: %1").arg(mode);
        } else {
            status = "❌ Not Connected";
        }
    }*/

    statusBar()->showMessage(status);
}







// void MainWindow::updateDisplay()
// {
//     if (!isConnected) return;

//     if (isUSB3Mode && usb3Interface) {
//         // USB3.0流模式 - 从USB接口获取数据
//         auto usbData = usb3Interface->getLatestData();

//         if (!usbData.ch1Data.isEmpty()) {
//             ch1TimeData = usbData.ch1Time;
//             ch1VoltageData = usbData.ch1Data;
//             ch2TimeData = usbData.ch2Time;
//             ch2VoltageData = usbData.ch2Data;

//             updateDualChannelPlot();

//             // 更新频谱(仅CH1)
//             if (signalAnalyzer) {
//                 signalAnalyzer->computeSpectrum(ch1VoltageData, sampleRateSpinBox->value());
//                 auto spectrumData = signalAnalyzer->getSpectrumData();
//                 auto freqData = signalAnalyzer->getFrequencyData();

//                 if (!freqData.isEmpty() && !spectrumData.isEmpty()) {
//                     QCPBars *bars = new QCPBars(spectrumPlot->xAxis, spectrumPlot->yAxis);
//                     bars->setData(freqData, spectrumData);
//                     bars->setWidth(freqData[1] - freqData[0]);
//                     bars->setPen(QPen(Qt::darkBlue));
//                     bars->setBrush(QColor(0, 0, 255, 100));
//                     spectrumPlot->rescaleAxes();
//                     spectrumPlot->replot();
//                 }
//             }
//         }
//     } else {
//         // 原有的以太网模式逻辑
//         if (signalAnalyzer && signalAnalyzer->hasNewData()) {
//             ch1TimeData = signalAnalyzer->getTimeData();
//             ch1VoltageData = signalAnalyzer->getAnalogData();

//             // 模拟第二通道(实际应从FPGA接收)
//             ch2TimeData = ch1TimeData;
//             ch2VoltageData.clear();
//             for (double val : ch1VoltageData) {
//                 ch2VoltageData.append(val * 0.8 + 0.5); // 示例变换
//             }

//             updateDualChannelPlot();

//             // 更新频谱
//             auto spectrumData = signalAnalyzer->getSpectrumData();
//             auto freqData = signalAnalyzer->getFrequencyData();
//             if (!freqData.isEmpty() && !spectrumData.isEmpty()) {
//                 QCPBars *bars = new QCPBars(spectrumPlot->xAxis, spectrumPlot->yAxis);
//                 bars->setData(freqData, spectrumData);
//                 bars->setPen(QPen(Qt::darkRed));
//                 bars->setBrush(QBrush(Qt::red, Qt::SolidPattern));
//                 spectrumPlot->rescaleAxes();
//                 spectrumPlot->replot();
//             }
//         }
//     }
// }

void MainWindow::updateDisplay()
{
    if (!isConnected) return;
    updateStatusBar();

    // ========== USB3.0 Stream模式 ==========
   /* if (isUSB3Mode && usb3Interface) {
        auto usbData = usb3Interface->getLatestData();

        if (!usbData.ch1Data.isEmpty()) {
            // 更新双通道波形
            ch1TimeData = usbData.ch1Time;
            ch1VoltageData = usbData.ch1Data;
            ch2TimeData = usbData.ch2Time;
            ch2VoltageData = usbData.ch2Data;
            updateDualChannelPlot();

            // 显示预触发
            if (usbData.triggerPosition >= 0) {
                displayPreTriggerWaveform();
                updateTriggerStatusUI("TRIGGERED");
            }
        }

        // *** 修改:直接从USB接口获取FPGA频谱(不再计算) ***
        // auto spectrumData = usb3Interface->getSpectrumData();
        // auto freqData = usb3Interface->getFrequencyData();

        // if (!freqData.isEmpty() && !spectrumData.isEmpty()) {
        //     int spectrumChannel = usb3Interface->getSpectrumChannel();
        //     QColor barColor = (spectrumChannel == 0) ? Qt::darkBlue : Qt::darkRed;

        //     updateSpectrumPlot(freqData, spectrumData, barColor);

        //     // 更新频谱标题显示通道信息
        //     QCPTextElement* title = qobject_cast<QCPTextElement*>(
        //         spectrumPlot->plotLayout()->element(0, 0));
        //     if (title) {
        //         title->setText(QString("Channel %1 Frequency Spectrum (FPGA Computed)")
        //                            .arg(spectrumChannel + 1));
        //     }
        // }
    }*/
    // ========== Buffer模式(UDP) ==========
   // else {
        // if (signalAnalyzer && signalAnalyzer->hasNewData()) {
        //     auto timeData = signalAnalyzer->getTimeData();
        //     auto analogData = signalAnalyzer->getAnalogData();

        //     // 更新时间域波形
        //     if (!timeData.isEmpty() && !analogData.isEmpty()) {
        //         analogPlot->graph(0)->setData(timeData, analogData);

        //         double minVolt = -3.3 - stretchCount;
        //         double maxVolt = 3.3 + stretchCount;
        //         double minTime = *std::min_element(timeData.begin(), timeData.end());
        //         double maxTime = *std::max_element(timeData.begin(), timeData.end());

        //         analogPlot->xAxis->setRange(minTime, maxTime);
        //         analogPlot->yAxis->setRange(minVolt, maxVolt);
        //         analogPlot->replot();

        //         updateTriggerLevelIndicator();
        //     }

        //     // 显示预触发
        //     if (signalAnalyzer->hasTrigger()) {
        //         displayBufferPreTriggerWaveform();
        //         updateTriggerStatusUI("TRIGGERED");
        //     }
        // }
        if (signalAnalyzer && signalAnalyzer->hasNewData()) {
            // *** 关键修改：批量获取数据，避免多次锁定 ***
            QMutexLocker locker(&dataMutex);

            // 获取CH1数据
            QVector<double> newCh1Time = signalAnalyzer->getCh1TimeData();
            QVector<double> newCh1Voltage = signalAnalyzer->getCh1VoltageData();

            // 获取CH2数据
            QVector<double> newCh2Time = signalAnalyzer->getCh2TimeData();
            QVector<double> newCh2Voltage = signalAnalyzer->getCh2VoltageData();

            locker.unlock();

            // *** 防闪烁逻辑：仅当数据确实变化时才更新 ***
            bool ch1Changed = (newCh1Voltage.size() != ch1VoltageData.size()) ||
                              (newCh1Voltage != ch1VoltageData);
            bool ch2Changed = (newCh2Voltage.size() != ch2VoltageData.size()) ||
                              (newCh2Voltage != ch2VoltageData);

            if (ch1Changed) {
                ch1TimeData = newCh1Time;
                ch1VoltageData = newCh1Voltage;
                ch1HasData = !ch1VoltageData.isEmpty();
            }

            if (ch2Changed || ch1Changed) {
                ch2TimeData = newCh2Time;
                ch2VoltageData = newCh2Voltage;
                ch2HasData = !ch2VoltageData.isEmpty();
            }
            if (!ch1VoltageData.isEmpty() && exportCSVButton) {
                exportCSVButton->setEnabled(true);
            }

            // 仅在数据变化时更新绘图
            if (ch1Changed || ch2Changed) {
                updateDualChannelPlot();

                // 预触发显示（固定中间，不闪烁）
                if (signalAnalyzer->hasTrigger()) {
                    displayPreTriggerWaveform();
                    updateTriggerStatusUI("TRIGGERED");
                }
            }}
        // *** 修改:直接显示FPGA发送的频谱(不计算) ***
        // 先判断signalAnalyzer是否有效，再获取频谱数据
        // if (signalAnalyzer) {
        //     auto spectrumData = signalAnalyzer->getSpectrumData();
        //     auto freqData = signalAnalyzer->getFrequencyData();

        //     if (!freqData.isEmpty() && !spectrumData.isEmpty()) {
        //         updateSpectrumPlot(freqData, spectrumData, Qt::darkRed);

        //         // 更新标题
        //         QCPTextElement* title = qobject_cast<QCPTextElement*>(
        //             spectrumPlot->plotLayout()->element(0, 0));
        //         if (title) {
        //             title->setText("Channel 1 Frequency Spectrum (FPGA Computed)");
        //         }
        //     }
        // }

        // 数字信号更新
        if (protocolAnalyzer && protocolAnalyzer->hasNewData()) {
            auto digitalTimeData = protocolAnalyzer->getTimeData();
            auto multiChannelData = protocolAnalyzer->getMultiChannelData();
            auto channelConfigs = protocolAnalyzer->getChannelConfigs();
            auto protocolInfo = protocolAnalyzer->getProtocolInfo();

            qDebug() << "更新数字显示 - 时间点:" << digitalTimeData.size()
                     << ", 通道数:" << multiChannelData.size();

            // 更新每个通道的数据
            for (int ch = 0; ch < multiChannelData.size() && ch < digitalGraphs.size(); ++ch) {
                if (ch < channelConfigs.size() && channelConfigs[ch].enabled &&
                    channelCheckBoxes[ch]->isChecked()) {

                    const QVector<double>& channelData = multiChannelData[ch];

                    if (!digitalTimeData.isEmpty() && !channelData.isEmpty() &&
                        digitalTimeData.size() == channelData.size()) {

                        digitalGraphs[ch]->setData(digitalTimeData, channelData);
                        digitalGraphs[ch]->setVisible(true);

                        qDebug() << "通道" << channelConfigs[ch].name << "数据已更新："
                                 << channelData.size() << "个点";
                    } else {
                        qDebug() << "通道" << ch << "数据大小不匹配";
                    }
                } else {
                    digitalGraphs[ch]->setVisible(false);
                }
            }

            // 自动调整显示范围
            if (!digitalTimeData.isEmpty()) {
                double minTime = *std::min_element(digitalTimeData.begin(), digitalTimeData.end());
                double maxTime = *std::max_element(digitalTimeData.begin(), digitalTimeData.end());
                double timeMargin = (maxTime - minTime) * 0.02;

                digitalPlot->xAxis->setRange(minTime - timeMargin, maxTime + timeMargin);

                // Y轴范围根据显示的通道数自动调整
                int visibleChannels = 0;
                double maxVoltage = 0;
                for (int i = 0; i < channelConfigs.size(); ++i) {
                    if (channelCheckBoxes[i]->isChecked()) {
                        visibleChannels++;
                        maxVoltage = qMax(maxVoltage, channelConfigs[i].highVoltage);
                    }
                }

                if (visibleChannels > 0) {
                    digitalPlot->yAxis->setRange(-1, maxVoltage + 1);
                }

                digitalPlot->replot();

                qDebug() << "数字信号图表已更新 - 时间范围:" << minTime << "到" << maxTime
                         << "s, 显示通道:" << visibleChannels;
            }

            // 更新协议分析结果
            if (!protocolInfo.isEmpty()) {
                protocolAnalysisText->append(protocolInfo);

                // 限制文本长度，避免内存占用过大
                if (protocolAnalysisText->toPlainText().length() > 10000) {
                    QString currentText = protocolAnalysisText->toPlainText();
                    protocolAnalysisText->setPlainText(currentText.right(5000));
                    protocolAnalysisText->append("\n--- 历史记录已清理 ---\n");
                }

                // 自动滚动到底部
                protocolAnalysisText->moveCursor(QTextCursor::End);
            }

            // 清除新数据标志
            protocolAnalyzer->clearNewDataFlag();
        }

    }






void MainWindow::updateSpectrum()
{
    // qDebug() << "=== updateSpectrum() 调试信息 ===";
    // qDebug() << "enableSpectrumCalc:" << enableSpectrumCalc;       // 检查频谱计算是否启用
    // qDebug() << "ch1VoltageData size:" << ch1VoltageData.size(); // 检查输入数据是否有效
    // qDebug() << "fftWorker指针:" << (fftWorker ? "有效" : "空指针"); // 检查工作对象是否初始化




    if (!enableSpectrumCalc || !isConnected || !fftWorker) {
        //  qDebug() << "FFT 任务跳过：功能未启用/未连接/工作对象空";
        return;
    }

    QVector<double> fftInput;
    //int currentSampleRate = sampleRateSpinBox->value();
//auto timeData = signalAnalyzer->getTimeData();
    // ========== USB3.0模式 - 使用CH1数据 ==========
  /*  if (isUSB3Mode && usb3Interface) {
        if (ch1VoltageData.isEmpty()) return;

        fftInput = ch1VoltageData;
        if (fftInput.size() > 2048) {
            fftInput = fftInput.mid(0, 2048);
        }
    }*/
    // ========== Buffer模式 - 使用单通道数据 ==========
  //  else if (signalAnalyzer) {
         QVector<double> analogData = signalAnalyzer->getAnalogData();
    if (analogData.isEmpty())  {qDebug() << "Buffer模式：ch1VoltageData 为空，跳过任务";return;}

        fftInput = analogData;


        if (fftInput.size() > 2048) {
            fftInput = fftInput.mid(0, 2048);
      //  }
            qDebug() << "llllll";
    }
 qDebug() << "空不空"<<!fftInput.isEmpty();
    if (!fftInput.isEmpty()) {
        int samplerateFromSignalAnalyzer = signalAnalyzer->sampleRate;
        // *** 关键:提交任务到子线程,不阻塞主线程 ***
        fftWorker->submitFFTTask(fftInput, samplerateFromSignalAnalyzer);
         qDebug() << "[MainWindow] FFT 任务已提交，数据量：" << fftInput.size() << "点，采样率：" <<samplerateFromSignalAnalyzer << "Hz";
    }
}



void MainWindow::onFFTCompleted(QVector<double> freqData, QVector<double> magnitudeDB)
{
    if (!enableSpectrumCalc) return;

    qDebug() << "[MainWindow] FFT result received in main thread";

    // 确定颜色和通道名
   // QColor barColor = isUSB3Mode ? Qt::darkBlue : Qt::darkRed;
    QColor barColor = Qt::darkRed;
    QString channelName = "Channel 1";

    // 更新频谱显示
    if (!freqData.isEmpty() && !magnitudeDB.isEmpty()) {
        updateSpectrumPlot(freqData, magnitudeDB, barColor);

        QCPTextElement* title = qobject_cast<QCPTextElement*>(
            spectrumPlot->plotLayout()->element(0, 0));
        if (title) {
            title->setText(QString("%1 Frequency Spectrum (FFT)").arg(channelName));
        }

        qDebug() << "[MainWindow] Spectrum updated:" << freqData.size() << "points";
    }
}








void MainWindow::displayBufferPreTriggerWaveform()
{
    if (!analogPlot || !signalAnalyzer) {
        qDebug() << "displayBufferPreTriggerWaveform: Missing analogPlot or signalAnalyzer";
        return;
    }

    // 1. 获取 Buffer 模式的波形与触发数据
    auto timeData = signalAnalyzer->getTimeData();
    auto analogData = signalAnalyzer->getAnalogData();

   // int triggerPos = signalAnalyzer->getTriggerPosition();
  // int preTriggerSamples = signalAnalyzer->getPreTriggerSamples();
  // int postTriggerSamples = signalAnalyzer->getPostTriggerSamples();
    int triggerPos = timeData.size()/2;

    // 2. 校验数据有效性
    // if (timeData.isEmpty() || analogData.isEmpty() || triggerPos < 0 || triggerPos >= timeData.size()) {
    //     qDebug() << "Invalid buffer pre-trigger data: timeSize=" << timeData.size()
    //     << ", analogSize=" << analogData.size() << ", triggerPos=" << triggerPos;
    //     return;
    // }

    // 3. 绘制单通道波形
    analogPlot->graph(0)->setData(timeData, analogData);

    // 4. 清除旧的触发标记
    for (int i = analogPlot->itemCount() - 1; i >= 0; --i) {
        QCPAbstractItem* item = analogPlot->item(i);
        if (item->objectName().startsWith("buffer_trigger_")) {
            analogPlot->removeItem(i);
        }
    }

    // 5. 绘制触发点垂直线
    QCPItemLine* triggerLine = new QCPItemLine(analogPlot);
    triggerLine->setObjectName("buffer_trigger_line");
    triggerLine->start->setCoords(timeData[triggerPos], analogPlot->yAxis->range().lower);
    triggerLine->end->setCoords(timeData[triggerPos], analogPlot->yAxis->range().upper);
    triggerLine->setPen(QPen(Qt::red, 2, Qt::DashLine));

    // 6. 绘制触发标签
    QCPItemText* triggerLabel = new QCPItemText(analogPlot);
    triggerLabel->setObjectName("buffer_trigger_label");
    triggerLabel->position->setCoords(timeData[triggerPos], analogPlot->yAxis->range().upper * 0.9);
    triggerLabel->setText("▼ Trigger");
    triggerLabel->setFont(QFont("Arial", 10, QFont::Bold));
    triggerLabel->setColor(Qt::red);

    // 7. 高亮预触发区域（触发前的样本）
    if (triggerPos > 0) {
        QCPItemRect* preTriggerArea = new QCPItemRect(analogPlot);
        preTriggerArea->setObjectName("buffer_trigger_area");
        preTriggerArea->topLeft->setCoords(timeData[0], analogPlot->yAxis->range().upper);
       //  preTriggerArea->bottomRight->setCoords(timeData[triggerPos], analogPlot->yAxis->range().lower);
       // preTriggerArea->setBrush(QBrush(QColor(255, 200, 200, 50))); // 淡红色半透明
        preTriggerArea->setPen(Qt::NoPen);
    }

    // 8. 刷新图表与状态栏信息
    analogPlot->replot();
    // QString status = QString("Buffer Pre-trigger: %1 samples (%2%) | Trigger at: %3 ms")
    //                      .arg(preTriggerSamples)
    //                      .arg(preTriggerSamples * 100 / (preTriggerSamples + postTriggerSamples))
    //                      .arg(timeData[triggerPos] * 1000, 0, 'f', 3);
    // statusBar()->showMessage(status);
    QString status = QString("Buffer Pre-trigger: %1 samples (%2%) | Trigger at: %3 ms")
                         .arg(256)
                         .arg(256* 100 / 512)
                         .arg(timeData[triggerPos] * 1000, 0, 'f', 3);
    statusBar()->showMessage(status);




}
























void MainWindow::updateSpectrumPlot(const QVector<double>& freqData,
                                    const QVector<double>& spectrumData,
                                    const QColor& lineColor)
{
    if (!spectrumPlot || freqData.isEmpty() || spectrumData.isEmpty() || freqData.size() != spectrumData.size()) {
        qDebug() << "updateSpectrumPlot: Invalid data/plot";
        return;
    }

    // ===================== 关键修改：清理冗余组件，保留当前显示组件 =====================
    QCPGraph* currentCurve = nullptr; // 用于存储“当前正在显示的频谱曲线”

    // 遍历所有组件，区分“当前显示的曲线”和“冗余组件”
    for (int i = spectrumPlot->plottableCount() - 1; i >= 0; --i) {
        QCPAbstractPlottable* plottable = spectrumPlot->plottable(i);
        QCPGraph* curve = qobject_cast<QCPGraph*>(plottable);

        if (curve) {
            // 若还没有“当前显示的曲线”，则标记为当前曲线（保留显示）
            if (!currentCurve) {
                currentCurve = curve;
            }
            // 若已有当前曲线，说明这个是“冗余的旧曲线”，删除并释放内存
            else {
                spectrumPlot->removePlottable(curve);
                delete curve; // 释放冗余组件的内存
                qDebug() << "Released redundant spectrum curve memory";
            }
        }
        // 若存在非曲线组件（如旧柱状图），直接删除（避免混合显示）
        else if (qobject_cast<QCPBars*>(plottable)) {
            spectrumPlot->removePlottable(plottable);
            delete plottable;
            qDebug() << "Removed old bar chart and released memory";
        }
    }

    // ===================== 复用或创建新曲线，保持显示 =====================
    // 若已有“当前显示的曲线”，直接复用（更新数据和样式，不删除）
    if (currentCurve) {
        currentCurve->setData(freqData, spectrumData); // 更新数据，显示不变
        currentCurve->setPen(QPen(lineColor, 2, Qt::SolidLine)); // 保持样式
       // currentCurve->setBrush(QBrush(lineColor.lighter(180), Qt::SolidPattern));
    }
    // 若没有当前曲线（首次绘制），创建新曲线并显示
    else {
        currentCurve = new QCPGraph(spectrumPlot->xAxis, spectrumPlot->yAxis);
        currentCurve->setData(freqData, spectrumData);
        currentCurve->setPen(QPen(lineColor, 2, Qt::SolidLine));
        currentCurve->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 3));
      //  currentCurve->setBrush(QBrush(lineColor.lighter(180), Qt::SolidPattern));
      //  currentCurve->setFillBelowGraph(true);
    }

    // ===================== 保持显示：仅更新数据，不清空界面 =====================
    spectrumPlot->rescaleAxes(); // 适配新数据范围，不影响显示状态
    spectrumPlot->replot(); // 刷新数据，但界面显示的曲线组件不消失

    qDebug() << "Spectrum updated (display retained), points:" << freqData.size() << ", memory released for redundant components";
}












// void MainWindow::updateSpectrumPlot(const QVector<double>& freqData,
//                                     const QVector<double>& spectrumData,
//                                     const QColor& lineColor)
// {
//     // 有效性检查：确保绘图对象和数据非空
//     if (!spectrumPlot || freqData.isEmpty() || spectrumData.isEmpty() || freqData.size() != spectrumData.size()) {
//         qDebug() << "updateSpectrumPlot: Invalid data/plot (size mismatch or empty)";
//         return;
//     }

//     // 1. 清除旧的频谱图（避免曲线重叠）
//     // 遍历所有绘图组件，只删除QCPGraph类型的曲线（保留坐标轴、标题等其他元素）
//     for (int i = spectrumPlot->plottableCount() - 1; i >= 0; --i) {
//         QCPAbstractPlottable* plottable = spectrumPlot->plottable(i);
//         if (qobject_cast<QCPGraph*>(plottable)) { // 只清除曲线图，不影响其他组件
//             spectrumPlot->removePlottable(plottable);
//             delete plottable; // 释放内存，避免泄漏
//         }
//     }

//     // 2. 创建新的曲线图（QCPGraph）
//     // 参数：x轴（频率轴）、y轴（幅度轴）
//     QCPGraph* spectrumCurve = new QCPGraph(spectrumPlot->xAxis, spectrumPlot->yAxis);
//     // 设置曲线数据：x=freqData（频率），y=spectrumData（dB幅度）
//     spectrumCurve->setData(freqData, spectrumData);

//     // 3. 配置曲线样式（关键：让曲线清晰、美观）
//     // 3.1 线条样式：宽度2px，实线（可改为虚线/点线）
//     spectrumCurve->setPen(QPen(lineColor, 2, Qt::SolidLine));
//     // 3.2 可选：添加数据点标记（适合观察离散频率点，如不需要可删除）
//     spectrumCurve->setScatterStyle(QCPScatterStyle(
//         QCPScatterStyle::ssCircle,  // 标记形状：圆形
//         3                          // 标记大小：3px
//         ));


//     // 4. 调整坐标轴范围（让曲线完整显示）
//     // rescaleAxes()：自动适配数据范围，避免曲线超出视图
//     spectrumPlot->rescaleAxes();
//     // 可选：添加少量边距，避免曲线贴紧坐标轴（更美观）
//     spectrumPlot->xAxis->scaleRange(1.05, spectrumPlot->xAxis->range().center()); // x轴扩展5%
//     spectrumPlot->yAxis->scaleRange(1.1, spectrumPlot->yAxis->range().center());  // y轴扩展10%（dB幅度范围可能更宽）

//     // 5. 刷新图表，显示新曲线
//     spectrumPlot->replot();

//     // 调试日志：确认更新成功
//     qDebug() << "Spectrum curve updated: " << freqData.size() << "points, Line Color:" << lineColor.name();
// }
































void MainWindow::loadFromFile(const QString& fileName)
{
    if (!fileName.isEmpty()) {
        signalAnalyzer->loadFromFile(fileName);
    }
}
void MainWindow::uploadWaveformToFPGA(const QVector<double>& waveform)
{
    if (!isConnected) {
        QMessageBox::warning(this, "Error", "Not connected to FPGA!");
        return;
    }

    if (waveform.isEmpty()) {
        QMessageBox::warning(this, "Error", "No waveform data to upload!");
        return;
    }

    // 移除通道选择，使用固定通道（例如通道1）
    const int fixedChannel = 0; // 假设0代表第一个通道

    // 发送波形数据到FPGA，不包含通道参数或使用固定通道
    if (ethComm->sendWaveformData(fixedChannel, waveform, frequencySpinBox->value(), amplitudeSpinBox->value())) {
        QMessageBox::information(this, "Success",
                                 QString("Waveform uploaded successfully!\n"
                                         "Sample Count: %1\n"
                                         "Frequency: %2 Hz\n"
                                         "Amplitude: %3 V\n\n"
                                         "Click 'Start Generation' to begin output.")
                                     .arg(waveform.size())
                                     .arg(frequencySpinBox->value())
                                     .arg(amplitudeSpinBox->value()));
    } else {
        QMessageBox::warning(this, "Error", "Failed to upload waveform to FPGA!");
    }
}

// 同时修改startWaveformGeneration函数以移除通道相关代码
void MainWindow::startWaveformGeneration()
{
    if (!isConnected) {
        QMessageBox::warning(this, "Error", "Not connected to FPGA!");
        return;
    }

    // 创建波形生成配置（无通道参数）
    QVariantMap genConfig;
    genConfig["mode"] = "continuous";  // 连续播放模式
    genConfig["trigger"] = "manual";   // 手动触发
    genConfig["frequency"] = frequencySpinBox->value();
    genConfig["amplitude"] = amplitudeSpinBox->value();
    genConfig["waveformType"] = waveformTypeCombo->currentText();

    // 添加其他必要参数
    if (waveformTypeCombo->currentText() == "矩形波" || waveformTypeCombo->currentText() == "三角波") {
        genConfig["dutyCycle"] = dutyCycleSpinBox->value();
    }

    // QByteArray startCommand = ethComm->createCommandPacket("START_WAVEFORM", genConfig);
    // if (ethComm->sendCommand(startCommand)) {
    //     QMessageBox::information(this, "Success", "Started waveform generation successfully!");
    // } else {
    //     QMessageBox::warning(this, "Error", "Failed to start waveform generation!");
    // }
}
// void MainWindow::uploadWaveformToFPGA(const QVector<double>& waveform)
// {
//     if (!isConnected) {
//         QMessageBox::warning(this, "Error", "Not connected to FPGA!");
//         return;
//     }

//     if (waveform.isEmpty()) {
//         QMessageBox::warning(this, "Error", "No waveform data to upload!");
//         return;
//     }

//     // 获取当前选择的通道
//     int selectedChannel = channelCombo->currentIndex();

//     // 发送波形数据到FPGA
//     if (ethComm->sendWaveformData(selectedChannel, waveform, frequencySpinBox->value(), amplitudeSpinBox->value())) {
//         QMessageBox::information(this, "Success",
//             QString("Waveform uploaded to Channel %1 successfully!\n"
//                    "Sample Count: %2\n"
//                    "Frequency: %3 Hz\n"
//                    "Amplitude: %4 V\n\n"
//                    "Click 'Start Generation' to begin output.")
//             .arg(selectedChannel + 1)
//             .arg(waveform.size())
//             .arg(frequencySpinBox->value())
//             .arg(amplitudeSpinBox->value()));
//     } else {
//         QMessageBox::warning(this, "Error", "Failed to upload waveform to FPGA!");
//     }
// }

// void MainWindow::startWaveformGeneration()
// {
//     if (!isConnected) {
//         QMessageBox::warning(this, "Error", "Not connected to FPGA!");
//         return;
//     }

//     // 创建波形生成配置
//     QVariantMap genConfig;
//     genConfig["channel"] = channelCombo->currentIndex();
//     genConfig["mode"] = "continuous";  // 连续播放模式
//     genConfig["trigger"] = "manual";   // 手动触发
//     genConfig["frequency"] = frequencySpinBox->value();
//     genConfig["amplitude"] = amplitudeSpinBox->value();

//     QByteArray startCommand = ethComm->createCommandPacket("START_WAVEFORM", genConfig);
//     if (ethComm->sendCommand(startCommand)) {
//         QMessageBox::information(this, "Success",
//             QString("Started waveform generation on Channel %1")
//             .arg(channelCombo->currentIndex() + 1));
//     } else {
//         QMessageBox::warning(this, "Error", "Failed to start waveform generation!");
//     }
// }

void MainWindow::stopWaveformGeneration()
{
    if (!isConnected) {
        QMessageBox::warning(this, "Error", "Not connected to FPGA!");
        return;
    }

    QVariantMap stopConfig;
    stopConfig["channel"] = channelCombo->currentIndex();

   // QByteArray stopCommand = ethComm->createCommandPacket("STOP_WAVEFORM", stopConfig);
    // if (ethComm->sendCommand(stopCommand)) {
    //     QMessageBox::information(this, "Success",
    //         QString("Stopped waveform generation on Channel %1")
    //         .arg(channelCombo->currentIndex() + 1));
    // } else {
    //     QMessageBox::warning(this, "Error", "Failed to stop waveform generation!");
    // }
}


void MainWindow::updateTriggerStatusUI(const QString& status)
{
     QLabel* statusLabel = findChild<QLabel*>("triggerStatusLabel", Qt::FindChildrenRecursively);

    qDebug() << "画图了 "<<statusLabel;
    if (!statusLabel) {  qDebug() << "meihuatu ";
        return;}

    qDebug() << "Updating trigger status to:" << status;

    if (status == "READY" || status == "UPDATED") {
        statusLabel->setText("Ready");
        statusLabel->setStyleSheet("QLabel { color: blue; font-weight: bold; padding: 2px; border: 1px solid blue; }");
    } else if (status == "CONFIGURING" || status == "TESTING") {
        statusLabel->setText("Configuring...");
        statusLabel->setStyleSheet("QLabel { color: orange; font-weight: bold; padding: 2px; border: 1px solid orange; }");
    } else if (status == "WAITING") {
        statusLabel->setText("Waiting for Trigger");
        statusLabel->setStyleSheet("QLabel { color: purple; font-weight: bold; padding: 2px; border: 1px solid purple; }");
    } else if (status == "TRIGGERED") {
        statusLabel->setText("Triggered!");
        statusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; padding: 2px; border: 1px solid green; }");
    } else if (status == "AUTO") {
        statusLabel->setText("Auto Timeout");
        statusLabel->setStyleSheet("QLabel { color: cyan; font-weight: bold; padding: 2px; border: 1px solid cyan; }");
    } else if (status == "ERROR") {
        statusLabel->setText("Error");
        statusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; padding: 2px; border: 1px solid red; }");
    } else {
        statusLabel->setText(status);
        statusLabel->setStyleSheet("QLabel { color: gray; font-weight: bold; padding: 2px; border: 1px solid gray; }");
    }
}

// void MainWindow::updateTriggerLevelIndicator()
// {
//        qDebug() << "画图啊啊啊";
//     if (!dualChannelPlot) {
//         qDebug() << "真的没画图啊啊啊";
//         return;
//     }

//     double triggerLevel = triggerLevelSpinBox ? triggerLevelSpinBox->value() : 0.0;
//     QString triggerMode = triggerModeCombo ? triggerModeCombo->currentText() : "Free Run";

//     qDebug() << "Updating trigger indicator - Level:" << triggerLevel << "V, Mode:" << triggerMode;

//     // 查找或创建触发电平指示线
//     QCPItemLine* triggerLine = nullptr;

//     // 遍历所有item查找触发线
//     for (int i = 0; i < dualChannelPlot->itemCount(); ++i) {
//         QCPAbstractItem* item = dualChannelPlot->item(i);
//         QCPItemLine* line = qobject_cast<QCPItemLine*>(item);
//         if (line && line->objectName() == "triggerLine") {
//             triggerLine = line;
//             break;
//         }
//     }

//     // 如果没有找到，创建新的指示线
//     if (!triggerLine) {
//         triggerLine = new QCPItemLine(dualChannelPlot);
//         triggerLine->setObjectName("triggerLine");
//         triggerLine->start->setType(QCPItemPosition::ptAxisRectRatio);
//         triggerLine->end->setType(QCPItemPosition::ptAxisRectRatio);
//         qDebug() << "Created new trigger line";
//     }

//     if (triggerMode == "Free Run") {
//         // 自由运行模式不显示触发线
//         triggerLine->setVisible(false);
//         qDebug() << "Trigger line hidden (Free Run mode)";
//     } else {
//         // 显示触发电平线
//         triggerLine->setVisible(true);

//         // 计算触发电平在Y轴上的相对位置（0到1之间）
//         QCPRange yRange = dualChannelPlot->yAxis->range();
//         double yMin = yRange.lower;
//         double yMax = yRange.upper;
//         double rangeSize = yRange.size();

//         if (rangeSize > 0 && triggerLevel >= yMin && triggerLevel <= yMax) {
//           //  double relativePos = (triggerLevel - yMin) / rangeSize;
//             double originalPos = (triggerLevel - yMin) / rangeSize;

//             // 对Y轴方向取反：用1减去原始位置，实现"加一变减一"的视觉效果
//             double relativePos = 1 - originalPos;
//             triggerLine->start->setCoords(0, relativePos);
//             triggerLine->end->setCoords(1, relativePos);

//             // 根据触发模式设置不同的线型和颜色
//             if (triggerMode == "Rising Edge") {
//                 triggerLine->setPen(QPen(Qt::red, 2, Qt::DashLine));
//             } else if (triggerMode == "Falling Edge") {
//                 triggerLine->setPen(QPen(Qt::darkRed, 2, Qt::DashLine));
//             } else if (triggerMode == "Level") {
//                 triggerLine->setPen(QPen(Qt::magenta, 2, Qt::DashLine));
//             }

//             qDebug() << "Updated trigger line at" << triggerLevel << "V (relative pos:" << relativePos << ")";
//             qDebug() << "Y range: [" << yMin << "," << yMax << "], size:" << rangeSize;
//         } else {
//             triggerLine->setVisible(false);
//             qDebug() << "Trigger level" << triggerLevel << "V is outside display range [" << yMin << "," << yMax << "]";
//         }
//     }

//     dualChannelPlot->replot();
// }
void MainWindow::updateTriggerLevelIndicator()
{
    // 根据当前模式选择正确的图表
    QCustomPlot* targetPlot = nullptr;
    QString mode = acquisitionModeCombo->currentText();

    // if (mode.contains("BUFFER")) {
    //     targetPlot = analogPlot;
    // } else if (mode.contains("STREAM")) {
        targetPlot = dualChannelPlot;
   // }

    if (!targetPlot) {
        qDebug() << "No valid plot for trigger indicator";
        return;
    }

    double triggerLevel = currentTriggerConfig.level;
    QString triggerMode = currentTriggerConfig.mode;

    qDebug() << "Updating trigger line - Mode:" << mode
             << ", Trigger:" << triggerMode << ", Level:" << triggerLevel << "V";

    // 查找或创建触发电平线
    QCPItemLine* triggerLine = nullptr;
    for (int i = 0; i < targetPlot->itemCount(); ++i) {
        QCPAbstractItem* item = targetPlot->item(i);
        QCPItemLine* line = qobject_cast<QCPItemLine*>(item);
        if (line && line->objectName() == "triggerLine") {
            triggerLine = line;
            break;
        }
    }

    if (!triggerLine) {
        triggerLine = new QCPItemLine(targetPlot);
        triggerLine->setObjectName("triggerLine");
        triggerLine->start->setType(QCPItemPosition::ptAxisRectRatio);
        triggerLine->end->setType(QCPItemPosition::ptAxisRectRatio);
        qDebug() << "Created new trigger line on" << mode << "plot";
    }

    // Free Run模式隐藏触发线
    if (triggerMode == "Free Run") {
        triggerLine->setVisible(false);
        targetPlot->replot();
        return;
    }

    // 计算触发电平在Y轴的相对位置
    QCPRange yRange = targetPlot->yAxis->range();
    double yMin = yRange.lower;
    double yMax = yRange.upper;

    if (triggerLevel < yMin || triggerLevel > yMax) {
        qDebug() << "Trigger level" << triggerLevel << "V out of range [" << yMin << "," << yMax << "]";
        triggerLine->setVisible(false);
        targetPlot->replot();
        return;
    }

    double originalPos = (triggerLevel - yMin) / (yMax - yMin);

  //  double relativePos = (triggerLevel - yMin) / ;
    // 对Y轴方向取反：用1减去原始位置，实现"加一变减一"的视觉效果
              double relativePos = 1 - originalPos;

    triggerLine->start->setCoords(0, relativePos);
    triggerLine->end->setCoords(1, relativePos);
    triggerLine->setVisible(true);

    // 根据触发模式设置线型
    if (triggerMode == "Rising Edge") {
        triggerLine->setPen(QPen(Qt::red, 2, Qt::DashLine));
    } else if (triggerMode == "Falling Edge") {
        triggerLine->setPen(QPen(Qt::darkRed, 2, Qt::DashLine));
    } else if (triggerMode == "Level") {
        triggerLine->setPen(QPen(Qt::magenta, 2, Qt::DashLine));
    }

    // *** 新增:添加触发标签 ***
    QCPItemText* triggerLabel = nullptr;
    for (int i = 0; i < targetPlot->itemCount(); ++i) {
        QCPAbstractItem* item = targetPlot->item(i);
        QCPItemText* text = qobject_cast<QCPItemText*>(item);
        if (text && text->objectName() == "triggerLabel") {
            triggerLabel = text;
            break;
        }
    }

    if (!triggerLabel) {
        triggerLabel = new QCPItemText(targetPlot);
        triggerLabel->setObjectName("triggerLabel");
        triggerLabel->setPositionAlignment(Qt::AlignRight | Qt::AlignVCenter);
        triggerLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
        triggerLabel->setFont(QFont("Arial", 9, QFont::Bold));
        triggerLabel->setColor(Qt::red);
        triggerLabel->setBrush(QBrush(QColor(255, 255, 255, 200)));
        triggerLabel->setPadding(QMargins(4, 2, 4, 2));
    }

    // 在USB模式下显示触发通道信息
    QString labelText = QString("%1V").arg(triggerLevel, 0, 'f', 2);
   // if (mode.contains("STREAM") && currentTriggerConfig.channel == 1) {
        labelText += " (CH1)";
    //}

    triggerLabel->setText(labelText);
    triggerLabel->position->setCoords(0.98, relativePos);
    triggerLabel->setVisible(true);

    targetPlot->replot();

    qDebug() << "Trigger line updated at" << triggerLevel << "V (pos:" << relativePos << ")";
}






























// void MainWindow::handleTriggerStatusResponse(const QByteArray& data)
// {
//     qDebug() << "=== Trigger Status Response ===";

//     if (data.size() < 16) { // 最小包大小检查
//         qDebug() << "Trigger status packet too small:" << data.size();
//         return;
//     }

//     QDataStream stream(data);
//     stream.setByteOrder(QDataStream::LittleEndian);

//     QString status;
//     quint32 mode;
//    double level;
//     quint64 timestamp;

//     stream >> status >> mode >> level >> timestamp;

//     // 转换ADC电平回电压值
//     double voltage = ((double)level / 65535.0) * 20.0 - 10.0;

//     qDebug() << "Trigger status from FPGA:";
//     qDebug() << "  Status:" << status;
//     qDebug() << "  Mode:" << mode;
//     qDebug() << "  Level:" << voltage << "V (ADC:" << level << ")";
//     qDebug() << "  Timestamp:" << timestamp;

//     // 更新界面显示
//     updateTriggerStatusUI(status);

//     // 如果触发参数与界面不一致，更新界面
//     QString expectedMode;
//     switch (mode) {
//     case 0: expectedMode = "Free Run"; break;
//     case 1: expectedMode = "Rising Edge"; break;
//     case 2: expectedMode = "Falling Edge"; break;
//     case 3: expectedMode = "Level"; break;
//     default: expectedMode = "Unknown"; break;
//     }

//     if (triggerModeCombo->currentText() != expectedMode) {
//         qDebug() << "Trigger mode mismatch! UI:" << triggerModeCombo->currentText()
//         << ", FPGA:" << expectedMode;
//     }

//     double currentLevel = triggerLevelSpinBox->value();
//     if (abs(currentLevel - voltage) > 0.01) { // 10mV误差
//         qDebug() << "Trigger level mismatch! UI:" << currentLevel << "V, FPGA:" << voltage << "V";
//     }

//     // 显示状态消息
//     if (status == "TRIGGERED") {
//         QMessageBox::information(this, "Trigger Event",
//                                  QString("Trigger event detected!\n"
//                                          "Mode: %1\n"
//                                          "Level: %2 V")
//                                      .arg(expectedMode)
//                                      .arg(voltage, 0, 'f', 3));
//     }
// }
void MainWindow::onTriggerSettingsChanged()
{
    qDebug() << "=== Trigger Settings Changed ===";

    QString triggerMode = triggerModeCombo->currentText();
    double triggerLevel = triggerLevelSpinBox->value();

    qDebug() << "New trigger settings:";
    qDebug() << "  Mode:" << triggerMode;
    qDebug() << "  Level:" << triggerLevel << "V";

    // 实时更新触发电平指示线
    updateTriggerLevelIndicator();

    // 如果正在采集，发送新的触发设置给FPGA
    if (isAcquiring && ethComm) {
        // 检查数据格式，避免在JSON模式下发送二进制触发命令
        qDebug() << "Sending updated trigger settings to FPGA during acquisition";
        testTriggerSettings();
    }

    // 更新状态显示
    updateTriggerStatusUI("UPDATED");
}

void MainWindow::testTriggerSettings()
{
    if (!isConnected) {
        QMessageBox::information(this, "Test Trigger", "Please connect to FPGA first!");
        return;
    }

    QString triggerMode = triggerModeCombo->currentText();
    double triggerLevel = triggerLevelSpinBox->value();

    qDebug() << "=== Testing Trigger Settings ===";
    qDebug() << "  Mode:" << triggerMode;
    qDebug() << "  Level:" << triggerLevel << "V";

    // 转换触发参数
    quint16 triggerLevelADC = static_cast<quint16>((triggerLevel + 10.0) * 65535.0 / 20.0);
    quint8 triggerModeCode = 0;
    if (triggerMode == "Free Run") triggerModeCode = 0;
    else if (triggerMode == "Rising Edge") triggerModeCode = 1;
    else if (triggerMode == "Falling Edge") triggerModeCode = 2;
    else if (triggerMode == "Level") triggerModeCode = 3;

    // 创建触发测试命令
    QVariantMap testConfig;
    testConfig["command"] = "SET_TRIGGER";
    testConfig["triggerMode"] = triggerModeCode;
    testConfig["triggerLevel"] = triggerLevelADC;
    testConfig["triggerChannel"] = 0;

    QByteArray testCommand = ethComm->createCommandPacket("SET_TRIGGER", testConfig);

    if (ethComm->sendCommand(testCommand)) {
        updateTriggerStatusUI("TESTING");

        QMessageBox::information(this, "Trigger Test",
            QString("Trigger settings sent to FPGA:\n"
                   "Mode: %1\n"
                   "Level: %2 V (ADC: %3)\n\n"
                   "Check FPGA response for confirmation.")
            .arg(triggerMode)
            .arg(triggerLevel)
            .arg(triggerLevelADC));  // 传入转换后的ADC值
    } else {
            updateTriggerStatusUI("ERROR");
            QMessageBox::warning(this, "Trigger Test", "Failed to send trigger settings to FPGA!");
    }}

void MainWindow::onDisplaySettingsChanged()
{
    qDebug() << "=== Display Settings Changed ===";

    // 获取当前设置
    QComboBox *timeUnitCombo = findChild<QComboBox*>("timeUnitCombo");
    QComboBox *xRangeCombo = findChild<QComboBox*>("xRangeCombo");

    if (timeUnitCombo) {
        qDebug() << "Time Unit:" << timeUnitCombo->currentText();
    }
    if (xRangeCombo) {
        qDebug() << "X Range:" << xRangeCombo->currentText();
    }

    // 当显示设置改变时，重新绘制当前数据
    if (signalAnalyzer && signalAnalyzer->hasNewData()) {
        auto timeData = signalAnalyzer->getTimeData();
        auto analogData = signalAnalyzer->getAnalogData();

        if (!timeData.isEmpty() && !analogData.isEmpty()) {
            qDebug() << "Replotting with new display settings";
            updateAnalogPlotAxis(timeData, analogData);
        }
    } else {
        qDebug() << "No data available for replotting";
    }
}

void MainWindow::updateAnalogPlotAxis(const QVector<double>& timeData, const QVector<double>& analogData)
{
    if (timeData.isEmpty() || analogData.isEmpty() || timeData.size() != analogData.size()) {
        qDebug() << "Invalid data for plot update - timeData:" << timeData.size()
        << ", analogData:" << analogData.size();
        return;
    }

    // 获取显示设置
    QComboBox *timeUnitCombo = findChild<QComboBox*>("timeUnitCombo");
    QComboBox *xRangeCombo = findChild<QComboBox*>("xRangeCombo");

    if (!timeUnitCombo || !xRangeCombo || !analogPlot) {
        qDebug() << "Missing UI components for plot update";
        return;
    }

    // 准备时间数据和标签
    QVector<double> displayTimeData = timeData;
    QString timeLabel;
    double timeScale = 1.0;

    // 根据时间单位设置进行转换
    QString timeUnit = timeUnitCombo->currentText();
    if (timeUnit.contains("Auto")) {
        // 自动选择最合适的单位
        double maxTime = *std::max_element(timeData.begin(), timeData.end());
        if (maxTime < 1e-3) {
            timeLabel = "Time (μs)";
            timeScale = 1e6;
        } else if (maxTime < 1.0) {
            timeLabel = "Time (ms)";
            timeScale = 1e3;
        } else {
            timeLabel = "Time (s)";
            timeScale = 1.0;
        }
    } else if (timeUnit.contains("Microseconds")) {
        timeLabel = "Time (μs)";
        timeScale = 1e6;
    } else if (timeUnit.contains("Milliseconds")) {
        timeLabel = "Time (ms)";
        timeScale = 1e3;
    } else {
        timeLabel = "Time (s)";
        timeScale = 1.0;
    }

    // 转换时间数据
    if (timeScale != 1.0) {
        for (int i = 0; i < displayTimeData.size(); ++i) {
            displayTimeData[i] *= timeScale;
        }
    }

    // 更新图表数据
    analogPlot->graph(0)->setData(displayTimeData, analogData);
    analogPlot->xAxis->setLabel(timeLabel);

    // 设置显示范围
    QString xRange = xRangeCombo->currentText();
    double minTime = *std::min_element(displayTimeData.begin(), displayTimeData.end());
    double maxTime = *std::max_element(displayTimeData.begin(), displayTimeData.end());
    double minVolt = *std::min_element(analogData.begin(), analogData.end());
    double maxVolt = *std::max_element(analogData.begin(), analogData.end());

    if (xRange == "Auto Scale") {
        // 自动缩放
        double timeMargin = (maxTime - minTime) * 0.02;
        analogPlot->xAxis->setRange(minTime - timeMargin, maxTime + timeMargin);
    } else if (xRange == "Full Buffer") {
        // 显示完整缓冲区
        analogPlot->xAxis->setRange(minTime, maxTime);
    } else {
        // 固定时间范围
        double rangeValue = 0;
        if (xRange.contains("1 ms")) rangeValue = 1 * timeScale / 1e3;
        else if (xRange.contains("10 ms")) rangeValue = 10 * timeScale / 1e3;
        else if (xRange.contains("100 ms")) rangeValue = 100 * timeScale / 1e3;
        else if (xRange.contains("1 s")) rangeValue = 1 * timeScale;

        if (rangeValue > 0) {
            analogPlot->xAxis->setRange(minTime, minTime + rangeValue);
        }
    }

    // Y轴范围（电压）
    double voltMargin = (maxVolt - minVolt) * 0.1;
    if (voltMargin < 0.1) voltMargin = 0.1; // 最小边距
    analogPlot->yAxis->setRange(minVolt - voltMargin, maxVolt + voltMargin);

    analogPlot->replot();

    qDebug() << "Plot updated - X range:" << analogPlot->xAxis->range().lower
             << "to" << analogPlot->xAxis->range().upper << timeLabel.mid(6);
    qDebug() << "Y range:" << analogPlot->yAxis->range().lower
             << "to" << analogPlot->yAxis->range().upper << "V";

    // 更新触发电平指示线
    updateTriggerLevelIndicator();
}

























// class USB3Interface {
// private:
//     libusb_device_handle *device_handle;
//     libusb_context *usb_context;

//     // 循环缓冲区
//     CircularBuffer<uint16_t> rxBuffer;
//     std::mutex bufferMutex;
//     std::atomic<bool> isRunning;

//     // 预触发参数
//     int preTriggerSamples;
//     int postTriggerSamples;
//     int triggerPosition;

// public:
//     bool initUSB3() {
//         // 初始化libusb
//         if (libusb_init(&usb_context) < 0) {
//             return false;
//         }

//         // 打开设备 (VID:PID根据实际USB芯片)
//         device_handle = libusb_open_device_with_vid_pid(
//             usb_context,
//             0x0403,  // FTDI VID
//             0x601F   // FT601 PID
//             );

//         if (!device_handle) {
//             qDebug() << "Failed to open USB device";
//             return false;
//         }

//         // 配置USB传输参数
//         libusb_claim_interface(device_handle, 0);

//         return true;
//     }

//     void startContinuousAcquisition() {
//         isRunning = true;

//         // 启动接收线程
//         std::thread([this]() {
//             const int TRANSFER_SIZE = 16384; // 16KB传输块
//             uint8_t buffer[TRANSFER_SIZE];
//             int transferred;

//             while (isRunning) {
//                 // 批量传输接收数据
//                 int ret = libusb_bulk_transfer(
//                     device_handle,
//                     0x81,  // Endpoint IN
//                     buffer,
//                     TRANSFER_SIZE,
//                     &transferred,
//                     1000   // 超时1秒
//                     );

//                 if (ret == 0 && transferred > 0) {
//                     // 解析数据包
//                     processReceivedData(buffer, transferred);
//                 }
//             }
//         }).detach();
//     }

//     void processReceivedData(uint8_t* data, int size) {
//         std::lock_guard<std::mutex> lock(bufferMutex);

//         // 解析包头
//         if (size < 20) return; // 包头至少20字节

//         uint32_t* header = reinterpret_cast<uint32_t*>(data);
//         uint32_t packetType = header[0];

//         if (packetType == 0x03) { // 数字信号包
//             uint32_t sampleCount = header[1];
//             triggerPosition = header[2];
//             preTriggerSamples = header[3];
//             postTriggerSamples = header[4];

//             qDebug() << "Pre-trigger packet received:";
//             qDebug() << "  Trigger position:" << triggerPosition;
//             qDebug() << "  Pre-trigger samples:" << preTriggerSamples;
//             qDebug() << "  Post-trigger samples:" << postTriggerSamples;

//             // 提取样本数据
//             uint16_t* samples = reinterpret_cast<uint16_t*>(data + 20);
//             int numSamples = (size - 20) / 2;

//             for (int i = 0; i < numSamples; i++) {
//                 rxBuffer.push(samples[i]);
//             }

//             // 通知界面更新
//             emit dataReady();
//         }
//     }
// };


// void MainWindow::updateDualChannelPlot()
// {
//     // 第一步：无CH1数据时，清空绘图
//     if (!ch1HasData || ch1TimeData.isEmpty() || ch1VoltageData.isEmpty()) {
//         // *** 优化：仅在数据确实为空时才清空 ***
//         if (dualChannelPlot->graph(0)->data()->size() > 0) {
//             dualChannelPlot->graph(0)->data()->clear();
//             dualChannelPlot->graph(1)->data()->clear();
//             dualChannelPlot->replot();
//             qDebug() << "Cleared dualChannelPlot (no CH1 data)";
//         }
//         return;
//     }



//     // 第二步：更新CH1（迁移原analogPlot的Y轴缩放逻辑）
//     if (ch1EnableCheckBox->isChecked() && dualChannelPlot->graph(0)) {
//         // Y轴缩放（关联yasuo函数）
//         double minVolt = -3.3 - stretchCount;
//         double maxVolt = 3.3 + stretchCount;
//         //  QCPRange yRange = dualChannelPlot->yAxis->range(); // 获取自动适配后的Y轴范围
//         double yMargin = (maxVolt-minVolt) * 0.5; // 边界比例：10%（可调整，如0.05=5%）
//         dualChannelPlot->yAxis->setRange(
//             minVolt- yMargin,  // 下限 = 原下限 - 边界
//             maxVolt + yMargin   // 上限 = 原上限 + 边界
//             );
//         // *** 仅当范围变化时才更新Y轴 ***
//         // if (dualChannelPlot->yAxis->range().lower != minVolt ||
//         //     dualChannelPlot->yAxis->range().upper != maxVolt) {
//         //   dualChannelPlot->yAxis->setRange(minVolt, maxVolt);
//         //     needsReplot = true;
//         // }

//         // 时间轴单位自动适配
//         double maxTime = *std::max_element(ch1TimeData.begin(), ch1TimeData.end());
//         QString currentLabel = dualChannelPlot->xAxis->label();
//         QString newLabel;
//         QVector<double> displayTimeData;

//         if (maxTime < 1e-3) { // μs
//             newLabel = "Time (μs)";
//             displayTimeData = ch1TimeData;
//             std::transform(displayTimeData.begin(), displayTimeData.end(),
//                            displayTimeData.begin(), [](double s) { return s * 1e6; });
//         } else if (maxTime < 1.0) { // ms
//             newLabel = "Time (ms)";
//             displayTimeData = ch1TimeData;
//             std::transform(displayTimeData.begin(), displayTimeData.end(),
//                            displayTimeData.begin(), [](double s) { return s * 1e3; });
//         } else { // s
//             newLabel = "Time (s)";
//             displayTimeData = ch1TimeData;
//         }

//         // *** 仅当标签变化时才更新 ***
//         if (currentLabel != newLabel) {
//             dualChannelPlot->xAxis->setLabel(newLabel);

//         }

//         // 更新CH1数据
//         dualChannelPlot->graph(0)->setData(displayTimeData, ch1VoltageData);
//         dualChannelPlot->graph(0)->setVisible(true);

//     } else {
//         if (dualChannelPlot->graph(0)->visible()) {
//             dualChannelPlot->graph(0)->setVisible(false);

//         }
//     }

//     // 第三步：更新CH2（如果有数据）
//     if (ch2HasData && !ch2VoltageData.isEmpty() &&
//         ch2VoltageData.size() == ch1VoltageData.size() &&
//         ch2EnableCheckBox->isChecked() && dualChannelPlot->graph(1)) {

//         // 同步CH2的时间轴单位
//         QVector<double> displayTimeData;
//         if (dualChannelPlot->xAxis->label() == "Time (μs)") {
//             displayTimeData = ch2TimeData;
//             std::transform(displayTimeData.begin(), displayTimeData.end(),
//                            displayTimeData.begin(), [](double s) { return s * 1e6; });
//         } else if (dualChannelPlot->xAxis->label() == "Time (ms)") {
//             displayTimeData = ch2TimeData;
//             std::transform(displayTimeData.begin(), displayTimeData.end(),
//                            displayTimeData.begin(), [](double s) { return s * 1e3; });
//         } else {
//             displayTimeData = ch2TimeData;
//         }

//         dualChannelPlot->graph(1)->setData(displayTimeData, ch2VoltageData);
//         dualChannelPlot->graph(1)->setVisible(true);

//     } else {
//         if (dualChannelPlot->graph(1)->visible()) {
//             dualChannelPlot->graph(1)->setVisible(false);

//         }
//     }
//     //  dualChannelPlot->rescaleAxes();

//     // 2. 关键：手动扩展Y轴边界（添加10%余量，避免占满）

//     //dualChannelPlot->rescaleAxes();
//     dualChannelPlot->replot();
//     updateTriggerLevelIndicator();
//     updateCursorReadings();

// }
void MainWindow::updateDualChannelPlot()
{
    // 第一步：无CH1数据时，清空绘图
    if (!ch1HasData || ch1TimeData.isEmpty() || ch1VoltageData.isEmpty()) {
        if (dualChannelPlot->graph(0)->data()->size() > 0) {
            dualChannelPlot->graph(0)->data()->clear();
            dualChannelPlot->graph(1)->data()->clear();
            dualChannelPlot->replot();
            qDebug() << "Cleared dualChannelPlot (no CH1 data)";
        }
        return;
    }

    // 第二步：更新CH1（保持yasuo的Y轴范围）
    if (
            ch1EnableCheckBox->isChecked() &&
            dualChannelPlot->graph(0)) {
        // *** 关键修改：直接使用yasuo设置的Y轴范围，不再自动缩放 ***
        double minVolt = -3.0 - stretchCount;
        double maxVolt = 3.0 + stretchCount;
        double yMargin = (maxVolt - minVolt) * 0.01;
qDebug() << "jjjjjjjjjjjjjjjjjjjjjjjjjjjj)";
        // 设置Y轴范围（保持yasuo的效果）
        dualChannelPlot->yAxis->setRange(minVolt - yMargin, maxVolt + yMargin);

        // 时间轴单位自动适配
        double maxTime = *std::max_element(ch1TimeData.begin(), ch1TimeData.end());
        QString currentLabel = dualChannelPlot->xAxis->label();
        QString newLabel;
        QVector<double> displayTimeData;

        if (maxTime < 1e-3) { // μs
            newLabel = "Time (μs)";
            displayTimeData = ch1TimeData;
            std::transform(displayTimeData.begin(), displayTimeData.end(),
                           displayTimeData.begin(), [](double s) { return s * 1e6; });
        } else if (maxTime < 1.0) { // ms
            newLabel = "Time (ms)";
            displayTimeData = ch1TimeData;
            std::transform(displayTimeData.begin(), displayTimeData.end(),
                           displayTimeData.begin(), [](double s) { return s * 1e3; });
        } else { // s
            newLabel = "Time (s)";
            displayTimeData = ch1TimeData;
        }

        if (currentLabel != newLabel) {
            dualChannelPlot->xAxis->setLabel(newLabel);
        }

        // 更新CH1数据
        dualChannelPlot->graph(0)->setData(displayTimeData, ch1VoltageData);
        dualChannelPlot->graph(0)->setVisible(true);

        // *** 关键修改：只自动调整X轴，不改变Y轴 ***
        dualChannelPlot->xAxis->rescale();  // 仅重新缩放X轴

    } else {
        if (dualChannelPlot->graph(0)->visible()) {
            dualChannelPlot->graph(0)->setVisible(false);
        }
    }

    // 第三步：更新CH2（如果有数据）
    if (ch2HasData && !ch2VoltageData.isEmpty() &&
        ch2VoltageData.size() == ch1VoltageData.size() &&
              ch2EnableCheckBox &&      ch2EnableCheckBox->isChecked() &&
            dualChannelPlot->graph(1)) {

        // 同步CH2的时间轴单位
        QVector<double> displayTimeData;
        if (dualChannelPlot->xAxis->label() == "Time (μs)") {
            displayTimeData = ch2TimeData;
            std::transform(displayTimeData.begin(), displayTimeData.end(),
                           displayTimeData.begin(), [](double s) { return s * 1e6; });
        } else if (dualChannelPlot->xAxis->label() == "Time (ms)") {
            displayTimeData = ch2TimeData;
            std::transform(displayTimeData.begin(), displayTimeData.end(),
                           displayTimeData.begin(), [](double s) { return s * 1e3; });
        } else {
            displayTimeData = ch2TimeData;
        }

        dualChannelPlot->graph(1)->setData(displayTimeData, ch2VoltageData);
        dualChannelPlot->graph(1)->setVisible(true);

    } else {
        if (dualChannelPlot->graph(1)->visible()) {
            dualChannelPlot->graph(1)->setVisible(false);
        }
    }

    // *** 删除这行代码，避免覆盖yasuo的Y轴设置 ***
    // dualChannelPlot->rescaleAxes();  // ❌ 不要调用这个

    // 重绘图表
    dualChannelPlot->replot();
    updateTriggerLevelIndicator();
    updateCursorReadings();
}



void MainWindow::displayPreTriggerWaveform()
{
    if (!dualChannelPlot) return;

    // // 优化：检查是否已有触发标记，避免重复绘制
    // static int lastTriggerPos = -1;
    // static int lastDataSize = 0;

    // 获取CH1数据（与updateDualChannelPlot保持一致的数据源）
    QVector<double> ch1Time, ch1Voltage, ch2Time, ch2Voltage;
    QString mode = acquisitionModeCombo->currentText();
        if (mode.contains("STREAM")) {
            qDebug() << "Stream mode: Pre-trigger line disabled";

            // 清除可能存在的旧触发标记
            for (int i = dualChannelPlot->itemCount() - 1; i >= 0; --i) {
                QCPAbstractItem* item = dualChannelPlot->item(i);
                if (item->objectName().startsWith("trigger_")) {
                    dualChannelPlot->removeItem(i);
                }
            }
            dualChannelPlot->replot();
            return;  // 直接返回，不绘制预触发线
        }
    /*if (isUSB3Mode && usb3Interface) {
        ch1Time = ch1TimeData;
        ch1Voltage = ch1VoltageData;
    } else {*/
        //if (!signalAnalyzer) return;
        ch1Time = signalAnalyzer->getCh1TimeData();
        ch1Voltage = signalAnalyzer->getCh1VoltageData();
  //  }

    // 数据有效性校验
    if (ch1Time.isEmpty() || ch1Voltage.isEmpty() || ch1Time.size() != ch1Voltage.size()) {
        qDebug() << "Invalid CH1 data, skip drawing trigger markers";
        return;
    }

    // 固定触发位置（确保不越界）
    int triggerPos = 256;
    if (triggerPos >= ch1Time.size()) {
        triggerPos = ch1Time.size() / 2; // 若256超出范围，自动调整到中间
        qDebug() << "TriggerPos out of range, adjusted to:" << triggerPos;
    }
    if (ch1Time.size() <= 1) {
        triggerPos = 0;
    }

    // 防闪烁：仅当数据变化时重绘
    // bool needsUpdate = (triggerPos != lastTriggerPos) || (ch1Time.size() != lastDataSize);
    // if (!needsUpdate) {
    //     return;
    // }

 //  int lastTriggerPos = triggerPos;
 //  int lastDataSize = ch1Time.size();

    // 清除旧的触发标记
    for (int i = dualChannelPlot->itemCount() - 1; i >= 0; --i) {
        QCPAbstractItem* item = dualChannelPlot->item(i);
        if (item->objectName().startsWith("trigger_")) {
            dualChannelPlot->removeItem(i);
        }
    }

    // 关键：获取当前波形图的时间轴单位（与updateDualChannelPlot同步）
    QString timeLabel = dualChannelPlot->xAxis->label();
    double triggerTime = ch1Time[triggerPos]; // 原始时间（秒）
    double startTime = ch1Time[0]; // 起始时间（秒）

    // 根据波形图时间单位转换触发时间（与updateDualChannelPlot保持一致）
    if (timeLabel == "Time (ms)") {
        triggerTime *= 1e3;  // 秒 -> 毫秒
        startTime *= 1e3;
    } else if (timeLabel == "Time (μs)") {
        triggerTime *= 1e6;  // 秒 -> 微秒
        startTime *= 1e6;
    }
    // 若为"Time (s)"则无需转换

    // 创建触发点垂直线（使用转换后的时间值）
    QCPItemLine *triggerMarker = new QCPItemLine(dualChannelPlot);
    triggerMarker->setObjectName("trigger_marker");
    triggerMarker->start->setCoords(triggerTime, dualChannelPlot->yAxis->range().lower);
    triggerMarker->end->setCoords(triggerTime, dualChannelPlot->yAxis->range().upper);
    triggerMarker->setPen(QPen(Qt::red, 2, Qt::DashLine));

    // 添加触发标签（使用转换后的时间值）
    QCPItemText *triggerLabel = new QCPItemText(dualChannelPlot);
    triggerLabel->setObjectName("trigger_label");
    triggerLabel->position->setCoords(triggerTime, dualChannelPlot->yAxis->range().upper * 0.9);
    triggerLabel->setText("▼ Trigger");
    triggerLabel->setFont(QFont("Arial", 10, QFont::Bold));
    triggerLabel->setColor(Qt::red);

    // 预触发区域（使用转换后的时间范围）
    if (triggerPos > 0) {
        QCPItemRect *preTriggerArea = new QCPItemRect(dualChannelPlot);
        preTriggerArea->setObjectName("trigger_pretrigger_area");
        preTriggerArea->topLeft->setCoords(startTime, dualChannelPlot->yAxis->range().upper);
        preTriggerArea->bottomRight->setCoords(triggerTime, dualChannelPlot->yAxis->range().lower);
        preTriggerArea->setPen(Qt::NoPen);
    }

    // 重绘并更新状态栏
    dualChannelPlot->replot();

    // 状态栏信息（使用原始时间计算，保持毫秒单位显示）
    int preTriggerSamples = triggerPos;
    int totalSamples = ch1Time.size();
    int postTriggerSamples = totalSamples - preTriggerSamples;
    double triggerTimeMs = ch1Time[triggerPos] * 1000; // 原始秒 -> 毫秒显示

    QString info = QString("Pre-trigger: %1 samples (%2%) | Trigger: %3 ms | Post-trigger: %4 samples (%5%)")
                       .arg(preTriggerSamples)
                       .arg(totalSamples > 0 ? (preTriggerSamples * 100.0 / totalSamples) : 0, 0, 'f', 1)
                       .arg(triggerTimeMs, 0, 'f', 3)
                       .arg(postTriggerSamples)
                       .arg(totalSamples > 0 ? (postTriggerSamples * 100.0 / totalSamples) : 0, 0, 'f', 1);

    statusBar()->showMessage(info);
}






















// void MainWindow::displayPreTriggerWaveform()
// {
//     if (!dualChannelPlot || !signalAnalyzer) return;

//     if (!signalAnalyzer->hasTrigger()) {
//         qDebug() << "No trigger information available";
//         return;
//     }

//     // 获取数据和触发位置
//     auto timeData = signalAnalyzer->getTimeData();
//     auto analogData = signalAnalyzer->getAnalogData();
//     int triggerPos = signalAnalyzer->getTriggerPosition();
//     int preTriggerSamples = signalAnalyzer->getPreTriggerSamples();
//     int postTriggerSamples = signalAnalyzer->getPostTriggerSamples();

//     if (triggerPos < 0 || triggerPos >= timeData.size()) {
//         qDebug() << "Invalid trigger position:" << triggerPos;
//         return;
//     }

//     // 绘制波形
//     dualChannelPlot->graph(0)->setData(timeData, analogData);

//     // *** 清除之前的触发标记 ***
//     for (int i = dualChannelPlot->itemCount() - 1; i >= 0; --i) {
//         QCPAbstractItem* item = dualChannelPlot->item(i);
//         if (item->objectName().startsWith("trigger_")) {
//             dualChannelPlot->removeItem(i);
//         }
//     }

//     // *** 创建触发点垂直线 ***
//     QCPItemLine *triggerMarker = new QCPItemLine(dualChannelPlot);
//     triggerMarker->setObjectName("trigger_marker");
//     triggerMarker->start->setCoords(timeData[triggerPos],
//                                     dualChannelPlot->yAxis->range().lower);
//     triggerMarker->end->setCoords(timeData[triggerPos],
//                                   dualChannelPlot->yAxis->range().upper);
//     triggerMarker->setPen(QPen(Qt::red, 2, Qt::DashLine));

//     // *** 添加触发点文字标签 ***
//     QCPItemText *triggerLabel = new QCPItemText(dualChannelPlot);
//     triggerLabel->setObjectName("trigger_label");
//     triggerLabel->position->setCoords(timeData[triggerPos],
//                                       dualChannelPlot->yAxis->range().upper * 0.9);
//     triggerLabel->setText("▼ Trigger");
//     triggerLabel->setFont(QFont("Arial", 10, QFont::Bold));
//     triggerLabel->setColor(Qt::red);

//     // *** 高亮预触发区域 ***
//     if (triggerPos > 0) {
//         QCPItemRect *preTriggerArea = new QCPItemRect(dualChannelPlot);
//         preTriggerArea->setObjectName("trigger_pretrigger_area");
//         preTriggerArea->topLeft->setCoords(timeData[0],
//                                            dualChannelPlot->yAxis->range().upper);
//         preTriggerArea->bottomRight->setCoords(timeData[triggerPos],
//                                                dualChannelPlot->yAxis->range().lower);
//         preTriggerArea->setBrush(QBrush(QColor(255, 200, 200, 50))); // 淡红色
//         preTriggerArea->setPen(Qt::NoPen);
//     }

//     dualChannelPlot->replot();

//     // 显示预触发信息
//     QString info = QString("Pre-trigger: %1 samples (%2%) | Trigger at: %3 ms | Post-trigger: %4 samples (%5%)")
//                        .arg(preTriggerSamples)
//                        .arg(preTriggerSamples * 100 / (preTriggerSamples + postTriggerSamples))
//                        .arg(timeData[triggerPos] * 1000, 0, 'f', 3)
//                        .arg(postTriggerSamples)
//                        .arg(postTriggerSamples * 100 / (preTriggerSamples + postTriggerSamples));

//     statusBar()->showMessage(info);

//     qDebug() << "Pre-trigger waveform displayed with trigger at position" << triggerPos;
// }




// void MainWindow::setupCursors()
// {
//     // 电压光标 - CH1 (蓝色水平线)
//     ch1Cursor = new QCPItemLine(dualChannelPlot);
//     ch1Cursor->start->setType(QCPItemPosition::ptAxisRectRatio);
//     ch1Cursor->end->setType(QCPItemPosition::ptAxisRectRatio);
//     ch1Cursor->start->setCoords(0, 0.6);
//     ch1Cursor->end->setCoords(1, 0.6);
//     ch1Cursor->setPen(QPen(Qt::blue, 1, Qt::DashLine));
//     ch1Cursor->setVisible(false);

//     // 电压光标 - CH2 (红色水平线)
//     ch2Cursor = new QCPItemLine(dualChannelPlot);
//     ch2Cursor->start->setType(QCPItemPosition::ptAxisRectRatio);
//     ch2Cursor->end->setType(QCPItemPosition::ptAxisRectRatio);
//     ch2Cursor->start->setCoords(0, 0.4);
//     ch2Cursor->end->setCoords(1, 0.4);
//     ch2Cursor->setPen(QPen(Qt::red, 1, Qt::DashLine));
//     ch2Cursor->setVisible(false);

//     // 时间光标1 (黄色垂直线)
//     timeCursor1 = new QCPItemLine(dualChannelPlot);
//     timeCursor1->start->setType(QCPItemPosition::ptAxisRectRatio);
//     timeCursor1->end->setType(QCPItemPosition::ptAxisRectRatio);
//     timeCursor1->start->setCoords(0.3, 0);
//     timeCursor1->end->setCoords(0.3, 1);
//     timeCursor1->setPen(QPen(QColor(155, 179, 217), 1, Qt::DashLine));
//     timeCursor1->setVisible(false);

//     // 时间光标2 (绿色垂直线)
//     timeCursor2 = new QCPItemLine(dualChannelPlot);
//     timeCursor2->start->setType(QCPItemPosition::ptAxisRectRatio);
//     timeCursor2->end->setType(QCPItemPosition::ptAxisRectRatio);
//     timeCursor2->start->setCoords(0.7, 0);
//     timeCursor2->end->setCoords(0.7, 1);
//     timeCursor2->setPen(QPen(Qt::green, 1, Qt::DashLine));
//     timeCursor2->setVisible(false);
// }


void MainWindow::setupCursors()
{
    // 电压光标 - CH1 (蓝色水平线)
    ch1Cursor = new QCPItemLine(dualChannelPlot);
    ch1Cursor->start->setType(QCPItemPosition::ptAxisRectRatio);
    ch1Cursor->end->setType(QCPItemPosition::ptAxisRectRatio);
    ch1Cursor->start->setCoords(0, 0.6);
    ch1Cursor->end->setCoords(1, 0.6);
    ch1Cursor->setPen(QPen(Qt::blue, 1.2, Qt::DashLine));
    ch1Cursor->setVisible(false);

    // *** 新增: CH1光标数值标签 ***
    ch1CursorLabel = new QCPItemText(dualChannelPlot);
    ch1CursorLabel->setPositionAlignment(Qt::AlignRight | Qt::AlignVCenter);
    ch1CursorLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
    ch1CursorLabel->position->setParentAnchor(ch1Cursor->end);
    ch1CursorLabel->setFont(QFont("Arial", 9, QFont::Bold));
    ch1CursorLabel->setColor(Qt::blue);
    ch1CursorLabel->setBrush(QBrush(QColor(255, 255, 255, 200)));
    ch1CursorLabel->setPadding(QMargins(4, 2, 4, 2));
    ch1CursorLabel->setVisible(false);

    // 电压光标 - CH2 (红色水平线)
    ch2Cursor = new QCPItemLine(dualChannelPlot);
    ch2Cursor->start->setType(QCPItemPosition::ptAxisRectRatio);
    ch2Cursor->end->setType(QCPItemPosition::ptAxisRectRatio);
    ch2Cursor->start->setCoords(0, 0.4);
    ch2Cursor->end->setCoords(1, 0.4);
    ch2Cursor->setPen(QPen(Qt::red, 1.2, Qt::DashLine));
    ch2Cursor->setVisible(false);

    // *** 新增: CH2光标数值标签 ***
    ch2CursorLabel = new QCPItemText(dualChannelPlot);
    ch2CursorLabel->setPositionAlignment(Qt::AlignRight | Qt::AlignVCenter);
    ch2CursorLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
    ch2CursorLabel->position->setParentAnchor(ch2Cursor->end);
    ch2CursorLabel->setFont(QFont("Arial", 9, QFont::Bold));
    ch2CursorLabel->setColor(Qt::red);
    ch2CursorLabel->setBrush(QBrush(QColor(255, 255, 255, 200)));
    ch2CursorLabel->setPadding(QMargins(4, 2, 4, 2));
    ch2CursorLabel->setVisible(false);

    // 时间光标1 (黄色垂直线)
    timeCursor1 = new QCPItemLine(dualChannelPlot);
    timeCursor1->start->setType(QCPItemPosition::ptAxisRectRatio);
    timeCursor1->end->setType(QCPItemPosition::ptAxisRectRatio);
    timeCursor1->start->setCoords(0.3, 0);
    timeCursor1->end->setCoords(0.3, 1);
    timeCursor1->setPen(QPen(QColor(165, 179, 217), 1.2, Qt::DashLine));
    timeCursor1->setVisible(false);

    // *** 新增: 时间光标1数值标签 ***
    timeCursor1Label = new QCPItemText(dualChannelPlot);
    timeCursor1Label->setPositionAlignment(Qt::AlignTop | Qt::AlignHCenter);
    timeCursor1Label->position->setType(QCPItemPosition::ptAxisRectRatio);
    timeCursor1Label->position->setParentAnchor(timeCursor1->start);
    timeCursor1Label->setFont(QFont("Arial", 9, QFont::Bold));
    timeCursor1Label->setColor(QColor(155, 179, 217));
    timeCursor1Label->setBrush(QBrush(QColor(255, 255, 255, 200)));
    timeCursor1Label->setPadding(QMargins(4, 2, 4, 2));
    timeCursor1Label->setVisible(false);

    // 时间光标2 (绿色垂直线)
    timeCursor2 = new QCPItemLine(dualChannelPlot);
    timeCursor2->start->setType(QCPItemPosition::ptAxisRectRatio);
    timeCursor2->end->setType(QCPItemPosition::ptAxisRectRatio);
    timeCursor2->start->setCoords(0.7, 0);
    timeCursor2->end->setCoords(0.7, 1);
    timeCursor2->setPen(QPen(Qt::green, 1.2, Qt::DashLine));
    timeCursor2->setVisible(false);

    // *** 新增: 时间光标2数值标签 ***
    timeCursor2Label = new QCPItemText(dualChannelPlot);
    timeCursor2Label->setPositionAlignment(Qt::AlignTop | Qt::AlignHCenter);
    timeCursor2Label->position->setType(QCPItemPosition::ptAxisRectRatio);
    timeCursor2Label->position->setParentAnchor(timeCursor2->start);
    timeCursor2Label->setFont(QFont("Arial", 9, QFont::Bold));
    timeCursor2Label->setColor(Qt::green);
    timeCursor2Label->setBrush(QBrush(QColor(255, 255, 255, 200)));
    timeCursor2Label->setPadding(QMargins(4, 2, 4, 2));
    timeCursor2Label->setVisible(false);

    // *** 新增: ΔT差值标签(显示在两条时间光标中间) ***
    deltaTimeCursorLabel = new QCPItemText(dualChannelPlot);
    deltaTimeCursorLabel->setPositionAlignment(Qt::AlignBottom | Qt::AlignHCenter);
    deltaTimeCursorLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
    deltaTimeCursorLabel->setFont(QFont("Arial", 10, QFont::Bold));
    deltaTimeCursorLabel->setColor(QColor(255, 140, 0)); // 深橙色
    deltaTimeCursorLabel->setBrush(QBrush(QColor(255, 255, 200, 220))); // 淡黄色背景
    deltaTimeCursorLabel->setPadding(QMargins(6, 3, 6, 3));
    deltaTimeCursorLabel->setVisible(false);

    // *** 新增: ΔV差值标签(显示在两条电压光标中间) ***
    deltaVoltageCursorLabel = new QCPItemText(dualChannelPlot);
    deltaVoltageCursorLabel->setPositionAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    deltaVoltageCursorLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
    deltaVoltageCursorLabel->setFont(QFont("Arial", 10, QFont::Bold));
    deltaVoltageCursorLabel->setColor(QColor(255, 0, 255)); // 品红色
    deltaVoltageCursorLabel->setBrush(QBrush(QColor(255, 200, 255, 220))); // 淡紫色背景
    deltaVoltageCursorLabel->setPadding(QMargins(6, 3, 6, 3));
    deltaVoltageCursorLabel->setVisible(false);
}
















void MainWindow::setupDualChannelDisplay()
{
    dualChannelPlot = new QCustomPlot();
    dualChannelPlot->setMinimumHeight(500);

    // 1. 添加CH1/CH2图形（CH1默认显示，CH2按需显示）
    dualChannelPlot->addGraph(); // CH1 - 蓝色（原analogPlot颜色）
    dualChannelPlot->graph(0)->setPen(QPen(Qt::blue, 2));
    dualChannelPlot->graph(0)->setName("Channel 1");
    dualChannelPlot->addGraph(); // CH2 - 粉色
    dualChannelPlot->graph(1)->setPen(QPen(Qt::green, 2));
    dualChannelPlot->graph(1)->setName("Channel 2");

    // 2. 迁移原analogPlot的坐标轴配置
    dualChannelPlot->xAxis->setLabel("Time (ms)"); // 支持后续单位切换（如μs/s）
    dualChannelPlot->yAxis->setLabel("Amplitude (V)");
    // 原analogPlot的Y轴范围（-3.3~3.3V，关联yasuo函数的缩放计数）
    dualChannelPlot->yAxis->setRange(-3.3 - stretchCount, 3.3 + stretchCount);

    // 3. 迁移原analogPlot的交互功能
    //dualChannelPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
   // dualChannelPlot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical); // 拖拽缩放
   // dualChannelPlot->axisRect()->setRangeZoom(Qt::Horizontal | Qt::Vertical);

    // 4. 图例、标题（保持原风格）
    dualChannelPlot->legend->setVisible(true);
    dualChannelPlot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop|Qt::AlignRight);
    QCPTextElement *title = new QCPTextElement(dualChannelPlot, "Dual Channel Waveform");
    title->setFont(QFont("Arial", 12, QFont::Bold));
    dualChannelPlot->plotLayout()->insertRow(0);
    dualChannelPlot->plotLayout()->addElement(0, 0, title);

    // 5. 光标、鼠标事件（原analogPlot无光标，此处保留双通道原有光标功能）
    setupCursors();
    dualChannelPlot->installEventFilter(this);
}


// void MainWindow::updateDualChannelPlot()
// {
//     if (ch1TimeData.isEmpty()) return;

//     // CH1始终显示（主通道）
//     if (ch1EnableCheckBox->isChecked() && dualChannelPlot->graph(0)) {
//         dualChannelPlot->graph(0)->setData(ch1TimeData, ch1VoltageData);
//         dualChannelPlot->graph(0)->setVisible(true);
//     } else {
//         dualChannelPlot->graph(0)->setVisible(false);
//     }

//     // CH2跟随显示（从通道）
//     if (!ch2VoltageData.isEmpty() &&
//         ch2VoltageData.size() == ch1VoltageData.size() &&
//         ch2EnableCheckBox->isChecked() &&
//         dualChannelPlot->graph(1)) {
//         dualChannelPlot->graph(1)->setData(ch2TimeData, ch2VoltageData);
//         dualChannelPlot->graph(1)->setVisible(true);
//     } else {
//         dualChannelPlot->graph(1)->setVisible(false);
//     }

//     // 自动缩放（基于CH1范围）
//     dualChannelPlot->rescaleAxes();
//     dualChannelPlot->replot();
//     updateTriggerLevelIndicator();

//     // 更新光标读数
//     updateCursorReadings();
// }



bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == dualChannelPlot && cursorMode) {
        if (event->type() == QEvent::MouseMove) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            onMouseMove(mouseEvent);
            return true;
        }
        else if (event->type() == QEvent::MouseButtonPress) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            onMousePress(mouseEvent);
            return true;
        }
        else if (event->type() == QEvent::MouseButtonRelease) {
            onMouseRelease(static_cast<QMouseEvent*>(event));
            return true;
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::onMousePress(QMouseEvent *event)
{
    if (!cursorMode) return;

    QPointF pos = event->pos();
    double x = dualChannelPlot->xAxis->pixelToCoord(pos.x());
   // double y = dualChannelPlot->yAxis->pixelToCoord(pos.y());
    QCPRange yRange = dualChannelPlot->yAxis->range();
  //  double mouseY = dualChannelPlot->yAxis->pixelToCoord(pos.y()); // 鼠标对应的电压值
   double tolerance = 10.0;

    // 步骤1：计算CH1/CH2光标的当前电压值（比例→电压）
    double ch1Ratio = 1 - ch1Cursor->start->coords().y(); // 光标比例→绘图比例
    double ch1Voltage = ch1Ratio * yRange.size() + yRange.lower; // 比例→电压

    double ch2Ratio = 1 - ch2Cursor->start->coords().y();
    double ch2Voltage = ch2Ratio * yRange.size() + yRange.lower;

    // 步骤2：判断鼠标是否点击在某根光标上（用“屏幕像素差”判断，更准确）
    double ch1ScreenY = dualChannelPlot->yAxis->coordToPixel(ch1Voltage); // 光标→屏幕Y坐标
    double ch2ScreenY = dualChannelPlot->yAxis->coordToPixel(ch2Voltage);
    double mouseScreenY = pos.y(); // 鼠标屏幕Y坐标


    // 判断点击的是哪个光标(容差10像素)
    activeCursor = 0; // 先重置
    if (qAbs(mouseScreenY - ch1ScreenY) < tolerance) {
        activeCursor = 1; // 选中CH1
    } else if (qAbs(mouseScreenY - ch2ScreenY) < tolerance) {
        activeCursor = 2; // 选中CH2
    }
    // 检查电压光标
   // double ch1Y = ch1Cursor->start->coords().y() * dualChannelPlot->yAxis->range().size() +
    //               dualChannelPlot->yAxis->range().lower;
    // double ch2Y = ch2Cursor->start->coords().y() * dualChannelPlot->yAxis->range().size() +
    //               dualChannelPlot->yAxis->range().lower;



    // activeCursor = 0; // 先重置
    // if (qAbs(dualChannelPlot->yAxis->coordToPixel(y) -
    //          dualChannelPlot->yAxis->coordToPixel(ch1Y)) < tolerance) {
    //     activeCursor = 1; // CH1电压光标
    // }
    // else if (qAbs(dualChannelPlot->yAxis->coordToPixel(y) -
    //               dualChannelPlot->yAxis->coordToPixel(ch2Y)) < tolerance) {
    //     activeCursor = 2; // CH2电压光标
    // }

    // 检查时间光标
    double t1X = timeCursor1->start->coords().x() * dualChannelPlot->xAxis->range().size() +
                 dualChannelPlot->xAxis->range().lower;
    double t2X = timeCursor2->start->coords().x() * dualChannelPlot->xAxis->range().size() +
                 dualChannelPlot->xAxis->range().lower;

    if (qAbs(dualChannelPlot->xAxis->coordToPixel(x) -
             dualChannelPlot->xAxis->coordToPixel(t1X)) < tolerance) {
        activeCursor = 3; // 时间光标1
    }
    else if (qAbs(dualChannelPlot->xAxis->coordToPixel(x) -
                  dualChannelPlot->xAxis->coordToPixel(t2X)) < tolerance) {
        activeCursor = 4; // 时间光标2
    }

    lastMousePos = pos;
}

void MainWindow::onMouseMove(QMouseEvent *event)
{
    if (!cursorMode || activeCursor == 0) return;

    QPointF pos = event->pos();
    double x = dualChannelPlot->xAxis->pixelToCoord(pos.x());
   // double y = dualChannelPlot->yAxis->pixelToCoord(pos.y());
      QCPRange yRange = dualChannelPlot->yAxis->range();
    double plotY = dualChannelPlot->yAxis->pixelToCoord(pos.y()); // 鼠标对应的电压值
    double yRatio = (plotY - yRange.lower) / yRange.size(); // 电压值→比例（0~1）
    yRatio = 1 - yRatio; // 反转比例：适配屏幕Y轴向下、绘图Y轴向上的差异
    yRatio = qBound(0.0, yRatio, 1.0); // 限制范围：避免超出0~1
    // 计算归一化坐标
    QCPRange xRange = dualChannelPlot->xAxis->range();
    //QCPRange yRange = dualChannelPlot->yAxis->range();
    double xRatio = (x - xRange.lower) / xRange.size();
   // double yRatio = (y - yRange.lower) / yRange.size();

    //double yRatio = (y - yRange.lower) / yRange.size();
   // double plotY = dualChannelPlot->yAxis->pixelToCoord(pos.y()); // 鼠标对应的电压值


    yRatio = qBound(0.0, yRatio, 1.0); // 限制在0~1之间，避免光标超出图框

    // 限制范围
    xRatio = qBound(0.0, xRatio, 1.0);
    yRatio = qBound(0.0, yRatio, 1.0);

    // 移动对应的光标
    switch (activeCursor) {
    case 1: // CH1电压光标
        ch1Cursor->start->setCoords(0, yRatio);
        ch1Cursor->end->setCoords(1, yRatio);
        break;
    case 2: // CH2电压光标
        ch2Cursor->start->setCoords(0, yRatio);
        ch2Cursor->end->setCoords(1, yRatio);
        break;
    case 3: // 时间光标1
        timeCursor1->start->setCoords(xRatio, 0);
        timeCursor1->end->setCoords(xRatio, 1);
        break;
    case 4: // 时间光标2
        timeCursor2->start->setCoords(xRatio, 0);
        timeCursor2->end->setCoords(xRatio, 1);
        break;
    }

    dualChannelPlot->replot();
    updateCursorReadings();
    lastMousePos = pos;
}

void MainWindow::onMouseRelease(QMouseEvent *event)
{
    Q_UNUSED(event);
    activeCursor = 0;
}

void MainWindow::updateCursorReadings()
{
    if (!cursorMode) return;

    QCPRange xRange = dualChannelPlot->xAxis->range();
    QCPRange yRange = dualChannelPlot->yAxis->range();

    // 关键：将光标存储的"反转后比例"还原为"绘图坐标系原始比例"
    double ch1ReversedRatio = ch1Cursor->start->coords().y();
    double ch1OriginalRatio = 1 - ch1ReversedRatio;
    double ch1Voltage = ch1OriginalRatio * yRange.size() + yRange.lower;

    double ch2ReversedRatio = ch2Cursor->start->coords().y();
    double ch2OriginalRatio = 1 - ch2ReversedRatio;
    double ch2Voltage = ch2OriginalRatio * yRange.size() + yRange.lower;

    // 时间光标读数
    double time1 = timeCursor1->start->coords().x() * xRange.size() + xRange.lower;
    double time2 = timeCursor2->start->coords().x() * xRange.size() + xRange.lower;

    // *** 获取X轴单位 ***
    QString xAxisLabel = dualChannelPlot->xAxis->label();
    QString timeUnit;

    if (xAxisLabel.contains("μs")) {
        timeUnit = "μs";
    } else if (xAxisLabel.contains("ms")) {
        timeUnit = "ms";
    } else {
        timeUnit = "s";
    }

    // *** 更新CH1光标标签(显示在蓝色水平线右侧) ***
    if (ch1CursorLabel) {
        ch1CursorLabel->setText(QString("CH1: %1V").arg(ch1Voltage, 0, 'f', 3));
        ch1CursorLabel->position->setCoords(0.98, ch1Cursor->start->coords().y()); // 右侧对齐
        ch1CursorLabel->setVisible(ch1Cursor->visible());
    }

    // *** 更新CH2光标标签(显示在红色水平线右侧) ***
    if (ch2CursorLabel) {
        ch2CursorLabel->setText(QString("CH2: %1V").arg(ch2Voltage, 0, 'f', 3));
        ch2CursorLabel->position->setCoords(0.98, ch2Cursor->start->coords().y());
        ch2CursorLabel->setVisible(ch2Cursor->visible());
    }

    // *** 更新时间光标1标签(显示在黄色垂直线顶部) ***
    if (timeCursor1Label) {
        timeCursor1Label->setText(QString("T1: %1%2").arg(time1, 0, 'f', 3).arg(timeUnit));
        timeCursor1Label->position->setCoords(timeCursor1->start->coords().x(), 0.02); // 顶部对齐
        timeCursor1Label->setVisible(timeCursor1->visible());
    }

    // *** 更新时间光标2标签(显示在绿色垂直线顶部) ***
    if (timeCursor2Label) {
        timeCursor2Label->setText(QString("T2: %1%2").arg(time2, 0, 'f', 3).arg(timeUnit));
        timeCursor2Label->position->setCoords(timeCursor2->start->coords().x(), 0.02);
        timeCursor2Label->setVisible(timeCursor2->visible());
    }

    // *** 更新ΔT差值标签(显示在两条时间光标中间偏下位置) ***
    if (deltaTimeCursorLabel) {
        double deltaT = qAbs(time2 - time1);
        double midX = (timeCursor1->start->coords().x() + timeCursor2->start->coords().x()) / 2.0;

        deltaTimeCursorLabel->setText(QString("ΔT: %1%2").arg(deltaT, 0, 'f', 3).arg(timeUnit));
        deltaTimeCursorLabel->position->setCoords(midX, 0.95); // 底部中间
        deltaTimeCursorLabel->setVisible(timeCursor1->visible() && timeCursor2->visible());
    }

    // *** 更新ΔV差值标签(显示在两条电压光标中间偏左位置) ***
    if (deltaVoltageCursorLabel) {
        double deltaV = qAbs(ch2Voltage - ch1Voltage);
        double midY = (ch1Cursor->start->coords().y() + ch2Cursor->start->coords().y()) / 2.0;

        deltaVoltageCursorLabel->setText(QString("ΔV: %1V").arg(deltaV, 0, 'f', 3));
        deltaVoltageCursorLabel->position->setCoords(0.02, midY); // 左侧中间
        deltaVoltageCursorLabel->setVisible(ch1Cursor->visible() && ch2Cursor->visible());
    }

    // *** 保留原来的底部读数标签(可选,如果不需要可删除) ***
    // 计算频率：基于原时间差ΔT（需确保time2 - time1为周期值，若为其他时间差需调整逻辑）
    double period = qAbs(time2 - time1);  // 周期（单位与timeUnit一致，如s、ms等）
    double frequency = 0.0;
    // 避免除以0，当周期大于0时才计算频率
    if (period > 1e-9)  // 阈值可根据实际精度需求调整，防止极小值导致频率异常
    {
        // 根据时间单位转换频率单位（确保频率单位与周期单位匹配）
        if (timeUnit == "s")
            frequency = 1.0 / period;  // 周期单位为秒 → 频率单位为Hz
        else if (timeUnit == "ms")
            frequency = 1000.0 / period;  // 周期单位为毫秒 → 频率单位为Hz（1ms=0.001s）
        else if (timeUnit == "μs")
            frequency = 1000000.0 / period;  // 周期单位为微秒 → 频率单位为Hz
        else
            frequency = 1.0 / period;  // 其他未定义单位，默认按秒计算（需根据实际补充）
    }

    // 显示频率（保留3位小数）和电压差
    timeDeltaLabel->setText(QString("频率: %1 Hz").arg(frequency, 0, 'f', 3));  // ΔT已改为频率，单位统一为Hz
    voltageDeltaLabel->setText(QString("ΔV: %1 V").arg(qAbs(ch2Voltage - ch1Voltage), 0, 'f', 3));
    // // *** 保留原来的底部读数标签(可选,如果不需要可删除) ***
    // timeDeltaLabel->setText(QString("ΔT: %1 %2").arg(qAbs(time2 - time1), 0, 'f', 3).arg(timeUnit));
    // voltageDeltaLabel->setText(QString("ΔV: %1 V").arg(qAbs(ch2Voltage - ch1Voltage), 0, 'f', 3));
}

// void MainWindow::updateCursorReadings()
// {
//     if (!cursorMode) return;
//     QCPRange xRange = dualChannelPlot->xAxis->range();
//     QCPRange yRange = dualChannelPlot->yAxis->range();

//     // 关键：将光标存储的"反转后比例"还原为"绘图坐标系原始比例"
//     double ch1ReversedRatio = ch1Cursor->start->coords().y(); // 光标存储的是反转后的比例
//     double ch1OriginalRatio = 1 - ch1ReversedRatio; // 还原为原始比例
//     double ch1Voltage = ch1OriginalRatio * yRange.size() + yRange.lower; // 计算正确电压

//     double ch2ReversedRatio = ch2Cursor->start->coords().y();
//     double ch2OriginalRatio = 1 - ch2ReversedRatio;
//     double ch2Voltage = ch2OriginalRatio * yRange.size() + yRange.lower;

//     // 时间光标读数（无需反转,X轴方向一致）
//     double time1 = timeCursor1->start->coords().x() * xRange.size() + xRange.lower;
//     double time2 = timeCursor2->start->coords().x() * xRange.size() + xRange.lower;

//     // *** 核心修改：根据X轴标签动态调整时间单位 ***
//     QString xAxisLabel = dualChannelPlot->xAxis->label(); // 获取当前X轴标签
//     QString timeUnit;

//     if (xAxisLabel.contains("μs")) {
//         timeUnit = "μs"; // 微秒
//     } else if (xAxisLabel.contains("ms")) {
//         timeUnit = "ms"; // 毫秒
//     } else {
//         timeUnit = "s";  // 秒
//     }

//     // 更新读数标签(单位自动适配)
//     timeDeltaLabel->setText(QString("ΔT: %1 %2")
//                                 .arg(qAbs(time2 - time1), 0, 'f', 3)
//                                 .arg(timeUnit));
//     voltageDeltaLabel->setText(QString("ΔV: %1 V")
//                                    .arg(qAbs(ch2Voltage - ch1Voltage), 0, 'f', 3));
// }







void MainWindow::onAcquisitionModeChanged(const QString &mode)
{
    qDebug() << "Acquisition mode changed to:" << mode;

  //  isUSB3Mode = mode.contains("STREAM");

   // if (isUSB3Mode) {
       // qDebug() << "Switching to USB3.0 Stream mode";

        // 禁用触发设置(流模式不使用触发)
        // if (triggerModeCombo) {
        //     triggerModeCombo->setEnabled(false);
        //     triggerLevelSpinBox->setEnabled(false);
        // }

        // 初始化USB3.0接口
       /* if (!usb3Interface) {
            usb3Interface = new USB3Interface(this);

            connect(usb3Interface, &USB3Interface::streamDataReady,
                    this, []() {
                        // 数据就绪，界面会在updateDisplay中自动更新
                    });

            connect(usb3Interface, &USB3Interface::errorOccurred,
                    this, [this](const QString& error) {
                        QMessageBox::critical(this, "USB3.0 Error", error);
                        // 自动切换回Buffer模式
                        acquisitionModeCombo->setCurrentText("BUFFER");
                    });

            connect(usb3Interface, &USB3Interface::connectionChanged,
                    this, [](bool connected) {
                        qDebug() << "USB3.0 connection status:" << connected;
                    });
        }

        // 尝试初始化USB设备
        if (usb3Interface && !usb3Interface->isDeviceConnected()) {
            if (!usb3Interface->initUSB3()) {
                QMessageBox::warning(this, "USB3.0 Warning",
                                     "Failed to initialize USB3.0 interface!\n"
                                     "Device may not be connected.\n"
                                     "You can still switch to this mode, but acquisition will fail.");
            } else {
                QMessageBox::information(this, "USB3.0 Ready",
                                         "USB3.0 interface initialized successfully!");
            }
        }

    } *///else {
        qDebug() << "Switching to Buffer mode (Ethernet)";

        // 启用触发设置
        if (triggerModeCombo) {
            triggerModeCombo->setEnabled(true);
            triggerLevelSpinBox->setEnabled(true);
        }



    // 更新状态栏
    updateStatusBar();
    updateTriggerLevelIndicator();
}

// bool MainWindow::startUSB3StreamMode()
// {
//     qDebug() << "=== Starting USB3.0 Stream Mode ===";

//     if (!usb3Interface) {
//         usb3Interface = new USB3Interface(this);

//         // 连接USB数据信号
//         connect(usb3Interface, &USB3Interface::dataReady,
//                 this, [this]() {
//                     // USB数据就绪,触发界面更新
//                     updateDisplay();
//                 });

//         connect(usb3Interface, &USB3Interface::errorOccurred,
//                 this, [this](const QString &error) {
//                     QMessageBox::critical(this, "USB3.0 Error", error);
//                     stopAcquisition();
//                 });
//     }

//     if (!usb3Interface->initUSB3()) {
//         QMessageBox::critical(this, "USB3.0 Error",
//                               "Failed to initialize USB3.0 interface!\n"
//                               "Please check:\n"
//                               "1. USB device is connected\n"
//                               "2. Correct drivers installed\n"
//                               "3. Device permissions (Linux)");
//         return false;
//     }

//     int sampleRate = sampleRateSpinBox->value();
//     int bufferSize = bufferSizeSpinBox->value();

//     if (!usb3Interface->startContinuousAcquisition(sampleRate, bufferSize)) {
//         QMessageBox::critical(this, "Error", "Failed to start USB3.0 streaming!");
//         return false;
//     }

//     isAcquiring = true;
//     isUSB3Mode = true;
//     startAnalogButton->setEnabled(false);
//     stopAnalogButton->setEnabled(true);

//     qDebug() << "USB3.0 Stream Mode started successfully";
//     qDebug() << "  Sample Rate:" << sampleRate << "Hz";
//     qDebug() << "  Buffer Size:" << bufferSize << "samples";
//     qDebug() << "  Expected throughput:" << (sampleRate * 4 / 1024.0 / 1024.0) << "MB/s";

//     return true;
// }


bool MainWindow::startBufferMode()
{
    qDebug() << "=== Starting Buffer Mode (UDP with Pre-trigger & Level Trigger) ===";

    int sampleRate = sampleRateSpinBox->value();
    int bufferSize = bufferSizeSpinBox->value();
    // 2. 恢复预触发样本数计算（原第二个代码未定义的变量）
    //  int preTriggerPercent = currentTriggerConfig.preTriggerPercent;
     // preTriggerSamples = (bufferSize * preTriggerPercent) / 100;
      postTriggerSamples = bufferSize - preTriggerSamples;
    // 读取触发配置
    QString triggerMode = currentTriggerConfig.mode;
    double triggerLevel = currentTriggerConfig.level;
 qDebug() << "触发电平"<<triggerLevel;
    int preTriggerPercent = currentTriggerConfig.preTriggerPercent;

    // 计算预触发样本数
  //  int preTriggerSamples = (bufferSize * preTriggerPercent) / 100;
  //  int postTriggerSamples = bufferSize - preTriggerSamples;

    // 转换触发参数
   // quint16 triggerLevelADC = static_cast<quint16>(triggerLevel +2.3)*65535/4.6;
    quint16 triggerLevelADC =(triggerLevel +2.3)*65535/4.6;
     qDebug() << "触发电平"<<triggerLevelADC;
    quint8 triggerModeCode = 0;
    if (triggerMode == "Rising Edge") triggerModeCode = 1;
    else if (triggerMode == "Falling Edge") triggerModeCode = 2;
    else if (triggerMode == "Level") triggerModeCode = 3;

    qDebug() << "Buffer Mode Configuration:";
  //  qDebug() << "  Sample Rate:" << sampleRate << "Hz";
  //  qDebug() << "  Buffer Size:" << bufferSize << "samples";
    qDebug() << "  Trigger Mode:" << triggerMode << "(code:" << triggerModeCode << ")";
    qDebug() << "  Trigger Level:" << triggerLevel << "V (ADC:" << triggerLevelADC << ")";
    qDebug() << "  Pre-trigger:" << preTriggerSamples << "samples (" << preTriggerPercent << "%)";
    qDebug() << "  Post-trigger:" << postTriggerSamples << "samples";
//myslef = new EthernetCommunication(this);
  ethComm-> mshujv.chufadianping =triggerLevelADC;
    //    qDebug() << "  触发电平" <<triggerLevelADC;
    QVariantMap config;
    config["mode"] = "buffer";
 //   config["bufferSize"] = bufferSize;
  //  config["triggerMode"] = triggerModeCode;
    config["sampleRate"] = sampleRate;          // 恢复采样率配置
     config["bufferSize"] = bufferSize;          // 恢复缓冲区大小配置
     config["triggerMode"] = triggerModeCode;    // 原有触发模式
     config["triggerLevel"] = triggerLevelADC;   // 原有触发电平
    config["triggerLevel"] = triggerLevelADC;
    config["triggerChannel"] = 0;  // Buffer模式固定CH1
    config["preTriggerSamples"] = preTriggerSamples;
    config["postTriggerSamples"] = postTriggerSamples;
    config["triggerTimeout"] = 5000;  // 5秒超时

    if (ethComm->startAcquisition(config)) {
        isAcquiring = true;
      //  isUSB3Mode = false;
       // startAnalogButton->setEnabled(false);
      //  stopAnalogButton->setEnabled(true);

        // 更新状态显示
        QString status = (triggerMode == "Free Run") ? "Running" :
                             QString("Waiting (Level: %1V, Pre: %2%)")
                                 .arg(triggerLevel, 0, 'f', 2).arg(preTriggerPercent);
        updateTriggerStatusUI(status);
        triggerStatusLabel->setStyleSheet("color: blue; font-weight: bold; border: 1px solid blue;");

        qDebug() << "Buffer Mode started successfully";
        return true;
    }

    updateTriggerStatusUI("ERROR");
    QMessageBox::warning(this, "Error", "Failed to start Buffer Mode!");
    return false;
}

// ========== Stream模式(USB3.0,含预触发+双通道电平触发) ==========
bool MainWindow::startUSB3StreamMode()
{
    qDebug() << "=== Starting USB3.0 Stream Mode (Real-time) ===";

   /* if (!usb3Interface) {
        usb3Interface = new USB3Interface(this);
        setupConnections();  // 连接信号
    }

    if (!usb3Interface->initUSB3()) {
        QMessageBox::critical(this, "USB3.0 Error", "Failed to initialize USB3.0!");
        return false;
    }*/

  //  int sampleRate = sampleRateSpinBox->value();
   // int bufferSize = bufferSizeSpinBox->value();

    // *** 配置上位机触发 ***
   /* usb3Interface->setTriggerConfig(
        currentTriggerConfig.mode,
        currentTriggerConfig.level,
        currentTriggerConfig.channel,
        currentTriggerConfig.preTriggerPercent
        );*/

    // *** 启动流式采样 ***
 /*   if (!usb3Interface->startContinuousAcquisition(sampleRate, bufferSize)) {
        QMessageBox::critical(this, "Error", "Failed to start streaming!");
        return false;
    }*/

    isAcquiring = true;
  // isUSB3Mode = true;
    //startAnalogButton->setEnabled(false);
  //  stopAnalogButton->setEnabled(true);

    QString status = (currentTriggerConfig.mode == "Free Run") ? "Streaming" :
                         QString("Streaming (Trigger: %1, CH%2)")
                             .arg(currentTriggerConfig.mode).arg(currentTriggerConfig.channel + 1);
    updateTriggerStatusUI(status);

    qDebug() << "USB3.0 real-time streaming started (FPGA→PC continuous flow)";
    return true;
}
// 2. Buffer模式启动(以太网)
// bool MainWindow::startBufferMode()
// {
//     qDebug() << "=== Starting Buffer Mode (Ethernet) ===";

//     int sampleRate = sampleRateSpinBox->value();
//     int bufferSize = bufferSizeSpinBox->value();
//     QString triggerMode = triggerModeCombo->currentText();
//     double triggerLevel = triggerLevelSpinBox->value();

//     // 转换触发参数
//     quint16 triggerLevelADC = static_cast<quint16>((triggerLevel + 10.0) * 65535.0 / 20.0);
//     quint8 triggerModeCode = 0;
//     if (triggerMode == "Rising Edge") triggerModeCode = 1;
//     else if (triggerMode == "Falling Edge") triggerModeCode = 2;
//     else if (triggerMode == "Level") triggerModeCode = 3;

//     QVariantMap config;
//     config["mode"] = "buffer";
//     config["sampleRate"] = sampleRate;
//     config["bufferSize"] = bufferSize;
//     config["triggerMode"] = triggerModeCode;
//     config["triggerLevel"] = triggerLevelADC;
//     config["triggerChannel"] = 0;
//     config["preTriggerSamples"] = bufferSize / 10;
//     config["postTriggerSamples"] = bufferSize * 9 / 10;

//     if (ethComm->startAcquisition(config)) {
//         isAcquiring = true;
//         isUSB3Mode = false;
//         startAnalogButton->setEnabled(false);
//         stopAnalogButton->setEnabled(true);

//         updateTriggerStatusUI("WAITING");

//         qDebug() << "Buffer Mode started successfully";
//         return true;
//     }

//     return false;
// }
// bool MainWindow::startBufferMode()
// {
//     qDebug() << "=== Starting Buffer Mode (Ethernet with Trigger Level) ===";

//     int sampleRate = sampleRateSpinBox->value();
//     int bufferSize = bufferSizeSpinBox->value();
//     QString triggerMode = triggerModeCombo->currentText();
//     double triggerLevel = triggerLevelSpinBox->value();

//     // 转换触发电平为ADC码值（仅在Buffer模式下使用）
//     quint16 triggerLevelADC = static_cast<quint16>((triggerLevel + 10.0) * 65535.0 / 20.0);
//     quint8 triggerModeCode = 0;
//     if (triggerMode == "Rising Edge") triggerModeCode = 1;
//     else if (triggerMode == "Falling Edge") triggerModeCode = 2;
//     else if (triggerMode == "Level") triggerModeCode = 3;

//     QVariantMap config;
//     config["mode"] = "buffer";
//     config["sampleRate"] = sampleRate;
//     config["bufferSize"] = bufferSize;
//     config["triggerMode"] = triggerModeCode;
//     config["triggerLevel"] = triggerLevelADC;  // 传递触发电平
//     config["triggerChannel"] = 0;
//     config["preTriggerSamples"] = bufferSize / 10;  // 10%预触发
//     config["postTriggerSamples"] = bufferSize * 9 / 10;  // 90%后触发

//     // 显示触发电平信息
//     qDebug() << "Trigger Level Configuration:";
//     qDebug() << "  Trigger Mode:" << triggerMode;
//     qDebug() << "  Trigger Level:" << triggerLevel << "V (" << triggerLevelADC << " ADC)";

//     if (ethComm->startAcquisition(config)) {
//         isAcquiring = true;
//         isUSB3Mode = false;
//         startAnalogButton->setEnabled(false);
//         stopAnalogButton->setEnabled(true);

//         // 更新触发状态为等待触发（显示触发电平模式）
//         QString status = QString("WAITING (Level: %1V)").arg(triggerLevel);
//         updateTriggerStatusUI(status);
//         triggerStatusLabel->setStyleSheet("color: blue; font-weight: bold;");

//         qDebug() << "Buffer Mode started successfully";
//         return true;
//     }

//     updateTriggerStatusUI("ERROR");
//     triggerStatusLabel->setStyleSheet("color: red; font-weight: bold;");
//     QMessageBox::warning(this, "Error", "Failed to start acquisition!");
//     return false;
// }




// 3. 键盘事件处理
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // 处理快捷键
    switch (event->key()) {
    case Qt::Key_Space:
        // 空格键: 开始/停止采集
        // if (isAcquiring) {
        //   //  stopAcquisition();
        // } else {
            startAcquisition();
       // }
        break;

    case Qt::Key_C:
        // Ctrl+C: 切换光标模式
        if (event->modifiers() & Qt::ControlModifier) {
            cursorMode = !cursorMode;
            if (ch1Cursor) ch1Cursor->setVisible(cursorMode);
            if (ch2Cursor) ch2Cursor->setVisible(cursorMode);
            if (timeCursor1) timeCursor1->setVisible(cursorMode);
            if (timeCursor2) timeCursor2->setVisible(cursorMode);
            if (dualChannelPlot) dualChannelPlot->replot();

            qDebug() << "Cursor mode:" << (cursorMode ? "ON" : "OFF");
        }
        break;

    case Qt::Key_S:
        // Ctrl+S: 保存数据
        if (event->modifiers() & Qt::ControlModifier) {
            exportDataToCSV();
        }
        break;

    case Qt::Key_R:
        // R键: 重置显示
        if (dualChannelPlot) {
            dualChannelPlot->rescaleAxes();
            dualChannelPlot->replot();
        }
        qDebug() << "Display reset";
        break;

    case Qt::Key_1:
        // 数字键1: 切换CH1显示
        if (ch1EnableCheckBox) {
            ch1EnableCheckBox->setChecked(!ch1EnableCheckBox->isChecked());
        }
        break;

    case Qt::Key_2:
        // 数字键2: 切换CH2显示
        if (ch2EnableCheckBox) {
            ch2EnableCheckBox->setChecked(!ch2EnableCheckBox->isChecked());
        }
        break;

    default:
        // 其他键交给父类处理
        QMainWindow::keyPressEvent(event);
        break;
    }
}

// 4. CSV导出功能
void MainWindow::exportDataToCSV()
{
    // 检查是否有数据可导出
    if (ch1VoltageData.isEmpty() ) {
        QMessageBox::warning(this, "Export Error",
                             "No data to export! Please start acquisition first.");
        return;
    }

    // *** 关键修改1: 固定保存目录 ***
    QString saveDir = "D:/Desktop/BOXINGSHUJV";

    // 检查目录是否存在,不存在则创建
    QDir dir(saveDir);
    if (!dir.exists()) {
        if (!dir.mkpath(saveDir)) {
            QMessageBox::critical(this, "Export Error",
                                  QString("Cannot create directory: %1\n"
                                          "Please check disk permissions!").arg(saveDir));
            return;
        }
    }

    // *** 关键修改2: 自动生成文件名(时间戳) ***
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
  //  QString mode = isUSB3Mode ? "Stream" : "Buffer";
    QString filename = QString("Waveform_%1_%2.csv").arg("").arg(timestamp);
    QString fullPath = dir.filePath(filename);

    // *** 可选: 如果需要用户确认文件名,取消下面的注释 ***
    // fullPath = QFileDialog::getSaveFileName(this,
    //     "Export Data", fullPath, "CSV Files (*.csv)");
    // if (fullPath.isEmpty()) return;  // 用户取消

    // 打开文件写入
    QFile file(fullPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Export Error",
                              QString("Cannot open file for writing:\n%1\n\n"
                                      "Error: %2").arg(fullPath).arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
 //   out.setCodec("UTF-8");  // 设置UTF-8编码支持中文路径

    // *** 写入CSV表头(包含元数据) ***
    out << "# FPGA Signal Acquisition Data Export\n";
    out << "# Export Time: " << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss") << "\n";
   // out << "# Acquisition Mode: " << (isUSB3Mode ? "USB3.0 Stream" : "Ethernet Buffer") << "\n";
    out << "# Sample Rate: " << sampleRateSpinBox->value() << " Hz\n";
    out << "# Trigger Mode: " << triggerModeCombo->currentText() << "\n";
    out << "# Trigger Level: " << triggerLevelSpinBox->value() << " V\n";
    out << "#\n";

    // *** 写入数据表头 ***
    if (!ch2VoltageData.isEmpty() && ch2VoltageData.size() == ch1VoltageData.size()) {
        // 双通道数据
        out << "Index,Time(s),CH1_Voltage(V),CH2_Voltage(V)\n";

        int dataSize = ch1VoltageData.size();
        for (int i = 0; i < dataSize; ++i) {
            out << i << ","
                << QString::number(ch1TimeData[i], 'f', 9) << ","  // 9位小数精度
                << QString::number(ch1VoltageData[i], 'f', 6) << ","
                << QString::number(ch2VoltageData[i], 'f', 6) << "\n";
        }

        qDebug() << "Exported dual-channel data:" << dataSize << "samples";

    } else if (!ch1VoltageData.isEmpty()) {
        // 单通道CH1数据
        out << "Index,Time(s),CH1_Voltage(V)\n";

        int dataSize = ch1VoltageData.size();
        for (int i = 0; i < dataSize; ++i) {
            out << i << ","
                << QString::number(ch1TimeData[i], 'f', 9) << ","
                << QString::number(ch1VoltageData[i], 'f', 6) << "\n";
        }

        qDebug() << "Exported single-channel CH1 data:" << dataSize << "samples";

    }
    file.close();

    // *** 成功提示(显示完整路径) ***
    QMessageBox::information(this, "Export Success",
                             QString("Data exported successfully!\n\n"
                                     "File: %1\n"
                                     "Samples: %2\n"
                                     "Size: %3 KB\n\n"
                                     "Tip: Press Ctrl+S for quick export")
                                 .arg(fullPath)
                                 .arg(ch1VoltageData.size())
                                 .arg(file.size() / 1024.0, 0, 'f', 2));

    // *** 可选: 自动打开文件所在目录 ***
    // QDesktopServices::openUrl(QUrl::fromLocalFile(saveDir));

    qDebug() << "CSV exported to:" << fullPath;
}

// void MainWindow::updateDigitalSignalPlot()
// {
//     if (!digitalPlot || !protocolAnalyzer) {
//         qDebug() << "updateDigitalSignalPlot: Missing digitalPlot or protocolAnalyzer";
//         return;
//     }

//     // 1. 获取数字信号数据
//     auto digitalTimeData = protocolAnalyzer->getTimeData();
//     auto multiChannelData = protocolAnalyzer->getMultiChannelData();
//     auto channelConfigs = protocolAnalyzer->getChannelConfigs();

//     // 2. 校验数据有效性
//     if (digitalTimeData.isEmpty() || multiChannelData.isEmpty()) {
//         qDebug() << "No digital data to plot: timeSize=" << digitalTimeData.size()
//         << ", channelCount=" << multiChannelData.size();
//         return;
//     }

//     // 3. 更新每个通道的数字波形
//     for (int ch = 0; ch < multiChannelData.size() && ch < digitalGraphs.size(); ++ch) {
//         if (ch >= channelConfigs.size() || !channelConfigs[ch].enabled) {
//             digitalGraphs[ch]->setVisible(false);
//             continue;
//         }

//         const QVector<double>& channelData = multiChannelData[ch];
//         if (digitalTimeData.size() != channelData.size()) {
//             qDebug() << "Digital channel" << ch << "data size mismatch: time=" << digitalTimeData.size()
//             << ", data=" << channelData.size();
//             digitalGraphs[ch]->setVisible(false);
//             continue;
//         }

//         // 设置通道数据与样式
//         digitalGraphs[ch]->setData(digitalTimeData, channelData);
//         digitalGraphs[ch]->setPen(QPen(channelConfigs[ch].color, 2));
//         digitalGraphs[ch]->setLineStyle(QCPGraph::lsStepLeft); // 数字信号用阶梯线
//         digitalGraphs[ch]->setVisible(channelCheckBoxes[ch]->isChecked());
//     }

//     // 4. 调整坐标轴范围
//     double minTime = *std::min_element(digitalTimeData.begin(), digitalTimeData.end());
//     double maxTime = *std::max_element(digitalTimeData.begin(), digitalTimeData.end());
//     double timeMargin = (maxTime - minTime) * 0.02; // 2%边距

//     digitalPlot->xAxis->setRange(minTime - timeMargin, maxTime + timeMargin);
//     digitalPlot->xAxis->setLabel("Time (s)");
//     digitalPlot->yAxis->setRange(-1, 32); // 适配8个通道（每个通道4V间隔）
//     digitalPlot->yAxis->setLabel("Signal Level (V)");

//     // 5. 刷新图表
//     digitalPlot->replot();
//     qDebug() << "Digital plot updated: time range [" << minTime << "," << maxTime << "]s";
// }
// void MainWindow::displayStreamingTriggerMarker(int triggerPos)
// {
//     if (!dualChannelPlot || ch1TimeData.isEmpty()) return;

//     // 清除旧标记
//     for (int i = dualChannelPlot->itemCount() - 1; i >= 0; --i) {
//         QCPAbstractItem* item = dualChannelPlot->item(i);
//         if (item->objectName() == "streaming_trigger") {
//             dualChannelPlot->removeItem(i);
//         }
//     }

//     // 触发点在显示窗口内才绘制
//     if (triggerPos >= 0 && triggerPos < ch1TimeData.size()) {
//         QCPItemLine *marker = new QCPItemLine(dualChannelPlot);
//         marker->setObjectName("streaming_trigger");
//         marker->start->setCoords(ch1TimeData[triggerPos], dualChannelPlot->yAxis->range().lower);
//         marker->end->setCoords(ch1TimeData[triggerPos], dualChannelPlot->yAxis->range().upper);
//         marker->setPen(QPen(Qt::green, 2, Qt::DashLine));

//         dualChannelPlot->replot();
//     }
// }

void MainWindow::displayStreamingTriggerMarker(int triggerPos)
{
    if (!dualChannelPlot || ch1TimeData.isEmpty()) return;

    // 清除旧标记
    for (int i = dualChannelPlot->itemCount() - 1; i >= 0; --i) {
        QCPAbstractItem* item = dualChannelPlot->item(i);
        if (item->objectName() == "streaming_trigger") {
            dualChannelPlot->removeItem(i);
        }
    }

    // 触发点在显示窗口内才绘制
    if (triggerPos >= 0 && triggerPos < ch1TimeData.size()) {
        QCPItemLine *marker = new QCPItemLine(dualChannelPlot);
        marker->setObjectName("streaming_trigger");
        marker->start->setCoords(ch1TimeData[triggerPos], dualChannelPlot->yAxis->range().lower);
        marker->end->setCoords(ch1TimeData[triggerPos], dualChannelPlot->yAxis->range().upper);
        marker->setPen(QPen(Qt::green, 2, Qt::DashLine));

        dualChannelPlot->replot();
    }
}




void MainWindow::setupDigitalMeasurementTab()
{
    digitalMeasurementTab = new QWidget();
    tabWidget->addTab(digitalMeasurementTab, "Digital Measurement");

    QHBoxLayout *mainLayout = new QHBoxLayout(digitalMeasurementTab);

    // ========== 左侧控制面板 ==========
    QWidget *controlPanel = new QWidget();
    controlPanel->setMaximumWidth(700);
    QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);

    // ===== 测量配置组 =====
    QGroupBox *measureGroup = new QGroupBox("Signal Measurement");
    QGridLayout *measureLayout = new QGridLayout(measureGroup);

    measureLayout->addWidget(new QLabel("周期性数字信号"), 0, 0, 1, 2);
    startAnalogButton = new QPushButton("Start");

    controlLayout->addWidget(measureGroup);
 controlLayout->addWidget(startAnalogButton);
    // ===== 测量结果显示组 =====
    QGroupBox *resultGroup = new QGroupBox("Measurement Results");
    QGridLayout *resultLayout = new QGridLayout(resultGroup);

    // 频率
    resultLayout->addWidget(new QLabel("Frequency:"), 0, 0);
    freqLabel = new QLabel("--- Hz");
    freqLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 14pt; "
                             "font-weight: bold; color: blue; }");
    resultLayout->addWidget(freqLabel, 0, 1);

    // 周期
    resultLayout->addWidget(new QLabel("Period:"), 1, 0);
    periodLabel = new QLabel("--- ms");
    periodLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 12pt; }");
    resultLayout->addWidget(periodLabel, 1, 1);

    // 占空比
    resultLayout->addWidget(new QLabel("Duty Cycle:"), 2, 0);
    dutyLabel = new QLabel("--- %");
    dutyLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 12pt; "
                             "color: green; }");
    resultLayout->addWidget(dutyLabel, 2, 1);

    // 高电平时间
    resultLayout->addWidget(new QLabel("High Time:"), 3, 0);
    highTimeLabel = new QLabel("--- ms");
    highTimeLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 11pt; }");
    resultLayout->addWidget(highTimeLabel, 3, 1);

    // 低电平时间
    resultLayout->addWidget(new QLabel("Low Time:"), 4, 0);
    lowTimeLabel = new QLabel("--- ms");
    lowTimeLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 11pt; }");
    resultLayout->addWidget(lowTimeLabel, 4, 1);

    // 01序列显示
    resultLayout->addWidget(new QLabel("Bit Sequence:"), 5, 0);
    bitSequenceLabel = new QLabel("---");
    bitSequenceLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 11pt; "
                                    "color: darkblue; font-weight: bold; }");
    bitSequenceLabel->setWordWrap(true);
    resultLayout->addWidget(bitSequenceLabel, 5, 1);

    controlLayout->addWidget(resultGroup);

    // ===== 序列输出配置组 =====
    QGroupBox *sequenceGroup = new QGroupBox("Sequence Output");
    QGridLayout *sequenceLayout = new QGridLayout(sequenceGroup);

    sequenceLayout->addWidget(new QLabel("CH1 (8-bit):"), 0, 0);
    ch1SequenceEdit = new QLineEdit();
    ch1SequenceEdit->setPlaceholderText("e.g., 10101010");
    ch1SequenceEdit->setMaxLength(8);
    ch1SequenceEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[01]{1,8}"), this));
    sequenceLayout->addWidget(ch1SequenceEdit, 0, 1);

    sequenceLayout->addWidget(new QLabel("序列波1频率:"), 1, 0);
    sequence1FreqSpinBox = new QSpinBox();
    sequence1FreqSpinBox->setRange(1, 10000000);
    sequence1FreqSpinBox->setValue(100000);
    sequence1FreqSpinBox->setSuffix(" Hz");
    sequenceLayout->addWidget(sequence1FreqSpinBox, 1, 1);

    sequenceLayout->addWidget(new QLabel("CH2 (8-bit):"), 2, 0);
    ch2SequenceEdit = new QLineEdit();
    ch2SequenceEdit->setPlaceholderText("e.g., 11001100");
    ch2SequenceEdit->setMaxLength(8);
    ch2SequenceEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[01]{1,8}"), this));
    sequenceLayout->addWidget(ch2SequenceEdit, 2, 1);

    sequenceLayout->addWidget(new QLabel("序列波2频率:"), 3, 0);
    sequence2FreqSpinBox = new QSpinBox();
    sequence2FreqSpinBox->setRange(1, 10000000);
    sequence2FreqSpinBox->setValue(1000000);
    sequence2FreqSpinBox->setSuffix(" Hz");
    sequenceLayout->addWidget(sequence2FreqSpinBox, 3, 1);

    uploadSequenceButton = new QPushButton("Upload Sequence");
    uploadSequenceButton->setToolTip("Upload custom sequence to FPGA");
    sequenceLayout->addWidget(uploadSequenceButton, 4, 0);

    sequenceStatusLabel = new QLabel("Status: Ready");
    sequenceStatusLabel->setStyleSheet("QLabel { color: blue; font-weight: bold; }");
    sequenceLayout->addWidget(sequenceStatusLabel, 6, 0, 1, 2);

    controlLayout->addWidget(sequenceGroup);
    controlLayout->addStretch();

    mainLayout->addWidget(controlPanel);

    // ========== 右侧波形显示 ==========
    // digitalWaveformPlot = new QCustomPlot();
    // digitalWaveformPlot->setMinimumHeight(400);

    // // 添加一个图形显示数字波形
    // digitalWaveformPlot->addGraph();
    // digitalWaveformPlot->graph(0)->setPen(QPen(Qt::blue, 2));
    // digitalWaveformPlot->graph(0)->setLineStyle(QCPGraph::lsStepLeft);
    // digitalWaveformPlot->graph(0)->setName("Measured Signal");

    // digitalWaveformPlot->xAxis->setLabel("Time (ms)");
    // digitalWaveformPlot->yAxis->setLabel("Voltage (V)");
    // digitalWaveformPlot->yAxis->setRange(-0.2, 2.2);  // 0-2V电压范围，留出边距

    // // 添加0V和2V参考线
    // QCPItemLine *zeroLine = new QCPItemLine(digitalWaveformPlot);
    // zeroLine->start->setCoords(0, 0);
    // zeroLine->end->setCoords(1, 0);
    // zeroLine->setPen(QPen(Qt::gray, 1, Qt::DashLine));

    // QCPItemLine *twoVLine = new QCPItemLine(digitalWaveformPlot);
    // twoVLine->start->setCoords(0, 2);
    // twoVLine->end->setCoords(1, 2);
    // twoVLine->setPen(QPen(Qt::gray, 1, Qt::DashLine));

    // digitalWaveformPlot->legend->setVisible(true);

    // // 添加标题
    // digitalWaveformPlot->plotLayout()->insertRow(0);
    // QCPTextElement *title = new QCPTextElement(digitalWaveformPlot,
    //                                            "Digital Signal Waveform (0-2V)");
    // title->setFont(QFont("Arial", 12, QFont::Bold));
    // digitalWaveformPlot->plotLayout()->addElement(0, 0, title);

    // mainLayout->addWidget(digitalWaveformPlot);

    // ========== 连接信号槽 ==========
     connect(startAnalogButton, &QPushButton::clicked, this,[this]() {
     // 移除重复计数逻辑，统一由 XStretch() 处理
    // this->XStretch();
     // 保留原 sendNumberOnXPress（若该逻辑需保留，否则可删除）
     //if (ethComm) {
         EthernetCommunication::SHUJV& data = ethComm->mshujv;
         data.moshi = 06;  // 写入采样率参数
         // 3. 复用XStretch的发送逻辑:结构体转数据包+多次发送
         QByteArray packet = ethComm->shuJVToByteArray(data);

         // 3.1 多次发送确保FPGA接收(与XStretch一致,20次间隔10ms)
         for (int i = 0; i < 20; ++i) {
             QThread::msleep(10);  // 10ms间隔,降低FPGA接收压力
             ethComm->sendCommand(packet);
         }


 }
     );
 //&MainWindow::startAcquisition);
    connect(uploadSequenceButton, &QPushButton::clicked,
            this, &MainWindow::uploadSequenceToFPGA);

    connect(ch1SequenceEdit, &QLineEdit::textChanged,
            this, &MainWindow::validateSequenceInput);
    connect(ch2SequenceEdit, &QLineEdit::textChanged,
            this, &MainWindow::validateSequenceInput);
}

// // 更新测量结果（在onDataReceived中调用）
// void MainWindow::updateDigitalMeasurement(const QByteArray& data)
// {
//     // 解析FPGA发送的测量数据
//     QDataStream stream(data);
//     stream.setByteOrder(QDataStream::LittleEndian);

//     quint32 frequency;      // 频率(Hz)
//     quint32 highTime;       // 高电平时间(ns)
//     quint32 lowTime;        // 低电平时间(ns)
//     quint8 weishu;


//     quint8 xulie[100];

//      stream >> frequency >> highTime >> lowTime >>weishu;
//     for(int i = 0;i<weishu;i++)
//     {
//         quint8 xulie;
//      stream >> xulie;

//            xulie[i] =xulie;

//     }

//     //if数组下标为偶数，如shu1=xulie[0],shu2=xulie[2]等，输出为依次为shu1个0和shu2个0
//     //if数组下标为奇数，如s1=xulie[1],s2=xulie[3]等，输出为依次为s1个1和s2个1
//     //将shu1个0和s1个1和shu2个0和s2个1拼起来即为所显示的序列，只需要把序列正确显示即可，不用显示序列波形








//     quint8 dutyCycle = highTime * frequency;       // 占空比(%)zijisuanziji
//     quint32 period=  1/frequency;         // 周期(ns)
//     // quint16 sampleCount;    // 一个周期的采样点数buxianshi
//     // quint8 shujvchasngdu;//2468

//    // stream >> frequency >> highTime >> lowTime >> dutyCycle >> period >> sampleCount;

//     // 更新测量参数显示
//     freqLabel->setText(QString("%1 Hz").arg(frequency));
//     periodLabel->setText(QString("%1 ms").arg(period / 1000000.0, 0, 'f', 3));
//     dutyLabel->setText(QString("%1 %").arg(dutyCycle));
//     highTimeLabel->setText(QString("%1 ms").arg(highTime / 1000000.0, 0, 'f', 3));
//     lowTimeLabel->setText(QString("%1 ms").arg(lowTime / 1000000.0, 0, 'f', 3));

//     // 读取一个周期的波形数据
//     QVector<double> timeData;
//     QVector<double> voltageData;
//    QString bitSequence = "";

//     double timeStep = (period / 1000000.0) / sampleCount;  // 每个采样点的时间间隔(ms)

//     for (int i = 0; i < sampleCount; i++) {
//         quint8 logicLevel;
//         stream >> logicLevel;

//         timeData.append(i * timeStep);
//         voltageData.append(logicLevel ? 2.0 : 0.0);  // 逻辑1=2V, 逻辑0=0V
//         bitSequence += (logicLevel ? "1" : "0");
//     }

//     // 更新波形显示
//     digitalWaveformPlot->graph(0)->setData(timeData, voltageData);
//     digitalWaveformPlot->xAxis->setRange(0, timeData.last());
//     digitalWaveformPlot->replot();

//     // 更新01序列显示
//     bitSequenceLabel->setText(bitSequence);

//     qDebug() << "Measurement updated: Freq=" << frequency << "Hz, Duty=" << dutyCycle
//              << "%, Sequence=" << bitSequence;
// }
void MainWindow::updateDigitalMeasurement(const QByteArray& data)
{
    // 解析FPGA发送的测量数据
    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

    quint32 frequency = 0;      // 频率(Hz)，初始化为0避免未初始化
    quint32 highTime = 0;       // 高电平时间(ns)
    quint32 lowTime = 0;        // 低电平时间(ns)
    quint8 weishu = 1;          // 序列数组的有效长度，默认1避免空数组
    quint8 xulie[100] = {0};    // 存储0/1个数的数组，初始化避免脏数据

    // 读取前4个固定参数：频率、高电平时间、低电平时间、序列有效长度
    stream >> frequency >> highTime >> lowTime >> weishu;

    // 读取序列数组数据（长度由weishu指定，同时限制最大长度避免越界）
    weishu = qMin(weishu, static_cast<quint8>(100)); // 确保不超过数组xulie的长度
    quint8 d = 0;
    quint8 count = 0; // 初始化count为0，统计高电平（'1'）的段数
    for(int i = 0; i < weishu; i++)
    {
        quint8 tempByte;
        stream >> tempByte;
        xulie[i] = tempByte;

        if(i % 2 == 0)
        {
            d += xulie[i];
        }
        else
        {
            count += xulie[i];
          //  count++; // 仅在奇数下标（'1'的段）时计数
        }
    }

    // 拼接01序列：偶数下标→拼对应个数的0，奇数下标→拼对应个数的1
    QString bitSequence = "";
   // quint8 count = 0; // 初始化count为0，统计高电平（'1'）的段数
    for(int i = 0; i < weishu; i++)
    {
        if(i % 2 == 0)
        {
            bitSequence += QString(xulie[i], '0');
        }
        else
        {
            bitSequence += QString(xulie[i], '1');
           // count++; // 仅在奇数下标（'1'的段）时计数
        }
    }

    // 修正计算：周期（ns转ms）、占空比（确保结果为合理百分比）
    double period = 0.0;
    quint8 dutyCycle = 0;
    double h = 0.0;
    double l = 0.0;

    // 防护：frequency为0时跳过除法运算
    if (frequency > 0)
    {
        period = 1000000.0 / frequency;  // ns转ms：1e6 ns = 1 ms
    }

    // 防护：weishu为0或count为0时，避免除零
    if ((count+d) > 0)
    {
        dutyCycle = static_cast<quint8>((count * 100.0) /(count+d)); // 占空比计算修正为百分比逻辑
    }

    // 防护：count为0或(weishu-count)为0时，避免除零

        h =1000000.0 *  count/ ((count+d) * frequency);
        l = 1000000.0 *d/ ( (count+d) * frequency);


    // 更新测量参数显示（单位统一为ms/μs，保留3位小数）
    freqLabel->setText(QString("%1 Hz").arg(frequency));
    periodLabel->setText(QString("%1 us").arg(period, 0, 'f', 3));
    dutyLabel->setText(QString("%1 %").arg(dutyCycle));
    highTimeLabel->setText(QString("%1 us").arg(h, 0, 'f', 3));
    lowTimeLabel->setText(QString("%1 us").arg(l, 0, 'f', 3));

    // 更新01序列显示（直接显示拼接后的结果）
    bitSequenceLabel->setText(bitSequence);

    // 调试信息：打印关键参数，便于排查问题
    qDebug() << "Measurement updated:";
    qDebug() << "Freq=" << frequency << "Hz, Period=" << period << "ns (" << period / 1000000.0 << "ms), Duty=" << dutyCycle << "%";
    qDebug() << "Sequence length=" << weishu << ", Bit Sequence=" << bitSequence;
    qDebug() << "High time segments=" << count << ", High time=" << h << "us, Low time=" << l << "us";
}
// void MainWindow::updateDigitalMeasurement(const QByteArray& data)
// {
//     // 解析FPGA发送的测量数据
//     QDataStream stream(data);
//     stream.setByteOrder(QDataStream::LittleEndian);

//     quint32 frequency;      // 频率(Hz)
//     quint32 highTime;       // 高电平时间(ns)
//     quint32 lowTime;        // 低电平时间(ns)
//     quint8 weishu = 1;          // 序列数组的有效长度
//     quint8 xulie[100];      // 存储0/1个数的数组，下标偶数=0的个数，下标奇数=1的个数

//     // 读取前4个固定参数：频率、高电平时间、低电平时间、序列有效长度
//     stream >> frequency >> highTime >> lowTime >> weishu;

//     // 读取序列数组数据（长度由weishu指定）
//     for(int i = 0; i < weishu; i++)
//     {
//         quint8 tempByte;  // 临时变量，避免与数组xulie重名
//         stream >> tempByte;
//         xulie[i] = tempByte;  // 正确给数组赋值
//     }

//     // 拼接01序列：偶数下标→拼对应个数的0，奇数下标→拼对应个数的1
//     QString bitSequence = "";
//     quint8 count = 1;
//     for(int i = 0; i < weishu; i++)
//     {
//         if(i % 2 == 0)
//         {
//             // 偶数下标：拼接 xulie[i] 个 '0'
//             bitSequence += QString(xulie[i], '0');
//         }
//         else
//         {
//             // 奇数下标：拼接 xulie[i] 个 '1'
//             bitSequence += QString(xulie[i], '1');
//             count++;
//         }
//     }

//     // 修正计算：周期（ns转ms）、占空比（确保结果为合理百分比）
//     double period = 1000000.0 / frequency;  // 1e9 ns = 1s，除以频率得周期(ns)，后续转ms
//     quint8 dutyCycle = count/weishu;  // 高电平时间/周期 * 100 = 占空比(%)
// quint8 h = 1000000*weishu * frequency/count;
//     quint8 l = 1000000*weishu * frequency/(weishu-count);



//     // 更新测量参数显示（单位统一为ms，保留3位小数）
//     freqLabel->setText(QString("%1 Hz").arg(frequency));
//     periodLabel->setText(QString("%1 ms").arg(period / 1000000.0, 0, 'f', 3));  // ns→ms：除以1e6
//     dutyLabel->setText(QString("%1 %").arg(dutyCycle));

//     // 高电平时间：假设h是数值，显示为秒并保留3位小数（修正arg参数顺序）
//     highTimeLabel->setText(QString("%1 us").arg(static_cast<double>(h), 0, 'f', 3));

//     // 低电平时间：同理修正参数
//     lowTimeLabel->setText(QString("%1 us").arg(static_cast<double>(l), 0, 'f', 3));


//     // 更新01序列显示（直接显示拼接后的结果）
//     bitSequenceLabel->setText(bitSequence);

//     // 调试信息：打印关键参数，便于排查问题
//     qDebug() << "Measurement updated:";
//     qDebug() << "Freq=" << frequency << "Hz, Period=" << period / 1000000.0 << "ms, Duty=" << dutyCycle << "%";
//     qDebug() << "Sequence length=" << weishu << ", Bit Sequence=" << bitSequence;
// }





// 上传序列到FPGA
void MainWindow::uploadSequenceToFPGA()
{
    if (!isConnected) {
        QMessageBox::warning(this, "Error", "Not connected to FPGA!");
        return;
    }

    QString ch1Seq = ch1SequenceEdit->text();
    QString ch2Seq = ch2SequenceEdit->text();
    quint8 ch1BitCount = ch1Seq.length();
    quint8 ch2BitCount = ch2Seq.length();

    if (ch1Seq.isEmpty() || ch2Seq.isEmpty()) {
        QMessageBox::warning(this, "Input Error",
                             "Please enter both CH1 and CH2 sequences!");
        return;
    }

    qDebug() << "=== Uploading Custom Sequence ===";
    qDebug() << "CH1:" << ch1Seq;
    qDebug() << "CH2:" << ch2Seq;

    quint8 ch1Byte = ch1Seq.toUShort(nullptr, 2);
    quint8 ch2Byte = ch2Seq.toUShort(nullptr, 2);

    EthernetCommunication::SHUJV& data = ethComm->mshujv;

    data.moshi = 1;
    data.xshensuo = 1;
    data.chufadianping = 1;
    data.CH1 = ch1Byte;
    data.CH2 = ch2Byte;
    data.xuliepinlv1 = sequence1FreqSpinBox->value();
    data.weishu1 = ch1BitCount;
    data.xuliepinlv2 = sequence2FreqSpinBox->value();
    data.weishu2 = ch2BitCount;

    qDebug() << "CH1:" << data.CH1 << data.weishu1 << data.xuliepinlv1;
    qDebug() << "CH2:" << data.CH2 << data.weishu2 << data.xuliepinlv2;

    QByteArray packet = ethComm->shuJVToByteArray(data);
    ethComm->sendCommand(packet);
    // 3. 用sendCommand发送数据包
    for(int i=0;i<50;i++){

        QThread::msleep(20);
      ethComm-> sendCommand(packet);


    }
    sequenceStatusLabel->setText("Status: Sequence Uploaded");
    sequenceStatusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; }");
}

// 验证序列输入
void MainWindow::validateSequenceInput()
{
    QString ch1 = ch1SequenceEdit->text();
    QString ch2 = ch2SequenceEdit->text();

    bool ch1Valid = !ch1.isEmpty() && ch1.length() <= 8;
    bool ch2Valid = !ch2.isEmpty() && ch2.length() <= 8;

    uploadSequenceButton->setEnabled(ch1Valid && ch2Valid);

    if (ch1Valid) {
        ch1SequenceEdit->setStyleSheet("QLineEdit { border: 2px solid green; }");
    } else {
        ch1SequenceEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    }

    if (ch2Valid) {
        ch2SequenceEdit->setStyleSheet("QLineEdit { border: 2px solid green; }");
    } else {
        ch2SequenceEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    }
}

void MainWindow::handleSequenceConfirmation(const QByteArray& data)
{
    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

    quint8 status;
    stream >> status;

    if (status == 0) {
        qDebug() << "Sequence output confirmed by FPGA";
    } else {
        qDebug() << "Sequence output failed on FPGA";
        QMessageBox::warning(this, "Output Error",
                             "FPGA failed to start sequence output!");
    }
}






// void MainWindow::setupDigitalMeasurementTab()
// {
//     digitalMeasurementTab = new QWidget();
//     tabWidget->addTab(digitalMeasurementTab, "Digital Measurement");

//     QHBoxLayout *mainLayout = new QHBoxLayout(digitalMeasurementTab);

//     // ========== 左侧控制面板 ==========
//     QWidget *controlPanel = new QWidget();
//     controlPanel->setMaximumWidth(350);
//     QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);

//     // ===== 测量配置组 =====
//     QGroupBox *measureGroup = new QGroupBox("Signal Measurement");
//     QGridLayout *measureLayout = new QGridLayout(measureGroup);

//     // measureLayout->addWidget(new QLabel("Measure Channel:"), 0, 0);
//     // measureChannelCombo = new QComboBox();
//     // measureChannelCombo->addItems({"周期性数字信号"});
//     // measureLayout->addWidget(measureChannelCombo, 0, 1);
//     // 直接创建一个包含完整文本的标签，添加到布局中
//     measureLayout->addWidget(new QLabel("周期性数字信号"), 0, 0, 1, 2);
//     // startMeasureButton = new QPushButton("Start Measure");
//     // stopMeasureButton = new QPushButton("Stop Measure");
//     // stopMeasureButton->setEnabled(false);

//     // measureLayout->addWidget(startMeasureButton, 1, 0);
//     // measureLayout->addWidget(stopMeasureButton, 1, 1);

//     controlLayout->addWidget(measureGroup);

//     // ===== 测量结果显示组 =====
//     QGroupBox *resultGroup = new QGroupBox("Measurement Results");
//     QGridLayout *resultLayout = new QGridLayout(resultGroup);

//     // 频率
//     resultLayout->addWidget(new QLabel("Frequency:"), 0, 0);
//     freqLabel = new QLabel("--- Hz");
//     freqLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 14pt; "
//                              "font-weight: bold; color: blue; }");
//     resultLayout->addWidget(freqLabel, 0, 1);

//     // 周期
//     resultLayout->addWidget(new QLabel("Period:"), 1, 0);
//     periodLabel = new QLabel("--- ms");
//     periodLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 12pt; }");
//     resultLayout->addWidget(periodLabel, 1, 1);

//     // 占空比
//     resultLayout->addWidget(new QLabel("Duty Cycle:"), 2, 0);
//     dutyLabel = new QLabel("--- %");
//     dutyLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 12pt; "
//                              "color: green; }");
//     resultLayout->addWidget(dutyLabel, 2, 1);

//     // 高电平时间
//     resultLayout->addWidget(new QLabel("High Time:"), 3, 0);
//     highTimeLabel = new QLabel("--- ms");
//     highTimeLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 11pt; }");
//     resultLayout->addWidget(highTimeLabel, 3, 1);

//     // 低电平时间
//     resultLayout->addWidget(new QLabel("Low Time:"), 4, 0);
//     lowTimeLabel = new QLabel("--- ms");
//     lowTimeLabel->setStyleSheet("QLabel { font-family: 'Consolas'; font-size: 11pt; }");
//     resultLayout->addWidget(lowTimeLabel, 4, 1);

//     controlLayout->addWidget(resultGroup);

//     // ===== 序列输出配置组 =====
//     QGroupBox *sequenceGroup = new QGroupBox("Sequence Output");
//     QGridLayout *sequenceLayout = new QGridLayout(sequenceGroup);

//     sequenceLayout->addWidget(new QLabel("CH1 (8-bit):"), 0, 0);
//     ch1SequenceEdit = new QLineEdit();
//     ch1SequenceEdit->setPlaceholderText("e.g., 10101010");
//     ch1SequenceEdit->setMaxLength(8);
//    ch1SequenceEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[01]{1,8}"), this));
//     sequenceLayout->addWidget(ch1SequenceEdit, 0, 1);


//    sequenceLayout->addWidget(new QLabel("序列波1频率:"), 1, 0);
//    sequence1FreqSpinBox = new QSpinBox();
//    sequence1FreqSpinBox->setRange(1, 10000000);  // 1Hz - 10MHz
//    sequence1FreqSpinBox->setValue(1000);  // 默认1kHz
//    sequence1FreqSpinBox->setSuffix(" Hz");
//    sequenceLayout->addWidget(sequence1FreqSpinBox, 1, 1);

//     sequenceLayout->addWidget(new QLabel("CH2 (8-bit):"), 2, 0);
//     ch2SequenceEdit = new QLineEdit();
//     ch2SequenceEdit->setPlaceholderText("e.g., 11001100");
//     ch2SequenceEdit->setMaxLength(8);
//   ch2SequenceEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[01]{1,8}"), this));
//     sequenceLayout->addWidget(ch2SequenceEdit, 2, 1);

//     sequenceLayout->addWidget(new QLabel("序列波2频率:"), 3, 0);
//     sequence2FreqSpinBox = new QSpinBox();
//     sequence2FreqSpinBox->setRange(1, 10000000);  // 1Hz - 10MHz
//     sequence2FreqSpinBox->setValue(1000);  // 默认1kHz
//     sequence2FreqSpinBox->setSuffix(" Hz");
//     sequenceLayout->addWidget(sequence2FreqSpinBox, 3, 1);

//     uploadSequenceButton = new QPushButton("Upload Sequence");
//     uploadSequenceButton->setToolTip("Upload custom sequence to FPGA");
//     sequenceLayout->addWidget(uploadSequenceButton, 4, 0);

//     // startSequenceOutputButton = new QPushButton("Start Output");
//     // startSequenceOutputButton->setEnabled(false);
//     // sequenceLayout->addWidget(startSequenceOutputButton, 4, 1);

//     // stopSequenceOutputButton = new QPushButton("Stop Output");
//     // stopSequenceOutputButton->setEnabled(false);
//     // sequenceLayout->addWidget(stopSequenceOutputButton, 5, 0, 1, 2);

//     sequenceStatusLabel = new QLabel("Status: Ready");
//     sequenceStatusLabel->setStyleSheet("QLabel { color: blue; font-weight: bold; }");
//     sequenceLayout->addWidget(sequenceStatusLabel, 6, 0, 1, 2);

//     controlLayout->addWidget(sequenceGroup);
//     controlLayout->addStretch();

//     mainLayout->addWidget(controlPanel);

//     // ========== 右侧波形显示 ==========
//     digitalWaveformPlot = new QCustomPlot();
//     digitalWaveformPlot->setMinimumHeight(400);

//     // 添加两个图形（通道1蓝色，通道2红色）
//     digitalWaveformPlot->addGraph();
//     digitalWaveformPlot->graph(0)->setPen(QPen(Qt::blue, 2));
//     digitalWaveformPlot->graph(0)->setLineStyle(QCPGraph::lsStepLeft);
//     digitalWaveformPlot->graph(0)->setName("Measured Signal");

//     digitalWaveformPlot->xAxis->setLabel("Time (ms)");
//     digitalWaveformPlot->yAxis->setLabel("Logic Level");
//     digitalWaveformPlot->yAxis->setRange(-0.5, 1.5);
//     digitalWaveformPlot->legend->setVisible(true);

//     // 添加标题
//     digitalWaveformPlot->plotLayout()->insertRow(0);
//     QCPTextElement *title = new QCPTextElement(digitalWaveformPlot,
//                                                "Digital Signal Waveform");
//     title->setFont(QFont("Arial", 12, QFont::Bold));
//     digitalWaveformPlot->plotLayout()->addElement(0, 0, title);

//     mainLayout->addWidget(digitalWaveformPlot);

//     // ========== 连接信号槽 ==========
//     // connect(startMeasureButton, &QPushButton::clicked,
//     //         this, &MainWindow::startDigitalMeasurement);
//     // connect(stopMeasureButton, &QPushButton::clicked,
//     //         this, &MainWindow::stopDigitalMeasurement);
//     connect(uploadSequenceButton, &QPushButton::clicked,
//             this, &MainWindow::uploadSequenceToFPGA);
//     // connect(startSequenceOutputButton, &QPushButton::clicked,
//     //         this, &MainWindow::startSequenceOutput);
//     // connect(stopSequenceOutputButton, &QPushButton::clicked,
//     //         this, &MainWindow::stopSequenceOutput);

//     // 验证序列输入（实时检查）
//     connect(ch1SequenceEdit, &QLineEdit::textChanged,
//             this, &MainWindow::validateSequenceInput);
//     connect(ch2SequenceEdit, &QLineEdit::textChanged,
//             this, &MainWindow::validateSequenceInput);
// }

// // 4. 开始数字信号测量
// void MainWindow::startDigitalMeasurement()
// {
//     if (!isConnected) {
//         QMessageBox::warning(this, "Error", "Not connected to FPGA!");
//         return;
//     }

//     int channel = measureChannelCombo->currentIndex();

//     qDebug() << "=== Starting Digital Signal Measurement ===";
//     qDebug() << "Measure Channel:" << channel;

//     // 创建测量命令配置
//     QVariantMap measureConfig;
//     measureConfig["mode"] = "digital_measure";
//     measureConfig["channel"] = channel;
//     measureConfig["sampleRate"] = 10000000;  // 10MHz采样率
//     measureConfig["duration"] = 1000;  // 测量时长1秒

//     // 发送命令到FPGA（需要在EthernetCommunication中实现）
//     if (ethComm) {
//         QByteArray measureCommand = ethComm->createCommandPacket("START_MEASURE", measureConfig);
//         if (ethComm->sendCommand(measureCommand)) {
//             isMeasuring = true;
//             startMeasureButton->setEnabled(false);
//             stopMeasureButton->setEnabled(true);

//             QMessageBox::information(this, "Measurement Started",
//                                      QString("Started measuring CH%1").arg(channel));
//         } else {
//             QMessageBox::warning(this, "Error", "Failed to start measurement!");
//         }
//     }
// }

// // 5. 停止测量
// void MainWindow::stopDigitalMeasurement()
// {
//     if (!isConnected) return;

//     QVariantMap stopConfig;
//     stopConfig["command"] = "STOP_MEASURE";

//     if (ethComm) {
//         QByteArray stopCommand = ethComm->createCommandPacket("STOP_MEASURE", stopConfig);
//         ethComm->sendCommand(stopCommand);
//     }

//     isMeasuring = false;
//     startMeasureButton->setEnabled(true);
//     stopMeasureButton->setEnabled(false);
// }

// // 6. 更新测量结果（在onDataReceived中调用）
// void MainWindow::updateDigitalMeasurement(const QByteArray& data)
// {
//     // 解析FPGA发送的测量数据
//     QDataStream stream(data);
//     stream.setByteOrder(QDataStream::LittleEndian);

//     quint32 frequency;      // 频率(Hz)
//     quint32 highTime;       // 高电平时间(ns)
//     quint32 lowTime;        // 低电平时间(ns)
//     quint8 dutyCycle;       // 占空比(%)
//     quint32 period;         // 周期(ns)

//     stream >> frequency >> highTime >> lowTime >> dutyCycle >> period;

//     // 更新界面显示
//     freqLabel->setText(QString("%1 Hz").arg(frequency));
//     periodLabel->setText(QString("%1 ms").arg(period / 1000000.0, 0, 'f', 3));
//     dutyLabel->setText(QString("%1 %").arg(dutyCycle));
//     highTimeLabel->setText(QString("%1 ms").arg(highTime / 1000000.0, 0, 'f', 3));
//     lowTimeLabel->setText(QString("%1 ms").arg(lowTime / 1000000.0, 0, 'f', 3));

//     qDebug() << "Measurement updated: Freq=" << frequency << "Hz, Duty=" << dutyCycle << "%";
// }

// // 7. 上传序列到FPGA
// void MainWindow::uploadSequenceToFPGA()
// {
//     if (!isConnected) {
//         QMessageBox::warning(this, "Error", "Not connected to FPGA!");
//         return;
//     }

//     // 验证序列输入
//     QString ch1Seq = ch1SequenceEdit->text();
//     QString ch2Seq = ch2SequenceEdit->text();
//     // 获取通道1序列波的位数
//     quint8 ch1BitCount = ch1Seq.length();
//     // 获取通道2序列波的位数
//     quint8 ch2BitCount = ch2Seq.length();
//     if (ch1Seq.isEmpty() || ch2Seq.isEmpty()) {
//         QMessageBox::warning(this, "Input Error",
//                              "Please enter both CH1 and CH2 sequences!");
//         return;
//     }

//     // 补全到8位（不足则左侧补0）
//     //ch1Seq = ch1Seq.rightJustified(8, '0');
//     //ch2Seq = ch2Seq.rightJustified(8, '0');

//     qDebug() << "=== Uploading Custom Sequence ===";
//     qDebug() << "CH1:" << ch1Seq;
//     qDebug() << "CH2:" << ch2Seq;

//     // // 转换为字节数组
//      quint8 ch1Byte = ch1Seq.toUShort(nullptr, 2);  // 二进制转十进制
//      quint8 ch2Byte = ch2Seq.toUShort(nullptr, 2);

//     // 创建序列上传包
//     // 获取EthernetCommunication的结构体引用，写入参数
//     EthernetCommunication::SHUJV& data = ethComm->mshujv;

//     // 基础配置
//     data.moshi = 1;                  // 模式（按实际需求调整）
//     data.xshensuo = 1;               // 分频
//     data.chufadianping = 1;          // 触发点频
//     data.CH1 =  ch1Byte;
//     qDebug() << "CH1:" << data.CH1 ;

//     data.CH2 =  ch2Byte ;
//     qDebug() << "CH2:" <<data.CH2;

//     data.xuliepinlv1 = sequence1FreqSpinBox->value();

//     data.weishu1 = ch1BitCount;
//      qDebug() << "CH1:" << data.CH1 << data.weishu1<< data.xuliepinlv1;
//     data.weishu2 =  ch2BitCount;
//     data.xuliepinlv2 = sequence2FreqSpinBox->value();
//     // 2. 生成数据包（调用shuJVToByteArray转换结构体为QByteArray）
//          qDebug() << "CH2:" << data.CH2 << data.weishu2<< data.xuliepinlv2;
//     QByteArray packet = ethComm->shuJVToByteArray(data);



//     // QByteArray sequencePacket;
//     // QDataStream stream(&sequencePacket, QIODevice::WriteOnly);
//     // stream.setByteOrder(QDataStream::LittleEndian);

//     // stream << quint32(0xDEADBEEF);  // 魔数
//     // stream << quint32(0x30);  // 序列上传命令
//     // stream << ch1Byte;  // CH1序列
//     // stream << ch2Byte;  // CH2序列
//     // stream << quint32(sequenceFreqSpinBox->value());  // 输出频率

//    // if (ethComm->sendCommand(sequencePacket)) {
//     //if (
//     ethComm->sendCommand(packet);
//                              //))// {
//         sequenceStatusLabel->setText("Status: Sequence Uploaded");
//         sequenceStatusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; }");
//         startSequenceOutputButton->setEnabled(true);

//         // QMessageBox::information(this, "Upload Success",
//         //                          QString("Sequence uploaded successfully!\n"
//         //                                  "CH1: %1 (0x%2)\n"
//         //                                  "CH2: %3 (0x%4)\n"
//         //                                  "Frequency: %5 Hz")
//         //                              .arg(ch1Seq)
//         //                              .arg(ch1Byte, 2, 16, QChar('0'))
//         //                              .arg(ch2Seq)
//         //                              .arg(ch2Byte, 2, 16, QChar('0'))
//         //                              .arg(sequenceFreqSpinBox->value()));
//    // } else {
//        // QMessageBox::warning(this, "Upload Error", "Failed to upload sequence!");
//     //}
// }

// // 8. 开始序列输出
// void MainWindow::startSequenceOutput()
// {
//     if (!isConnected) {
//         QMessageBox::warning(this, "Error", "Not connected to FPGA!");
//         return;
//     }

//     QVariantMap startConfig;
//     startConfig["command"] = "START_SEQUENCE";

//     QByteArray startCommand = ethComm->createCommandPacket("START_SEQUENCE", startConfig);

//     if (ethComm->sendCommand(startCommand)) {
//         sequenceStatusLabel->setText("Status: Output Running");
//         sequenceStatusLabel->setStyleSheet("QLabel { color: blue; font-weight: bold; }");
//         startSequenceOutputButton->setEnabled(false);
//         stopSequenceOutputButton->setEnabled(true);

//         QMessageBox::information(this, "Sequence Output",
//                                  "Sequence output started successfully!");
//     } else {
//         QMessageBox::warning(this, "Error", "Failed to start sequence output!");
//     }
// }

// // 9. 停止序列输出
// void MainWindow::stopSequenceOutput()
// {
//     if (!isConnected) return;

//     QVariantMap stopConfig;
//     stopConfig["command"] = "STOP_SEQUENCE";

//     QByteArray stopCommand = ethComm->createCommandPacket("STOP_SEQUENCE", stopConfig);
//     ethComm->sendCommand(stopCommand);

//     sequenceStatusLabel->setText("Status: Output Stopped");
//     sequenceStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");
//     startSequenceOutputButton->setEnabled(true);
//     stopSequenceOutputButton->setEnabled(false);
// }

// // 10. 验证序列输入
// void MainWindow::validateSequenceInput()
// {
//     QString ch1 = ch1SequenceEdit->text();
//     QString ch2 = ch2SequenceEdit->text();

//     // 检查是否为有效的二进制序列
//     bool ch1Valid = !ch1.isEmpty() && ch1.length() <= 8;
//     bool ch2Valid = !ch2.isEmpty() && ch2.length() <= 8;

//     // 启用/禁用上传按钮
//     uploadSequenceButton->setEnabled(ch1Valid && ch2Valid);

//     // 实时显示输入状态
//     if (ch1Valid) {
//         ch1SequenceEdit->setStyleSheet("QLineEdit { border: 2px solid green; }");
//     } else {
//         ch1SequenceEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
//     }

//     if (ch2Valid) {
//         ch2SequenceEdit->setStyleSheet("QLineEdit { border: 2px solid green; }");
//     } else {
//         ch2SequenceEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
//     }
// }
// void MainWindow::handleSequenceConfirmation(const QByteArray& data)
// {
//     QDataStream stream(data);
//     stream.setByteOrder(QDataStream::LittleEndian);

//     quint8 status;  // 0:成功, 1:失败
//     stream >> status;

//     if (status == 0) {
//         qDebug() << "Sequence output confirmed by FPGA";
//     } else {
//         qDebug() << "Sequence output failed on FPGA";
//         QMessageBox::warning(this, "Output Error",
//                              "FPGA failed to start sequence output!");
//     }
// }
// *** 新增：处理UDP流模式数据包 ***
void MainWindow::handleStreamPacket(const QByteArray& data)
{
    if (!streamThread || !streamThread->isThreadRunning()) {  // *** 修复：使用新方法 ***
            qDebug() << "[UI] Stream thread not running, ignoring packet";
            return;
        }


        // 直接提交到处理线程，不阻塞UI
        streamThread->submitPacket(data);
}
void MainWindow::onStreamDataReady(QVector<double> timeData, QVector<double> voltageData)
{
    qDebug() << "[UI] Received stream data:" << voltageData.size() << "samples";

    // 更新成员变量
    ch1TimeData = timeData;
    ch1VoltageData = voltageData;
    ch1HasData = true;
    ch2HasData = false;

    // 更新显示
    updateDualChannelPlot();

    // 触发频谱计算
    if (enableSpectrumCalc) {
        updateSpectrum();
    }
}

// 新增：处理缓冲区状态
void MainWindow::onStreamBufferStatus(int receivedSamples, int totalSamples, double lossRate)
{
    streamStats.lossRate = lossRate;
    streamStats.lastUpdateTime = QTime::currentTime();

    // 更新状态栏
    QString status = QString("🔴 Streaming | Buffer: %1/%2 | Loss: %3%")
        .arg(receivedSamples)
        .arg(totalSamples)
        .arg(lossRate * 100, 0, 'f', 2);

    if (statusBar()) {
        statusBar()->showMessage(status);
    }
}

void MainWindow::processPartialStreamData()
{
    // QMutexLocker locker(&streamMutex);

    // if (streamBuffer.ch1RawData.isEmpty() || streamBuffer.receivedPackets == 0) {
    //     return;
    // }

    // qDebug() << "=== Processing Partial Stream Data ===";

    // // 只处理已接收的数据（用于实时显示）
    // const int DISPLAY_WINDOW = 10000; // 只显示最近10000个样本点
    // int startIndex = qMax(0, streamBuffer.receivedPackets * 512 - DISPLAY_WINDOW);
    // int endIndex = qMin(streamBuffer.receivedPackets * 512, streamBuffer.ch1RawData.size());

    // ch1TimeData.clear();
    // ch1VoltageData.clear();

    // const double SAMPLE_RATE = 50000.0;
    // const double timeStep = 1.0 / SAMPLE_RATE;

    // ch1TimeData.reserve(endIndex - startIndex);
    // ch1VoltageData.reserve(endIndex - startIndex);

    // for (int i = startIndex; i < endIndex; ++i) {
    //     double time = i * timeStep;
    //     double ch1Voltage = 2.3 - (streamBuffer.ch1RawData[i] / 65536.0) * 4.6;

    //     ch1TimeData.append(time);
    //     ch1VoltageData.append(ch1Voltage);
    // }

    // ch1HasData = true;
    // ch2HasData = false;

    // qDebug() << "Partial data converted: samples [" << startIndex << "-" << endIndex << "]";

    // // 更新显示
    // locker.unlock();
    // QMetaObject::invokeMethod(this, "updateDualChannelPlot", Qt::QueuedConnection);
}
StreamProcessThread::StreamProcessThread(QObject* parent)
    : QThread(parent), m_isRunning(false)
{
}

StreamProcessThread::~StreamProcessThread()
{
    stop();
}

void StreamProcessThread::submitPacket(const QByteArray& packet)
{
    QMutexLocker locker(&queueMutex);
    packetQueue.enqueue(packet);
    queueCondition.wakeOne();
}

void StreamProcessThread::stop()
{
    m_isRunning.store(false);
    queueCondition.wakeAll();
    if (!wait(3000)) {
        terminate();
        wait();
    }
}

void StreamProcessThread::run()
{
   m_isRunning.store(true);  //
    qDebug() << "[StreamThread] Started";

    while (m_isRunning.load()) {
        QByteArray packet;

        {
            QMutexLocker locker(&queueMutex);
            if (packetQueue.isEmpty()) {
                queueCondition.wait(&queueMutex, 100); // 100ms超时
                continue;
            }
            packet = packetQueue.dequeue();
        }

        if (!packet.isEmpty()) {
            processPacket(packet);
        }

        // 缓冲区满了，立即刷新
        if (buffer.isFull()) {
            flushBuffer();
        }
    }

    // 线程退出前处理剩余数据
    if (buffer.writePos > 0) {
        flushBuffer();
    }

    qDebug() << "[StreamThread] Stopped";
}

void StreamProcessThread::processPacket(const QByteArray& data)
{
    if (data.size() < 2 + StreamBuffer::SAMPLES_PER_PACKET * 2) {
        qDebug() << "[StreamThread] Invalid packet size:" << data.size();
        return;
    }

    QDataStream stream(data);
    stream.setByteOrder(QDataStream::LittleEndian);

    // 1. 解析序列号（仅用于统计，不影响逻辑）
    quint16 sequenceNumber;
    stream >> sequenceNumber;
    // quint8 s;
    //  stream >> s ;

     for (int i = 0; i <15; ++i) {

        stream >> sequenceNumber;
     }

    // 2. 解析样本数据
    QVector<quint16> samples;
    samples.reserve(StreamBuffer::SAMPLES_PER_PACKET);

    for (int i = 0; i < StreamBuffer::SAMPLES_PER_PACKET; ++i) {
        if (stream.atEnd()) break;

        quint16 sample;
        stream >> sample;
        samples.append(sample);
    }

    // 3. 写入固定缓冲区（循环写入）
    int samplesToWrite = qMin(samples.size(),
                               StreamBuffer::BUFFER_SIZE - buffer.writePos);

    for (int i = 0; i < samplesToWrite; ++i) {
        buffer.rawData[buffer.writePos++] = samples[i];
    }

    // 4. 统计信息（仅供参考）
    buffer.totalReceived++;
    buffer.receivedIndices.insert(sequenceNumber);

    // 每100包打印一次进度
    if (buffer.totalReceived % 2 == 0) {
        double lossRate = calculateLossRate();
        emit bufferStatus(buffer.writePos, StreamBuffer::BUFFER_SIZE, lossRate);

        qDebug() << "[StreamThread] Progress:"
                 << buffer.writePos << "/" << StreamBuffer::BUFFER_SIZE
                 << "| Loss:" << QString::number(lossRate * 100, 'f', 2) << "%";
    }
}

void StreamProcessThread::flushBuffer()
{
    if (buffer.writePos == 0) return;

    qDebug() << "[StreamThread] Flushing buffer:" << buffer.writePos << "samples";

    // 转换为电压值
    const double SAMPLE_RATE = 50000.0; // 1MHz
    const double timeStep = 1.0 / SAMPLE_RATE;

    QVector<double> timeData;
    QVector<double> voltageData;
    timeData.reserve(buffer.writePos);
    voltageData.reserve(buffer.writePos);

    for (int i = 0; i < buffer.writePos; ++i) {
        double time = i * timeStep;
        double voltage = 2.3 - (buffer.rawData[i] / 65536.0) * 4.6;

        timeData.append(time);
        voltageData.append(voltage);
    }

    // 发送数据到UI线程
    emit dataReady(timeData, voltageData);

    // 重置缓冲区
    buffer.reset();
}

double StreamProcessThread::calculateLossRate() const
{
    if (buffer.totalReceived == 0) return 0.0;

    // 检查连续性：期望收到的包数 vs 实际收到的包数
    int expectedPackets = buffer.totalReceived;
    int actualUniquePackets = buffer.receivedIndices.size();

    if (expectedPackets == 0) return 0.0;

    return 1.0 - (double)actualUniquePackets / expectedPackets;
}
