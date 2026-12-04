// ============================================================
// 单例日志系统实现
// ============================================================
#include "logger.h"

#include <QDebug>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>
#include <QTextStream>

Logger::Logger(QObject *parent)
    : QObject(parent)
{
}

Logger::~Logger()
{
    if (m_file) {
        m_file->flush();
        delete m_file;
    }
}

Logger *Logger::instance()
{
    // 【C++11 线程安全静态局部】函数内静态变量初始化由编译器保证线程安全
    // 这是现代 C++ 最简洁的单例实现，无需 double-checked locking
    static Logger instance;
    return &instance;
}

void Logger::setLogFile(const QString &path)
{
    QMutexLocker locker(&m_mutex);
    if (m_file) {
        m_file->flush();
        delete m_file;
        m_file = nullptr;
    }
    if (path.isEmpty()) {
        return;
    }
    // 【边界处理】自动创建父目录
    QFileInfo fi(path);
    QDir().mkpath(fi.absolutePath());

    m_file = new QFile(path);
    if (!m_file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qWarning() << "无法打开日志文件:" << path;
        delete m_file;
        m_file = nullptr;
        return;
    }
}

void Logger::write(Level level, const QString &message)
{
    // 【RAII】QMutexLocker 构造加锁、析构解锁，异常/return 都不忘解锁
    QMutexLocker locker(&m_mutex);

    static const char *LEVEL_NAME[] = {"DEBUG", "INFO ", "WARN ", "ERROR"};
    QString timestamp = QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz"));
    QString formatted = QStringLiteral("[%1] [%2] %3")
                        .arg(timestamp)
                        .arg(QString::fromLatin1(LEVEL_NAME[level]))
                        .arg(message);

    // 输出到控制台（调试用）
    qDebug().noquote() << formatted;

    // 写文件（如果配置了）
    if (m_file && m_file->isOpen()) {
        QTextStream stream(m_file);
        stream.setCodec("UTF-8");
        stream << formatted << '\n';
        m_file->flush();
    }

    // 【观察者】发信号，所有订阅者自行处理（注意：此时还持有锁）
    // 行业实践：可在锁外发信号避免死锁，这里为教学简化，且订阅者只做 UI 更新
    emit messageLogged(level, formatted);
}

void Logger::debug(const QString &message)   { write(Debug, message); }
void Logger::info(const QString &message)    { write(Info, message); }
void Logger::warning(const QString &message) { write(Warning, message); }
void Logger::error(const QString &message)   { write(Error, message); }
