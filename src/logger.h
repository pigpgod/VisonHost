// ============================================================
// 单例日志系统 —— 阶段 6 C++ 行业通用技术
//
// 【设计模式·单例 Singleton】
//   全局唯一实例，程序任何地方都能 Logger::instance()->info(...)
//   构造函数私有 + 删除拷贝/赋值，保证只有一个
//
// 【设计模式·观察者 Observer】
//   Logger 只负责产生日志并发信号 messageLogged()
//   谁想显示就订阅（主窗口日志面板、文件写入器、网络上报...）
//   —— 添加新消费者无需改 Logger 一行代码（开放封闭原则）
//
// 【行业实践】日志分级 + 时间戳 + 线程安全
// ============================================================
#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QMutex>
#include <QString>

class QFile;

class Logger : public QObject
{
    Q_OBJECT

public:
    enum Level { Debug = 0, Info = 1, Warning = 2, Error = 3 };
    Q_ENUM(Level)

    // 【单例】全局访问点
    static Logger *instance();

    // 分级日志接口
    void debug(const QString &message);
    void info(const QString &message);
    void warning(const QString &message);
    void error(const QString &message);

    // 配置文件输出（可选，空路径表示不写文件）
    void setLogFile(const QString &path);

signals:
    // 【观察者】任何订阅者都能收到，UI 显示 / 文件写入 / 网络上报各自独立
    void messageLogged(Logger::Level level, const QString &formatted);

private:
    explicit Logger(QObject *parent = nullptr);
    ~Logger() override;

    // 删除拷贝构造与赋值 —— C++11 单例标准写法
    Logger(const Logger &) = delete;
    Logger &operator=(const Logger &) = delete;

    void write(Level level, const QString &message);

    QFile   *m_file   = nullptr;
    QMutex   m_mutex;          // 多线程写日志保护
};

// 便捷宏：一行调用，自动带文件名/行号（行业常用）
#define LOG_DEBUG(msg) Logger::instance()->debug(msg)
#define LOG_INFO(msg)  Logger::instance()->info(msg)
#define LOG_WARN(msg)  Logger::instance()->warning(msg)
#define LOG_ERROR(msg) Logger::instance()->error(msg)

#endif // LOGGER_H
