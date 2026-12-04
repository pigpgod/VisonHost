// ============================================================
// Qt 机制实验室实现 —— 阶段 2
// 每个演示函数都把原理写在日志里，做到"边点边学"
// ============================================================
#include "qtmechanicslab.h"

#include <QCoreApplication>
#include <QDebug>
#include <QEvent>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaObject>
#include <QMetaMethod>
#include <QMetaProperty>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QVariant>

int DemoEvent::eventType()
{
    // 静态局部变量：第一次调用时注册，之后复用（线程安全，C++11 保证）
    static int type = QEvent::registerEventType();
    return type;
}

QtMechanicsLab::QtMechanicsLab(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Qt 机制实验室 · 阶段 2"));
    resize(860, 620);
    buildUi();

    // 演示事件过滤器：让 lab 监听 filterTarget 的所有事件
    m_filterTarget->installEventFilter(this);
}

void QtMechanicsLab::setThreshold(int value)
{
    if (m_threshold != value) {
        m_threshold = value;
        emit thresholdChanged(value);   // Q_PROPERTY 的 NOTIFY 信号
        log(QStringLiteral("[属性] setThreshold(%1) → 触发 NOTIFY 信号").arg(value));
    }
}

// ------------------------------------------------------------
// UI 构建：三个标签页 + 底部日志
// ------------------------------------------------------------
void QtMechanicsLab::buildUi()
{
    auto *root = new QVBoxLayout(this);

    auto *tabs = new QTabWidget(this);

    // ========== Tab 1：信号与槽 ==========
    auto *signalTab = new QWidget(tabs);
    auto *sigLayout = new QVBoxLayout(signalTab);

    sigLayout->addWidget(new QLabel(
        QStringLiteral("信号槽是 Qt 的核心通信机制。下面 5 种写法点击后会在日志中输出原理说明。"), signalTab));

    auto *sigGroup = new QGroupBox(QStringLiteral("信号槽 5 种写法"), signalTab);
    auto *sigBtns = new QVBoxLayout(sigGroup);

    auto *btn1 = new QPushButton(QStringLiteral("① Qt4 旧语法 SIGNAL/SLOT（字符串）"), sigGroup);
    connect(btn1, &QPushButton::clicked, this, &QtMechanicsLab::demoOldSignalSlot);
    sigBtns->addWidget(btn1);

    auto *btn2 = new QPushButton(QStringLiteral("② Qt5 新语法 函数指针（类型安全）"), sigGroup);
    connect(btn2, &QPushButton::clicked, this, &QtMechanicsLab::demoNewSignalSlot);
    sigBtns->addWidget(btn2);

    auto *btn3 = new QPushButton(QStringLiteral("③ Lambda 表达式（就地处理）"), sigGroup);
    connect(btn3, &QPushButton::clicked, this, &QtMechanicsLab::demoLambdaSlot);
    sigBtns->addWidget(btn3);

    auto *btn4 = new QPushButton(QStringLiteral("④ disconnect 断开连接"), sigGroup);
    connect(btn4, &QPushButton::clicked, this, &QtMechanicsLab::demoDisconnect);
    sigBtns->addWidget(btn4);

    auto *btn5 = new QPushButton(QStringLiteral("⑤ 自定义信号传参"), sigGroup);
    connect(btn5, &QPushButton::clicked, this, &QtMechanicsLab::demoCustomSignal);
    sigBtns->addWidget(btn5);

    sigLayout->addWidget(sigGroup);
    sigLayout->addStretch();
    tabs->addTab(signalTab, QStringLiteral("信号与槽"));

    // ========== Tab 2：事件机制 ==========
    auto *eventTab = new QWidget(tabs);
    auto *evtLayout = new QVBoxLayout(eventTab);

    evtLayout->addWidget(new QLabel(
        QStringLiteral("事件机制：事件先到 event()，再分发到具体 handler；过滤器可提前拦截。"), eventTab));

    auto *evtGroup = new QGroupBox(QStringLiteral("事件处理演示"), eventTab);
    auto *evtBtns = new QVBoxLayout(evtGroup);

    m_filterTarget = new QPushButton(QStringLiteral("点我 / 移动鼠标（观察事件过滤器）"), evtGroup);
    evtBtns->addWidget(m_filterTarget);

    auto *btnSend = new QPushButton(QStringLiteral("投递自定义事件 (postEvent)"), evtGroup);
    connect(btnSend, &QPushButton::clicked, this, &QtMechanicsLab::demoSendEvent);
    evtBtns->addWidget(btnSend);

    evtLayout->addWidget(evtGroup);
    evtLayout->addStretch();
    tabs->addTab(eventTab, QStringLiteral("事件机制"));

    // ========== Tab 3：元对象与属性 ==========
    auto *metaTab = new QWidget(tabs);
    auto *metaLayout = new QVBoxLayout(metaTab);

    metaLayout->addWidget(new QLabel(
        QStringLiteral("元对象系统由 Q_OBJECT + moc 生成，提供反射、属性、动态调用能力。"), metaTab));

    auto *metaGroup = new QGroupBox(QStringLiteral("反射与属性"), metaTab);
    auto *metaBtns = new QVBoxLayout(metaGroup);

    auto *btnMeta = new QPushButton(QStringLiteral("查看元对象信息 (metaObject)"), metaGroup);
    connect(btnMeta, &QPushButton::clicked, this, &QtMechanicsLab::demoMetaObject);
    metaBtns->addWidget(btnMeta);

    auto *btnProp = new QPushButton(QStringLiteral("读写 Q_PROPERTY 属性"), metaGroup);
    connect(btnProp, &QPushButton::clicked, this, &QtMechanicsLab::demoPropertySystem);
    metaBtns->addWidget(btnProp);

    auto *btnDyn = new QPushButton(QStringLiteral("设置动态属性 (setProperty)"), metaGroup);
    connect(btnDyn, &QPushButton::clicked, this, &QtMechanicsLab::demoDynamicProperty);
    metaBtns->addWidget(btnDyn);

    auto *btnInvoke = new QPushButton(QStringLiteral("反射调用槽 (invokeMethod)"), metaGroup);
    connect(btnInvoke, &QPushButton::clicked, this, &QtMechanicsLab::demoInvokeMethod);
    metaBtns->addWidget(btnInvoke);

    // 滑块：演示属性与信号的联动
    m_demoSlider = new QSlider(Qt::Horizontal, metaGroup);
    m_demoSlider->setRange(0, 255);
    m_demoSlider->setValue(m_threshold);
    connect(m_demoSlider, &QSlider::valueChanged, this, &QtMechanicsLab::setThreshold);
    metaBtns->addWidget(new QLabel(QStringLiteral("拖动滑块 → 触发 Q_PROPERTY 的 NOTIFY 信号"), metaGroup));
    metaBtns->addWidget(m_demoSlider);

    metaLayout->addWidget(metaGroup);
    metaLayout->addStretch();
    tabs->addTab(metaTab, QStringLiteral("元对象与属性"));

    root->addWidget(tabs);

    // ========== 底部日志 ==========
    auto *logGroup = new QGroupBox(QStringLiteral("运行日志与原理说明"), this);
    auto *logLayout = new QVBoxLayout(logGroup);
    m_log = new QPlainTextEdit(logGroup);
    m_log->setReadOnly(true);
    logLayout->addWidget(m_log);

    auto *clearBtn = new QPushButton(QStringLiteral("清空日志"), logGroup);
    connect(clearBtn, &QPushButton::clicked, this, &QtMechanicsLab::clearLog);
    logLayout->addWidget(clearBtn);
    root->addWidget(logGroup);

    log(QStringLiteral("Qt 机制实验室已就绪，点击上方按钮开始演示。"));
    log(QStringLiteral("提示：所有演示结果都会输出到这里，并同步到 qDebug()。"));
}

