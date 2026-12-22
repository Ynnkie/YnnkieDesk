#include "centralwidget.h"
#include "publiccache.h"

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
    // 缓存
    PublicCache *cache = PublicCache::instance();
    cache->set("list", QJsonArray({"1", "2", "3", "4"}));
    QJsonArray listArray = cache->get("list").toArray();

    // 创建主布局
    QHBoxLayout *mainLayout = new QHBoxLayout(this);

    // 左侧列表
    QListWidget *listWidget = new QListWidget;
    listWidget->setFixedWidth(150); // 设置列表宽度
    for (const QJsonValue &value : listArray)
    {
        listWidget->addItem("选项" + value.toString());
    }
    listWidget->setCurrentRow(0); // 设置默认选中第一项
    mainLayout->addWidget(listWidget);

    // 右侧堆叠窗口
    QStackedWidget *stackedWidget = new QStackedWidget;
    for (const QJsonValue &value : listArray)
    {
        QLabel *label = new QLabel("内容" + value.toString());
        label->setAlignment(Qt::AlignCenter);
        stackedWidget->addWidget(label);
    }
    mainLayout->addWidget(stackedWidget);
    connect(listWidget, &QListWidget::currentRowChanged, stackedWidget, &QStackedWidget::setCurrentIndex);
}

CentralWidget::~CentralWidget()
{
}
