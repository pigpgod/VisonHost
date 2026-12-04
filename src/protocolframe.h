// ============================================================
// 自定义通信协议帧 —— 阶段 7
//
// 帧格式（工业上位机最常用的 TL-LV 变体）：
// ┌──────┬──────┬──────┬─────────┬──────┬──────┐
// │ 0xAA │ 0x55 │ LEN  │ CMD+DATA│ CHECK│ 0x0D │
// │ 帧头2│      │ 1字节│  N字节  │ 异或 │ 帧尾 │
// └──────┴──────┴──────┴─────────┴──────┴──────┘
//   CHECK = CMD 到 DATA 所有字节的异或（简单但有效的校验）
//
// 【关键难点·粘包拆分】TCP/串口是字节流，可能：
//   • 一次收到半帧   → 缓存等待剩余
//   • 一次收到两帧半 → 拆出完整帧，剩余缓存
//   ProtocolParser 用 QByteArray 缓冲 + 状态机解决
// ============================================================
#ifndef PROTOCOLFRAME_H
#define PROTOCOLFRAME_H

#include <QByteArray>
#include <QList>
#include <QString>

struct ProtocolFrame
{
    quint8  cmd  = 0;
    QByteArray data;

    QString toString() const;   // 十六进制可读性输出
};

class ProtocolParser
{
public:
    // 打包：把命令+数据封装成完整帧（发送用）
    static QByteArray build(quint8 cmd, const QByteArray &data);

    // 解析：喂入收到的字节流，返回拆出的完整帧列表
    QList<ProtocolFrame> parse(const QByteArray &chunk);

    // 清空缓冲（断开连接时调用）
    void reset();

    // 当前缓冲字节数（调试用）
    int bufferedSize() const { return m_buffer.size(); }

private:
    QByteArray m_buffer;   // 累积未解析的字节
};

#endif // PROTOCOLFRAME_H
