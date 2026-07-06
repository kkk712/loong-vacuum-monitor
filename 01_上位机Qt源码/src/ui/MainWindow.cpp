/**
 * @file MainWindow.cpp
 * @brief 主窗口实现
 */

#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QFileDialog>
#include <QDateTime>
#include <QDebug>
#include <QGuiApplication>
#include <QScreen>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_sampleCount(0)
    , m_lastSampleTime(0)
    , m_lastUiUpdateTime(0)
    , m_compactLayout(false)
{
    // 创建核心组件
    m_calculator = new VacuumCalculator(this);
    m_serialManager = new SerialPortManager(this);

    QScreen *screen = QGuiApplication::primaryScreen();
    const QRect screenGeometry = screen ? screen->availableGeometry() : QRect();
    m_compactLayout = screenGeometry.isValid() &&
                      (screenGeometry.width() <= 1024 || screenGeometry.height() <= 600);

    // 设置窗口属性
    setWindowTitle("溅射仪真空度监测系统 v1.0");
    if (screenGeometry.isValid()) {
        const QSize targetSize = m_compactLayout
                ? screenGeometry.size()
                : QSize(qMax(1280, screenGeometry.width()), qMax(800, screenGeometry.height()));
        setMinimumSize(m_compactLayout ? QSize(800, 480) : QSize(1024, 700));
        resize(targetSize);
    } else {
        setMinimumSize(1024, 700);
        resize(1280, 800);
    }
    
    // 初始化 UI
    setupUi();
    setupConnections();
    applyStyles();
    
    // 启动状态更新定时器
    m_statusTimer = new QTimer(this);
    connect(m_statusTimer, &QTimer::timeout, this, &MainWindow::updateStatusBar);
    m_statusTimer->start(1000);
    
    // 刷新串口列表
    onRefreshPortsClicked();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUi()
{
    createMenuBar();
    createToolBar();
    createStatusBar();
    createCentralWidget();
}

void MainWindow::createMenuBar()
{
    QMenu *fileMenu = menuBar()->addMenu("文件(&F)");
    fileMenu->addAction("导出数据(&E)", this, [this]() {
        QString fileName = QFileDialog::getSaveFileName(this, "导出数据",
            QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".csv",
            "CSV 文件 (*.csv)");
        if (!fileName.isEmpty()) {
            if (m_chartWidget->exportToCsv(fileName)) {
                QMessageBox::information(this, "成功", "数据导出成功！");
            } else {
                QMessageBox::warning(this, "错误", "数据导出失败！");
            }
        }
    });
    fileMenu->addSeparator();
    fileMenu->addAction("退出(&X)", this, &QMainWindow::close);
    
    QMenu *viewMenu = menuBar()->addMenu("视图(&V)");
    viewMenu->addAction("清除曲线", this, [this]() {
        m_chartWidget->clearData();
    });
    
    QMenu *helpMenu = menuBar()->addMenu("帮助(&H)");
    helpMenu->addAction("关于(&A)", this, [this]() {
        QMessageBox::about(this, "关于",
            "溅射仪真空度监测系统\n\n"
            "版本: 1.0.0\n"
            "基于 Qt 5.15 开发\n"
            "运行平台: 龙芯 2K0300");
    });
}

void MainWindow::createToolBar()
{
    QToolBar *toolBar = addToolBar("工具栏");
    toolBar->setMovable(false);
    
    // 串口选择
    toolBar->addWidget(new QLabel(" 串口: "));
    m_portComboBox = new QComboBox();
    m_portComboBox->setMinimumWidth(100);
    toolBar->addWidget(m_portComboBox);
    
    // 波特率选择
    toolBar->addWidget(new QLabel(" 波特率: "));
    m_baudRateComboBox = new QComboBox();
    m_baudRateComboBox->addItems({"9600", "19200", "38400", "57600", "115200"});
    m_baudRateComboBox->setCurrentText("115200");
    toolBar->addWidget(m_baudRateComboBox);
    
    toolBar->addSeparator();
    
    // 刷新按钮
    m_refreshButton = new QPushButton("刷新串口");
    connect(m_refreshButton, &QPushButton::clicked, this, &MainWindow::onRefreshPortsClicked);
    toolBar->addWidget(m_refreshButton);

    m_clearDataButton = new QPushButton("清空数据");
    connect(m_clearDataButton, &QPushButton::clicked, this, &MainWindow::onClearDataClicked);
    toolBar->addWidget(m_clearDataButton);
    
    // 连接按钮
    m_connectButton = new QPushButton("连接");
    m_connectButton->setCheckable(true);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    toolBar->addWidget(m_connectButton);
}

void MainWindow::createStatusBar()
{
    m_statusLabel = new QLabel("就绪");
    m_connectionLabel = new QLabel("● 未连接");
    m_connectionLabel->setStyleSheet("color: #ff5555;");
    m_sampleRateLabel = new QLabel("采样率: -- Hz");
    
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_sampleRateLabel);
    statusBar()->addPermanentWidget(m_connectionLabel);
}

