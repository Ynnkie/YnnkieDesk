#include "pluginmanager.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QTimer>

std::atomic<PluginManager *> PluginManager::m_instance{nullptr};
std::mutex PluginManager::m_mutex;

PluginManager *PluginManager::instance()
{
    PluginManager *instance = m_instance.load();  // 先尝试获取实例指针
    if (!instance)  // 如果实例不存在，则创建一个新的实例
    {
        std::lock_guard<std::mutex> lock(m_mutex);  // 使用互斥锁确保线程安全
        instance = m_instance.load();
        if (!instance)  // 再次检查实例是否存在，防止多线程下重复创建
        {
            instance = new PluginManager();
            m_instance.store(instance);
        }
    }
    return instance;
}

bool PluginManager::load()
{
    if (m_loading)
    {
        return false;
    }

    // 保留同步加载入口；启动界面使用 loadAsync() 避免阻塞进度刷新。
    // 重新加载前先释放已有插件，避免重复加载
    unload();
    findPluginPaths();

    const int total = m_pluginPaths.size();
    emit loadProgress(0, total, QString());
    int current = 0;
    for (const QString &pluginPath : m_pluginPaths)
    {
        QString pluginName;
        loadPlugin(pluginPath, pluginName);
        emit loadProgress(++current, total, pluginName);
    }
    m_pluginPaths.clear();
    const bool success = !m_pluginEntries.isEmpty();
    emit loadFinished(success);
    return success;
}

void PluginManager::loadAsync()
{
    if (m_loading)
    {
        return;
    }

    unload();
    findPluginPaths();
    emit loadProgress(0, m_pluginPaths.size(), QString());
    if (m_pluginPaths.isEmpty())
    {
        emit loadFinished(false);
        return;
    }

    // 每次事件循环只加载一个插件，以便界面及时处理进度更新。
    m_loading = true;
    QTimer::singleShot(0, QCoreApplication::instance(), [this]() {
        loadNextPlugin();
    });
}

void PluginManager::findPluginPaths()
{
    // 插件目录位于应用程序目录的 plugin 子目录
    const QDir pluginDir(QCoreApplication::applicationDirPath() + "/plugin/");
    if (pluginDir.exists())
    {
        // 递归遍历插件目录，搜索所有 DLL
        QDirIterator iterator(pluginDir.absolutePath(), QDir::Files, QDirIterator::Subdirectories);
        while (iterator.hasNext())
        {
            const QFileInfo fileInfo(iterator.next());
            if (fileInfo.suffix().compare("dll", Qt::CaseInsensitive) == 0)
            {
                m_pluginPaths.append(fileInfo.absoluteFilePath());
            }
        }
    }
    // 固定处理顺序，保证进度对应的插件次序稳定。
    m_pluginPaths.sort(Qt::CaseInsensitive);
    m_nextPluginIndex = 0;
}

void PluginManager::loadNextPlugin()
{
    if (!m_loading)
    {
        return;
    }

    // 处理单个 DLL 后将剩余工作重新投递到事件循环。
    QString pluginName;
    loadPlugin(m_pluginPaths.at(m_nextPluginIndex), pluginName);
    ++m_nextPluginIndex;
    emit loadProgress(m_nextPluginIndex, m_pluginPaths.size(), pluginName);

    if (m_nextPluginIndex == m_pluginPaths.size())
    {
        m_loading = false;
        m_pluginPaths.clear();
        emit loadFinished(!m_pluginEntries.isEmpty());
        return;
    }

    QTimer::singleShot(0, QCoreApplication::instance(), [this]() {
        loadNextPlugin();
    });
}

bool PluginManager::loadPlugin(const QString &filePath, QString &pluginName)
{
    // 目录名仍能标识插件，即使 DLL 无法提供名称或加载失败。
    pluginName = QFileInfo(filePath).dir().dirName();
    QLibrary *library = new QLibrary(filePath, this);
    if (!library->load())
    {
        delete library;
        return false;
    }

    // 插件必须提供创建和释放对象的导出函数
    typedef PluginInterface *(*GetObject)();
    GetObject getObject = reinterpret_cast<GetObject>(library->resolve("getDllObject"));
    ReleaseObject releaseObject = reinterpret_cast<ReleaseObject>(library->resolve("releseDllObject"));
    if (!getObject || !releaseObject)
    {
        library->unload();
        delete library;
        return false;
    }

    PluginInterface *plugin = getObject();
    if (!plugin)
    {
        library->unload();
        delete library;
        return false;
    }

    const QString displayName = plugin->name();
    if (!displayName.isEmpty())
    {
        pluginName = displayName;
    }
    PluginEntry entry;
    entry.library = library;
    entry.plugin = plugin;
    entry.releaseObject = releaseObject;
    m_pluginEntries.append(entry);
    return true;
}

void PluginManager::unload()
{
    m_loading = false;
    m_pluginPaths.clear();
    m_nextPluginIndex = 0;

    // 倒序释放，确保插件对象先于其所属库卸载
    for (auto iterator = m_pluginEntries.rbegin(); iterator != m_pluginEntries.rend(); ++iterator)
    {
        if (iterator->plugin && iterator->releaseObject)
        {
            iterator->releaseObject(iterator->plugin);
        }
        if (iterator->library)
        {
            iterator->library->unload();
            delete iterator->library;
        }
    }
    m_pluginEntries.clear();
}

QVector<QString> PluginManager::names()
{
    QVector<QString> res;
    for (const PluginEntry &entry : m_pluginEntries)
    {
        res.append(entry.plugin->name());
    }
    return res;
}

QVector<QWidget *> PluginManager::widgets()
{
    QVector<QWidget *> res;
    for (const PluginEntry &entry : m_pluginEntries)
    {
        res.append(entry.plugin->getWidget());
    }
    return res;
}

PluginManager::PluginManager()
{
}
