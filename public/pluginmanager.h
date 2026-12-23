#pragma once

#include <QObject>
#include <QLibrary>
#include <atomic>
#include <mutex>
#include <QVector>

#include "plugininterface.h"

class PluginManager : public QObject
{
    Q_OBJECT
public:
    // 单例模式
    PluginManager(const PluginManager &) = delete;
    PluginManager &operator=(const PluginManager &) = delete;

    static PluginManager* instance(); // 获取单例实例

    bool load();    // 加载
    void unload();  // 卸载

    QVector<QString> names();
    QVector<QWidget*> widgets();

private:
    explicit PluginManager();

private:
    static std::atomic<PluginManager*> m_instance; // 单例实例指针
    static std::mutex m_mutex; // 互斥锁，用于线程安全的
    
private:
    typedef void (*ReleaseObject)(PluginInterface *pdll);

    struct PluginEntry
    {
        QLibrary *library = nullptr;
        PluginInterface *plugin = nullptr;
        ReleaseObject releaseObject = nullptr;
    };

    QVector<PluginEntry> m_pluginEntries;
};
