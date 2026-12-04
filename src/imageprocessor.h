// ============================================================
// 后台图像处理工作者 —— 阶段 3
// 【Qt 官方推荐模式】QObject + moveToThread
//   1.  worker 继承 QObject，不继承 QThread
//   2.  耗时逻辑放在槽函数里（运行在 worker 所属线程）
//   3.  通过信号把进度/结果回传主线程，主线程只更新 UI
//   对比：继承 QThread 重写 run() 是老写法，槽函数不会自动在子线程执行
// ============================================================
#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QObject>
#include <QMutex>
#include <QAtomicInt>

class ImageProcessor : public QObject
{
    Q_OBJECT

public:
    explicit ImageProcessor(QObject *parent = nullptr);

public slots:
    // 槽函数：运行在 worker 所属线程（子线程）
    void processFrames(int frameCount);
    void stop();                       // 请求停止（跨线程安全调用）

signals:
    void progressChanged(int percent); // 回传进度给主线程
    void frameProcessed(int frameNo, int costMs);
    void finished(const QString &summary);
    void stopped();

private:
    // 【线程安全】stop() 从主线程调用，processFrames() 在子线程读取
    // QAtomicInt 保证原子读写，无需加锁
    QAtomicInt m_abort;

    // 演示 QMutex 保护共享资源
    QMutex m_mutex;
    int    m_sharedCounter = 0;
};

#endif // IMAGEPROCESSOR_H
