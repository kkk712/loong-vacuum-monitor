/**
 * @file DataFilter.cpp
 * @brief 数据滤波器实现
 */

#include "DataFilter.h"
#include <cmath>
#include <QDebug>

DataFilter::DataFilter(QObject *parent)
    : QObject(parent)
    , m_previousValue(0.0f)
    , m_adaptiveAlpha(0.1f)
    , m_noiseThreshold(0.02f)
    , m_adaptiveInitialized(false)
    , m_lowPassAlpha(0.2f)
    , m_filteredValue(0.0f)
    , m_lowPassInitialized(false)
    , m_averageSize(10)
    , m_averageIndex(0)
    , m_averageSum(0.0f)
    , m_averageInitialized(false)
{
    m_averageBuffer.resize(m_averageSize);
    m_averageBuffer.fill(0.0f);
}

DataFilter::~DataFilter()
{
}

float DataFilter::adaptiveFilter(float currentValue)
{
    if (!m_adaptiveInitialized) {
        m_previousValue = currentValue;
        m_adaptiveInitialized = true;
        return currentValue;
    }

    // 计算变化幅度
    float diff = std::fabs(currentValue - m_previousValue);

    // 根据变化幅度调整 alpha
    if (diff > m_noiseThreshold) {
        m_adaptiveAlpha = 0.9f;  // 快速响应
    } else {
        m_adaptiveAlpha = 0.1f;  // 平滑滤波
    }

    // 应用滤波
    float result = m_adaptiveAlpha * currentValue + (1.0f - m_adaptiveAlpha) * m_previousValue;
    m_previousValue = result;

    return result;
}

float DataFilter::lowPassFilter(float rawValue)
{
    if (!m_lowPassInitialized) {
        m_filteredValue = rawValue;
        m_lowPassInitialized = true;
        return m_filteredValue;
    }

    // 一阶 IIR 低通滤波
    m_filteredValue = m_lowPassAlpha * rawValue + (1.0f - m_lowPassAlpha) * m_filteredValue;

    return m_filteredValue;
}

float DataFilter::movingAverageFilter(float value)
{
    if (!m_averageInitialized) {
        // 初始化：用第一个值填充整个缓冲区
        m_averageBuffer.fill(value);
        m_averageSum = value * m_averageSize;
        m_averageInitialized = true;
        return value;
    }

    // 减去最旧的值，加上新值
    m_averageSum -= m_averageBuffer[m_averageIndex];
    m_averageBuffer[m_averageIndex] = value;
    m_averageSum += value;

    // 移动索引
    m_averageIndex = (m_averageIndex + 1) % m_averageSize;

    return m_averageSum / m_averageSize;
}

void DataFilter::setLowPassAlpha(float alpha)
{
    m_lowPassAlpha = qBound(0.01f, alpha, 1.0f);
}

void DataFilter::setNoiseThreshold(float threshold)
{
    m_noiseThreshold = threshold;
}

void DataFilter::setMovingAverageSize(int size)
{
    if (size > 0 && size != m_averageSize) {
        m_averageSize = size;
        m_averageBuffer.resize(size);
        reset();
    }
}

void DataFilter::reset()
{
    m_previousValue = 0.0f;
    m_adaptiveInitialized = false;

    m_filteredValue = 0.0f;
    m_lowPassInitialized = false;

    m_averageBuffer.fill(0.0f);
    m_averageIndex = 0;
    m_averageSum = 0.0f;
    m_averageInitialized = false;

    qDebug() << "DataFilter reset";
}
