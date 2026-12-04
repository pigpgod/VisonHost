// ============================================================
// 通信面板 —— 阶段 7 UI
// 独立对话框：链路选择 / 参数配置 / 连接管理 / 收发测试
// 与 Communicator 通过信号槽交互，UI 不碰底层 API
// ============================================================
#ifndef COMMPANEL_H
#define COMMPANEL_H

#include <QDialog>
#include "communicator.h"

class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QLabel;
class QPushButton;
class QRadioButton;

class CommPanel : public QDialog
{
    Q_OBJECT

public:
    explicit CommPanel(QWidget *parent = nullptr);
    ~CommPanel() override;

private slots:
    void onLinkTypeChanged();
    void onRefreshPorts();
    void onConnect();
    void onDisconnect();
    void onSend();
    void onConnected(const QString &info);
    void onDisconnected(const QString &reason);
    void onFrameReceived(const ProtocolFrame &frame);
    void onRawDataReceived(const QByteArray &data);
    void onError(const QString &error);
    void onClearLog();

private:
    void buildUi();
    void appendLog(const QString &text, const QString &color = QString());
    void updateUiState();

    Communicator *m_comm = nullptr;

    QRadioButton *m_serialRadio = nullptr;
    QRadioButton *m_tcpClientRadio = nullptr;
    QRadioButton *m_tcpServerRadio = nullptr;

    QComboBox *m_portCombo   = nullptr;
    QComboBox *m_baudCombo   = nullptr;
    QComboBox *m_dataBitsCombo = nullptr;
    QComboBox *m_parityCombo = nullptr;
    QComboBox *m_stopBitsCombo = nullptr;

    QLineEdit *m_hostEdit = nullptr;
    QLineEdit *m_tcpPortEdit = nullptr;
    QLineEdit *m_sendDataEdit = nullptr;
    QComboBox *m_cmdCombo = nullptr;

    QPushButton *m_connectBtn = nullptr;
    QPushButton *m_disconnectBtn = nullptr;
    QLabel      *m_statusLabel = nullptr;
    QPlainTextEdit *m_logView = nullptr;
};

#endif // COMMPANEL_H