void MainWindow::createCentralWidget()
{
    QWidget *centralWidget = new QWidget();
    setCentralWidget(centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setSpacing(m_compactLayout ? 8 : 15);
    mainLayout->setContentsMargins(m_compactLayout ? 8 : 15,
                                   m_compactLayout ? 8 : 15,
                                   m_compactLayout ? 8 : 15,
                                   m_compactLayout ? 8 : 15);
    
    // 上部：仪表盘区域
    QHBoxLayout *gaugeLayout = new QHBoxLayout();
    gaugeLayout->setSpacing(m_compactLayout ? 8 : 20);
    
    // 真空度仪表
    m_pressureGauge = new GaugeWidget();
    m_pressureGauge->setTitle("真空度");
    m_pressureGauge->setUnit("Pa");
    m_pressureGauge->setRange(0, 100000);
    m_pressureGauge->setPrecision(0);
    m_pressureGauge->setAnimationEnabled(!m_compactLayout);
    gaugeLayout->addWidget(m_pressureGauge);
    
    // 电流仪表
    m_currentGauge = new GaugeWidget();
    m_currentGauge->setTitle("电流");
    m_currentGauge->setUnit("mA");
    m_currentGauge->setRange(0, 20);
    m_currentGauge->setPrecision(2);
    m_currentGauge->setColors(QColor(100, 150, 255), QColor(255, 180, 0), QColor(255, 80, 80));
    m_currentGauge->setAnimationEnabled(!m_compactLayout);
    gaugeLayout->addWidget(m_currentGauge);

    // 电阻仪表
    m_resistanceGauge = new GaugeWidget();
    m_resistanceGauge->setTitle("电阻");
    m_resistanceGauge->setUnit("Ω");
    m_resistanceGauge->setRange(0, 200);
    m_resistanceGauge->setPrecision(2);
    m_resistanceGauge->setColors(QColor(255, 180, 0), QColor(255, 120, 0), QColor(255, 80, 80));
    m_resistanceGauge->setAnimationEnabled(!m_compactLayout);
    gaugeLayout->addWidget(m_resistanceGauge);

    mainLayout->addLayout(gaugeLayout, m_compactLayout ? 0 : 1);

    // 下部：图表区域
    m_chartWidget = new ChartWidget();
    mainLayout->addWidget(m_chartWidget, m_compactLayout ? 1 : 2);
}

void MainWindow::setupConnections()
{
    // 串口连接状态
    connect(m_serialManager, &SerialPortManager::connectionChanged,
            this, &MainWindow::onConnectionChanged);

    // ADC 数据接收
    connect(m_serialManager, &SerialPortManager::adcDataReceived,
            this, &MainWindow::onAdcDataReceived);

    // 计算结果
    connect(m_calculator, &VacuumCalculator::dataReady,
            this, &MainWindow::onDataReady);

    // 错误处理
    connect(m_serialManager, &SerialPortManager::errorOccurred,
            this, [this](const QString &error) {
        m_statusLabel->setText("错误: " + error);
    });
}

void MainWindow::applyStyles()
{
    // 设置连接按钮对象名（用于样式表）
    m_connectButton->setObjectName("connectButton");
}

void MainWindow::onConnectClicked()
{
    if (m_serialManager->isConnected()) {
        m_serialManager->stopSampling();
        m_serialManager->close();
        m_connectButton->setText("连接");
        m_connectButton->setChecked(false);
    } else {
        SerialConfig config;
        config.portName = m_portComboBox->currentText();
        config.baudRate = m_baudRateComboBox->currentText().toInt();

        if (m_serialManager->open(config)) {
            m_serialManager->startSampling();
            m_connectButton->setText("断开");
            m_connectButton->setChecked(true);
        } else {
            m_connectButton->setChecked(false);
            QMessageBox::warning(this, "连接失败", "无法打开串口，请检查设备连接。");
        }
    }
}

void MainWindow::onRefreshPortsClicked()
{
    const QString currentPort = m_portComboBox->currentText();
    const QStringList ports = SerialPortManager::availablePorts();

    m_portComboBox->blockSignals(true);
    m_portComboBox->clear();
    m_portComboBox->addItems(ports);

    const int currentIndex = ports.indexOf(currentPort);
    if (currentIndex >= 0) {
        m_portComboBox->setCurrentIndex(currentIndex);
    } else if (!ports.isEmpty()) {
        m_portComboBox->setCurrentIndex(0);
    }
    m_portComboBox->blockSignals(false);

    if (!m_serialManager->isConnected()) {
        m_statusLabel->setText(ports.isEmpty() ? "未检测到可用串口" : "串口列表已刷新");
    }
}

void MainWindow::onClearDataClicked()
{
    m_chartWidget->clearData();
    m_pressureGauge->setValue(0.0);
    m_currentGauge->setValue(0.0);
    m_resistanceGauge->setValue(0.0);

    m_calculator->reset();
    m_sampleCount = 0;
    m_lastSampleTime = 0;
    m_lastUiUpdateTime = 0;
    m_sampleRateLabel->setText("采样率: -- Hz");

    if (m_serialManager->isConnected()) {
        m_statusLabel->setText("数据已清空，等待新采样...");
    } else {
        m_statusLabel->setText("数据已清空");
    }
}

void MainWindow::onConnectionChanged(bool connected)
{
    m_portComboBox->setEnabled(!connected);
    m_baudRateComboBox->setEnabled(!connected);
    m_refreshButton->setEnabled(!connected);

    if (connected) {
        m_connectionLabel->setText("● 已连接");
        m_connectionLabel->setStyleSheet("color: #00c896;");
        m_statusLabel->setText("设备已连接，正在采集数据...");
        m_lastUiUpdateTime = 0;
    } else {
        m_connectionLabel->setText("● 未连接");
        m_connectionLabel->setStyleSheet("color: #ff5555;");
        m_statusLabel->setText("设备已断开");
        m_connectButton->setText("连接");
        m_connectButton->setChecked(false);
        m_lastUiUpdateTime = 0;
    }
}

void MainWindow::onAdcDataReceived(uint16_t adc1, uint16_t adc2, uint32_t timestamp)
{
    Q_UNUSED(timestamp)

    // 处理 ADC 数据
    m_calculator->process(adc1, adc2);
    m_sampleCount++;
}

void MainWindow::onDataReady(const MeasurementData &data)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_compactLayout && m_lastUiUpdateTime > 0 && (now - m_lastUiUpdateTime) < 100) {
        return;
    }
    m_lastUiUpdateTime = now;

    // 更新仪表盘
    m_pressureGauge->setValue(data.pressure);
    m_currentGauge->setValue(data.current * 1000);  // 转换为 mA
    m_resistanceGauge->setValue(data.resistance);

    // 更新图表
    m_chartWidget->addDataPoint(data.pressure, data.current, data.resistance);
}

void MainWindow::updateStatusBar()
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();

    if (m_lastSampleTime > 0) {
        double elapsed = (now - m_lastSampleTime) / 1000.0;
        if (elapsed > 0) {
            double rate = m_sampleCount / elapsed;
            m_sampleRateLabel->setText(QString("采样率: %1 Hz").arg(rate, 0, 'f', 1));
        }
    }

    m_lastSampleTime = now;
    m_sampleCount = 0;
}

bool MainWindow::useCompactLayout() const
{
    return m_compactLayout;
}
