// ============================================================
// 主窗口实现 —— 阶段 1-6 完整版（重建于阶段 6）
// 菜单 / 工具栏 / 停靠面板 / QSS / 无边框 / OpenCV / 算法流水线 / 日志 / 配置
// ============================================================
#include "mainwindow.h"
#include "qtmechanicslab.h"
#include "threadlab.h"
#include "cvqtconverter.h"
#include "imagepipeline.h"
#include "settingsmanager.h"
#include "commpanel.h"

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>

#include <QAction>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDebug>
#include <QDockWidget>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QStatusBar>
#include <QStyle>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("VisionHost - 机器视觉检测上位机 [阶段6]"));
    resize(1100, 700);

    // 无边框窗口
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);
    setAttribute(Qt::WA_TranslucentBackground, false);

    buildCentralWidget();
    createActions();
    createToolBars();
    createDockWidgets();
    createMenus();

    // 【阶段 6 观察者】订阅 Logger：日志 centralized，任何地方 LOG_INFO 都会显示到这里
    connect(Logger::instance(), &Logger::messageLogged,
            this, &MainWindow::onLogMessage);

    // 【阶段 6 配置恢复】加载参数到 UI + 窗口布局
    applyParamsToUi(SettingsManager::instance()->loadProcessParams());
    QByteArray geometry = SettingsManager::instance()->loadWindowGeometry();
    if (!geometry.isEmpty()) {
        restoreGeometry(geometry);
    }
    QByteArray state = SettingsManager::instance()->loadWindowState();
    if (!state.isEmpty()) {
        restoreState(state);
    }

    LOG_INFO(tr("程序启动 | Qt 5.14.1 + MSVC + OpenCV 4.10.0 | 阶段 6"));
}

MainWindow::~MainWindow()
{
    closeCamera();   // RAII 下 m_camera 自动 delete，这里只 release 硬件
    LOG_DEBUG("MainWindow destroyed");
}

// ------------------------------------------------------------
// 中央区域
// ------------------------------------------------------------
void MainWindow::buildCentralWidget()
{
    auto *central = new QWidget(this);
    auto *layout  = new QVBoxLayout(central);

    m_infoLabel = new QLabel(central);
    m_infoLabel->setText(tr(
        "<h2>VisionHost · 阶段 6 工程化重构</h2>"
        "<p>单例日志 / QSettings 配置 / RAII 智能指针 / 观察者模式 已全部接入</p>"
        "<p>试试：调整右侧参数后关闭程序，重新打开参数会自动恢复</p>"));
    m_infoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_infoLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    m_imageLabel = new QLabel(central);
    m_imageLabel->setText(tr(
        "<div align='center'><p style='color:#5a5a5a; font-size:16px;'>图像显示区</p>"
        "<p style='color:#4a4a4a;'>文件 → 打开图片 开始</p></div>"));
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setMinimumSize(640, 400);
    m_imageLabel->setScaledContents(false);
    m_imageLabel->setStyleSheet(QStringLiteral(
        "border: 1px solid #c5d5e8; border-radius: 8px; background:#fafbfd;"));

    layout->addWidget(m_infoLabel);
    layout->addWidget(m_imageLabel, 1);
    setCentralWidget(central);
}

// ------------------------------------------------------------
// QAction 工厂
// ------------------------------------------------------------
QAction *MainWindow::makeAction(const QString &text,
                                const QKeySequence &shortcut,
                                const QString &statusTip)
{
    auto *act = new QAction(text, this);
    act->setShortcut(shortcut);
    act->setStatusTip(statusTip);
    return act;
}

