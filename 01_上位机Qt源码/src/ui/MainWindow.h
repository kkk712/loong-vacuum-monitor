/**
 * @file MainWindow.h
 * @brief 主窗口类
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>

#include "VacuumCalculator.h"
#include "SerialPortManager.h"
#include "GaugeWidget.h"
#include "ChartWidget.h"

/**
 * @brief 主窗口类
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 串口相关
    void onConnectClicked();
    void onRefreshPortsClicked();
    void onClearDataClicked();
    void onConnectionChanged(bool connected);
    
    // 数据处理
    void onAdcDataReceived(uint16_t adc1, uint16_t adc2, uint32_t timestamp);
    void onDataReady(const MeasurementData &data);
    
    // 界面更新
    void updateStatusBar();

private:
    void setupUi();
    void setupConnections();
    void createMenuBar();
    void createToolBar();
    void createStatusBar();
    void createCentralWidget();
    void applyStyles();
    bool useCompactLayout() const;

private:
    // 核心组件
    VacuumCalculator *m_calculator;
    SerialPortManager *m_serialManager;
    
    // UI 组件 - 仪表盘
    GaugeWidget *m_pressureGauge;    // 真空度仪表
    GaugeWidget *m_currentGauge;     // 电流仪表
    GaugeWidget *m_resistanceGauge;  // 电阻仪表
    
    // UI 组件 - 图表
    ChartWidget *m_chartWidget;
    
    // UI 组件 - 控制区
    QComboBox *m_portComboBox;
    QComboBox *m_baudRateComboBox;
    QPushButton *m_connectButton;
    QPushButton *m_refreshButton;
    QPushButton *m_clearDataButton;
    
    // 状态栏
    QLabel *m_statusLabel;
    QLabel *m_connectionLabel;
    QLabel *m_sampleRateLabel;
    
    // 定时器
    QTimer *m_statusTimer;

    // 统计
    int m_sampleCount;
    qint64 m_lastSampleTime;
    qint64 m_lastUiUpdateTime;
    bool m_compactLayout;
};

#endif // MAINWINDOW_H
