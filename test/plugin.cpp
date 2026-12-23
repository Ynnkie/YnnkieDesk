#include "plugin.h"
#include "publiccache.h"

#include <QDebug>
#include <QWidget>
#include <QPushButton>
#include <QMessageBox>

Plugin::Plugin()
{
    qDebug() << "Plugin::Plugin()";
}

QString Plugin::name()
{
    return "测试插件";
}

QWidget *Plugin::getWidget()
{
    QWidget *widget = new QWidget();
    widget->setWindowTitle("动态库窗口");
    widget->resize(400, 300);

    button = new QPushButton("点击我", widget);
    button->setGeometry(150, 130, 100, 40);

    connect(button, &QPushButton::clicked, this, &Plugin::pushButtonClicked);

    return widget;
}

void Plugin::pushButtonClicked()
{
    qDebug() << "Plugin::pushButtonClicked()";
    QMessageBox::information(nullptr, "提示", "按钮被点击了！");
}

PluginInterface *getDllObject()
{
    return (PluginInterface *)new Plugin();
}

void releseDllObject(PluginInterface *pdll)
{
    if (pdll)
    {
        delete pdll;
        pdll = nullptr;
    }
}