void MainWindow::createActions()
{
    const QStyle *style = this->style();

    m_openImageAct = makeAction(tr("打开图片(&O)..."), QKeySequence::Open, tr("打开图片"));
    m_openImageAct->setIcon(style->standardIcon(QStyle::SP_DialogOpenButton));
    connect(m_openImageAct, &QAction::triggered, this, &MainWindow::onOpenImage);

    m_openCameraAct = makeAction(tr("打开相机(&C)..."), QKeySequence(), tr("连接相机"));
    m_openCameraAct->setIcon(style->standardIcon(QStyle::SP_ComputerIcon));
    connect(m_openCameraAct, &QAction::triggered, this, &MainWindow::onOpenCamera);

    m_saveResultAct = makeAction(tr("保存结果(&S)"), QKeySequence::Save, tr("保存结果（阶段 7）"));
    m_saveResultAct->setIcon(style->standardIcon(QStyle::SP_DialogSaveButton));
    connect(m_saveResultAct, &QAction::triggered, this, &MainWindow::onSaveResult);

    m_exitAct = makeAction(tr("退出(&E)"), QKeySequence::Quit, tr("退出"));
    m_exitAct->setIcon(style->standardIcon(QStyle::SP_DialogCloseButton));
    connect(m_exitAct, &QAction::triggered, this, &QWidget::close);

    m_viewToolBarAct = makeAction(tr("显示工具栏(&T)"), QKeySequence(), tr("显示/隐藏工具栏"));
    m_viewToolBarAct->setCheckable(true);
    m_viewToolBarAct->setChecked(true);
    connect(m_viewToolBarAct, &QAction::toggled, this, &MainWindow::onToggleToolBar);

    m_viewStatusBarAct = makeAction(tr("显示状态栏(&B)"), QKeySequence(), tr("显示/隐藏状态栏"));
    m_viewStatusBarAct->setCheckable(true);
    m_viewStatusBarAct->setChecked(true);
    connect(m_viewStatusBarAct, &QAction::toggled, this, &MainWindow::onToggleStatusBar);

    m_grayAct = makeAction(tr("灰度化(&G)"), QKeySequence(), tr("灰度化"));
    connect(m_grayAct, &QAction::triggered, this, &MainWindow::onGrayScale);

    m_binaryAct = makeAction(tr("二值化(&B)"), QKeySequence(), tr("二值化"));
    connect(m_binaryAct, &QAction::triggered, this, &MainWindow::onBinary);

    m_edgeAct = makeAction(tr("边缘检测(&E)"), QKeySequence(), tr("Canny 边缘"));
    connect(m_edgeAct, &QAction::triggered, this, &MainWindow::onEdgeDetect);

    m_contourAct = makeAction(tr("轮廓检测(&O)"), QKeySequence(), tr("目标轮廓检测"));
    connect(m_contourAct, &QAction::triggered, this, &MainWindow::onContourDetect);

    m_restoreAct = makeAction(tr("还原原图(&R)"), QKeySequence(), tr("还原原图"));
    connect(m_restoreAct, &QAction::triggered, this, &MainWindow::onRestoreImage);

    m_serialAct = makeAction(tr("串口连接(&P)..."), QKeySequence(), tr("阶段 7"));
    m_serialAct->setIcon(style->standardIcon(QStyle::SP_DriveHDIcon));
    connect(m_serialAct, &QAction::triggered, this, &MainWindow::onSerialConnect);

    m_tcpAct = makeAction(tr("TCP 连接(&N)..."), QKeySequence(), tr("阶段 7"));
    m_tcpAct->setIcon(style->standardIcon(QStyle::SP_DriveNetIcon));
    connect(m_tcpAct, &QAction::triggered, this, &MainWindow::onTcpConnect);

    m_settingsAct = makeAction(tr("偏好设置(&P)..."), QKeySequence::Preferences, tr("阶段 7"));
    m_settingsAct->setIcon(style->standardIcon(QStyle::SP_FileDialogDetailedView));
    connect(m_settingsAct, &QAction::triggered, this, &MainWindow::onSettings);

    m_labAct = makeAction(tr("Qt 机制实验室(&L)..."), QKeySequence(), tr("阶段 2"));
    connect(m_labAct, &QAction::triggered, this, &MainWindow::onOpenMechanicsLab);

    m_threadLabAct = makeAction(tr("线程实验室(&T)..."), QKeySequence(), tr("阶段 3"));
    connect(m_threadLabAct, &QAction::triggered, this, &MainWindow::onOpenThreadLab);

    m_aboutAct = makeAction(tr("关于 VisionHost(&A)"), QKeySequence(), tr("关于"));
    connect(m_aboutAct, &QAction::triggered, this, &MainWindow::onAbout);

    m_aboutQtAct = makeAction(tr("关于 Qt(&Q)"), QKeySequence(), tr("关于 Qt"));
    connect(m_aboutQtAct, &QAction::triggered, this, &MainWindow::onAboutQt);
}

