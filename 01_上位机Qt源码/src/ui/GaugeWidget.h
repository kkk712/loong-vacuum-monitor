/**
 * @file GaugeWidget.h
 * @brief 仪表盘组件 - 现代化圆形仪表显示
 */

#ifndef GAUGE_WIDGET_H
#define GAUGE_WIDGET_H

#include <QWidget>
#include <QPropertyAnimation>

/**
 * @brief 仪表盘组件
 * 
 * 显示一个现代化的圆形仪表盘，支持动画效果
 */
class GaugeWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)

public:
    explicit GaugeWidget(QWidget *parent = nullptr);
    ~GaugeWidget();

    // 属性访问
    double value() const { return m_value; }
    double minValue() const { return m_minValue; }
    double maxValue() const { return m_maxValue; }
    QString title() const { return m_title; }
    QString unit() const { return m_unit; }

    // 设置方法
    void setValue(double value);
    void setRange(double min, double max);
    void setTitle(const QString &title);
    void setUnit(const QString &unit);
    void setPrecision(int precision);
    void setColors(const QColor &normalColor, const QColor &warningColor, const QColor &dangerColor);
    void setWarningThreshold(double warning, double danger);
    void setAnimationEnabled(bool enabled);

signals:
    void valueChanged(double value);

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    void drawBackground(QPainter &painter);
    void drawScale(QPainter &painter);
    void drawNeedle(QPainter &painter);
    void drawValueText(QPainter &painter);
    void drawTitle(QPainter &painter);
    QColor getCurrentColor() const;

private:
    double m_value;
    double m_minValue;
    double m_maxValue;
    double m_targetValue;
    
    QString m_title;
    QString m_unit;
    int m_precision;
    
    QColor m_normalColor;
    QColor m_warningColor;
    QColor m_dangerColor;
    QColor m_backgroundColor;
    QColor m_textColor;
    
    double m_warningThreshold;
    double m_dangerThreshold;
    
    bool m_animationEnabled;
    QPropertyAnimation *m_animation;
};

#endif // GAUGE_WIDGET_H

