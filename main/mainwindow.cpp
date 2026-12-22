#include "mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    resize(800, 600);   // 设置窗口大小
    setWindowTitle("云可"); // 设置窗口标题

    centralWidget = new CentralWidget(this);
    setCentralWidget(centralWidget);
}

MainWindow::~MainWindow()
{
    if (centralWidget) delete centralWidget;
}
