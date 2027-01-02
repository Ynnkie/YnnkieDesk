#include "startupsplash.h"

#include <QGuiApplication>
#include <QPainter>
#include <QScreen>
#include <QTimer>

StartupSplash::StartupSplash(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(360, 280);
    setWindowFlags(Qt::SplashScreen | Qt::WindowStaysOnTopHint);    // 启动窗口 | 窗口置顶

    m_progressAnimation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_progressAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_progress = value.toReal();
        update();
    });
    connect(&m_progressAnimation, &QVariantAnimation::finished, this, [this]() {
        if (m_finishing && qFuzzyCompare(m_progress, qreal(100.0)))
        {
            scheduleCompletion();
        }
    });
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
}

void StartupSplash::setProgress(int progress)
{
    const int targetProgress = qBound(0, progress, 100);
    if (m_progressAnimation.state() == QAbstractAnimation::Running
        && m_progressAnimation.endValue().toReal() == targetProgress)
    {
        return;
    }

    m_progressAnimation.stop();
    if (qFuzzyCompare(m_progress, qreal(targetProgress)))
    {
        if (m_finishing && qFuzzyCompare(m_progress, qreal(100.0)))
        {
            scheduleCompletion();
        }
        return;
    }

    m_progressAnimation.setStartValue(m_progress);
    m_progressAnimation.setEndValue(qreal(targetProgress));
    m_progressAnimation.setDuration(qMax(250, qRound(qAbs(targetProgress - m_progress) * 12.0)));
    m_progressAnimation.start();
}

void StartupSplash::setStatusText(const QString &text)
{
    m_statusText = text;
    update();
}

void StartupSplash::finishAnimation()
{
    if (m_finishing)
    {
        return;
    }

    m_finishing = true;
    setStatusText(QStringLiteral("加载完成"));
    setProgress(100);
}

void StartupSplash::scheduleCompletion()
{
    if (m_completionHoldStarted)
    {
        return;
    }

    m_completionHoldStarted = true;
    QTimer::singleShot(1200, this, [this]() {
        emit animationFinished();
    });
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
    painter.drawArc(ring, 90 * 16, qRound(-m_progress * 360.0 * 16 / 100.0));

    // 百分比
    painter.setPen(QColor(239, 243, 250));
    painter.setFont(QFont("Segoe UI", 18, QFont::DemiBold));
    painter.drawText(ring, Qt::AlignCenter, QStringLiteral("%1%").arg(qRound(m_progress)));

    // 提示
    painter.setPen(QColor(159, 171, 191));
    painter.setFont(QFont("Microsoft YaHei UI", 9));
    painter.drawText(QRect(0, 202, width(), 24), Qt::AlignCenter, m_statusText);
}