void MainWindow::createToolBars()
{
    m_fileToolBar = addToolBar(tr("文件"));
    m_fileToolBar->setObjectName(QStringLiteral("fileToolBar"));
    m_fileToolBar->addAction(m_openImageAct);
    m_fileToolBar->addAction(m_openCameraAct);
    m_fileToolBar->addAction(m_saveResultAct);
    m_fileToolBar->addSeparator();
    m_fileToolBar->addAction(m_exitAct);

    m_processToolBar = addToolBar(tr("图像处理"));
    m_processToolBar->setObjectName(QStringLiteral("processToolBar"));
    m_processToolBar->addAction(m_grayAct);
    m_processToolBar->addAction(m_binaryAct);
    m_processToolBar->addAction(m_edgeAct);
    m_processToolBar->addAction(m_contourAct);
    m_processToolBar->addAction(m_restoreAct);

    m_commToolBar = addToolBar(tr("通信"));
    m_commToolBar->setObjectName(QStringLiteral("commToolBar"));
    m_commToolBar->addAction(m_serialAct);
    m_commToolBar->addAction(m_tcpAct);

    m_fileToolBar->setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);
    m_processToolBar->setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);
    m_commToolBar->setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);
}

void MainWindow::createMenus()
{
    // 顶部复合区：第一行标题栏 + 第二行菜单栏
    auto *topWidget = new QWidget(this);
    auto *topLayout = new QVBoxLayout(topWidget);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(0);

    m_titleBar = new QWidget(topWidget);
    m_titleBar->setObjectName(QStringLiteral("titleBar"));
    m_titleBar->setFixedHeight(38);
    auto *titleLayout = new QHBoxLayout(m_titleBar);
    titleLayout->setContentsMargins(14, 0, 0, 0);
    titleLayout->setSpacing(0);

    auto *titleLabel = new QLabel(tr("VisionHost — 机器视觉检测上位机"), m_titleBar);
    titleLabel->setObjectName(QStringLiteral("appTitle"));
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();

    auto *minBtn = new QPushButton(QStringLiteral("−"), m_titleBar);
    minBtn->setObjectName(QStringLiteral("windowControlBtn"));
    minBtn->setToolTip(tr("最小化"));
    connect(minBtn, &QPushButton::clicked, this, &QWidget::showMinimized);

    auto *maxBtn = new QPushButton(QStringLiteral("□"), m_titleBar);
    maxBtn->setObjectName(QStringLiteral("windowControlBtn"));
    maxBtn->setToolTip(tr("最大化/还原"));
    connect(maxBtn, &QPushButton::clicked, this, [this, maxBtn]() {
        if (isMaximized()) { showNormal();    maxBtn->setText(QStringLiteral("□")); }
        else               { showMaximized(); maxBtn->setText(QStringLiteral("❐")); }
    });

    auto *closeBtn = new QPushButton(QStringLiteral("×"), m_titleBar);
    closeBtn->setObjectName(QStringLiteral("windowCloseBtn"));
    closeBtn->setToolTip(tr("关闭"));
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::close);

    titleLayout->addWidget(minBtn);
    titleLayout->addWidget(maxBtn);
    titleLayout->addWidget(closeBtn);

    m_menuBar = new QMenuBar(topWidget);
    m_menuBar->setObjectName(QStringLiteral("mainMenuBar"));
    topLayout->addWidget(m_titleBar);
    topLayout->addWidget(m_menuBar);
    setMenuWidget(topWidget);

    QMenu *fileMenu = m_menuBar->addMenu(tr("文件(&F)"));
    fileMenu->addAction(m_openImageAct);
    fileMenu->addAction(m_openCameraAct);
    fileMenu->addSeparator();
    fileMenu->addAction(m_saveResultAct);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exitAct);

    QMenu *viewMenu = m_menuBar->addMenu(tr("视图(&V)"));
    viewMenu->addAction(m_viewToolBarAct);
    viewMenu->addAction(m_viewStatusBarAct);
    viewMenu->addSeparator();
    viewMenu->addAction(m_sourceDock->toggleViewAction());
    viewMenu->addAction(m_paramDock->toggleViewAction());
    viewMenu->addAction(m_logDock->toggleViewAction());

    QMenu *processMenu = m_menuBar->addMenu(tr("图像处理(&I)"));
    processMenu->addAction(m_grayAct);
    processMenu->addAction(m_binaryAct);
    processMenu->addAction(m_edgeAct);
    processMenu->addAction(m_contourAct);
    processMenu->addSeparator();
    processMenu->addAction(m_restoreAct);

    QMenu *commMenu = m_menuBar->addMenu(tr("通信(&C)"));
    commMenu->addAction(m_serialAct);
    commMenu->addAction(m_tcpAct);

    QMenu *settingsMenu = m_menuBar->addMenu(tr("设置(&S)"));
    settingsMenu->addAction(m_settingsAct);

    QMenu *helpMenu = m_menuBar->addMenu(tr("帮助(&H)"));
    helpMenu->addAction(m_labAct);
    helpMenu->addAction(m_threadLabAct);
    helpMenu->addSeparator();
    helpMenu->addAction(m_aboutAct);
    helpMenu->addAction(m_aboutQtAct);
}