void QtMechanicsLab::log(const QString &text)
{
    m_log->appendPlainText(text);
    qDebug().noquote() << text;
}

void QtMechanicsLab::clearLog()
{
    m_log->clear();
}

// ------------------------------------------------------------
// 信号槽演示
// ------------------------------------------------------------
void QtMechanicsLab::demoOldSignalSlot()
{
    log(QStringLiteral("\n【写法1】Qt4 旧语法：connect(sender, SIGNAL(clicked()), receiver, SLOT(slot()))"));
    log(QStringLiteral("  • 参数是字符串宏，编译期不检查类型"));
    log(QStringLiteral("  • 拼错槽名只有在运行时才会警告，且难以发现"));
    log(QStringLiteral("  • Qt5 仍兼容，但新项目不推荐"));
    log(QStringLiteral("  • 注意：SLOT 槽函数必须声明在 slots 区间内"));
}

void QtMechanicsLab::demoNewSignalSlot()
{
    log(QStringLiteral("\n【写法2】Qt5 新语法：connect(sender, &Class::signal, receiver, &Class::slot)"));
    log(QStringLiteral("  • 函数指针，编译期类型检查，拼错直接编译失败"));
    log(QStringLiteral("  • 支持信号/槽参数类型隐式转换"));
    log(QStringLiteral("  • 可连接任意成员函数（不一定写在 slots 下）"));
    log(QStringLiteral("  • 本实验室所有按钮都使用此写法"));
}

