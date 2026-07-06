/**
 * @file ChartWidget.h
 * @brief 实时曲线图组件
 */

#ifndef CHART_WIDGET_H
#define CHART_WIDGET_H

#include <QWidget>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QDateTimeAxis>
#include <QTimer>

QT_CHARTS_USE_NAMESPACE

/**
 * @brief 实时曲线图组件
 */
class ChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ChartWidget(QWidget *parent = nullptr);
    ~ChartWidget();

    /**
     * @brief 添加数据点
     * @param pressure 真空度值
     * @param current 电流值
     * @param resistance 电阻值
     */
    void addDataPoint(double pressure, double current, double resistance);

    /**
     * @brief 清除所有数据
     */
    void clearData();

    /**
     * @brief 设置显示时间范围（秒）
     */
    void setTimeRange(int seconds);

    /**
     * @brief 设置是否自动滚动
     */
    void setAutoScroll(bool enabled);

    /**
     * @brief 设置曲线可见性
     */
    void setPressureVisible(bool visible);
    void setCurrentVisible(bool visible);
    void setResistanceVisible(bool visible);

    /**
     * @brief 导出数据到 CSV
     */
    bool exportToCsv(const QString &filePath);

private:
    void setupChart();
    void updateAxisRange();
    void updateValueAxisRanges(qint64 now);

private:
    QChartView *m_chartView;
    QChart *m_chart;
    
    // 数据系列
    QLineSeries *m_pressureSeries;
    QLineSeries *m_currentSeries;
    QLineSeries *m_resistanceSeries;
    
    // 坐标轴
    QDateTimeAxis *m_axisX;
    QValueAxis *m_axisPressure;
    QValueAxis *m_axisCurrent;
    
    // 配置
    int m_timeRangeSeconds;
    int m_maxDataPoints;
    bool m_autoScroll;
    qint64 m_lastAxisUpdateMs;
    
    // 数据存储（用于导出）
    struct DataPoint {
        qint64 timestamp;
        double pressure;
        double current;
        double resistance;
    };
    QVector<DataPoint> m_dataHistory;
};

#endif // CHART_WIDGET_H