// ------------------------------------------------------------
// 参数面板辅助：创建"标签+滑块+数值"
// ------------------------------------------------------------
void MainWindow::buildParamPanel(QWidget *panel, QVBoxLayout *layout)
{
    Q_UNUSED(panel);
    auto makeSliderRow = [this](const QString &label, int min, int max, int def) {
        auto *widget = new QWidget();
        auto *row = new QHBoxLayout(widget);
        row->setContentsMargins(0, 0, 0, 0);
        auto *nameLabel = new QLabel(label, widget);
        auto *slider = new QSlider(Qt::Horizontal, widget);
        slider->setRange(min, max);
        slider->setValue(def);
        auto *valueLabel = new QLabel(QString::number(def), widget);
        valueLabel->setMinimumWidth(32);
        valueLabel->setAlignment(Qt::AlignRight);
        row->addWidget(nameLabel);
        row->addWidget(slider, 1);
        row->addWidget(valueLabel);
        connect(slider, &QSlider::valueChanged, valueLabel, [valueLabel](int v) {
            valueLabel->setText(QString::number(v));
        });
        connect(slider, &QSlider::valueChanged, this, &MainWindow::onParamsChanged);
        return QPair<QSlider*, QLabel*>(slider, valueLabel);
    };

    auto *modeGroup = new QGroupBox(tr("处理模式"));
    auto *modeLayout = new QVBoxLayout(modeGroup);
    m_modeCombo = new QComboBox(modeGroup);
    m_modeCombo->addItems({ tr("原图"), tr("灰度化"), tr("滤波去噪"),
                            tr("二值化"), tr("形态学"), tr("Canny边缘"), tr("轮廓检测") });
    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onModeChanged);
    modeLayout->addWidget(m_modeCombo);
    layout->addWidget(modeGroup);

    auto *blurGroup = new QGroupBox(tr("滤波去噪"));
    auto *blurLayout = new QVBoxLayout(blurGroup);
    m_blurCombo = new QComboBox(blurGroup);
    m_blurCombo->addItems({ tr("无"), tr("高斯滤波"), tr("中值滤波"), tr("双边滤波") });
    m_blurCombo->setCurrentIndex(1);
    connect(m_blurCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onParamsChanged);
    blurLayout->addWidget(m_blurCombo);
    auto blurKernel = makeSliderRow(tr("核大小"), 3, 15, 5);
    m_blurKernel = blurKernel.first;
    blurLayout->addWidget(blurKernel.first->parentWidget());
    layout->addWidget(blurGroup);

    auto *binGroup = new QGroupBox(tr("二值化"));
    auto *binLayout = new QVBoxLayout(binGroup);
    auto thresholdRow = makeSliderRow(tr("阈值"), 0, 255, 128);
    m_thresholdSlider = thresholdRow.first;
    m_thresholdValue = thresholdRow.second;
    binLayout->addWidget(m_thresholdSlider->parentWidget());
    m_otsuCheck = new QCheckBox(tr("OTSU 自动阈值"), binGroup);
    connect(m_otsuCheck, &QCheckBox::toggled, this, &MainWindow::onParamsChanged);
    binLayout->addWidget(m_otsuCheck);
    layout->addWidget(binGroup);

    auto *morphGroup = new QGroupBox(tr("形态学"));
    auto *morphLayout = new QVBoxLayout(morphGroup);
    m_morphCombo = new QComboBox(morphGroup);
    m_morphCombo->addItems({ tr("无"), tr("腐蚀"), tr("膨胀"), tr("开运算"), tr("闭运算") });
    connect(m_morphCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onParamsChanged);
    morphLayout->addWidget(m_morphCombo);
    auto morphKernel = makeSliderRow(tr("核大小"), 3, 15, 3);
    m_morphKernel = morphKernel.first;
    morphLayout->addWidget(m_morphKernel->parentWidget());
    layout->addWidget(morphGroup);

    auto *edgeGroup = new QGroupBox(tr("边缘与轮廓"));
    auto *edgeLayout = new QVBoxLayout(edgeGroup);
    auto lowRow = makeSliderRow(tr("Canny低"), 0, 200, 50);
    m_cannyLow = lowRow.first;
    edgeLayout->addWidget(m_cannyLow->parentWidget());
    auto highRow = makeSliderRow(tr("Canny高"), 0, 400, 150);
    m_cannyHigh = highRow.first;
    edgeLayout->addWidget(m_cannyHigh->parentWidget());
    auto areaRow = makeSliderRow(tr("最小面积"), 0, 5000, 500);
    m_minArea = areaRow.first;
    edgeLayout->addWidget(m_minArea->parentWidget());
    layout->addWidget(edgeGroup);

    m_costLabel = new QLabel(tr("耗时：-- ms"));
    m_costLabel->setAlignment(Qt::AlignCenter);
    m_costLabel->setStyleSheet(QStringLiteral(
        "color:#1565c0; font-weight:500; padding:6px; background:#e3f2fd; border-radius:4px;"));
    layout->addWidget(m_costLabel);

    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    connect(m_debounceTimer, &QTimer::timeout, this, &MainWindow::onRunPipeline);
}

