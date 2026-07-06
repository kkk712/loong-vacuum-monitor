/**
 * @file SerialPortManager.cpp
 * @brief 串口管理器实现
 */

#include "SerialPortManager.h"
#include <QDebug>

SerialPortManager::SerialPortManager(QObject *parent)
    : QObject(parent)
    , m_connected(false)
{
    m_serialPort = new QSerialPort(this);
    m_protocol = new Protocol(this);
    m_heartbeatTimer = new QTimer(this);

    // 连接信号
    connect(m_serialPort, &QSerialPort::readyRead,
            this, &SerialPortManager::onReadyRead);
    connect(m_serialPort, &QSerialPort::errorOccurred,
            this, &SerialPortManager::onError);

    // 协议层信号转发
    connect(m_protocol, &Protocol::adcDataReceived,
            this, &SerialPortManager::adcDataReceived);
    connect(m_protocol, &Protocol::parseError,
            this, [](const QString &error) {
        Q_UNUSED(error)
    });

    // 心跳定时器
    connect(m_heartbeatTimer, &QTimer::timeout,
            this, &SerialPortManager::onHeartbeatTimeout);
}

SerialPortManager::~SerialPortManager()
{
    close();
}

QStringList SerialPortManager::availablePorts()
{
    QStringList ports;
    const auto infos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : infos) {
        ports << info.portName();
    }
    return ports;
}

bool SerialPortManager::open(const SerialConfig &config)
{
    if (m_serialPort->isOpen()) {
        close();
    }

    m_protocol->reset();
    m_config = config;
    m_serialPort->setPortName(config.portName);
    m_serialPort->setBaudRate(config.baudRate);
    m_serialPort->setDataBits(config.dataBits);
    m_serialPort->setParity(config.parity);
    m_serialPort->setStopBits(config.stopBits);
    m_serialPort->setFlowControl(config.flowControl);

    if (m_serialPort->open(QIODevice::ReadWrite)) {
        m_serialPort->clear(QSerialPort::AllDirections);
        m_connected = true;
        m_heartbeatTimer->start(3000);  // 3秒心跳
        emit connectionChanged(true);
        qDebug() << "Serial port opened:" << config.portName;
        return true;
    } else {
        emit errorOccurred(m_serialPort->errorString());
        qDebug() << "Failed to open serial port:" << m_serialPort->errorString();
        return false;
    }
}

void SerialPortManager::close()
{
    m_heartbeatTimer->stop();
    m_protocol->reset();
    
    if (m_serialPort->isOpen()) {
        m_serialPort->clear(QSerialPort::AllDirections);
        m_serialPort->close();
    }
    
    if (m_connected) {
        m_connected = false;
        emit connectionChanged(false);
        qDebug() << "Serial port closed";
    }
}

bool SerialPortManager::isConnected() const
{
    return m_connected && m_serialPort->isOpen();
}

qint64 SerialPortManager::send(const QByteArray &data)
{
    if (!isConnected()) {
        return -1;
    }
    return m_serialPort->write(data);
}

void SerialPortManager::startSampling()
{
    if (isConnected()) {
        send(Protocol::buildStartSampleCommand());
        qDebug() << "Start sampling command sent";
    }
}

void SerialPortManager::stopSampling()
{
    if (isConnected()) {
        send(Protocol::buildStopSampleCommand());
        qDebug() << "Stop sampling command sent";
    }
}

void SerialPortManager::onReadyRead()
{
    QByteArray data = m_serialPort->readAll();
    emit dataReceived(data);
    m_protocol->parseData(data);
}

void SerialPortManager::onError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) {
        return;
    }

    QString errorMsg = m_serialPort->errorString();
    qDebug() << "Serial port error:" << errorMsg;

    if (error == QSerialPort::ResourceError) {
        close();
    }

    emit errorOccurred(errorMsg);
}

void SerialPortManager::onHeartbeatTimeout()
{
    if (isConnected()) {
        send(Protocol::buildHeartbeatCommand());
    }
}
