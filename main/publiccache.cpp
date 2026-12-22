#include "publiccache.h"
#include "stddefine.h"

#include <QCoreApplication>
#include <QFile>

std::atomic<PublicCache*> PublicCache::m_instance{nullptr};
std::mutex PublicCache::m_mutex;

PublicCache *PublicCache::instance()
{
    PublicCache *instance = m_instance.load();  // 先尝试获取实例指针
    if (!instance)  // 如果实例不存在，则创建一个新的实例
    {
        std::lock_guard<std::mutex> lock(m_mutex);  // 使用互斥锁确保线程安全
        instance = m_instance.load();
        if (!instance)  // 再次检查实例是否存在，防止多线程下重复创建
        {
            instance = new PublicCache();
            m_instance.store(instance);
        }
    }
    return instance;
}

void PublicCache::set(QString key, QJsonValue value)
{
    m_cache[key] = value; // 修改缓存数据
    // 将缓存数据写入文件
    QFile cacheFile(m_cachePath);
    if (!cacheFile.open(QIODevice::WriteOnly))
    {
        STD_DEBUG(cacheFile.cpp) << "缓存文件无法打开";
        return;
    }
    QJsonDocument jsonDoc(m_cache);
    cacheFile.write(jsonDoc.toJson());
    cacheFile.close();
}

QJsonValue PublicCache::get(QString key)
{
    return m_cache.value(key);
}

PublicCache::PublicCache()
{
    // 初始化缓存路径和数据
    m_cachePath = QCoreApplication::applicationDirPath() + "/cache.json";
    
    // 检查缓存文件是否存在
    QFile cacheFile(m_cachePath);
    if (!cacheFile.exists())
    {
        if (!cacheFile.open(QIODevice::WriteOnly))
        {
            STD_DEBUG(cacheFile.cpp) << "缓存文件无法创建";
            return;
        }
        cacheFile.write("{}"); // 写入空的 JSON 对象
        cacheFile.close();
    }

    // 读取缓存文件内容
    if (!cacheFile.open(QIODevice::ReadOnly))
    {
        STD_DEBUG(cacheFile.cpp) << "缓存文件无法打开";
        return;
    }

    // 解析缓存文件内容为 JSON 对象
    QJsonDocument jsonDoc = QJsonDocument::fromJson(cacheFile.readAll());
    if (jsonDoc.isNull() || !jsonDoc.isObject())
    {
        STD_DEBUG(cacheFile.cpp) << "缓存文件内容无效";
        return;
    }
    m_cache = jsonDoc.object();
    cacheFile.close();
}
