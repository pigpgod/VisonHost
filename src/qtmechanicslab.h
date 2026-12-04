// ============================================================
// Qt 机制实验室 —— 阶段 2 教学演示
// 覆盖：信号槽 5 种写法 / 事件机制 / 事件过滤器 / 元对象 / 属性系统
// 定位：独立 QDialog，从「帮助」菜单打开，不干扰主窗口
// ============================================================
#ifndef QTMECHANICSLAB_H
#define QTMECHANICSLAB_H

#include <QDialog>
#include <QEvent>      // DemoEvent 继承 QEvent，需要完整类型定义
#include <QVariant>

class QPlainTextEdit;
class QSlider;
class QLabel;
class QPushButton;

class QtMechanicsLab : public QDialog
{
    Q_OBJECT

    // 【知识点】Q_PROPERTY：把 C++ 成员暴露给 Qt 元系统
    // Qt Designer、QSS、动画、QML 都靠属性系统读写对象
    Q_PROPERTY(int threshold READ threshold WRITE setThreshold NOTIFY thresholdChanged)

public:
    explicit QtMechanicsLab(QWidget *parent = nullptr);

    int threshold() const { return m_threshold; }
    void setThreshold(int value);

signals:
    void thresholdChanged(int value);
    // 自定义信号：演示带参数的信号槽
    void valueReady(const QString &name, int value);

private slots:
    // 信号槽演示
    void demoOldSignalSlot();     // 写法1：Qt4 字符串宏
    void demoNewSignalSlot();     // 写法2：Qt5 函数指针
    void demoLambdaSlot();        // 写法3：Lambda
    void demoDisconnect();        // 写法4：断开连接
    void demoCustomSignal();      // 写法5：自定义信号传参
    void onValueReady(const QString &name, int value);

    // 事件机制演示
    void demoEventOverride();     // 重写事件处理函数
    void demoEventFilter();       // 事件过滤器
    void demoSendEvent();         // 主动投递事件

    // 元对象与属性演示
    void demoMetaObject();        // 元对象信息
    void demoPropertySystem();    // 属性系统读写
    void demoDynamicProperty();   // 动态属性
    void demoInvokeMethod();      // 反射调用

    void clearLog();

protected:
    // 事件过滤器：拦截目标控件的事件
    bool eventFilter(QObject *watched, QEvent *event) override;
    // 自定义事件处理
    void customEvent(QEvent *event) override;

private:
    void buildUi();
    void log(const QString &text);

    QPlainTextEdit *m_log = nullptr;
    QPushButton    *m_filterTarget = nullptr;   // 事件过滤器的观察目标
    QSlider        *m_demoSlider = nullptr;
    int             m_threshold = 128;
    int             m_disconnectCount = 0;
    int             m_customEventType = 0;      // 自定义事件类型 ID
};

// ------------------------------------------------------------
// 自定义事件类：演示 QEvent 的投递与处理
// 【知识点】QEvent::registerEventType() 保证全局唯一类型 ID
// ------------------------------------------------------------
class DemoEvent : public QEvent
{
public:
    explicit DemoEvent(const QString &message)
        : QEvent(static_cast<QEvent::Type>(eventType())), m_message(message) {}

    static int eventType();
    QString message() const { return m_message; }

private:
    QString m_message;
};

#endif // QTMECHANICSLAB_H
