// ============================================================
// 配置管理器实现
// ============================================================
#include "settingsmanager.h"
#include "imagepipeline.h"

#include <QSettings>

// 配置键集中定义 —— 避免魔法字符串散落各处（行业实践）
namespace Keys {
    static const char *Mode       = "process/mode";
    static const char *BlurType   = "process/blurType";
    static const char *BlurKernel = "process/blurKernel";
    static const char *Threshold  = "process/threshold";
    static const char *UseOtsu    = "process/useOtsu";
    static const char *MorphType  = "process/morphType";
    static const char *MorphKernel= "process/morphKernel";
    static const char *CannyLow   = "process/cannyLow";
    static const char *CannyHigh  = "process/cannyHigh";
    static const char *MinArea    = "process/minArea";
    static const char *Geometry   = "window/geometry";
    static const char *State      = "window/state";
}

SettingsManager::SettingsManager(QObject *parent)
    : QObject(parent)
{
    // 用 ini 文件而非注册表：便于部署、查看、删除（上位机常用）
    m_settings = new QSettings(QStringLiteral("config.ini"), QSettings::IniFormat);
    m_settings->setIniCodec("UTF-8");
}

SettingsManager::~SettingsManager()
{
    delete m_settings;
}

SettingsManager *SettingsManager::instance()
{
    static SettingsManager instance;
    return &instance;
}

void SettingsManager::setValue(const QString &key, const QVariant &value)
{
    m_settings->setValue(key, value);
}

QVariant SettingsManager::value(const QString &key, const QVariant &defaultValue) const
{
    return m_settings->value(key, defaultValue);
}

void SettingsManager::saveProcessParams(const ProcessParams &p)
{
    // 枚举转 int 存储；QSettings 自动处理类型
    m_settings->setValue(Keys::Mode,        static_cast<int>(p.mode));
    m_settings->setValue(Keys::BlurType,    static_cast<int>(p.blurType));
    m_settings->setValue(Keys::BlurKernel,  p.blurKernel);
    m_settings->setValue(Keys::Threshold,   p.threshold);
    m_settings->setValue(Keys::UseOtsu,     p.useOtsu);
    m_settings->setValue(Keys::MorphType,   static_cast<int>(p.morphType));
    m_settings->setValue(Keys::MorphKernel, p.morphKernel);
    m_settings->setValue(Keys::CannyLow,    p.cannyLow);
    m_settings->setValue(Keys::CannyHigh,   p.cannyHigh);
    m_settings->setValue(Keys::MinArea,     p.minArea);
    m_settings->sync();   // 立即写盘，防止程序异常退出丢失
}

ProcessParams SettingsManager::loadProcessParams() const
{
    ProcessParams p;
    // 【边界处理】每个值都带默认值，首次运行（无配置）也能正常工作
    p.mode        = static_cast<ProcessMode>(m_settings->value(Keys::Mode, 1).toInt());
    p.blurType    = static_cast<BlurType>(m_settings->value(Keys::BlurType, 1).toInt());
    p.blurKernel  = m_settings->value(Keys::BlurKernel, 5).toInt();
    p.threshold   = m_settings->value(Keys::Threshold, 128).toInt();
    p.useOtsu     = m_settings->value(Keys::UseOtsu, false).toBool();
    p.morphType   = static_cast<MorphType>(m_settings->value(Keys::MorphType, 0).toInt());
    p.morphKernel = m_settings->value(Keys::MorphKernel, 3).toInt();
    p.cannyLow    = m_settings->value(Keys::CannyLow, 50).toInt();
    p.cannyHigh   = m_settings->value(Keys::CannyHigh, 150).toInt();
    p.minArea     = m_settings->value(Keys::MinArea, 500).toInt();
    return p;
}

void SettingsManager::saveWindowGeometry(const QByteArray &geometry)
{
    m_settings->setValue(Keys::Geometry, geometry);
}

QByteArray SettingsManager::loadWindowGeometry() const
{
    return m_settings->value(Keys::Geometry).toByteArray();
}

void SettingsManager::saveWindowState(const QByteArray &state)
{
    m_settings->setValue(Keys::State, state);
}

QByteArray SettingsManager::loadWindowState() const
{
    return m_settings->value(Keys::State).toByteArray();
}
