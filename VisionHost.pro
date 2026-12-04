# ============================================================
# VisionHost - 机器视觉检测上位机 (教学 Demo)
# 阶段 0：工程骨架
# 构建方式：vcvarsall.bat x64 && qmake && nmake（MSVC 工具链）
# MSVC 环境：Visual Studio 2022 (D:\visualstutio) + Qt 5.14.1 msvc2017_64
# ============================================================

QT += core gui widgets serialport network

# C++11 是行业最低门槛，Qt5 默认支持；后续阶段会用到
CONFIG += c++11
CONFIG -= app_bundle

TARGET = VisionHost
TEMPLATE = app

# 有警告就暴露出来，养成干净代码的习惯
DEFINES += QT_DEPRECATED_WARNINGS

# ------------------------------------------------------------
# MSVC 编码配置（关键）
# 编译器默认用系统本地代码页(GBK)解读源码，UTF-8 中文注释会报 C4819 警告
# /utf-8 显式告诉编译器：源文件是 UTF-8，执行字符集也是 UTF-8
# 行业实践：源码统一 UTF-8 无 BOM + 编译器指定 /utf-8
# ------------------------------------------------------------
msvc {
    QMAKE_CXXFLAGS += /utf-8
    QMAKE_CFLAGS   += /utf-8
}

# 应用元信息（阶段 6 会用 QSettings 读取）
QMAKE_TARGET_COMPANY = VisionLab
QMAKE_TARGET_PRODUCT = VisionHost
QMAKE_TARGET_DESCRIPTION = Machine Vision Host Demo

SOURCES += \
    main.cpp \
    src/mainwindow.cpp \
    src/qtmechanicslab.cpp \
    src/imageprocessor.cpp \
    src/producerconsumer.cpp \
    src/threadlab.cpp \
    src/cvqtconverter.cpp \
    src/imagepipeline.cpp \
    src/logger.cpp \
    src/settingsmanager.cpp \
    src/protocolframe.cpp \
    src/communicator.cpp \
    src/commpanel.cpp

HEADERS += \
    src/mainwindow.h \
    src/qtmechanicslab.h \
    src/imageprocessor.h \
    src/producerconsumer.h \
    src/threadlab.h \
    src/cvqtconverter.h \
    src/imagepipeline.h \
    src/logger.h \
    src/settingsmanager.h \
    src/protocolframe.h \
    src/communicator.h \
    src/commpanel.h

# ---------------- OpenCV 配置（阶段 4 已启用） ----------------
# OpenCV 4.10.0 官方预编译包（x64/vc16），路径集中在 opencv.pri 管理
include(3rdparty/opencv.pri)

# ---------------- 资源文件（阶段 1 已启用） ----------------
# QSS 样式表通过 qrc 编译进二进制，部署时无需额外携带样式文件
RESOURCES += resources/resources.qrc
