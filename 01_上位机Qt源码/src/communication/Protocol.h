/**
 * @file Protocol.h
 * @brief 通信协议定义 - STM32 与龙芯之间的数据格式
 */

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QObject>
#include <QByteArray>
#include <cstdint>

/**
 * @brief 数据帧结构
 * 
 * 帧格式: [帧头(2B)] [长度(1B)] [命令(1B)] [数据(nB)] [校验(1B)] [帧尾(1B)]
 */
#pragma pack(push, 1)
struct DataFrame {
    uint8_t header[2];    // 帧头: 0xAA 0x55
    uint8_t length;       // 数据长度
    uint8_t command;      // 命令字
    uint8_t data[32];     // 数据区
    uint8_t checksum;     // 校验和
    uint8_t tail;         // 帧尾: 0x0D
};
#pragma pack(pop)

/**
 * @brief ADC 数据包结构
 */
struct AdcDataPacket {
    uint16_t adc1;        // ADC 通道1 值
    uint16_t adc2;        // ADC 通道2 值
    uint32_t timestamp;   // 时间戳
};

/**
 * @brief 命令类型枚举
 */
enum class CommandType : uint8_t {
    CMD_ADC_DATA     = 0x01,  // ADC 数据上报
    CMD_HEARTBEAT    = 0x02,  // 心跳包
    CMD_SET_PARAM    = 0x03,  // 设置参数
    CMD_GET_PARAM    = 0x04,  // 获取参数
    CMD_START_SAMPLE = 0x05,  // 开始采样
    CMD_STOP_SAMPLE  = 0x06,  // 停止采样
    CMD_ACK          = 0x10,  // 应答
    CMD_ERROR        = 0xFF   // 错误
};

/**
 * @brief 协议解析器类
 */
class Protocol : public QObject
{
    Q_OBJECT

public:
    explicit Protocol(QObject *parent = nullptr);
    ~Protocol();

    /**
     * @brief 重置解析状态和接收缓冲
     */
    void reset();

    /**
     * @brief 解析接收到的数据
     * @param data 原始字节数据
     */
    void parseData(const QByteArray &data);

    /**
     * @brief 构建 ADC 数据请求帧
     */
    static QByteArray buildStartSampleCommand();

    /**
     * @brief 构建停止采样命令
     */
    static QByteArray buildStopSampleCommand();

    /**
     * @brief 构建心跳包
     */
    static QByteArray buildHeartbeatCommand();

    /**
     * @brief 计算校验和
     */
    static uint8_t calculateChecksum(const uint8_t *data, int length);

signals:
    /**
     * @brief ADC 数据接收信号
     */
    void adcDataReceived(uint16_t adc1, uint16_t adc2, uint32_t timestamp);

    /**
     * @brief 心跳响应信号
     */
    void heartbeatReceived();

    /**
     * @brief 解析错误信号
     */
    void parseError(const QString &error);

private:
    void processFrame(const DataFrame &frame);

private:
    QByteArray m_buffer;           // 接收缓冲区
    static const uint8_t FRAME_HEADER_1 = 0xAA;
    static const uint8_t FRAME_HEADER_2 = 0x55;
    static const uint8_t FRAME_TAIL = 0x0D;
};

#endif // PROTOCOL_H
