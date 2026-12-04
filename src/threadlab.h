// ============================================================
// 线程实验室 —— 阶段 3 教学演示对话框
// 三个标签页：
//   ① QThread 正确用法（QObject + moveToThread）+ 跨线程信号槽
//   ② QMutex 保护共享资源
//   ③ 生产者消费者模型（QSemaphore 有界缓冲区）
// 核心验证点：耗时任务跑在子线程时，界面进度条/按钮始终可响应
// ============================================================
#ifndef THREADLAB_H
#define THREADLAB_H

#include <QDialog>

class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QLabel;
class QThread;
class ImageProcessor;
class SharedBuffer;
class Producer;
class Consumer;

class ThreadLab : public QDialog
{
    Q_OBJECT

public:
    explicit ThreadLab(QWidget *parent = nullptr);
    ~ThreadLab() override;

private slots:
    // Tab1：后台处理
    void onStartProcessing();
    void onStopProcessing();
    void onProgress(int percent);
    void onFrameDone(int frameNo, int costMs);
    void onProcessFinished(const QString &summary);
    void onProcessStopped();
    void onUiResponsiveTest();     // 验证主线程未阻塞

    // Tab3：生产者消费者
    void onStartPipeline();
    void onStopPipeline();
    void onProduced(int value);
    void onConsumed(int value);
    void onBufferState(int used, int capacity);

    void clearLog();

private:
    void buildUi();
    void log(const QString &text);
    void cleanupThreads();         // 安全退出线程（quit + wait）

    QPlainTextEdit *m_log = nullptr;
    QProgressBar   *m_progress = nullptr;
    QLabel         *m_threadInfo = nullptr;
    QLabel         *m_bufferLabel = nullptr;
    QPushButton    *m_startBtn = nullptr;
    QPushButton    *m_stopBtn = nullptr;

    // ---- 后台处理：子线程 + worker ----
    QThread        *m_workerThread = nullptr;
    ImageProcessor *m_processor = nullptr;

    // ---- 生产者消费者：共享缓冲区 + 两个子线程 ----
    QThread      *m_producerThread = nullptr;
    QThread      *m_consumerThread = nullptr;
    SharedBuffer *m_buffer = nullptr;
    Producer     *m_producer = nullptr;
    Consumer     *m_consumer = nullptr;

    int m_frameCount = 0;
};

#endif // THREADLAB_H
