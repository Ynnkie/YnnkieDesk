#include <QApplication>

#include "mainwindow.h"
#include "startupsplash.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 启动动画
    StartupSplash splash;
    splash.showAnimation();

    // 主窗口
    MainWindow w;
    splash.close();
    w.show();

    return a.exec();
}
