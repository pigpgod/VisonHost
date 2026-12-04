// ============================================================
// 后台处理工作者实现 —— 阶段 3
// 模拟图像处理：每帧 sleep 一小段时间，制造"耗时任务"效果
// ============================================================
#include "imageprocessor.h"

#include <QDebug>
#include <QMutexLocker>
#include <QThread>

ImageProcessor::ImageProcessor(QObject *parent)
    : QObject(parent)
{
    m_abort.storeRelaxed(0);
}

void ImageProcessor::processFrames(int frameCount)
{
    qDebug() << "[worker] processFrames 运行在线程:" << QThread::currentThread();

    for (int i = 1; i <= frameCount; ++i) {
        // 【线程安全退出】检查原子标志，响应式停止，不强制 terminate
        if (m_abort.loadRelaxed()) {
            emit stopped();
            return;
        }

        // 模拟图像处理耗时（真实场景这里是 cv::Mat 的卷积/检测等）
        QThread::msleep(30);

        // 【QMutex 演示】保护共享计数器：加锁 → 修改 → 解锁
        // RAII 风格 QMutexLocker 自动解锁，异常/提前 return 也不会忘记
        {
            QMutexLocker locker(&m_mutex);
            ++m_sharedCounter;
        }

        int percent = static_cast<int>(i * 100.0 / frameCount);
        emit progressChanged(percent);
        emit frameProcessed(i, 30);
    }

    emit finished(QStringLiteral("处理完成 %1 帧，共享计数=%2")
                  .arg(frameCount).arg(m_sharedCounter));
}

void ImageProcessor::stop()
{
    // 跨线程调用：主线程 → 子线程，用原子变量无锁通信
    m_abort.storeRelaxed(1);
}
