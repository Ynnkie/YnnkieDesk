#pragma once

#include <QObject>
#include <QLibrary>
#include <atomic>
#include <mutex>
#include <QStringList>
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

    bool load();    // 同步加载插件并返回是否至少加载成功一个
    void loadAsync(); // 异步加载插件，通过信号报告进度和完成状态
    void unload();  // 卸载

    QVector<QString> names();
    QVector<QWidget*> widgets();

signals:
    // current 为已处理的 DLL 数量，total 为发现的 DLL 总数，pluginName 为当前插件显示名。
    void loadProgress(int current, int total, QString pluginName);
    // success 表示是否至少成功加载一个插件。
    void loadFinished(bool success);

private:
    explicit PluginManager();
    void findPluginPaths();
    void loadNextPlugin();
    bool loadPlugin(const QString &filePath, QString &pluginName);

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
    QStringList m_pluginPaths; // 本轮待加载的 DLL 路径
    int m_nextPluginIndex = 0; // 下一个待加载路径的索引
    bool m_loading = false; // 防止异步加载期间重复启动
};
