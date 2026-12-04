// ============================================================
// 主窗口头文件 —— 阶段 1-6 完整版（重建于阶段 6）
//
// 【设计模式·命令模式 Command Pattern】
// QAction 把一个"动作"封装成对象：菜单项、工具栏按钮、快捷键
// 三者共享同一个 QAction，改一处（如禁用）三处同步生效。
//
// 【阶段 6 升级】
// • 单例 Logger：日志集中管理
// • QScopedPointer：RAII 自动释放相机资源
// • 观察者模式：订阅 Logger 信号更新日志面板
// ============================================================
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPoint>
#include <QScopedPointer>       // 阶段 6：RAII 智能指针

#include <opencv2/core.hpp>     // cv::Mat 是值成员，必须完整定义

#include "logger.h"             // 阶段 6：单例日志系统
#include "imagepipeline.h"      // ProcessMode / ProcessParams

// 前置声明：能只放指针就别 include 整个类（加快编译）
class QAction;
class QCheckBox;
class QComboBox;
class QDockWidget;
class QKeySequence;
class QLabel;
class QListWidget;
class QMenuBar;
class QMouseEvent;
class QPlainTextEdit;
class QSlider;
class QToolBar;
class QTimer;
class QWidget;
class QVBoxLayout;

namespace cv { class VideoCapture; }

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    // 无边框窗口：自绘标题栏拖动与双击最大化
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void closeEvent(QCloseEvent *event) override;   // 阶段 6：保存布局

private slots:
    // ---- 文件 ----
    void onOpenImage();
    void onOpenCamera();
    void onSaveResult();
    // ---- 图像处理 ----
    void onGrayScale();
    void onBinary();
    void onEdgeDetect();
    void onContourDetect();
    void onRestoreImage();
    void onCameraTimerTick();
    // ---- 通信（阶段 7）----
    void onSerialConnect();      // 阶段 7：打开通信面板（串口模式）
    void onTcpConnect();         // 阶段 7：打开通信面板（TCP 模式）
    // ---- 设置 / 帮助 ----
    void onSettings();
    void onOpenMechanicsLab();
    void onOpenThreadLab();
    void onAbout();
    void onAboutQt();
    // ---- 视图开关 ----
    void onToggleToolBar(bool visible);
    void onToggleStatusBar(bool visible);
    // ---- 阶段 5：参数与流水线 ----
    void onParamsChanged();
    void onRunPipeline();
    void onModeChanged(int index);
    // ---- 阶段 6：观察者模式 —— 订阅 Logger ----
    void onLogMessage(Logger::Level level, const QString &formatted);

private:
    void buildCentralWidget();
    void createActions();
    void createToolBars();
    void createMenus();
    void createDockWidgets();
    void buildParamPanel(QWidget *panel, QVBoxLayout *layout);

    QAction *makeAction(const QString &text, const QKeySequence &shortcut,
                        const QString &statusTip);

    void displayImage(const QImage &image);
    void runPipeline();
    ProcessParams collectParams() const;
    void applyParamsToUi(const ProcessParams &p);   // 阶段 6：从配置恢复到 UI
    void closeCamera();
    void appendLog(const QString &message, Logger::Level level = Logger::Info);

    // ---- 中央区域 ----
    QLabel         *m_infoLabel  = nullptr;
    QPlainTextEdit *m_logView    = nullptr;
    QLabel         *m_imageLabel = nullptr;

    // ---- 图像状态 ----
    cv::Mat m_originalImage;
    cv::Mat m_currentImage;
    bool    m_hasImage = false;

    // 【阶段 6 RAII】QScopedPointer 自动释放 camera，无需手动 delete
    QScopedPointer<cv::VideoCapture> m_camera;
    QTimer *m_cameraTimer = nullptr;

    // ---- 停靠面板 ----
    QDockWidget *m_sourceDock = nullptr;
    QDockWidget *m_paramDock  = nullptr;
    QDockWidget *m_logDock    = nullptr;
    QListWidget *m_sourceList = nullptr;

    // ---- 阶段 5：参数控件 ----
    QComboBox *m_modeCombo       = nullptr;
    QComboBox *m_blurCombo       = nullptr;
    QSlider   *m_blurKernel      = nullptr;
    QSlider   *m_thresholdSlider = nullptr;
    QLabel    *m_thresholdValue  = nullptr;
    QCheckBox *m_otsuCheck       = nullptr;
    QComboBox *m_morphCombo      = nullptr;
    QSlider   *m_morphKernel     = nullptr;
    QSlider   *m_cannyLow        = nullptr;
    QSlider   *m_cannyHigh       = nullptr;
    QSlider   *m_minArea         = nullptr;
    QTimer    *m_debounceTimer   = nullptr;
    QLabel    *m_costLabel       = nullptr;

    // ---- 无边框窗口 ----
    QWidget  *m_titleBar = nullptr;
    QMenuBar *m_menuBar  = nullptr;
    QPoint    m_dragPosition;
    bool      m_dragging = false;

    // ---- 工具栏 ----
    QToolBar *m_fileToolBar    = nullptr;
    QToolBar *m_processToolBar = nullptr;
    QToolBar *m_commToolBar    = nullptr;

    // ---- QAction ----
    QAction *m_openImageAct  = nullptr;
    QAction *m_openCameraAct = nullptr;
    QAction *m_saveResultAct = nullptr;
    QAction *m_exitAct       = nullptr;
    QAction *m_viewToolBarAct   = nullptr;
    QAction *m_viewStatusBarAct = nullptr;
    QAction *m_grayAct      = nullptr;
    QAction *m_binaryAct    = nullptr;
    QAction *m_edgeAct      = nullptr;
    QAction *m_contourAct   = nullptr;
    QAction *m_restoreAct   = nullptr;
    QAction *m_serialAct    = nullptr;
    QAction *m_tcpAct       = nullptr;
    QAction *m_settingsAct  = nullptr;
    QAction *m_labAct       = nullptr;
    QAction *m_threadLabAct = nullptr;
    QAction *m_aboutAct     = nullptr;
    QAction *m_aboutQtAct   = nullptr;
};

#endif // MAINWINDOW_H
