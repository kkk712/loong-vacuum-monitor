/**
 * @file AdcInterpolation.cpp
 * @brief ADC 插值算法实现
 */

#include "AdcInterpolation.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>
#include <cmath>

AdcInterpolation::AdcInterpolation(QObject *parent)
    : QObject(parent)
    , m_lastIndex(0)
    , m_initialized(false)
{
    loadDefaultCalibration();
    initialize();
}

AdcInterpolation::~AdcInterpolation()
{
}

void AdcInterpolation::loadDefaultCalibration()
{
    // 默认标定数据 - 移植自 STM32 项目
    const float defaultData[][2] = {
        {14.04227796f, 100000.0f}, {14.09932097f, 82000.0f},
        {14.18936755f, 54500.0f},  {14.29627339f, 38000.0f},
        {14.41988137f, 25166.67f}, {14.5878924f, 8166.67f},
        {14.75251945f, 4583.33f},  {14.89258445f, 2633.33f},
        {15.01923782f, 1616.67f},  {15.07330627f, 988.33f},
        {15.12553261f, 845.0f},    {15.18974418f, 678.33f},
        {15.23784535f, 551.67f},   {15.29724257f, 438.33f},
        {15.37869621f, 336.67f},   {15.46096908f, 256.67f},
        {15.56887462f, 213.33f},   {15.69163312f, 170.0f},
        {15.84658186f, 143.33f},   {16.03410389f, 113.33f},
        {16.50602534f, 90.0f},     {17.02348134f, 73.0f},
        {17.37995087f, 60.5f},     {17.95935829f, 54.67f},
        {18.32102091f, 50.33f},    {18.81582118f, 43.67f},
        {19.03365139f, 40.5f},     {19.3969345f, 35.33f},
        {19.67573454f, 32.17f},    {19.97750376f, 29.67f},
        {20.22627906f, 27.5f},     {20.4750371f, 25.83f},
        {20.70176602f, 24.17f},    {20.91340031f, 23.0f},
        {21.12099172f, 22.0f},     {21.33294514f, 21.0f},
        {21.64034862f, 20.0f},     {21.96907092f, 19.0f},
        {22.54010662f, 18.0f},     {23.11757931f, 17.0f},
        {23.78925135f, 16.0f},     {24.33884538f, 15.0f},
        {24.78341359f, 14.0f},     {25.22571198f, 13.0f},
        {25.54314373f, 12.0f},     {25.80397714f, 11.0f},
        {26.08072384f, 10.0f},     {26.25579348f, 9.8f},
        {26.46911086f, 9.6f},      {26.56870675f, 9.3f},
        {26.67440615f, 9.1f},      {26.76064973f, 9.0f},
        {26.84907258f, 8.8f},      {26.92643818f, 8.6f},
        {27.0216439f, 8.3f},       {27.12226345f, 8.1f},
        {27.2245132f, 8.0f},       {27.29641671f, 7.9f},
        {27.39327852f, 7.8f},      {27.50610733f, 7.5f},
        {27.56876663f, 7.4f},      {27.6562511f, 7.1f},
        {27.73368489f, 7.0f},      {27.83104963f, 6.9f},
        {27.91788255f, 6.6f},      {28.00134533f, 6.5f},
        {28.08865927f, 6.3f},      {28.17477879f, 6.0f},
        {28.34240379f, 5.9f},      {28.4360905f, 5.8f},
        {28.47905997f, 5.6f},      {28.57340897f, 5.5f},
        {28.72560902f, 5.4f},      {28.81292815f, 5.3f},
        {28.880928f, 5.1f},        {28.95015635f, 5.0f},
        {29.10138413f, 4.9f},      {29.18229465f, 4.6f},
        {29.26202746f, 4.5f},      {29.34926572f, 4.3f},
        {29.45008869f, 4.0f},      {29.55101238f, 3.9f},
        {29.6463659f, 3.7f},       {29.74733111f, 3.5f}
    };

    m_lookupTable.clear();
    int count = sizeof(defaultData) / sizeof(defaultData[0]);
    
    for (int i = 0; i < count; ++i) {
        LookupPoint point;
        point.adcValue = defaultData[i][0];
        point.physicalValue = defaultData[i][1];
        point.slope = 0.0f;
        m_lookupTable.append(point);
    }
}

void AdcInterpolation::initialize()
{
    // 预计算每个区间的斜率
    for (int i = 0; i < m_lookupTable.size() - 1; ++i) {
        float adcDiff = m_lookupTable[i + 1].adcValue - m_lookupTable[i].adcValue;
        if (std::fabs(adcDiff) > 1e-6f) {
            m_lookupTable[i].slope = 
                (m_lookupTable[i + 1].physicalValue - m_lookupTable[i].physicalValue) / adcDiff;
        } else {
            m_lookupTable[i].slope = 0.0f;
        }
    }
    
    if (!m_lookupTable.isEmpty()) {
        m_lookupTable.last().slope = 0.0f;
    }
    
    m_initialized = true;
    qDebug() << "AdcInterpolation initialized with" << m_lookupTable.size() << "points";
}

float AdcInterpolation::interpolate(float inputValue)
{
    if (!m_initialized || m_lookupTable.isEmpty()) {
        return 0.0f;
    }

    // 边界检查
    if (inputValue <= m_lookupTable.first().adcValue) {
        m_lastIndex = 0;
        return m_lookupTable.first().physicalValue;
    }
    
    if (inputValue >= m_lookupTable.last().adcValue) {
        m_lastIndex = m_lookupTable.size() - 1;
        return m_lookupTable.last().physicalValue;
    }

    // 先检查缓存的索引附近
    int idx = m_lastIndex;
    if (idx < m_lookupTable.size() - 1) {
        if (inputValue >= m_lookupTable[idx].adcValue && 
            inputValue < m_lookupTable[idx + 1].adcValue) {
            // 命中缓存
        } else {
            // 二分查找
            idx = binarySearch(inputValue);
        }
    } else {
        idx = binarySearch(inputValue);
    }

    m_lastIndex = idx;
    
    // 线性插值
    const LookupPoint &point = m_lookupTable[idx];
    return point.physicalValue + (inputValue - point.adcValue) * point.slope;
}

int AdcInterpolation::binarySearch(float value)
{
    int low = 0;
    int high = m_lookupTable.size() - 1;
    
    while (low <= high) {
        int mid = low + ((high - low) >> 1);
        
        if (m_lookupTable[mid].adcValue < value) {
            low = mid + 1;
        } else if (m_lookupTable[mid].adcValue > value) {
            high = mid - 1;
        } else {
            return mid;
        }
    }
    
    return qMax(0, low - 1);
}

void AdcInterpolation::reset()
{
    m_lastIndex = 0;
}

