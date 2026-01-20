#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    return app.exec();
}
// #include <QApplication>
// #include <QWidget>
// #include <QVBoxLayout>
// #include <QHBoxLayout>
// #include <QPushButton>
// #include <QLineEdit>
// #include <QSpinBox>
// #include <QLabel>
// #include <QTextEdit>
// #include "TestDataSender.h"

// class TestWindow : public QWidget
// {
//     Q_OBJECT

// public:
//     TestWindow(QWidget *parent = nullptr) : QWidget(parent)
//     {
//         setupUI();
//         sender = new TestDataSender(this);
//     }

// private slots:
//     void onStartClicked()
//     {
//         QString ip = ipEdit->text();
//         int port = portSpinBox->value();

//         sender->startSending(ip, port);
//         startButton->setEnabled(false);
//         stopButton->setEnabled(true);

//         logText->append(QString("Started sending to %1:%2").arg(ip).arg(port));
//     }

//     void onStopClicked()
//     {
//         sender->stopSending();
//         startButton->setEnabled(true);
//         stopButton->setEnabled(false);

//         logText->append("Stopped sending");
//     }

//     void onSendAnalog()
//     {
//         sender->sendAnalogPacket();
//         logText->append("Sent analog packet");
//     }

//     void onSendSpectrum()
//     {
//         sender->sendSpectrumPacket();
//         logText->append("Sent spectrum packet");
//     }

//     void onSendDigital()
//     {
//         sender->sendDigitalPacket();
//         logText->append("Sent digital packet");
//     }

// private:
//     void setupUI()
//     {
//         setWindowTitle("FPGA Data Test Tool");
//         setMinimumSize(500, 400);

//         QVBoxLayout *mainLayout = new QVBoxLayout(this);

//         // Connection settings
//         QHBoxLayout *connLayout = new QHBoxLayout();
//         connLayout->addWidget(new QLabel("Target IP:"));
//         ipEdit = new QLineEdit("127.0.0.1");
//         connLayout->addWidget(ipEdit);

//         connLayout->addWidget(new QLabel("Port:"));
//         portSpinBox = new QSpinBox();
//         portSpinBox->setRange(1000, 65535);
//         portSpinBox->setValue(8080);
//         connLayout->addWidget(portSpinBox);

//         mainLayout->addLayout(connLayout);

//         // Control buttons
//         QHBoxLayout *ctrlLayout = new QHBoxLayout();
//         startButton = new QPushButton("Start Auto Send");
//         stopButton = new QPushButton("Stop Auto Send");
//         stopButton->setEnabled(false);

//         connect(startButton, &QPushButton::clicked, this, &TestWindow::onStartClicked);
//         connect(stopButton, &QPushButton::clicked, this, &TestWindow::onStopClicked);

//         ctrlLayout->addWidget(startButton);
//         ctrlLayout->addWidget(stopButton);
//         ctrlLayout->addStretch();

//         mainLayout->addLayout(ctrlLayout);

//         // Manual send buttons
//         QHBoxLayout *manualLayout = new QHBoxLayout();
//         QPushButton *analogBtn = new QPushButton("Send Analog");
//         QPushButton *spectrumBtn = new QPushButton("Send Spectrum");
//         QPushButton *digitalBtn = new QPushButton("Send Digital");

//         connect(analogBtn, &QPushButton::clicked, this, &TestWindow::onSendAnalog);
//         connect(spectrumBtn, &QPushButton::clicked, this, &TestWindow::onSendSpectrum);
//         connect(digitalBtn, &QPushButton::clicked, this, &TestWindow::onSendDigital);

//         manualLayout->addWidget(analogBtn);
//         manualLayout->addWidget(spectrumBtn);
//         manualLayout->addWidget(digitalBtn);

//         mainLayout->addLayout(manualLayout);

//         // Log text
//         mainLayout->addWidget(new QLabel("Log:"));
//         logText = new QTextEdit();
//         logText->setMaximumHeight(200);
//         mainLayout->addWidget(logText);
//     }

// private:
//     TestDataSender *sender;
//     QLineEdit *ipEdit;
//     QSpinBox *portSpinBox;
//     QPushButton *startButton;
//     QPushButton *stopButton;
//     QTextEdit *logText;
// };

// int main(int argc, char *argv[])
// {
//     QApplication app(argc, argv);

//     TestWindow window;
//     window.show();

//     return app.exec();
// }

// //#include "main.moc"
