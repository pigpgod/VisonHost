// ============================================================
// 通信管理器 —— 串口 / TCP 统一封装（阶段 7）
//
// 【设计】一个接口，两种链路：
//   • 串口：QSerialPort
//   • TCP ：QTcpSocket（客户端）+ QTcpServer（服务端）
//
// 对外只暴露：connect/disconnect/send + 三个信号
// UI 不关心底层是串口还是 TCP —— 这是"面向接口编程"的实践
// ============================================================
#ifndef COMMUNICATOR_H
#define COMMUNICATOR_H

#include <QObject>
#include <QByteArray>
#include <QStringList>
#include "protocolframe.h"

class QSerialPort;
class QTcpSocket;
class QTcpServer;

class Communicator : public QObject
{
    Q_OBJECT

public:
    enum LinkType { Serial, TcpClient, TcpServer };

    explicit Communicator(QObject *parent = nullptr);
    ~Communicator() override;

    bool isConnected() const;

    // 串口配置
    void setSerialConfig(const QString &port, int baudRate, int dataBits,
                         int parity, int stopBits);
    static QStringList availablePorts();   // 枚举可用串口

    // TCP 配置
    void setTcpConfig(const QString &host, quint16 port);

public slots:
    bool connectLink(LinkType type);
    void disconnectLink();
    qint64 sendFrame(quint8 cmd, const QByteArray &data);
    qint64 sendRaw(const QByteArray &data);

signals:
    void connected(const QString &info);
    void disconnected(const QString &reason);
    void frameReceived(const ProtocolFrame &frame);
    void rawDataReceived(const QByteArray &data);
    void errorOccurred(const QString &error);

private slots:
    void onSerialReadyRead();
    void onTcpReadyRead();
    void onLinkError(const QString &error);

private:
    void processIncoming(const QByteArray &data);
    void cleanup();

    QSerialPort *m_serial   = nullptr;
    QTcpSocket  *m_socket   = nullptr;
    QTcpServer  *m_server   = nullptr;

    // 串口参数
    QString m_portName;
    int     m_baudRate = 115200;
    int     m_dataBits = 8;
    int     m_parity   = 0;   // 0=None 1=Even 2=Odd
    int     m_stopBits = 1;   // 1=One 2=Two

    // TCP 参数
    QString m_host = QStringLiteral("127.0.0.1");
    quint16 m_port = 8888;

    LinkType m_type = Serial;
    bool     m_connected = false;
    ProtocolParser m_parser;   // 粘包处理器
};

#endif // COMMUNICATOR_H