void MainWindow::createDockWidgets()
{
    m_sourceDock = new QDockWidget(tr("图像源"), this);
    m_sourceDock->setObjectName(QStringLiteral("sourceDock"));
    m_sourceDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_sourceList = new QListWidget(m_sourceDock);
    m_sourceList->addItems({ tr("本地图片（未加载）"), tr("相机 0（未连接）") });
    m_sourceDock->setWidget(m_sourceList);
    addDockWidget(Qt::LeftDockWidgetArea, m_sourceDock);

    m_paramDock = new QDockWidget(tr("算法参数"), this);
    m_paramDock->setObjectName(QStringLiteral("paramDock"));
    m_paramDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    auto *paramPanel = new QWidget(m_paramDock);
    auto *paramLayout = new QVBoxLayout(paramPanel);
    buildParamPanel(paramPanel, paramLayout);
    paramLayout->addStretch();
    m_paramDock->setWidget(paramPanel);
    addDockWidget(Qt::RightDockWidgetArea, m_paramDock);

    m_logDock = new QDockWidget(tr("运行日志"), this);
    m_logDock->setObjectName(QStringLiteral("logDock"));
    m_logDock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    m_logView = new QPlainTextEdit(m_logDock);
    m_logView->setReadOnly(true);
    m_logView->setPlaceholderText(tr("运行日志（通过 Logger 单例统一输出）"));
    m_logDock->setWidget(m_logView);
    addDockWidget(Qt::BottomDockWidgetArea, m_logDock);
}

