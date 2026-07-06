/**
 * @file VacuumCalculator.h
 * @brief 真空度计算器 - 整合 ADC 数据处理流程
 */

#ifndef VACUUM_CALCULATOR_H
#define VACUUM_CALCULATOR_H

#include <QObject>
#include "AdcInterpolation.h"
#include "DataFilter.h"

/**
 * @brief 测量数据结构
 */
struct MeasurementData {
    float voltage1;      // 电压1 (V)
    float voltage2;      // 电压2 (V)
    float current;       // 电流 (A)
    float resistance;    // 电阻 (Ω)
    float pressure;      // 真空度 (Pa)
    qint64 timestamp;    // 时间戳 (ms)
    
    MeasurementData()
        : voltage1(0), voltage2(0), current(0)
        , resistance(0), pressure(0), timestamp(0) {}
};

/**
 * @brief 真空度计算器类
 * 
 * 整合滤波、插值等算法，提供完整的数据处理流程
 */
class VacuumCalculator : public QObject
{
    Q_OBJECT

public:
    explicit VacuumCalculator(QObject *parent = nullptr);
    ~VacuumCalculator();

    /**
     * @brief 处理原始 ADC 数据
     * @param adcValue1 ADC 通道1 原始值
     * @param adcValue2 ADC 通道2 原始值
     * @return 计算后的测量数据
     */
    MeasurementData process(uint16_t adcValue1, uint16_t adcValue2);

    /**
     * @brief 处理电压数据
     * @param voltage1 电压1
     * @param voltage2 电压2
     * @return 计算后的测量数据
     */
    MeasurementData processVoltage(float voltage1, float voltage2);

    /**
     * @brief 设置 ADC 参考电压
     * @param vref 参考电压 (默认 3.3V)
     */
    void setReferenceVoltage(float vref);

    /**
     * @brief 设置 ADC 分辨率
     * @param bits ADC 位数 (默认 12 位)
     */
    void setAdcResolution(int bits);

    /**
     * @brief 设置分压电阻值
     * @param resistance 电阻值 (默认 21.5Ω)
     */
    void setDividerResistance(float resistance);

    /**
     * @brief 获取滤波器对象（用于参数调整）
     */
    DataFilter* getFilter() { return m_filter; }

    /**
     * @brief 获取插值器对象
     */
    AdcInterpolation* getInterpolator() { return m_interpolator; }

    /**
     * @brief 重置计算器状态
     */
    void reset();

signals:
    /**
     * @brief 新数据计算完成信号
     */
    void dataReady(const MeasurementData &data);

private:
    AdcInterpolation *m_interpolator;  // 插值器
    DataFilter *m_filter;              // 滤波器
    DataFilter *m_resistanceFilter;    // 电阻值专用滤波器
    
    float m_vref;                      // 参考电压
    int m_adcMaxValue;                 // ADC 最大值
    float m_dividerResistance;         // 分压电阻
};

#endif // VACUUM_CALCULATOR_H

