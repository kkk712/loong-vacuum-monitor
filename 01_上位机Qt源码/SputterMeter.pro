QT += core gui widgets serialport charts

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

TARGET = SputterMeter
TEMPLATE = app

# 源文件
SOURCES += \
    main.cpp \
    src/core/AdcInterpolation.cpp \
    src/core/DataFilter.cpp \
    src/core/VacuumCalculator.cpp \
    src/communication/SerialPortManager.cpp \
    src/communication/Protocol.cpp \
    src/ui/MainWindow.cpp \
    src/ui/GaugeWidget.cpp \
    src/ui/ChartWidget.cpp

# 头文件
HEADERS += \
    src/core/AdcInterpolation.h \
    src/core/DataFilter.h \
    src/core/VacuumCalculator.h \
    src/communication/SerialPortManager.h \
    src/communication/Protocol.h \
    src/ui/MainWindow.h \
    src/ui/GaugeWidget.h \
    src/ui/ChartWidget.h

# 资源文件
RESOURCES += \
    resources/resources.qrc

# 包含目录
INCLUDEPATH += \
    src \
    src/core \
    src/communication \
    src/ui

# 输出目录
DESTDIR = $$PWD/build/bin
OBJECTS_DIR = $$PWD/build/obj
MOC_DIR = $$PWD/build/moc
RCC_DIR = $$PWD/build/rcc

# 默认规则
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

