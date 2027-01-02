#include <QApplication>
#include <QEventLoop>
#include <QTimer>

#include "mainwindow.h"
#include "pluginmanager.h"
#include "startupsplash.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    StartupSplash splash;
    PluginManager *pluginManager = PluginManager::instance();

    // 显示正在处理的插件名称，并更新启动页进度环。
    QObject::connect(pluginManager, &PluginManager::loadProgress, &splash,
                     [&splash](int current, int total, const QString &pluginName) {
        if (!pluginName.isEmpty())
        {
            splash.setStatusText(QStringLiteral("正在加载插件：%1").arg(pluginName));
        }
        splash.setProgress(total > 0 ? current * 100 / total : 0);
    });
    // 无论是否成功加载插件，都结束启动页等待流程。
    QObject::connect(pluginManager, &PluginManager::loadFinished, &splash, [&splash](bool success) {
        if (!success)
        {
            qWarning() << "No plugins were loaded.";
        }
        splash.finishAnimation();
    });
    QEventLoop startupLoop;
    QObject::connect(&splash, &StartupSplash::animationFinished, &startupLoop, &QEventLoop::quit);

    splash.showAnimation();
    // 在启动事件循环开始后加载，保证异步插件任务可以逐个执行。
    QTimer::singleShot(0, &startupLoop, [pluginManager]() {
        pluginManager->loadAsync();
    });
    startupLoop.exec();

    // 插件加载完成后再创建主窗口，确保插件列表已就绪。
    splash.close();
    MainWindow mainWindow;
    mainWindow.show();

    return a.exec();
}