// ------------------------------------------------------------
// 无边框窗口事件
// ------------------------------------------------------------
void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_titleBar &&
            event->pos().y() <= m_titleBar->height()) {
        m_dragging = true;
        m_dragPosition = event->globalPos() - frameGeometry().topLeft();
        event->accept();
        return;
    }
    QMainWindow::mousePressEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && event->buttons() & Qt::LeftButton) {
        move(event->globalPos() - m_dragPosition);
        event->accept();
        return;
    }
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_dragging) {
        m_dragging = false;
        event->accept();
        return;
    }
    QMainWindow::mouseReleaseEvent(event);
}

void MainWindow::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_titleBar &&
            event->pos().y() <= m_titleBar->height()) {
        if (isMaximized()) showNormal(); else showMaximized();
        event->accept();
        return;
    }
    QMainWindow::mouseDoubleClickEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // 【阶段 6】退出前保存参数 + 窗口布局（行业实践）
    SettingsManager::instance()->saveProcessParams(collectParams());
    SettingsManager::instance()->saveWindowGeometry(saveGeometry());
    SettingsManager::instance()->saveWindowState(saveState());
    LOG_INFO("程序退出，配置已保存");
    QMainWindow::closeEvent(event);
}

// ------------------------------------------------------------
// 观察者：Logger 信号 → 日志面板
// ------------------------------------------------------------
void MainWindow::onLogMessage(Logger::Level level, const QString &formatted)
{
    Q_UNUSED(level);
    if (m_logView) {
        m_logView->appendPlainText(formatted);
    }
    statusBar()->showMessage(formatted, 4000);
}

void MainWindow::appendLog(const QString &message, Logger::Level level)
{
    // 统一入口：所有日志走 Logger（观察者会自动更新面板）
    switch (level) {
    case Logger::Debug:   LOG_DEBUG(message); break;
    case Logger::Warning: LOG_WARN(message);  break;
    case Logger::Error:   LOG_ERROR(message); break;
    default:              LOG_INFO(message);  break;
    }
}

// ------------------------------------------------------------
// 图像显示
// ------------------------------------------------------------
void MainWindow::displayImage(const QImage &image)
{
    if (image.isNull()) return;
    QPixmap pixmap = QPixmap::fromImage(image);
    QSize target = m_imageLabel->size() - QSize(20, 20);
    QPixmap scaled = pixmap.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_imageLabel->setPixmap(scaled);
}

void MainWindow::onOpenImage()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择图片"), QString(), tr("图片文件 (*.png *.jpg *.jpeg *.bmp *.tif)"));
    if (path.isEmpty()) return;

    cv::Mat loaded = cv::imread(path.toUtf8().constData(), cv::IMREAD_COLOR);
    if (loaded.empty()) {
        LOG_ERROR(tr("打开失败：%1").arg(path));
        return;
    }

    m_originalImage = loaded.clone();
    m_currentImage  = loaded;
    m_hasImage = true;
    displayImage(CvQtConverter::matToQImage(m_currentImage));
    LOG_INFO(tr("已加载图片：%1 (%2×%3)").arg(path).arg(loaded.cols).arg(loaded.rows));
    runPipeline();   // 加载后立即按当前参数处理
}

