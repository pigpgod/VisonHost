// ============================================================
// 通信面板实现
// ============================================================
#include "commpanel.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>
#include <QDateTime>

CommPanel::CommPanel(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("通信面板 · 阶段 7"));
    resize(760, 620);

    m_comm = new Communicator(this);
    // 【信号槽解耦】通信层只发信号，UI 只订阅
    connect(m_comm, &Communicator::connected,      this, &CommPanel::onConnected);
    connect(m_comm, &Communicator::disconnected,   this, &CommPanel::onDisconnected);
    connect(m_comm, &Communicator::frameReceived,  this, &CommPanel::onFrameReceived);
    connect(m_comm, &Communicator::rawDataReceived,this, &CommPanel::onRawDataReceived);
    connect(m_comm, &Communicator::errorOccurred,  this, &CommPanel::onError);

    buildUi();
    onRefreshPorts();
    updateUiState();
}

CommPanel::~CommPanel()
{
    m_comm->disconnectLink();
}

void CommPanel::buildUi()
{
    auto *root = new QVBoxLayout(this);

    // ===== 链路类型 =====
    auto *typeGroup = new QGroupBox(QStringLiteral("链路类型"), this);
    auto *typeLayout = new QHBoxLayout(typeGroup);
    m_serialRadio = new QRadioButton(QStringLiteral("串口"), typeGroup);
    m_tcpClientRadio = new QRadioButton(QStringLiteral("TCP 客户端"), typeGroup);
    m_tcpServerRadio = new QRadioButton(QStringLiteral("TCP 服务端"), typeGroup);
    m_serialRadio->setChecked(true);
    typeLayout->addWidget(m_serialRadio);
    typeLayout->addWidget(m_tcpClientRadio);
    typeLayout->addWidget(m_tcpServerRadio);
    typeLayout->addStretch();
    connect(m_serialRadio, &QRadioButton::clicked, this, &CommPanel::onLinkTypeChanged);
    connect(m_tcpClientRadio, &QRadioButton::clicked, this, &CommPanel::onLinkTypeChanged);
    connect(m_tcpServerRadio, &QRadioButton::clicked, this, &CommPanel::onLinkTypeChanged);
    root->addWidget(typeGroup);

    // ===== 串口参数 =====
    auto *serialGroup = new QGroupBox(QStringLiteral("串口参数"), this);
    auto *serialLayout = new QFormLayout(serialGroup);
    m_portCombo = new QComboBox(serialGroup);
    auto *refreshBtn = new QPushButton(QStringLiteral("刷新端口"), serialGroup);
    auto *portRow = new QWidget(serialGroup);
    auto *portRowLayout = new QHBoxLayout(portRow);
    portRowLayout->setContentsMargins(0, 0, 0, 0);
    portRowLayout->addWidget(m_portCombo, 1);
    portRowLayout->addWidget(refreshBtn);
    serialLayout->addRow(QStringLiteral("端口"), portRow);

    m_baudCombo = new QComboBox(serialGroup);
    m_baudCombo->addItems({ "9600", "19200", "38400", "57600", "115200", "230400", "460800" });
    m_baudCombo->setCurrentText("115200");
    serialLayout->addRow(QStringLiteral("波特率"), m_baudCombo);

    m_dataBitsCombo = new QComboBox(serialGroup);
    m_dataBitsCombo->addItems({ "8", "7", "6", "5" });
    serialLayout->addRow(QStringLiteral("数据位"), m_dataBitsCombo);

    m_parityCombo = new QComboBox(serialGroup);
    m_parityCombo->addItems({ "None", "Even", "Odd", "Space", "Mark" });
    serialLayout->addRow(QStringLiteral("校验位"), m_parityCombo);

    m_stopBitsCombo = new QComboBox(serialGroup);
    m_stopBitsCombo->addItems({ "1", "1.5", "2" });
    serialLayout->addRow(QStringLiteral("停止位"), m_stopBitsCombo);

    connect(refreshBtn, &QPushButton::clicked, this, &CommPanel::onRefreshPorts);
    root->addWidget(serialGroup);

    // ===== TCP 参数 =====
    auto *tcpGroup = new QGroupBox(QStringLiteral("TCP 参数"), this);
    auto *tcpLayout = new QFormLayout(tcpGroup);
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), tcpGroup);
    tcpLayout->addRow(QStringLiteral("主机地址"), m_hostEdit);
    m_tcpPortEdit = new QLineEdit(QStringLiteral("8888"), tcpGroup);
    tcpLayout->addRow(QStringLiteral("端口"), m_tcpPortEdit);
    root->addWidget(tcpGroup);

    // ===== 连接控制 =====
    auto *ctrlRow = new QHBoxLayout();
    m_connectBtn = new QPushButton(QStringLiteral("连接"), this);
    m_disconnectBtn = new QPushButton(QStringLiteral("断开"), this);
    auto *clearBtn = new QPushButton(QStringLiteral("清空日志"), this);
    m_statusLabel = new QLabel(QStringLiteral("状态：未连接"), this);
    ctrlRow->addWidget(m_connectBtn);
    ctrlRow->addWidget(m_disconnectBtn);
    ctrlRow->addWidget(clearBtn);
    ctrlRow->addStretch();
    ctrlRow->addWidget(m_statusLabel);
    root->addLayout(ctrlRow);

    connect(m_connectBtn, &QPushButton::clicked, this, &CommPanel::onConnect);
    connect(m_disconnectBtn, &QPushButton::clicked, this, &CommPanel::onDisconnect);
    connect(clearBtn, &QPushButton::clicked, this, &CommPanel::onClearLog);

    // ===== 发送区 =====
    auto *sendGroup = new QGroupBox(QStringLiteral("发送测试数据"), this);
    auto *sendLayout = new QHBoxLayout(sendGroup);
    m_cmdCombo = new QComboBox(sendGroup);
    m_cmdCombo->addItems({ "0x01 查询状态", "0x02 启动检测", "0x03 停止检测", "0x10 自定义" });
    m_sendDataEdit = new QLineEdit(sendGroup);
    m_sendDataEdit->setPlaceholderText(QStringLiteral("十六进制数据，如 01 03 00 01"));
    auto *sendBtn = new QPushButton(QStringLiteral("发送帧"), sendGroup);
    sendLayout->addWidget(m_cmdCombo);
    sendLayout->addWidget(m_sendDataEdit, 1);
    sendLayout->addWidget(sendBtn);
    root->addWidget(sendGroup);
    connect(sendBtn, &QPushButton::clicked, this, &CommPanel::onSend);

    // ===== 日志 =====
    auto *logGroup = new QGroupBox(QStringLiteral("收发日志"), this);
    auto *logLayout = new QVBoxLayout(logGroup);
    m_logView = new QPlainTextEdit(logGroup);
    m_logView->setReadOnly(true);
    logLayout->addWidget(m_logView);
    root->addWidget(logGroup);

    appendLog(QStringLiteral("通信面板就绪。选择链路类型并连接。"));
}

