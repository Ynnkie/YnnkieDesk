#pragma once

#include <QWidget>

class StartupSplash final : public QWidget
{
public:
    explicit StartupSplash(QWidget *parent = nullptr);
    ~StartupSplash() override;

    void showAnimation();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_progress = 0;
};