// ------------------------------------------------------------
// 参数收集 / 恢复 / 流水线 / 防抖
// ------------------------------------------------------------
ProcessParams MainWindow::collectParams() const
{
    ProcessParams p;
    p.mode        = static_cast<ProcessMode>(m_modeCombo->currentIndex());
    p.blurType    = static_cast<BlurType>(m_blurCombo->currentIndex());
    p.blurKernel  = m_blurKernel->value();
    p.threshold   = m_thresholdSlider->value();
    p.useOtsu     = m_otsuCheck->isChecked();
    p.morphType   = static_cast<MorphType>(m_morphCombo->currentIndex());
    p.morphKernel = m_morphKernel->value();
    p.cannyLow    = m_cannyLow->value();
    p.cannyHigh   = m_cannyHigh->value();
    p.minArea     = m_minArea->value();
    return p;
}

void MainWindow::applyParamsToUi(const ProcessParams &p)
{
    // 【阻塞信号】恢复配置时不触发 onParamsChanged，避免启动时乱跑处理
    QSignalBlocker b1(m_modeCombo);
    QSignalBlocker b2(m_blurCombo);
    QSignalBlocker b3(m_otsuCheck);
    QSignalBlocker b4(m_morphCombo);
    QSignalBlocker b5(m_blurKernel);
    QSignalBlocker b6(m_thresholdSlider);
    QSignalBlocker b7(m_morphKernel);
    QSignalBlocker b8(m_cannyLow);
    QSignalBlocker b9(m_cannyHigh);
    QSignalBlocker b10(m_minArea);

    m_modeCombo->setCurrentIndex(static_cast<int>(p.mode));
    m_blurCombo->setCurrentIndex(static_cast<int>(p.blurType));
    m_blurKernel->setValue(p.blurKernel);
    m_thresholdSlider->setValue(p.threshold);
    m_otsuCheck->setChecked(p.useOtsu);
    m_morphCombo->setCurrentIndex(static_cast<int>(p.morphType));
    m_morphKernel->setValue(p.morphKernel);
    m_cannyLow->setValue(p.cannyLow);
    m_cannyHigh->setValue(p.cannyHigh);
    m_minArea->setValue(p.minArea);
    LOG_INFO("已从 config.ini 恢复上次参数");
}

void MainWindow::runPipeline()
{
    if (!m_hasImage) return;

    cv::Mat result;
    ProcessResult r = ImagePipeline::process(m_originalImage, collectParams(), result);
    if (!r.success) {
        LOG_ERROR(tr("处理失败：%1").arg(r.message));
        return;
    }

    m_currentImage = result;
    displayImage(CvQtConverter::matToQImage(result));
    m_costLabel->setText(tr("耗时：%1 ms").arg(r.costMs, 0, 'f', 1));

    if (r.contourCount > 0) {
        LOG_INFO(tr("%1 | 耗时 %2 ms").arg(r.message).arg(r.costMs, 0, 'f', 1));
    }
}

void MainWindow::onParamsChanged()
{
    m_debounceTimer->start(80);   // 防抖：停手 80ms 才处理
}

void MainWindow::onRunPipeline()
{
    runPipeline();
}

void MainWindow::onModeChanged(int index)
{
    Q_UNUSED(index);
    runPipeline();
}

void MainWindow::onGrayScale()
{
    m_modeCombo->setCurrentIndex(static_cast<int>(ProcessMode::Grayscale));
    runPipeline();
}

void MainWindow::onBinary()
{
    m_modeCombo->setCurrentIndex(static_cast<int>(ProcessMode::Binary));
    runPipeline();
}

