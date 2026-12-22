#include "centralwidget.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>

CentralWidget::CentralWidget(QWidget *parent)
    : QWidget(parent)
{
    // 创建主布局
    QHBoxLayout *mainLayout = new QHBoxLayout(this);

    // 左侧列表
    QListWidget *listWidget = new QListWidget;
    listWidget->setFixedWidth(150); // 设置列表宽度
    listWidget->addItem("选项1");
    listWidget->addItem("选项2");
    listWidget->addItem("选项3");
    listWidget->addItem("选项4");
    listWidget->setCurrentRow(0); // 设置默认选中第一项
    mainLayout->addWidget(listWidget);

    // 右侧堆叠窗口
    QStackedWidget *stackedWidget = new QStackedWidget;
    stackedWidget->addWidget(new QLabel("页面1"));
    stackedWidget->addWidget(new QLabel("页面2"));
    stackedWidget->addWidget(new QLabel("页面3"));
    stackedWidget->addWidget(new QLabel("页面4"));
    mainLayout->addWidget(stackedWidget);
    connect(listWidget, &QListWidget::currentRowChanged, stackedWidget, &QStackedWidget::setCurrentIndex);
}

CentralWidget::~CentralWidget()
{
}
