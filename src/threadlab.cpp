// ============================================================
// 线程实验室实现 —— 阶段 3
// ============================================================
#include "threadlab.h"
#include "imageprocessor.h"
#include "producerconsumer.h"

#include <QDebug>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTabWidget>
#include <QThread>
#include <QVBoxLayout>

ThreadLab::ThreadLab(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("线程实验室 · 阶段 3"));
    resize(880, 640);
    buildUi();
}

ThreadLab::~ThreadLab()
{
    // 【关键】析构前必须让线程安全退出，否则进程崩溃
    cleanupThreads();
}

void ThreadLab::buildUi()
{
    auto *root = new QVBoxLayout(this);
    auto *tabs = new QTabWidget(this);

    // ==================== Tab1：QThread 正确用法 ====================
    auto *tab1 = new QWidget(tabs);
    auto *l1 = new QVBoxLayout(tab1);

    l1->addWidget(new QLabel(
        QStringLiteral("QObject + moveToThread：耗时任务在子线程，UI 在主线程，互不阻塞。"), tab1));

    auto *grp1 = new QGroupBox(QStringLiteral("后台图像处理模拟"), tab1);
    auto *v1 = new QVBoxLayout(grp1);

    m_threadInfo = new QLabel(QStringLiteral("主线程 ID：%1").arg(
        QString::number(reinterpret_cast<quintptr>(QThread::currentThread()), 16)), grp1);
    v1->addWidget(m_threadInfo);

    m_progress = new QProgressBar(grp1);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    v1->addWidget(m_progress);

    auto *btnRow = new QHBoxLayout();
    m_startBtn = new QPushButton(QStringLiteral("启动后台处理（100 帧）"), grp1);
    m_stopBtn = new QPushButton(QStringLiteral("停止"), grp1);
    m_stopBtn->setEnabled(false);
    auto *uiTestBtn = new QPushButton(QStringLiteral("测试界面响应"), grp1);
    btnRow->addWidget(m_startBtn);
    btnRow->addWidget(m_stopBtn);
    btnRow->addWidget(uiTestBtn);
    v1->addLayout(btnRow);

    connect(m_startBtn, &QPushButton::clicked, this, &ThreadLab::onStartProcessing);
    connect(m_stopBtn, &QPushButton::clicked, this, &ThreadLab::onStopProcessing);
    connect(uiTestBtn, &QPushButton::clicked, this, &ThreadLab::onUiResponsiveTest);

    l1->addWidget(grp1);
    l1->addWidget(new QLabel(
        QStringLiteral("验证方法：处理进行中点击「测试界面响应」，若弹窗立刻出现，说明主线程未卡死。"), tab1));
    l1->addStretch();
    tabs->addTab(tab1, QStringLiteral("① QThread 与跨线程信号槽"));

    // ==================== Tab2：QMutex ====================
    auto *tab2 = new QWidget(tabs);
    auto *l2 = new QVBoxLayout(tab2);
    l2->addWidget(new QLabel(
        QStringLiteral("QMutex + QMutexLocker：保护共享计数器，避免多线程同时写导致数据竞争。"), tab2));

    auto *grp2 = new QGroupBox(QStringLiteral("线程安全要点"), tab2);
    auto *v2 = new QVBoxLayout(grp2);
    v2->addWidget(new QLabel(
        QStringLiteral("•  QMutexLocker 用 RAII 自动加锁/解锁，异常安全\n"
                       "•  QAtomicInt 适合简单计数器，无锁更快\n"
                       "•  禁止 QThread::terminate() 强杀线程，用标志位协作退出"), grp2));
    l2->addWidget(grp2);
    l2->addStretch();
    tabs->addTab(tab2, QStringLiteral("② QMutex 线程安全"));

    // ==================== Tab3：生产者消费者 ====================
    auto *tab3 = new QWidget(tabs);
    auto *l3 = new QVBoxLayout(tab3);
    l3->addWidget(new QLabel(
        QStringLiteral("生产者-消费者：相机采集与图像处理解耦，QSemaphore 实现有界缓冲区同步。"), tab3));

    auto *grp3 = new QGroupBox(QStringLiteral("流水线模拟"), tab3);
    auto *v3 = new QVBoxLayout(grp3);

    m_bufferLabel = new QLabel(QStringLiteral("缓冲区：0 / 8"), grp3);
    v3->addWidget(m_bufferLabel);

    auto *btnRow3 = new QHBoxLayout();
    auto *startPipeBtn = new QPushButton(QStringLiteral("启动流水线（生产20/消费20）"), grp3);
    auto *stopPipeBtn = new QPushButton(QStringLiteral("停止流水线"), grp3);
    btnRow3->addWidget(startPipeBtn);
    btnRow3->addWidget(stopPipeBtn);
    v3->addLayout(btnRow3);

    connect(startPipeBtn, &QPushButton::clicked, this, &ThreadLab::onStartPipeline);
    connect(stopPipeBtn, &QPushButton::clicked, this, &ThreadLab::onStopPipeline);

    l3->addWidget(grp3);
    l3->addStretch();
    tabs->addTab(tab3, QStringLiteral("③ 生产者消费者"));

    root->addWidget(tabs);

    // ==================== 底部日志 ====================
    auto *logGroup = new QGroupBox(QStringLiteral("跨线程日志（信号槽自动 QueuedConnection）"), this);
    auto *logLayout = new QVBoxLayout(logGroup);
    m_log = new QPlainTextEdit(logGroup);
    m_log->setReadOnly(true);
    logLayout->addWidget(m_log);
    auto *clearBtn = new QPushButton(QStringLiteral("清空日志"), logGroup);
    connect(clearBtn, &QPushButton::clicked, this, &ThreadLab::clearLog);
    logLayout->addWidget(clearBtn);
    root->addWidget(logGroup);

    log(QStringLiteral("线程实验室就绪。主线程 ID：%1").arg(
        QString::number(reinterpret_cast<quintptr>(QThread::currentThread()), 16)));
}

