#include "plugin.h"
#include "publiccache.h"
#include "stddefine.h"
#include "mainwindow.h"

#include <QDebug>
#include <QWidget>
#include <QPushButton>
#include <QMessageBox>

Plugin::Plugin()
{
    STD_DEBUG(GlobalSearch/plugin.cpp) << "加载全局搜索插件";
}

QString Plugin::name()
{
    return "全局搜索";
}

QWidget *Plugin::getWidget()
{
    return new MainWindow();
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
