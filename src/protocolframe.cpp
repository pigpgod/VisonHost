// ============================================================
// 协议帧实现
// ============================================================
#include "protocolframe.h"

#include <QtEndian>

namespace {
    constexpr quint8 HEADER1 = 0xAA;
    constexpr quint8 HEADER2 = 0x55;
    constexpr quint8 FOOTER  = 0x0D;
    constexpr int    MIN_FRAME_SIZE = 6;   // H1 H2 LEN CMD CHECK FOOTER
}

QString ProtocolFrame::toString() const
{
    return QStringLiteral("CMD=0x%1 DATA=%2")
        .arg(cmd, 2, 16, QLatin1Char('0'))
        .arg(QString::fromLatin1(data.toHex(' ')));
}

QByteArray ProtocolParser::build(quint8 cmd, const QByteArray &data)
{
    // LEN = CMD(1) + DATA(n)，校验范围覆盖 CMD+DATA
    int payloadLen = 1 + data.size();
    if (payloadLen > 255) {
        return QByteArray();   // 单帧最大 255 字节，超长拒绝
    }

    QByteArray frame;
    frame.reserve(payloadLen + 4);
    frame.append(static_cast<char>(HEADER1));
    frame.append(static_cast<char>(HEADER2));
    frame.append(static_cast<char>(payloadLen));

    quint8 check = cmd;
    frame.append(static_cast<char>(cmd));
    for (int i = 0; i < data.size(); ++i) {
        quint8 b = static_cast<quint8>(data.at(i));
        check ^= b;
        frame.append(static_cast<char>(b));
    }
    frame.append(static_cast<char>(check));
    frame.append(static_cast<char>(FOOTER));
    return frame;
}

QList<ProtocolFrame> ProtocolParser::parse(const QByteArray &chunk)
{
    QList<ProtocolFrame> frames;
    m_buffer.append(chunk);

    // 【粘包处理循环】只要缓冲里能凑出一帧就继续拆
    while (m_buffer.size() >= MIN_FRAME_SIZE) {
        // 1) 找帧头：丢弃帧头之前的垃圾字节（噪声/残留）
        int headerPos = -1;
        for (int i = 0; i + 1 < m_buffer.size(); ++i) {
            if (static_cast<quint8>(m_buffer.at(i)) == HEADER1 &&
                static_cast<quint8>(m_buffer.at(i + 1)) == HEADER2) {
                headerPos = i;
                break;
            }
        }
        if (headerPos < 0) {
            // 没有帧头，只保留最后 1 字节（可能是半个帧头）
            m_buffer.remove(0, m_buffer.size() - 1);
            break;
        }
        if (headerPos > 0) {
            m_buffer.remove(0, headerPos);   // 丢弃垃圾字节
        }

        // 2) 帧头齐了，但长度字节还没到 → 等下一批
        if (m_buffer.size() < 3) break;

        quint8 payloadLen = static_cast<quint8>(m_buffer.at(2));
        if (payloadLen == 0) {
            m_buffer.remove(0, 2);   // 非法长度，跳过帧头重找
            continue;
        }

        // 完整帧长度 = 帧头2 + LEN1 + payload + CHECK1 + FOOTER1
        int totalLen = 3 + payloadLen + 2;
        if (m_buffer.size() < totalLen) break;   // 半帧，等下一批

        // 3) 校验帧尾
        if (static_cast<quint8>(m_buffer.at(totalLen - 1)) != FOOTER) {
            m_buffer.remove(0, 2);   // 帧尾错，丢弃帧头重同步
            continue;
        }

        // 4) 校验异或和
        quint8 check = 0;
        for (int i = 3; i < 3 + payloadLen; ++i) {
            check ^= static_cast<quint8>(m_buffer.at(i));
        }
        quint8 expected = static_cast<quint8>(m_buffer.at(3 + payloadLen));
        if (check != expected) {
            m_buffer.remove(0, 2);   // 校验失败，丢弃重同步
            continue;
        }

        // 5) 解析成功：CMD 是 payload 第一个字节，其余是 DATA
        ProtocolFrame frame;
        frame.cmd = static_cast<quint8>(m_buffer.at(3));
        frame.data = m_buffer.mid(4, payloadLen - 1);
        frames.append(frame);

        m_buffer.remove(0, totalLen);   // 移除已消费的帧，继续拆下一帧
    }

    return frames;
}

void ProtocolParser::reset()
{
    m_buffer.clear();
}