void ThreadLab::log(const QString &text)
{
    m_log->appendPlainText(text);
}

void ThreadLab::clearLog()
{
    m_log->clear();
}

// ------------------------------------------------------------
// Tab1：QThread 正确用法 —— QObject + moveToThread
// ------------------------------------------------------------
void ThreadLab::onStartProcessing()
{
    if (m_workerThread && m_workerThread->isRunning()) {
        log(QStringLiteral("[主线程] 任务已在运行中"));
        return;
    }

    // 1) 创建线程与 worker（不指定 parent，生命周期由我们管理）
    m_workerThread = new QThread(this);
    m_processor = new ImageProcessor();   // 注意：不能设 parent 为 this（会留在主线程）

    // 2) 【核心】把 worker 移到子线程
    m_processor->moveToThread(m_workerThread);

    // 3) 连接信号槽：线程启动 → 调用 worker 槽（此时槽在子线程执行）
    connect(m_workerThread, &QThread::started,
            m_processor, [this]() { m_processor->processFrames(100); });
    connect(m_processor, &ImageProcessor::progressChanged,
            this, &ThreadLab::onProgress);
    connect(m_processor, &ImageProcessor::frameProcessed,
            this, &ThreadLab::onFrameDone);
    connect(m_processor, &ImageProcessor::finished,
            this, &ThreadLab::onProcessFinished);
    connect(m_processor, &ImageProcessor::stopped,
            this, &ThreadLab::onProcessStopped);

    // 4) 【关键】线程 finish 时删除 worker，避免内存泄漏
    connect(m_workerThread, &QThread::finished,
            m_processor, &QObject::deleteLater);

    m_workerThread->start();
    m_startBtn->setEnabled(false);
    m_stopBtn->setEnabled(true);
    m_progress->setValue(0);
    log(QStringLiteral("[主线程] 已启动子线程，worker 已 moveToThread"));
    log(QStringLiteral("[主线程] 跨线程信号槽：Qt 自动使用 QueuedConnection 排队投递"));
}

void ThreadLab::onStopProcessing()
{
    if (m_processor) {
        // 跨线程调用 stop()：Qt 会把这个槽调用排队到 worker 线程执行
        QMetaObject::invokeMethod(m_processor, "stop", Qt::QueuedConnection);
        log(QStringLiteral("[主线程] 已发送停止请求（协作式停止，不强制杀线程）"));
    }
}