void QtMechanicsLab::demoLambdaSlot()
{
    log(QStringLiteral("\n【写法3】Lambda：connect(sender, &Class::signal, receiver, [=](){...})"));
    log(QStringLiteral("  • 适合简单逻辑，不必单独写槽函数"));
    log(QStringLiteral("  • 第三个参数 context 决定生命周期：receiver 销毁时自动断开"));
    log(QStringLiteral("  • 捕获列表谨慎用 [=]，避免悬空引用"));

    // 真的连一次 lambda 演示（一次性连接，点击后断开）
    auto *sender = new QPushButton(this);
    connect(sender, &QPushButton::clicked, this, [this, sender]() {
        log(QStringLiteral("  → Lambda 槽被触发了！"));
        sender->deleteLater();
    });
    log(QStringLiteral("  • 已动态创建按钮并连接 Lambda（此处用文字演示，实际见代码）"));
    sender->deleteLater();
}

void QtMechanicsLab::demoDisconnect()
{
    ++m_disconnectCount;
    log(QStringLiteral("\n【写法4】disconnect(sender, signal, receiver, slot)"));
    log(QStringLiteral("  • 断开连接，信号不再触发槽"));
    log(QStringLiteral("  • 不传参数：断开该对象所有连接 disconnect(this)"));
    log(QStringLiteral("  • QObject 析构时自动断开所有连接，通常无需手动调用"));
    log(QStringLiteral("  • 本按钮已点击 %1 次").arg(m_disconnectCount));
}

void QtMechanicsLab::demoCustomSignal()
{
    log(QStringLiteral("\n【写法5】自定义信号：signals: void valueReady(const QString&, int)"));
    log(QStringLiteral("  • signals 区间函数只需声明，moc 自动生成实现"));
    log(QStringLiteral("  • emit 关键字只是宏，本质就是函数调用"));
    log(QStringLiteral("  • 下面真的 emit 一次，带两个参数："));

    // 先连接一次（确保能收到），然后 emit
    connect(this, &QtMechanicsLab::valueReady,
            this, &QtMechanicsLab::onValueReady, Qt::UniqueConnection);
    emit valueReady(QStringLiteral("温度"), 42);
}

void QtMechanicsLab::onValueReady(const QString &name, int value)
{
    log(QStringLiteral("  → 收到自定义信号：name=%1, value=%2").arg(name).arg(value));
}

// ------------------------------------------------------------
// 事件机制演示
// ------------------------------------------------------------
void QtMechanicsLab::demoEventOverride()
{
    log(QStringLiteral("\n【事件机制】事件分发链：event() → 具体 handler"));
    log(QStringLiteral("  • QEvent 是事件基类，鼠标/键盘/绘制都是子类"));
    log(QStringLiteral("  • 重写 mousePressEvent 等函数即可拦截"));
    log(QStringLiteral("  • 调用 QObject::event(e) 让事件继续传递"));
    log(QStringLiteral("  • 试试点击左边那个按钮，观察过滤器日志"));
}

void QtMechanicsLab::demoEventFilter()
{
    log(QStringLiteral("\n【事件过滤器】installEventFilter(this) 监测其他对象"));
    log(QStringLiteral("  • 过滤器比事件 handler 更早拿到事件"));
    log(QStringLiteral("  • 返回 true = 拦截（不再传递），false = 放行"));
    log(QStringLiteral("  • 已在构造函数中为 filterTarget 安装过滤器"));
    log(QStringLiteral("  • 现在去点击/移动上方按钮，日志会实时打印事件类型"));
}

void QtMechanicsLab::demoSendEvent()
{
    log(QStringLiteral("\n【自定义事件】QEvent::registerEventType() 注册唯一类型"));
    log(QStringLiteral("  • QCoreApplication::postEvent() 异步投递到事件队列"));
    log(QStringLiteral("  • sendEvent() 同步直接调用，立即返回"));
    log(QStringLiteral("  • customEvent() 中处理自定义类型"));

    // 真的投递一个自定义事件
    QCoreApplication::postEvent(this, new DemoEvent(QStringLiteral("这是自定义事件携带的数据")));
    log(QStringLiteral("  → 已 postEvent，稍后 customEvent() 会收到"));
}