void CommPanel::onLinkTypeChanged()
{
    //  groupings 禁用不适用的参数区
    bool serial = m_serialRadio->isChecked();
    auto groups = findChildren<QGroupBox *>();
    for (QGroupBox *g : groups) {
        if (g->title() == QStringLiteral("串口参数")) g->setEnabled(serial);
        if (g->title() == QStringLiteral("TCP 参数")) g->setEnabled(!serial);
    }
}

void CommPanel::onRefreshPorts()
{
    m_portCombo->clear();
    m_portCombo->addItems(Communicator::availablePorts());
    if (m_portCombo->count() == 0) {
        m_portCombo->addItem(QStringLiteral("（无可用串口）"));
    }
}

void CommPanel::updateUiState()
{
    bool connected = m_comm->isConnected();
    m_connectBtn->setEnabled(!connected);
    m_disconnectBtn->setEnabled(connected);
}

void CommPanel::onConnect()
{
    Communicator::LinkType type = Communicator::Serial;
    if (m_tcpClientRadio->isChecked()) type = Communicator::TcpClient;
    else if (m_tcpServerRadio->isChecked()) type = Communicator::TcpServer;

    if (type == Communicator::Serial) {
        m_comm->setSerialConfig(m_portCombo->currentText(),
                                m_baudCombo->currentText().toInt(),
                                m_dataBitsCombo->currentText().toInt(),
                                m_parityCombo->currentIndex(),
                                m_stopBitsCombo->currentIndex() == 2 ? 2 : 1);
    } else {
        m_comm->setTcpConfig(m_hostEdit->text(), m_tcpPortEdit->text().toUShort());
    }

    m_comm->connectLink(type);
}

