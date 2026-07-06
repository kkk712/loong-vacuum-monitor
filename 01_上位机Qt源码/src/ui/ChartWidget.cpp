/**
 * @file ChartWidget.cpp
 * @brief 实时曲线图组件实现
 */

#include "ChartWidget.h"
#include <QVBoxLayout>
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QPen>
#include <cmath>
#include <limits>

ChartWidget::ChartWidget(QWidget *parent)
    : QWidget(parent)
    , m_timeRangeSeconds(60)
    , m_maxDataPoints(600)
    , m_autoScroll(true)
    , m_lastAxisUpdateMs(0)
{
    setupChart();
    
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_chartView);
}

ChartWidget::~ChartWidget()
{
}

void ChartWidget::setupChart()
{
    const QColor axisColor(200, 205, 215);
    const QColor gridColor(70, 75, 85);
    QPen axisPen(axisColor);
    axisPen.setWidth(1);

    m_chart = new QChart();
    m_chart->setTitle("实时数据曲线");
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->setBackgroundBrush(QBrush(QColor(30, 35, 45)));
    m_chart->setTitleBrush(QBrush(Qt::white));
    m_chart->legend()->setLabelColor(Qt::white);
    m_chart->legend()->setAlignment(Qt::AlignTop);
    m_chart->setMargins(QMargins(12, 12, 12, 24));
    
    // 创建数据系列
    m_pressureSeries = new QLineSeries();
    m_pressureSeries->setName("真空度 (Pa)");
    m_pressureSeries->setColor(QColor(0, 200, 150));
    
    m_currentSeries = new QLineSeries();
    m_currentSeries->setName("电流 (mA)");
    m_currentSeries->setColor(QColor(255, 180, 0));
    
    m_resistanceSeries = new QLineSeries();
    m_resistanceSeries->setName("电阻 (Ω)");
    m_resistanceSeries->setColor(QColor(100, 150, 255));
    m_resistanceSeries->setVisible(false);  // 默认隐藏
    
    m_chart->addSeries(m_pressureSeries);
    m_chart->addSeries(m_currentSeries);
    m_chart->addSeries(m_resistanceSeries);
    
    // 创建时间轴
    m_axisX = new QDateTimeAxis();
    m_axisX->setFormat("hh:mm:ss");
    m_axisX->setTitleText("时间");
    m_axisX->setLabelsColor(Qt::white);
    m_axisX->setTitleBrush(QBrush(Qt::white));
    m_axisX->setTickCount(5);
    m_axisX->setLabelsAngle(0);
    m_axisX->setLinePen(axisPen);
    m_axisX->setGridLineColor(gridColor);
    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    
    // 真空度 Y 轴（左侧）
    m_axisPressure = new QValueAxis();
    m_axisPressure->setTitleText("真空度 (Pa)");
    m_axisPressure->setRange(0, 100000);
    m_axisPressure->setLabelsColor(Qt::white);
    m_axisPressure->setTitleBrush(QBrush(Qt::white));
    m_axisPressure->setLinePen(axisPen);
    m_axisPressure->setGridLineColor(gridColor);
    m_chart->addAxis(m_axisPressure, Qt::AlignLeft);
    
    // 电流 Y 轴（右侧）
    m_axisCurrent = new QValueAxis();
    m_axisCurrent->setTitleText("电流 (mA)");
    m_axisCurrent->setRange(0, 20);
    m_axisCurrent->setLabelsColor(Qt::white);
    m_axisCurrent->setTitleBrush(QBrush(Qt::white));
    m_axisCurrent->setLinePen(axisPen);
    m_axisCurrent->setGridLineColor(gridColor);
    m_chart->addAxis(m_axisCurrent, Qt::AlignRight);
    
    // 绑定轴
    m_pressureSeries->attachAxis(m_axisX);
    m_pressureSeries->attachAxis(m_axisPressure);
    m_currentSeries->attachAxis(m_axisX);
    m_currentSeries->attachAxis(m_axisCurrent);
    m_resistanceSeries->attachAxis(m_axisX);
    m_resistanceSeries->attachAxis(m_axisPressure);
    
    // 创建视图
    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing, false);
    m_chartView->setBackgroundBrush(QBrush(QColor(30, 35, 45)));
    m_chartView->setViewportUpdateMode(QGraphicsView::MinimalViewportUpdate);
}