void ThreadLab::onProgress(int percent)
{
    // 【重点】此槽运行在主线程，安全更新 UI
    m_progress->setValue(percent);
}

void ThreadLab::onFrameDone(int frameNo, int costMs)
{
    if (frameNo % 20 == 0) {
        log(QStringLiteral("[主线程] 收到第 %1 帧完成信号，耗时 %2 ms")
            .arg(frameNo).arg(costMs));
    }
}

void ThreadLab::onProcessFinished(const QString &summary)
{
    log(QStringLiteral("[主线程] %1").arg(summary));
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
}

void ThreadLab::onProcessStopped()
{
    log(QStringLiteral("[主线程] worker 已协作停止"));
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
}

void ThreadLab::onUiResponsiveTest()
{
    // 主线程能立刻执行这个槽 → 证明 UI 没被后台任务阻塞
    log(QStringLiteral("[主线程] ✅ 界面响应正常！后台任务没有卡住 UI"));
}

// ------------------------------------------------------------
// Tab3：生产者消费者
// ------------------------------------------------------------
void ThreadLab::onStartPipeline()
{
    if (m_producerThread && m_producerThread->isRunning()) {
        log(QStringLiteral("[主线程] 流水线已在运行"));
        return;
    }

    // 共享缓冲区留在主线程（不 moveToThread），两个 worker 通过指针共享
    m_buffer = new SharedBuffer(this);
    m_producerThread = new QThread(this);
    m_consumerThread = new QThread(this);

    m_producer = new Producer(m_buffer);
    m_consumer = new Consumer(m_buffer);
    m_producer->moveToThread(m_producerThread);
    m_consumer->moveToThread(m_consumerThread);

    // 线程启动 → 各自开始生产/消费
    connect(m_producerThread, &QThread::started, m_producer, [this]() {
        m_producer->produce(20);
    });
    connect(m_consumerThread, &QThread::started, m_consumer, [this]() {
        m_consumer->consume(20);
    });

    // 信号回主线程显示
    connect(m_producer, &Producer::produced, this, &ThreadLab::onProduced);
    connect(m_consumer, &Consumer::consumed, this, &ThreadLab::onConsumed);
    connect(m_buffer, &SharedBuffer::stateChanged, this, &ThreadLab::onBufferState);

    connect(m_producerThread, &QThread::finished, m_producer, &QObject::deleteLater);
    connect(m_consumerThread, &QThread::finished, m_consumer, &QObject::deleteLater);

    m_producerThread->start();
    m_consumerThread->start();
    log(QStringLiteral("[主线程] 流水线启动：共享缓冲区(8) + 生产者/消费者各一线程"));
    log(QStringLiteral("[主线程] QSemaphore 自动阻塞：满则生产等，空则消费等"));
}

void ThreadLab::onStopPipeline()
{
    log(QStringLiteral("[主线程] 流水线任务有限（各20个），结束后自动退出"));
}

void ThreadLab::onProduced(int value)
{
    log(QStringLiteral("[主线程] 生产者放入产品 #%1").arg(value));
}

void ThreadLab::onConsumed(int value)
{
    log(QStringLiteral("[主线程] 消费者取出产品 #%1").arg(value));
}

void ThreadLab::onBufferState(int used, int capacity)
{
    m_bufferLabel->setText(QStringLiteral("缓冲区：%1 / %2").arg(used).arg(capacity));
}

// ------------------------------------------------------------
// 安全清理：quit() + wait()，绝不 terminate()
// ------------------------------------------------------------
void ThreadLab::cleanupThreads()
{
    auto stopThread = [](QThread *thread) {
        if (thread && thread->isRunning()) {
            thread->quit();              // 请求退出事件循环
            thread->wait(3000);          // 等待最多 3 秒
            if (thread->isRunning()) {
                qWarning() << "线程未能正常退出:" << thread;
            }
        }
    };

    stopThread(m_workerThread);
    stopThread(m_producerThread);
    stopThread(m_consumerThread);
}
