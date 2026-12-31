#include "startupsplash.h"

#include <QElapsedTimer>
#include <QEventLoop>
#include <QGuiApplication>
#include <QPainter>
#include <QScreen>
#include <QTimer>

StartupSplash::StartupSplash(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(360, 280);
    setWindowFlags(Qt::SplashScreen | Qt::WindowStaysOnTopHint);    // 启动窗口 | 窗口置顶
}

StartupSplash::~StartupSplash()
{
}

void StartupSplash::showAnimation()
{
    // 居中
    if (QScreen *screen = QGuiApplication::primaryScreen())
        move(screen->geometry().center() - rect().center());
    show();

    constexpr qint64 animationDurationMs = 1500;    // 动画时长
    QElapsedTimer elapsed;  // 计时器
    elapsed.start();    // 开始计时

    // 动画
    QEventLoop animationLoop;   // 动画事件循环
    QTimer animationTimer;  // 动画定时器
    QObject::connect(&animationTimer, &QTimer::timeout, this, [&]() {
        m_progress = qMin(100, static_cast<int>(elapsed.elapsed() * 100 / animationDurationMs));
        update();
        if (m_progress == 100)
            animationLoop.quit();
    });
    animationTimer.start(16);   // 16ms刷新一次
    animationLoop.exec();   // 进入动画事件循环
}

void StartupSplash::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);  // 抗锯齿

    // 背景矩形
    const QRectF background = rect().adjusted(1, 1, -1, -1);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(29, 36, 50));
    painter.drawRoundedRect(background, 18, 18);

    // 标题
    painter.setPen(QColor(239, 243, 250));
    painter.setFont(QFont("Microsoft YaHei UI", 16, QFont::DemiBold));
    painter.drawText(QRect(0, 32, width(), 30), Qt::AlignCenter, QStringLiteral("云可"));

    // 进度环
    const QRectF ring(width() / 2.0 - 48, 84, 96, 96);
    QPen trackPen(QColor(66, 77, 96), 9);
    trackPen.setCapStyle(Qt::RoundCap);
    painter.setPen(trackPen);
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(ring);

    // 进度
    QPen progressPen(QColor(89, 167, 255), 9);
    progressPen.setCapStyle(Qt::RoundCap);
    painter.setPen(progressPen);
    painter.drawArc(ring, 90 * 16, -m_progress * 360 * 16);

    // 百分比
    painter.setPen(QColor(239, 243, 250));
    painter.setFont(QFont("Segoe UI", 18, QFont::DemiBold));
    painter.drawText(ring, Qt::AlignCenter, QStringLiteral("%1%").arg(m_progress));

    // 提示
    painter.setPen(QColor(159, 171, 191));
    painter.setFont(QFont("Microsoft YaHei UI", 9));
    painter.drawText(QRect(0, 202, width(), 24), Qt::AlignCenter, QStringLiteral("正在启动..."));
}
