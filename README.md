# VisionHost — 机器视觉检测上位机

Qt 5.14.1 + MSVC + OpenCV 4.10.0 的教学 Demo，覆盖上位机开发的 8 个核心阶段。

---

## 一、环境要求

| 组件 | 版本 | 说明 |
|---|---|---|
| Qt | 5.14.1 | MSVC 2017 64bit 套件 |
| 编译器 | MSVC (VS2022 v143) | 与 Qt msvc2017_64 二进制兼容 |
| OpenCV | 4.10.0 | 官方预编译包 x64/vc16，位于 `D:\opencv\opencv\build` |
| CMake | 非必需 | 本项目用 qmake |

---

## 二、构建与运行

### 用 QtCreator（推荐）
1. 打开 `VisionHost.pro`
2. 选择套件 **Desktop Qt 5.14.1 MSVC2017 64bit**（不能用 MinGW —— OpenCV 是 MSVC 编译的）
3. 构建 → 运行

### 命令行构建
```bat
qmake VisionHost.pro
nmake
```

### 运行
- Debug 版 exe 目录需要 `opencv_world4100d.dll`（121M）
- Release 版需要 `opencv_world4100.dll`（62M）
- `.pri` 里的 `QMAKE_POST_LINK` 会在编译后**自动拷贝**这些 DLL，无需手动操作

---

## 三、8 个阶段的功能

| 阶段 | 内容 | 入口 |
|---|---|---|
| 1 | 菜单 / 工具栏 / 停靠面板 / QSS 蓝白主题 / 无边框窗口 | 主窗口 |
| 2 | 信号槽 5 种写法 / 事件机制 / 元对象 / 属性系统 | 帮助 → Qt 机制实验室 |
| 3 | QThread + moveToThread / QMutex / 生产者消费者 | 帮助 → 线程实验室 |
| 4 | OpenCV 接入 / Mat↔QImage 转换 / 打开图片 / 相机采集 | 文件 → 打开图片 |
| 5 | 四层算法流水线 / 7 种处理模式 / 实时调参 + 防抖 / 耗时统计 | 右侧参数面板 |
| 6 | 单例 Logger / QSettings 配置 / RAII 智能指针 / 观察者模式 | 全局 |
| 7 | 串口 / TCP 通信 / 自定义协议帧 / 粘包处理 | 通信 → 串口/TCP 连接 |
| 8 | 部署发布脚本 / 本项目 | `deploy.bat` |

---

## 四、各处理模式参数说明

| 模式 | 参数 | 作用 |
|---|---|---|
| 原图 | 无 | 对照基准 |
| 灰度化 | 无 | 三通道→单通道 |
| 滤波去噪 | 滤波方式 + 核大小 | 核越大越模糊；中值去椒盐噪声；双边保边 |
| 二值化 | 阈值 + OTSU | OTSU 自动算阈值，适合光照不均 |
| 形态学 | 类型 + 核大小 | 腐蚀/膨胀/开运算去噪/闭运算填孔 |
| Canny | 低阈值 + 高阈值 | 双阈值，比例通常 1:2~1:3 |
| 轮廓检测 | 二值化参数 + 最小面积 | 绿框标注目标，面积过滤噪点 |

---

## 五、部署发布

1. 用 QtCreator 切换到 **Release** 构建并编译
2. 双击 `deploy.bat`
3. 生成的 `publish/` 目录包含 exe + 所有 DLL + 插件，可直接拷贝到其他机器

> 目标机器需为 Windows x64。无需安装 Qt 或 OpenCV。

---

## 六、已知限制

- 相机功能依赖本机摄像头，无设备时会提示但不崩溃
- 通信面板的协议帧为教学自定义协议，对接真实设备需按设备手册调整
- 阶段 7 未实现数据持久化到数据库（预留阶段扩展）
- `config.ini` 保存在 exe 同目录，需有写权限

---

## 七、工程结构

```
VisionHost/
├── 3rdparty/opencv.pri       # OpenCV 路径 + 自动部署 DLL
├── resources/                 # QSS 样式 + qrc
├── src/
│   ├── mainwindow.*          # 主窗口（阶段 1-6）
│   ├── cvqtconverter.*       # Mat ↔ QImage 桥接
│   ├── imagepipeline.*       # 四层算法流水线（阶段 5）
│   ├── logger.*              # 单例日志（阶段 6）
│   ├── settingsmanager.*     # QSettings 配置（阶段 6）
│   ├── protocolframe.*       # 协议帧 + 粘包处理（阶段 7）
│   ├── communicator.*        # 串口/TCP 统一封装（阶段 7）
│   ├── commpanel.*           # 通信面板 UI（阶段 7）
│   └── ...实验室文件
├── deploy.bat                # 一键部署脚本
└── VisionHost.pro            # qmake 工程
```
