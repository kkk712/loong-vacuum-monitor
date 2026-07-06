/**
 * @file AdcInterpolation.h
 * @brief ADC 插值算法类 - 将电阻值转换为真空度(Pa)
 * 
 * 移植自 STM32 项目的 adc_interpolation.c
 */

#ifndef ADC_INTERPOLATION_H
#define ADC_INTERPOLATION_H

#include <QObject>
#include <QVector>
#include <QString>

/**
 * @brief 查找表数据点结构
 */
struct LookupPoint {
    float adcValue;      // ADC/电阻值
    float physicalValue; // 物理值(Pa)
    float slope;         // 预计算的斜率
};

/**
 * @brief ADC 插值算法类
 * 
 * 使用查找表和线性插值将电阻值转换为真空度
 */
class AdcInterpolation : public QObject
{
    Q_OBJECT

public:
    explicit AdcInterpolation(QObject *parent = nullptr);
    ~AdcInterpolation();

    /**
     * @brief 初始化插值器，预计算斜率
     */
    void initialize();

    /**
     * @brief 执行插值计算
     * @param inputValue 输入的电阻值
     * @return 对应的真空度值(Pa)
     */
    float interpolate(float inputValue);

    /**
     * @brief 从 JSON 文件加载标定数据
     * @param filePath JSON 文件路径
     * @return 是否加载成功
     */
    bool loadCalibrationData(const QString &filePath);

    /**
     * @brief 保存标定数据到 JSON 文件
     * @param filePath JSON 文件路径
     * @return 是否保存成功
     */
    bool saveCalibrationData(const QString &filePath);

    /**
     * @brief 重置插值器状态
     */
    void reset();

    /**
     * @brief 获取查找表大小
     */
    int getLutSize() const { return m_lookupTable.size(); }

private:
    /**
     * @brief 使用二分查找定位区间
     */
    int binarySearch(float value);

    /**
     * @brief 加载默认标定数据
     */
    void loadDefaultCalibration();

private:
    QVector<LookupPoint> m_lookupTable;  // 查找表
    int m_lastIndex;                      // 上次查找的索引（缓存优化）
    bool m_initialized;                   // 是否已初始化
};

#endif // ADC_INTERPOLATION_H

