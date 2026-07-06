/**
 * @file GaugeWidget.cpp
 * @brief 仪表盘组件实现
 */

#include "GaugeWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QFontMetricsF>
#include <QtMath>

GaugeWidget::GaugeWidget(QWidget *parent)
    : QWidget(parent)
    , m_value(0.0)
    , m_minValue(0.0)
    , m_maxValue(100.0)
    , m_targetValue(0.0)
    , m_title("Value")
    , m_unit("")
    , m_precision(2)
    , m_normalColor(QColor(0, 200, 150))
    , m_warningColor(QColor(255, 180, 0))
    , m_dangerColor(QColor(255, 80, 80))
    , m_backgroundColor(QColor(30, 35, 45))
    , m_textColor(Qt::white)
    , m_warningThreshold(70.0)
    , m_dangerThreshold(90.0)
    , m_animationEnabled(true)
{
    setMinimumSize(150, 150);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    
    m_animation = new QPropertyAnimation(this, "value", this);
    m_animation->setDuration(300);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
}

GaugeWidget::~GaugeWidget()
{
}

void GaugeWidget::setValue(double value)
{
    value = qBound(m_minValue, value, m_maxValue);
    
    if (qFuzzyCompare(m_value, value)) {
        return;
    }
    
    if (m_animationEnabled && m_animation) {
        m_animation->stop();
        m_animation->setStartValue(m_value);
        m_animation->setEndValue(value);
        m_animation->start();
    } else {
        m_value = value;
        update();
    }
    
    emit valueChanged(value);
}

void GaugeWidget::setRange(double min, double max)
{
    m_minValue = min;
    m_maxValue = max;
    update();
}

void GaugeWidget::setTitle(const QString &title)
{
    m_title = title;
    update();
}

void GaugeWidget::setUnit(const QString &unit)
{
    m_unit = unit;
    update();
}

void GaugeWidget::setPrecision(int precision)
{
    m_precision = precision;
    update();
}

void GaugeWidget::setColors(const QColor &normalColor, const QColor &warningColor, const QColor &dangerColor)
{
    m_normalColor = normalColor;
    m_warningColor = warningColor;
    m_dangerColor = dangerColor;
    update();
}

void GaugeWidget::setWarningThreshold(double warning, double danger)
{
    m_warningThreshold = warning;
    m_dangerThreshold = danger;
    update();
}

void GaugeWidget::setAnimationEnabled(bool enabled)
{
    m_animationEnabled = enabled;
}

QSize GaugeWidget::sizeHint() const
{
    return QSize(200, 200);
}

QSize GaugeWidget::minimumSizeHint() const
{
    return QSize(120, 120);
}

void GaugeWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    int side = qMin(width(), height());
    painter.translate(width() / 2, height() / 2);
    painter.scale(side / 200.0, side / 200.0);
    
    drawBackground(painter);
    drawScale(painter);
    drawNeedle(painter);
    drawValueText(painter);
    drawTitle(painter);
}

void GaugeWidget::drawBackground(QPainter &painter)
{
    // 外圈渐变
    QRadialGradient gradient(0, 0, 95);
    gradient.setColorAt(0.0, QColor(50, 55, 65));
    gradient.setColorAt(0.9, QColor(30, 35, 45));
    gradient.setColorAt(1.0, QColor(20, 25, 35));
    
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawEllipse(QPointF(0, 0), 95, 95);
    
    // 内圈
    QRadialGradient innerGradient(0, 0, 75);
    innerGradient.setColorAt(0.0, QColor(40, 45, 55));
    innerGradient.setColorAt(1.0, QColor(25, 30, 40));
    
    painter.setBrush(innerGradient);
    painter.drawEllipse(QPointF(0, 0), 75, 75);
}

void GaugeWidget::drawScale(QPainter &painter)
{
    painter.save();

    // 绘制背景弧
    QPen bgPen(QColor(60, 65, 75), 8, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(bgPen);
    painter.drawArc(QRectF(-65, -65, 130, 130), 225 * 16, -270 * 16);

    // 绘制值弧
    double range = m_maxValue - m_minValue;
    double valuePercent = (m_value - m_minValue) / range;

    QPen arcPen(getCurrentColor(), 8, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(arcPen);

    int startAngle = 225 * 16;
    int spanAngle = -static_cast<int>(valuePercent * 270 * 16);

    painter.drawArc(QRectF(-65, -65, 130, 130), startAngle, spanAngle);

    painter.restore();
}

void GaugeWidget::drawNeedle(QPainter &painter)
{
    painter.save();

    double range = m_maxValue - m_minValue;
    double valuePercent = (m_value - m_minValue) / range;
    double angle = 225 - valuePercent * 270;

    painter.rotate(-angle);

    // 指针
    QPainterPath needle;
    needle.moveTo(0, -4);
    needle.lineTo(50, 0);
    needle.lineTo(0, 4);
    needle.closeSubpath();

    painter.setPen(Qt::NoPen);
    painter.setBrush(getCurrentColor());
    painter.drawPath(needle);

    // 中心圆
    painter.setBrush(QColor(80, 85, 95));
    painter.drawEllipse(QPointF(0, 0), 10, 10);

    painter.restore();
}

void GaugeWidget::drawValueText(QPainter &painter)
{
    painter.save();

    painter.setPen(m_textColor);

    const QString valueStr = QString::number(m_value, 'f', m_precision);
    const QRectF valueRect(-72, 8, 144, 28);
    const QRectF unitRect(-72, 34, 144, 14);

    QFont valueFont;
    valueFont.setFamilies({"Noto Sans CJK SC", "WenQuanYi Micro Hei", "Microsoft YaHei",
                           "SimHei", "DejaVu Sans", "Sans Serif"});
    valueFont.setBold(true);
    valueFont.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));

    for (int pixelSize = 24; pixelSize >= 12; --pixelSize) {
        valueFont.setPixelSize(pixelSize);
        QFontMetricsF metrics(valueFont);
        if (metrics.horizontalAdvance(valueStr) <= valueRect.width() - 4 &&
            metrics.height() <= valueRect.height()) {
            break;
        }
    }
    painter.setFont(valueFont);
    painter.drawText(valueRect, Qt::AlignCenter, valueStr);

    if (!m_unit.isEmpty()) {
        QFont unitFont = valueFont;
        unitFont.setBold(false);
        unitFont.setPixelSize(10);
        painter.setFont(unitFont);
        painter.drawText(unitRect, Qt::AlignCenter, m_unit);
    }

    painter.restore();
}

void GaugeWidget::drawTitle(QPainter &painter)
{
    painter.save();

    QFont font;
    font.setFamilies({"Noto Sans CJK SC", "WenQuanYi Micro Hei", "Microsoft YaHei",
                      "SimHei", "DejaVu Sans", "Sans Serif"});
    font.setPixelSize(11);
    font.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));
    painter.setFont(font);
    painter.setPen(QColor(150, 155, 165));

    QRectF textRect(-72, 50, 144, 18);
    painter.drawText(textRect, Qt::AlignCenter, m_title);

    painter.restore();
}

QColor GaugeWidget::getCurrentColor() const
{
    double percent = (m_value - m_minValue) / (m_maxValue - m_minValue) * 100;

    if (percent >= m_dangerThreshold) {
        return m_dangerColor;
    } else if (percent >= m_warningThreshold) {
        return m_warningColor;
    }
    return m_normalColor;
}
