/**
 * @file DataFilter.h
 * @brief 数据滤波器类 - 包含自适应滤波和低通滤波
 * 
 * 移植自 STM32 项目的滤波算法
 */

#ifndef DATA_FILTER_H
#define DATA_FILTER_H

#include <QObject>

/**
 * @brief 数据滤波器类
 * 
 * 提供多种滤波算法用于平滑 ADC 采集数据
 */
class DataFilter : public QObject
{
    Q_OBJECT

public:
    explicit DataFilter(QObject *parent = nullptr);
    ~DataFilter();

    /**
     * @brief 自适应滤波
     * 
     * 根据数据变化幅度自动调整滤波系数
     * 
     * @param currentValue 当前值
     * @return 滤波后的值
     */
    float adaptiveFilter(float currentValue);

    /**
     * @brief 低通滤波
     * 
     * 一阶 IIR 低通滤波器
     * 
     * @param rawValue 原始值
     * @return 滤波后的值
     */
    float lowPassFilter(float rawValue);

    /**
     * @brief 滑动平均滤波
     * 
     * @param value 输入值
     * @return 滤波后的值
     */
    float movingAverageFilter(float value);

    /**
     * @brief 设置低通滤波器系数
     * @param alpha 滤波系数 (0.0 - 1.0)，越小越平滑
     */
    void setLowPassAlpha(float alpha);

    /**
     * @brief 设置自适应滤波的噪声阈值
     * @param threshold 噪声阈值
     */
    void setNoiseThreshold(float threshold);

    /**
     * @brief 设置滑动平均窗口大小
     * @param size 窗口大小
     */
    void setMovingAverageSize(int size);

    /**
     * @brief 重置所有滤波器状态
     */
    void reset();

private:
    // 自适应滤波参数
    float m_previousValue;
    float m_adaptiveAlpha;
    float m_noiseThreshold;
    bool m_adaptiveInitialized;

    // 低通滤波参数
    float m_lowPassAlpha;
    float m_filteredValue;
    bool m_lowPassInitialized;

    // 滑动平均参数
    QVector<float> m_averageBuffer;
    int m_averageSize;
    int m_averageIndex;
    float m_averageSum;
    bool m_averageInitialized;
};

#endif // DATA_FILTER_H

