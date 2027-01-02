#pragma once

#include <QString>
#include <QVariantAnimation>
#include <QWidget>

class StartupSplash final : public QWidget
{
    Q_OBJECT

public:
    explicit StartupSplash(QWidget *parent = nullptr);
    ~StartupSplash() override;

    void showAnimation(); // 显示启动界面；加载时序由 main() 协调
    void setProgress(int progress); // 平滑过渡到实际加载进度，数值限制在 0 到 100
    void setStatusText(const QString &text); // 更新启动页的当前任务提示
    void finishAnimation(); // 显示完成状态并延迟通知启动流程结束

signals:
    // 通知 main() 退出等待加载的启动事件循环。
    void animationFinished();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void scheduleCompletion();

    QVariantAnimation m_progressAnimation;
    qreal m_progress = 0.0; // 保留小数用于进度弧，百分比文字再取整显示
    bool m_finishing = false;
    bool m_completionHoldStarted = false;
    QString m_statusText = QStringLiteral("正在启动...");
};