void CommPanel::onDisconnect()
{
    m_comm->disconnectLink();
}

void CommPanel::onSend()
{
    // 命令码：下拉前三项固定，第四项可自定义（取输入第一个字节）
    quint8 cmd = 0x01;
    int idx = m_cmdCombo->currentIndex();
    if (idx == 0) cmd = 0x01;
    else if (idx == 1) cmd = 0x02;
    else if (idx == 2) cmd = 0x03;
    else {
        QByteArray first = QByteArray::fromHex(m_sendDataEdit->text().toLatin1());
        cmd = first.isEmpty() ? 0x10 : static_cast<quint8>(first.at(0));
    }

    QByteArray data = QByteArray::fromHex(m_sendDataEdit->text().toLatin1());
    qint64 sent = m_comm->sendFrame(cmd, data);
    if (sent > 0) {
        appendLog(QStringLiteral("发送 %1 字节: CMD=0x%2 DATA=%3")
                  .arg(sent).arg(cmd, 2, 16, QLatin1Char('0'))
                  .arg(QString::fromLatin1(data.toHex(' '))), "#1565c0");
    }
}

void CommPanel::onConnected(const QString &info)
{
    m_statusLabel->setText(QStringLiteral("状态：%1").arg(info));
    m_statusLabel->setStyleSheet("color:#0F6E56;");
    appendLog(QStringLiteral("已连接：%1").arg(info), "#0F6E56");
    updateUiState();
}

void CommPanel::onDisconnected(const QString &reason)
{
    m_statusLabel->setText(QStringLiteral("状态：未连接（%1）").arg(reason));
    m_statusLabel->setStyleSheet("color:#888780;");
    appendLog(QStringLiteral("断开：%1").arg(reason));
    updateUiState();
}

void CommPanel::onFrameReceived(const ProtocolFrame &frame)
{
    appendLog(QStringLiteral("收到帧 → %1").arg(frame.toString()), "#0F6E56");
}

void CommPanel::onRawDataReceived(const QByteArray &data)
{
    appendLog(QStringLiteral("原始字节(%1): %2")
              .arg(data.size()).arg(QString::fromLatin1(data.toHex(' '))));
}

void CommPanel::onError(const QString &error)
{
    appendLog(QStringLiteral("错误：%1").arg(error), "#A32D2D");
    m_statusLabel->setText(QStringLiteral("状态：错误"));
    m_statusLabel->setStyleSheet("color:#A32D2D;");
    updateUiState();
}

void CommPanel::onClearLog()
{
    m_logView->clear();
}

void CommPanel::appendLog(const QString &text, const QString &color)
{
    QString time = QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss"));
    QString line = QStringLiteral("[%1] %2").arg(time).arg(text);
    if (!color.isEmpty()) {
        m_logView->appendHtml(QStringLiteral("<span style='color:%1'>%2</span>")
                              .arg(color).arg(line));
    } else {
        m_logView->appendPlainText(line);
    }
}
