/**
 * @file VacuumCalculator.cpp
 * @brief 真空度计算器实现
 */

#include "VacuumCalculator.h"
#include <QDateTime>
#include <QDebug>
#include <cmath>
#include <algorithm>

VacuumCalculator::VacuumCalculator(QObject *parent)
    : QObject(parent)
    , m_vref(3.3f)
    , m_adcMaxValue(4096)
    , m_dividerResistance(21.5f)
{
    m_interpolator = new AdcInterpolation(this);
    m_filter = new DataFilter(this);
    m_resistanceFilter = new DataFilter(this);
    
    // 设置电阻滤波器参数
    m_resistanceFilter->setLowPassAlpha(0.2f);
}

VacuumCalculator::~VacuumCalculator()
{
}

MeasurementData VacuumCalculator::process(uint16_t adcValue1, uint16_t adcValue2)
{
    // ADC 值转电压
    float voltage1 = static_cast<float>(adcValue1) * m_vref / m_adcMaxValue;
    float voltage2 = static_cast<float>(adcValue2) * m_vref / m_adcMaxValue;
    
    return processVoltage(voltage1, voltage2);
}

MeasurementData VacuumCalculator::processVoltage(float voltage1, float voltage2)
{
    MeasurementData data;
    data.timestamp = QDateTime::currentMSecsSinceEpoch();

    // 两路采样中，高电位端用于计算分压电阻压降，低电位端作为传感器端电压。
    float lowVoltage = std::min(voltage1, voltage2);
    float highVoltage = std::max(voltage1, voltage2);

    data.voltage1 = m_filter->adaptiveFilter(lowVoltage);
    data.voltage2 = highVoltage;

    // 计算电流: I = (V_high - V_low) / R_divider
    if (std::fabs(m_dividerResistance) > 1e-6f) {
        const float dividerDrop = std::max(0.0f, data.voltage2 - data.voltage1);
        data.current = dividerDrop / m_dividerResistance;
    } else {
        data.current = 0.0f;
    }

    // 计算电阻: R_sensor = V_low / I
    if (std::fabs(data.current) > 1e-9f) {
        const float rawResistance = data.voltage1 / data.current;
        data.resistance = m_resistanceFilter->lowPassFilter(rawResistance);
    } else {
        data.resistance = 0.0f;
    }

    // 通过插值计算真空度
    data.pressure = m_interpolator->interpolate(data.resistance);

    emit dataReady(data);

    return data;
}

void VacuumCalculator::setReferenceVoltage(float vref)
{
    m_vref = vref;
    qDebug() << "Reference voltage set to" << vref << "V";
}

void VacuumCalculator::setAdcResolution(int bits)
{
    m_adcMaxValue = 1 << bits;
    qDebug() << "ADC resolution set to" << bits << "bits, max value:" << m_adcMaxValue;
}

void VacuumCalculator::setDividerResistance(float resistance)
{
    m_dividerResistance = resistance;
    qDebug() << "Divider resistance set to" << resistance << "Ω";
}

void VacuumCalculator::reset()
{
    m_filter->reset();
    m_resistanceFilter->reset();
    m_interpolator->reset();
    qDebug() << "VacuumCalculator reset";
}
