// ============================================================
// 通信管理器实现
// ============================================================
#include "communicator.h"

#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTcpSocket>
#include <QTcpServer>
#include <QHostAddress>
#include <QAbstractSocket>
#include <QDebug>

Communicator::Communicator(QObject *parent)
    : QObject(parent)
{
}

Communicator::~Communicator()
{
    cleanup();
}

QStringList Communicator::availablePorts()
{
    QStringList list;
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        list << info.portName();
    }
    return list;
}

bool Communicator::isConnected() const
{
    return m_connected;
}

void Communicator::setSerialConfig(const QString &port, int baudRate,
                                   int dataBits, int parity, int stopBits)
{
    m_portName = port;
    m_baudRate = baudRate;
    m_dataBits = dataBits;
    m_parity   = parity;
    m_stopBits = stopBits;
}

void Communicator::setTcpConfig(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;
}

bool Communicator::connectLink(LinkType type)
{
    disconnectLink();   // 先清理旧连接
    m_type = type;
    m_parser.reset();

    if (type == Serial) {
        if (m_portName.isEmpty()) {
            emit errorOccurred(QStringLiteral("请先选择串口"));
            return false;
        }
        m_serial = new QSerialPort(this);
        m_serial->setPortName(m_portName);
        m_serial->setBaudRate(m_baudRate);
        m_serial->setDataBits(static_cast<QSerialPort::DataBits>(m_dataBits));
        m_serial->setParity(static_cast<QSerialPort::Parity>(m_parity));
        m_serial->setStopBits(static_cast<QSerialPort::StopBits>(m_stopBits));
        m_serial->setFlowControl(QSerialPort::NoFlowControl);

        if (!m_serial->open(QIODevice::ReadWrite)) {
            emit errorOccurred(QStringLiteral("串口打开失败：%1").arg(m_serial->errorString()));
            cleanup();
            return false;
        }
        connect(m_serial, &QSerialPort::readyRead, this, &Communicator::onSerialReadyRead);
        m_connected = true;
        emit connected(QStringLiteral("串口 %1 @ %2").arg(m_portName).arg(m_baudRate));
        return true;
    }

    if (type == TcpClient) {
        m_socket = new QTcpSocket(this);
        connect(m_socket, &QTcpSocket::readyRead, this, &Communicator::onTcpReadyRead);
        // Qt 5.14 用老信号 error(QString)；Qt 5.15+ 才改名 errorOccurred
        connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
                this, [this]() { onLinkError(m_socket->errorString()); });
        m_socket->connectToHost(m_host, m_port);
        if (!m_socket->waitForConnected(3000)) {
            emit errorOccurred(QStringLiteral("TCP 连接失败：%1").arg(m_socket->errorString()));
            cleanup();
            return false;
        }
        m_connected = true;
        emit connected(QStringLiteral("TCP 客户端 → %1:%2").arg(m_host).arg(m_port));
        return true;
    }

    // TcpServer
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, [this]() {
        m_socket = m_server->nextPendingConnection();
        connect(m_socket, &QTcpSocket::readyRead, this, &Communicator::onTcpReadyRead);
        connect(m_socket, &QTcpSocket::disconnected, this, [this]() {
            m_connected = false;
            emit disconnected(QStringLiteral("客户端断开"));
        });
        m_connected = true;
        emit connected(QStringLiteral("TCP 服务端 :%1 客户端已接入").arg(m_port));
    });
    if (!m_server->listen(QHostAddress::Any, m_port)) {
        emit errorOccurred(QStringLiteral("TCP 监听失败：%1").arg(m_server->errorString()));
        cleanup();
        return false;
    }
    emit connected(QStringLiteral("TCP 服务端监听 :%1").arg(m_port));
    return true;   // 服务端 listen 成功即算 connected（等待客户端）
}

void Communicator::disconnectLink()
{
    if (!m_serial && !m_socket && !m_server) return;
    cleanup();
    m_connected = false;
    m_parser.reset();
    emit disconnected(QStringLiteral("主动断开"));
}

qint64 Communicator::sendFrame(quint8 cmd, const QByteArray &data)
{
    QByteArray frame = ProtocolParser::build(cmd, data);
    if (frame.isEmpty()) {
        emit errorOccurred(QStringLiteral("帧过长（最大 255 字节）"));
        return -1;
    }
    return sendRaw(frame);
}

qint64 Communicator::sendRaw(const QByteArray &data)
{
    if (m_serial && m_serial->isOpen()) {
        return m_serial->write(data);
    }
    if (m_socket && m_socket->state() == QTcpSocket::ConnectedState) {
        return m_socket->write(data);
    }
    emit errorOccurred(QStringLiteral("链路未连接，无法发送"));
    return -1;
}

void Communicator::processIncoming(const QByteArray &data)
{
    emit rawDataReceived(data);
    // 粘包解析：一次 chunk 可能含 0/1/多帧
    QList<ProtocolFrame> frames = m_parser.parse(data);
    for (const ProtocolFrame &frame : frames) {
        emit frameReceived(frame);
    }
}

void Communicator::onSerialReadyRead()
{
    if (m_serial) {
        processIncoming(m_serial->readAll());
    }
}

void Communicator::onTcpReadyRead()
{
    if (m_socket) {
        processIncoming(m_socket->readAll());
    }
}

void Communicator::onLinkError(const QString &error)
{
    emit errorOccurred(error);
    m_connected = false;
}

void Communicator::cleanup()
{
    if (m_serial) {
        if (m_serial->isOpen()) m_serial->close();
        delete m_serial;
        m_serial = nullptr;
    }
    if (m_socket) {
        m_socket->disconnectFromHost();
        delete m_socket;
        m_socket = nullptr;
    }
    if (m_server) {
        m_server->close();
        delete m_server;
        m_server = nullptr;
    }
}