void MainWindow::onEdgeDetect()
{
    m_modeCombo->setCurrentIndex(static_cast<int>(ProcessMode::Edges));
    runPipeline();
}

void MainWindow::onContourDetect()
{
    m_modeCombo->setCurrentIndex(static_cast<int>(ProcessMode::Contours));
    runPipeline();
}

void MainWindow::onRestoreImage()
{
    if (!m_hasImage) return;
    m_modeCombo->setCurrentIndex(static_cast<int>(ProcessMode::Original));
    runPipeline();
    LOG_INFO("已还原原图");
}

// ------------------------------------------------------------
// 相机（RAII：QScopedPointer 自动释放）
// ------------------------------------------------------------
void MainWindow::onOpenCamera()
{
    if (m_cameraTimer && m_cameraTimer->isActive()) {
        LOG_WARN("相机已在采集中");
        return;
    }
    m_camera.reset(new cv::VideoCapture(0));
    if (!m_camera->isOpened()) {
        m_camera.reset();
        LOG_WARN("未检测到可用相机 — 请先用「打开图片」体验");
        return;
    }
    m_cameraTimer = new QTimer(this);
    connect(m_cameraTimer, &QTimer::timeout, this, &MainWindow::onCameraTimerTick);
    m_cameraTimer->start(33);
    LOG_INFO("相机已启动，30 FPS");
}

void MainWindow::onCameraTimerTick()
{
    if (!m_camera || !m_camera->isOpened()) return;
    cv::Mat frame;
    if (m_camera->read(frame) && !frame.empty()) {
        m_originalImage = frame.clone();
        m_currentImage  = frame;
        m_hasImage = true;
        runPipeline();   // 相机帧也走统一流水线
    }
}

void MainWindow::closeCamera()
{
    if (m_cameraTimer) {
        m_cameraTimer->stop();
        delete m_cameraTimer;
        m_cameraTimer = nullptr;
    }
    if (m_camera) {
        if (m_camera->isOpened()) m_camera->release();
        m_camera.reset();   // RAII：自动 delete
    }
}

// ------------------------------------------------------------
// 其余槽
// ------------------------------------------------------------
void MainWindow::onSaveResult() { appendLog(tr("保存结果：阶段 8 实现")); }
void MainWindow::onSettings()   { appendLog(tr("偏好设置：阶段 8 实现")); }

void MainWindow::onSerialConnect()
{
    CommPanel panel(this);
    panel.exec();
    appendLog(tr("串口通信面板已关闭"));
}

void MainWindow::onTcpConnect()
{
    CommPanel panel(this);
    panel.exec();
    appendLog(tr("TCP 通信面板已关闭"));
}

void MainWindow::onToggleToolBar(bool visible)
{
    const auto toolBars = findChildren<QToolBar *>();
    for (QToolBar *toolBar : toolBars) toolBar->setVisible(visible);
    appendLog(visible ? tr("工具栏已显示") : tr("工具栏已隐藏"));
}

void MainWindow::onToggleStatusBar(bool visible)
{
    statusBar()->setVisible(visible);
    appendLog(visible ? tr("状态栏已显示") : tr("状态栏已隐藏"));
}

void MainWindow::onOpenMechanicsLab()
{
    QtMechanicsLab lab(this);
    lab.exec();
}

void MainWindow::onOpenThreadLab()
{
    ThreadLab lab(this);
    lab.exec();
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, tr("关于 VisionHost"),
        tr("<h3>VisionHost v0.6</h3><p>机器视觉检测上位机 · 教学 Demo</p>"
           "<p>Qt 5.14.1 + MSVC + OpenCV 4.10.0</p>"
           "<p>当前：阶段 6 —— C++ 工程化技术</p>"));
}

void MainWindow::onAboutQt()
{
    QMessageBox::aboutQt(this, tr("关于 Qt"));
}
