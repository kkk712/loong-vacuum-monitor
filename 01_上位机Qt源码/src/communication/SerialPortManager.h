/**
 * @file SerialPortManager.h
 * @brief 串口管理器 - 处理与 STM32 的串口通信
 */

#ifndef SERIAL_PORT_MANAGER_H
#define SERIAL_PORT_MANAGER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTimer>
#include "Protocol.h"

/**
 * @brief 串口配置结构
 */
struct SerialConfig {
    QString portName;
    qint32 baudRate = 115200;
    QSerialPort::DataBits dataBits = QSerialPort::Data8;
    QSerialPort::Parity parity = QSerialPort::NoParity;
    QSerialPort::StopBits stopBits = QSerialPort::OneStop;
    QSerialPort::FlowControl flowControl = QSerialPort::NoFlowControl;
};

/**
 * @brief 串口管理器类
 */
class SerialPortManager : public QObject
{
    Q_OBJECT

public:
    explicit SerialPortManager(QObject *parent = nullptr);
    ~SerialPortManager();

    /**
     * @brief 获取可用串口列表
     */
    static QStringList availablePorts();

    /**
     * @brief 打开串口
     */
    bool open(const SerialConfig &config);

    /**
     * @brief 关闭串口
     */
    void close();

    /**
     * @brief 是否已连接
     */
    bool isConnected() const;

    /**
     * @brief 发送数据
     */
    qint64 send(const QByteArray &data);

    /**
     * @brief 开始采样
     */
    void startSampling();

    /**
     * @brief 停止采样
     */
    void stopSampling();

    /**
     * @brief 获取协议解析器
     */
    Protocol* protocol() { return m_protocol; }

    /**
     * @brief 获取当前配置
     */
    SerialConfig currentConfig() const { return m_config; }

signals:
    /**
     * @brief 连接状态变化
     */
    void connectionChanged(bool connected);

    /**
     * @brief 数据接收信号
     */
    void dataReceived(const QByteArray &data);

    /**
     * @brief 错误信号
     */
    void errorOccurred(const QString &error);

    /**
     * @brief ADC 数据信号（转发自协议层）
     */
    void adcDataReceived(uint16_t adc1, uint16_t adc2, uint32_t timestamp);

private slots:
    void onReadyRead();
    void onError(QSerialPort::SerialPortError error);
    void onHeartbeatTimeout();

private:
    QSerialPort *m_serialPort;
    Protocol *m_protocol;
    QTimer *m_heartbeatTimer;
    SerialConfig m_config;
    bool m_connected;
};

#endif // SERIAL_PORT_MANAGER_H

