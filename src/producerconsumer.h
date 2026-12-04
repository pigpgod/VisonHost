// ============================================================
// 生产者-消费者模型 —— 阶段 3 并发经典案例
// 【应用场景】上位机上相机采集(生产者) 与 图像处理(消费者) 解耦
//
// 设计要点：
//   缓冲区 + 两个信号量是【共享资源】，必须放在同一个对象里。
//   生产者和消费者各自是一个 worker，通过指针共享这个缓冲区对象，
//   两个 worker 分属两个线程，缓冲区本身不 moveToThread（无线程亲和力），
//   这样两个线程调用它的函数时直接在本线程执行，由信号量保证同步。
// ============================================================
#ifndef PRODUCERCONSUMER_H
#define PRODUCERCONSUMER_H

#include <QObject>
#include <QSemaphore>
#include <QMutex>

// ---------- 共享缓冲区：被两个线程访问，靠信号量同步 ----------
class SharedBuffer : public QObject
{
    Q_OBJECT
public:
    static const int CAPACITY = 8;
    explicit SharedBuffer(QObject *parent = nullptr);

    void put(int value);   // 生产者调用：满则阻塞
    int  get();            // 消费者调用：空则阻塞
    int  used() const;     // 当前已用槽位（近似值，用于 UI 展示）

signals:
    void stateChanged(int used, int capacity);

private:
    QSemaphore m_freeSlots{CAPACITY};   // 空槽位数量
    QSemaphore m_usedSlots{0};          // 产品数量
    int  m_buffer[CAPACITY];
    int  m_writeIndex = 0;
    int  m_readIndex = 0;
    QMutex m_indexMutex;                // 保护读写索引
};

// ---------- 生产者 worker（运行在生产者线程）----------
class Producer : public QObject
{
    Q_OBJECT
public:
    explicit Producer(SharedBuffer *buffer, QObject *parent = nullptr);
public slots:
    void produce(int count);
signals:
    void produced(int value);
private:
    SharedBuffer *m_buffer;
};

// ---------- 消费者 worker（运行在消费者线程）----------
class Consumer : public QObject
{
    Q_OBJECT
public:
    explicit Consumer(SharedBuffer *buffer, QObject *parent = nullptr);
public slots:
    void consume(int count);
signals:
    void consumed(int value);
private:
    SharedBuffer *m_buffer;
};

#endif // PRODUCERCONSUMER_H
