#include "pluginmanager.h"

#include <QPluginLoader>
#include <QApplication>
#include <QMessageBox>
#include <QDir>
#include <QDirIterator>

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
    // 重新加载前先释放已有插件，避免重复加载
    unload();

    // 插件目录位于应用程序目录的 plugin 子目录
    const QDir pluginDir(QCoreApplication::applicationDirPath() + "/plugin/");
    if (!pluginDir.exists())
    {
        return false;
    }

    // 递归遍历插件目录，搜索所有文件
    QDirIterator iterator(pluginDir.absolutePath(), QDir::Files, QDirIterator::Subdirectories);
    while (iterator.hasNext())
    {
        const QFileInfo fileInfo(iterator.next());
        // 后缀不区分大小写，只有 .dll 文件才作为插件加载
        if (fileInfo.suffix().compare("dll", Qt::CaseInsensitive) != 0)
        {
            continue;
        }

        QLibrary *library = new QLibrary(fileInfo.absoluteFilePath(), this);
        if (!library->load())
        {
            // 无法加载的 DLL 直接跳过
            delete library;
            continue;
        }

        // 插件必须提供创建和释放对象的导出函数
        typedef PluginInterface *(*GetObject)();
        GetObject getObject = reinterpret_cast<GetObject>(library->resolve("getDllObject"));
        ReleaseObject releaseObject = reinterpret_cast<ReleaseObject>(library->resolve("releseDllObject"));
        if (!getObject || !releaseObject)
        {
            // 导出函数不完整，卸载并释放当前库
            library->unload();
            delete library;
            continue;
        }

        PluginInterface *plugin = getObject();
        if (!plugin)
        {
            // 创建对象失败，卸载并释放当前库
            library->unload();
            delete library;
            continue;
        }

        // 保存库、插件对象和释放函数，供后续使用和卸载
        PluginEntry entry;
        entry.library = library;
        entry.plugin = plugin;
        entry.releaseObject = releaseObject;
        m_pluginEntries.append(entry);
    }

    return !m_pluginEntries.isEmpty();
}

void PluginManager::unload()
{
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
    load();
}
