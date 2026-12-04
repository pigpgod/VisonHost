// ============================================================
// 程序入口：Qt 应用的生命周期从这里开始
// 知识点：QApplication 是 GUI 程序的"心脏"，必须最先创建
// ============================================================
#include "src/mainwindow.h"

#include <QApplication>
#include <QCoreApplication>   // setApplicationName 等静态接口来自这里
#include <QFile>              // 加载 QSS 样式表
#include <QTextStream>

int main(int argc, char *argv[])
{
    // 【行业实践】在构造 QApplication 之前设置组织/应用名，
    // 这决定了 QSettings 配置文件的默认存储位置（阶段 6 详解）
    QCoreApplication::setOrganizationName(QStringLiteral("VisionLab"));
    QCoreApplication::setApplicationName(QStringLiteral("VisionHost"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.2.0-stage1"));

    // 一个且仅有一个 QApplication 实例，管理事件循环、样式、字体等全局资源
    QApplication app(argc, argv);

    // 【阶段 1】加载 QSS 皮肤：从 Qt 资源系统读取，打包后依然可用
    // qss 用 UTF-8 读取，避免中文注释乱码
    QFile styleFile(QStringLiteral(":/style.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&styleFile);
        in.setCodec("UTF-8");
        app.setStyleSheet(in.readAll());
        styleFile.close();
    }

    MainWindow window;
    window.show();

    // exec() 进入事件循环：程序在此"活着"，直到最后一个窗口关闭或 quit() 被调用
    // 【常见误区】窗口 show() 后若没有 exec()，窗口会一闪而过
    return app.exec();
}
