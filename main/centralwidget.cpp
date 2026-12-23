#include "centralwidget.h"
#include "publiccache.h"
#include "pluginmanager.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QJsonObject>
#include <QJsonArray>

CentralWidget::CentralWidget(QWidget *parent)
    : QWidget(parent)
{
    // 插件
    PluginManager* plugins = PluginManager::instance();

    // 缓存
    PublicCache *cache = PublicCache::instance();
    cache->set("list", QJsonArray::fromStringList(plugins->names()));
    QJsonArray listArray = cache->get("list").toArray();

    // 创建主布局
    QHBoxLayout *mainLayout = new QHBoxLayout(this);

    // 左侧列表
    QListWidget *listWidget = new QListWidget;
    listWidget->setFixedWidth(150); // 设置列表宽度
    for (const QString &value : plugins->names())
    {
        listWidget->addItem(value);
    }
    listWidget->setCurrentRow(0); // 设置默认选中第一项
    mainLayout->addWidget(listWidget);

    // 右侧堆叠窗口
    QStackedWidget *stackedWidget = new QStackedWidget;
    for (QWidget * w : plugins->widgets())
    {
        stackedWidget->addWidget(w);
    }
    mainLayout->addWidget(stackedWidget);
    connect(listWidget, &QListWidget::currentRowChanged, stackedWidget, &QStackedWidget::setCurrentIndex);
}

CentralWidget::~CentralWidget()
{
}