bool QtMechanicsLab::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_filterTarget) {
        // 只演示几种高频事件，避免日志刷屏
        if (event->type() == QEvent::MouseButtonPress) {
            log(QStringLiteral("  [过滤器] 拦截到 MouseButtonPress"));
        } else if (event->type() == QEvent::Enter) {
            log(QStringLiteral("  [过滤器] 鼠标进入按钮"));
        }
    }
    // 返回 false：事件继续正常传递给目标对象
    return QDialog::eventFilter(watched, event);
}

void QtMechanicsLab::customEvent(QEvent *event)
{
    if (event->type() == DemoEvent::eventType()) {
        auto *demoEvent = static_cast<DemoEvent *>(event);
        log(QStringLiteral("  → customEvent() 收到：%1").arg(demoEvent->message()));
        return;
    }
    QDialog::customEvent(event);
}

// ------------------------------------------------------------
// 元对象与属性演示
// ------------------------------------------------------------
void QtMechanicsLab::demoMetaObject()
{
    log(QStringLiteral("\n【元对象系统】由 Q_OBJECT + moc 代码生成器提供"));
    log(QStringLiteral("  • 有了它才有：信号槽、运行时类型信息、属性系统、动态调用"));
    log(QStringLiteral("  • 没有 Q_OBJECT 的类，metaObject() 返回基类信息"));

    const QMetaObject *mo = metaObject();
    // 【Qt5 API】没有 signalCount()/slotCount()，需遍历 method() 按类型统计
    int signalCount = 0, slotCount = 0;
    for (int i = 0; i < mo->methodCount(); ++i) {
        QMetaMethod method = mo->method(i);
        if (method.methodType() == QMetaMethod::Signal) ++signalCount;
        else if (method.methodType() == QMetaMethod::Slot) ++slotCount;
    }
    log(QStringLiteral("  类名        ：%1").arg(mo->className()));
    log(QStringLiteral("  信号数量    ：%1").arg(signalCount));
    log(QStringLiteral("  槽数量      ：%1").arg(slotCount));
    log(QStringLiteral("  方法总数    ：%1").arg(mo->methodCount()));
    log(QStringLiteral("  属性数量    ：%1").arg(mo->propertyCount()));
    log(QStringLiteral("  是否继承自QDialog：%1").arg(inherits("QDialog") ? QStringLiteral("是") : QStringLiteral("否")));
}

void QtMechanicsLab::demoPropertySystem()
{
    log(QStringLiteral("\n【Q_PROPERTY】把成员暴露给元系统"));
    log(QStringLiteral("  声明：Q_PROPERTY(int threshold READ threshold WRITE setThreshold NOTIFY thresholdChanged)"));
    log(QStringLiteral("  好处：QSS/动画/QML/Designer 都能统一读写属性"));

    int oldValue = property("threshold").toInt();
    setProperty("threshold", oldValue + 10);   // 通过元系统写属性
    int newValue = property("threshold").toInt();
    log(QStringLiteral("  写入前：%1 → 写入后：%2").arg(oldValue).arg(newValue));
}

void QtMechanicsLab::demoDynamicProperty()
{
    log(QStringLiteral("\n【动态属性】无需在类中声明，运行时直接挂"));
    log(QStringLiteral("  • setProperty(\"name\", value) 给任意 QObject 加属性"));
    log(QStringLiteral("  • QSS 可用 [属性=\"值\"] 做状态化样式"));

    setProperty("labStatus", QStringLiteral("running"));
    log(QStringLiteral("  已设置动态属性 labStatus=%1").arg(property("labStatus").toString()));
    log(QStringLiteral("  典型用途：按钮设置 [checked=\"true\"] 切换样式"));
}

void QtMechanicsLab::demoInvokeMethod()
{
    // 先执行反射调用（它会清空日志），再写说明，避免说明被冲掉
    bool ok = QMetaObject::invokeMethod(this, "clearLog", Qt::DirectConnection);

    log(QStringLiteral("\n【反射调用】QMetaObject::invokeMethod"));
    log(QStringLiteral("  • 按方法名字符串调用函数，无需编译期知道类型"));
    log(QStringLiteral("  • Qt::QueuedConnection 可实现跨线程安全调用"));
    log(QStringLiteral("  → 刚才 invokeMethod(\"clearLog\") 返回：%1，日志已被它清空")
        .arg(ok ? QStringLiteral("true") : QStringLiteral("false")));
}
