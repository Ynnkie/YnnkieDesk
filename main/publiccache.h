#pragma once

#include <QObject>
#include <atomic>
#include <mutex>
#include <QJsonObject>

class PublicCache : public QObject
{
    Q_OBJECT

public:
    // 单例模式
    PublicCache(const PublicCache &) = delete;
    PublicCache &operator=(const PublicCache &) = delete;

    static PublicCache* instance(); // 获取单例实例

    void set(QString key, QJsonValue value); // 修改缓存
    QJsonValue get(QString key); // 获取缓存数据

private:
    explicit PublicCache();

private:
    static std::atomic<PublicCache*> m_instance; // 单例实例指针
    static std::mutex m_mutex; // 互斥锁，用于线程安全的

    QString m_cachePath; // 缓存文件路径
    QJsonObject m_cache; // 缓存数据
};
