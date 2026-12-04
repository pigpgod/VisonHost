#include "producerconsumer.h"

#include <QThread>
#include <QMutexLocker>

// ==================== SharedBuffer ====================
SharedBuffer::SharedBuffer(QObject *parent)
    : QObject(parent)
{
}

void SharedBuffer::put(int value)
{
    m_freeSlots.acquire();   // 缓冲区满时阻塞等待

    QMutexLocker locker(&m_indexMutex);
    m_buffer[m_writeIndex] = value;
    m_writeIndex = (m_writeIndex + 1) % CAPACITY;
    locker.unlock();

    m_usedSlots.release();   // 通知消费者：多了一个产品
    emit stateChanged(CAPACITY - m_freeSlots.available(), CAPACITY);
}

int SharedBuffer::get()
{
    m_usedSlots.acquire();   // 缓冲区空时阻塞等待

    QMutexLocker locker(&m_indexMutex);
    int value = m_buffer[m_readIndex];
    m_readIndex = (m_readIndex + 1) % CAPACITY;
    locker.unlock();

    m_freeSlots.release();   // 通知生产者：空出一个槽位
    emit stateChanged(CAPACITY - m_freeSlots.available(), CAPACITY);
    return value;
}

int SharedBuffer::used() const
{
    return CAPACITY - m_freeSlots.available();
}

// ==================== Producer ====================
Producer::Producer(SharedBuffer *buffer, QObject *parent)
    : QObject(parent), m_buffer(buffer)
{
}

void Producer::produce(int count)
{
    for (int i = 1; i <= count; ++i) {
        m_buffer->put(i);    // 共享缓冲区，跨线程直接调用（靠信号量同步）
        emit produced(i);
        QThread::msleep(20);
    }
}

// ==================== Consumer ====================
Consumer::Consumer(SharedBuffer *buffer, QObject *parent)
    : QObject(parent), m_buffer(buffer)
{
}

void Consumer::consume(int count)
{
    for (int i = 1; i <= count; ++i) {
        int value = m_buffer->get();
        emit consumed(value);
        QThread::msleep(35);   // 消费慢于生产，便于观察缓冲区波动
    }
}
