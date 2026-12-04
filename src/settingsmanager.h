// ============================================================
// 配置管理器 —— 阶段 6：QSettings 持久化
//
// 【行业实践】应用配置集中管理，不散落在各个控件里
//   • 参数：任意算法参数（阈值/滤波/模式...）保存为 QVariant
//   • 布局：窗口几何、停靠面板位置
//   • QSettings 自动选择平台存储位置：
//     Windows → 注册表 HKCU\Software\VisionLab\VisionHost
//     或 ini 文件（构造时指定路径）
//
// 单例 + 值对象，与 Logger 同一套风格
// ============================================================
#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QObject>
#include <QVariant>

class QSettings;
struct ProcessParams;   // 注意：ProcessParams 是 struct，前置声明必须一致（否则 MSVC C4099）

class SettingsManager : public QObject
{
    Q_OBJECT

public:
    static SettingsManager *instance();

    // 算法参数持久化
    void     saveProcessParams(const ProcessParams &params);
    ProcessParams loadProcessParams() const;

    // 窗口与布局
    void        saveWindowGeometry(const QByteArray &geometry);
    QByteArray  loadWindowGeometry() const;
    void        saveWindowState(const QByteArray &state);
    QByteArray  loadWindowState() const;

    // 通用键值
    void     setValue(const QString &key, const QVariant &value);
    QVariant value(const QString &key, const QVariant &defaultValue = QVariant()) const;

private:
    explicit SettingsManager(QObject *parent = nullptr);
    ~SettingsManager() override;

    SettingsManager(const SettingsManager &) = delete;
    SettingsManager &operator=(const SettingsManager &) = delete;

    QSettings *m_settings = nullptr;
};

#endif // SETTINGSMANAGER_H