void ChartWidget::addDataPoint(double pressure, double current, double resistance)
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    
    m_pressureSeries->append(now, pressure);
    m_currentSeries->append(now, current * 1000);  // 转换为 mA
    m_resistanceSeries->append(now, resistance);
    
    // 保存历史数据
    DataPoint dp;
    dp.timestamp = now;
    dp.pressure = pressure;
    dp.current = current;
    dp.resistance = resistance;
    m_dataHistory.append(dp);
    
    // 限制数据点数量
    const int excessPoints = m_pressureSeries->count() - m_maxDataPoints;
    if (excessPoints > 0) {
        m_pressureSeries->removePoints(0, excessPoints);
        m_currentSeries->removePoints(0, excessPoints);
        m_resistanceSeries->removePoints(0, excessPoints);
    }
    
    if (m_autoScroll && (m_lastAxisUpdateMs == 0 || (now - m_lastAxisUpdateMs) >= 200)) {
        m_lastAxisUpdateMs = now;
        updateAxisRange();
        updateValueAxisRanges(now);
    }
}

void ChartWidget::clearData()
{
    m_pressureSeries->clear();
    m_currentSeries->clear();
    m_resistanceSeries->clear();
    m_dataHistory.clear();
    m_lastAxisUpdateMs = 0;
}

void ChartWidget::setTimeRange(int seconds)
{
    m_timeRangeSeconds = seconds;
    updateAxisRange();
}

void ChartWidget::setAutoScroll(bool enabled)
{
    m_autoScroll = enabled;
}

void ChartWidget::setPressureVisible(bool visible)
{
    m_pressureSeries->setVisible(visible);
}

void ChartWidget::setCurrentVisible(bool visible)
{
    m_currentSeries->setVisible(visible);
}

void ChartWidget::setResistanceVisible(bool visible)
{
    m_resistanceSeries->setVisible(visible);
}

void ChartWidget::updateAxisRange()
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_axisX->setRange(
        QDateTime::fromMSecsSinceEpoch(now - m_timeRangeSeconds * 1000),
        QDateTime::fromMSecsSinceEpoch(now)
    );
}

void ChartWidget::updateValueAxisRanges(qint64 now)
{
    const qint64 windowStart = now - m_timeRangeSeconds * 1000;
    double minPressure = std::numeric_limits<double>::max();
    double maxPressure = std::numeric_limits<double>::lowest();
    double minCurrent = std::numeric_limits<double>::max();
    double maxCurrent = std::numeric_limits<double>::lowest();
    bool hasVisibleData = false;

    for (int i = m_dataHistory.size() - 1; i >= 0; --i) {
        const DataPoint &dp = m_dataHistory[i];
        if (dp.timestamp < windowStart) {
            break;
        }

        hasVisibleData = true;
        minPressure = qMin(minPressure, static_cast<double>(dp.pressure));
        maxPressure = qMax(maxPressure, static_cast<double>(dp.pressure));

        const double currentMa = dp.current * 1000.0;
        minCurrent = qMin(minCurrent, currentMa);
        maxCurrent = qMax(maxCurrent, currentMa);
    }

    if (!hasVisibleData) {
        return;
    }

    const auto applyAxisRange = [](QValueAxis *axis, double minValue, double maxValue, double fallbackSpan) {
        if (minValue > maxValue) {
            return;
        }

        if (qFuzzyCompare(minValue + 1.0, maxValue + 1.0)) {
            const double center = minValue;
            const double span = qMax(std::fabs(center) * 0.1, fallbackSpan);
            axis->setRange(qMax(0.0, center - span), center + span);
            return;
        }

        const double span = qMax(maxValue - minValue, fallbackSpan);
        const double padding = span * 0.1;
        axis->setRange(qMax(0.0, minValue - padding), maxValue + padding);
    };

    applyAxisRange(m_axisPressure, minPressure, maxPressure, 5.0);
    applyAxisRange(m_axisCurrent, minCurrent, maxCurrent, 1.0);
}

bool ChartWidget::exportToCsv(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    
    QTextStream out(&file);
    out << "Timestamp,Pressure(Pa),Current(A),Resistance(Ohm)\n";
    
    for (const DataPoint &dp : m_dataHistory) {
        out << QDateTime::fromMSecsSinceEpoch(dp.timestamp).toString(Qt::ISODate)
            << "," << dp.pressure
            << "," << dp.current
            << "," << dp.resistance << "\n";
    }
    
    file.close();
    return true;
}
