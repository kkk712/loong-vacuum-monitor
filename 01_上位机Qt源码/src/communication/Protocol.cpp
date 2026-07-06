/**
 * @file Protocol.cpp
 * @brief 通信协议实现
 */

#include "Protocol.h"
#include <QDebug>

Protocol::Protocol(QObject *parent)
    : QObject(parent)
{
}

Protocol::~Protocol()
{
}

void Protocol::reset()
{
    m_buffer.clear();
}

void Protocol::parseData(const QByteArray &data)
{
    m_buffer.append(data);

    // 查找帧头
    while (m_buffer.size() >= 6) {  // 最小帧长度
        int headerPos = -1;
        
        // 查找帧头 0xAA 0x55
        for (int i = 0; i < m_buffer.size() - 1; ++i) {
            if (static_cast<uint8_t>(m_buffer[i]) == FRAME_HEADER_1 &&
                static_cast<uint8_t>(m_buffer[i + 1]) == FRAME_HEADER_2) {
                headerPos = i;
                break;
            }
        }

        if (headerPos < 0) {
            m_buffer.clear();
            return;
        }

        // 丢弃帧头之前的数据
        if (headerPos > 0) {
            m_buffer.remove(0, headerPos);
        }

        // 检查是否有足够的数据
        if (m_buffer.size() < 6) {
            return;
        }

        // 获取数据长度
        uint8_t dataLen = static_cast<uint8_t>(m_buffer[2]);
        int frameLen = 6 + dataLen;  // 帧头(2) + 长度(1) + 命令(1) + 数据(n) + 校验(1) + 帧尾(1)

        if (m_buffer.size() < frameLen) {
            return;  // 等待更多数据
        }

        // 检查帧尾
        if (static_cast<uint8_t>(m_buffer[frameLen - 1]) != FRAME_TAIL) {
            m_buffer.remove(0, 2);  // 跳过错误的帧头
            emit parseError("Invalid frame tail");
            continue;
        }

        // 校验
        uint8_t checksum = calculateChecksum(
            reinterpret_cast<const uint8_t*>(m_buffer.constData() + 2),
            dataLen + 2);  // 长度 + 命令 + 数据

        if (checksum != static_cast<uint8_t>(m_buffer[frameLen - 2])) {
            m_buffer.remove(0, 2);
            emit parseError("Checksum error");
            continue;
        }

        // 解析帧
        DataFrame frame;
        frame.header[0] = FRAME_HEADER_1;
        frame.header[1] = FRAME_HEADER_2;
        frame.length = dataLen;
        frame.command = static_cast<uint8_t>(m_buffer[3]);
        memcpy(frame.data, m_buffer.constData() + 4, dataLen);
        frame.checksum = checksum;
        frame.tail = FRAME_TAIL;

        processFrame(frame);

        // 移除已处理的帧
        m_buffer.remove(0, frameLen);
    }
}

void Protocol::processFrame(const DataFrame &frame)
{
    CommandType cmd = static_cast<CommandType>(frame.command);

    switch (cmd) {
    case CommandType::CMD_ADC_DATA: {
        if (frame.length >= sizeof(AdcDataPacket)) {
            const AdcDataPacket *packet = reinterpret_cast<const AdcDataPacket*>(frame.data);
            emit adcDataReceived(packet->adc1, packet->adc2, packet->timestamp);
        }
        break;
    }
    case CommandType::CMD_HEARTBEAT:
        emit heartbeatReceived();
        break;
    default:
        qDebug() << "Unknown command:" << frame.command;
        break;
    }
}

QByteArray Protocol::buildStartSampleCommand()
{
    QByteArray frame;
    frame.append(static_cast<char>(FRAME_HEADER_1));
    frame.append(static_cast<char>(FRAME_HEADER_2));
    frame.append(static_cast<char>(0x00));  // 数据长度
    frame.append(static_cast<char>(static_cast<uint8_t>(CommandType::CMD_START_SAMPLE)));
    frame.append(static_cast<char>(calculateChecksum(
        reinterpret_cast<const uint8_t*>(frame.constData() + 2), 2)));
    frame.append(static_cast<char>(FRAME_TAIL));
    return frame;
}

QByteArray Protocol::buildStopSampleCommand()
{
    QByteArray frame;
    frame.append(static_cast<char>(FRAME_HEADER_1));
    frame.append(static_cast<char>(FRAME_HEADER_2));
    frame.append(static_cast<char>(0x00));
    frame.append(static_cast<char>(static_cast<uint8_t>(CommandType::CMD_STOP_SAMPLE)));
    frame.append(static_cast<char>(calculateChecksum(
        reinterpret_cast<const uint8_t*>(frame.constData() + 2), 2)));
    frame.append(static_cast<char>(FRAME_TAIL));
    return frame;
}

QByteArray Protocol::buildHeartbeatCommand()
{
    QByteArray frame;
    frame.append(static_cast<char>(FRAME_HEADER_1));
    frame.append(static_cast<char>(FRAME_HEADER_2));
    frame.append(static_cast<char>(0x00));
    frame.append(static_cast<char>(static_cast<uint8_t>(CommandType::CMD_HEARTBEAT)));
    frame.append(static_cast<char>(calculateChecksum(
        reinterpret_cast<const uint8_t*>(frame.constData() + 2), 2)));
    frame.append(static_cast<char>(FRAME_TAIL));
    return frame;
}

uint8_t Protocol::calculateChecksum(const uint8_t *data, int length)
{
    uint8_t sum = 0;
    for (int i = 0; i < length; ++i) {
        sum += data[i];
    }
    return sum;
}
