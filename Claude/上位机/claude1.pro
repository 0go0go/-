QT       += core gui
QT       += network
CONFIG += c++11
QT       += core gui widgets
QT += printsupport  # 必须添加，否则编译报错
INCLUDEPATH += .    # 确保编译器能找到头文件（如果文件在项目根目录可省略）
INCLUDEPATH += D:\SOFT\libusb-1.0.29\MinGW64\static
INCLUDEPATH +=D:\SOFT\fftw-3.3.5-dll64
LIBS += -LD:\SOFT\fftw-3.3.5-dll64 -lfftw3-3
LIBS += -LD:\SOFT\libusb-1.0.29\MinGW64\static -lusb-1.0
LIBS += -LD:\SOFT\libusb-1.0.29\MinGW64\dll -lusb-1.0
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    EthernetCommunication.cpp \
    MainWindow.cpp \
    ProtocolAnalyzer.cpp \
    QCustomPlot.cpp \
    SignalAnalyzer.cpp \
    TestDataSender.cpp \
    USB3Interface.cpp \
    WaveformGenerator.cpp \
    fftworker.cpp \
    main.cpp

HEADERS += \
    EthernetCommunication.h \
    MainWindow.h \
    ProtocolAnalyzer.h \
    QCustomPlot.h \
    SignalAnalyzer.h \
    TestDataSender.h \
    USB3Interface.h \
    WaveformGenerator.h \
    fftworker.h

FORMS += \
    MainWindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target


QT += core widgets network printsupport
CONFIG += c++17

# SOURCES += \
#  QCustomPlot.cpp \
#     main.cpp \
#     MainWindow.cpp \
#     EthernetCommunication.cpp \
#     SignalAnalyzer.cpp \
#     WaveformGenerator.cpp \
#     ProtocolAnalyzer.cpp

# HEADERS += \
#     MainWindow.h \
#     EthernetCommunication.h \
#     QCustomPlot.h \
#     SignalAnalyzer.h \
#     WaveformGenerator.h \
#     ProtocolAnalyzer.h

TARGET = FPGASignalSystem
