#include "mainwindow.h"
#include "searchbar.h"
#include "stddefine.h"

#include <QCoreApplication>
#include <QCursor>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);

    // 搜索栏
    QPushButton *openButton = new QPushButton("启用搜索栏", this);
    layout->addWidget(openButton);
    searchBar = new SearchBar(this);
    connect(openButton, &QPushButton::clicked, this, &MainWindow::showSearchBar);

    // 全局快捷键
    auto *hotKeyLayout = new QHBoxLayout;
    hotKeyLayout->addWidget(new QLabel("全局快捷键：", this));
    hotKeyEdit = new QKeySequenceEdit(QKeySequence(Qt::AltModifier | Qt::Key_P), this);
    hotKeyEdit->setMaximumSequenceLength(1);
    hotKeyLayout->addWidget(hotKeyEdit);
    auto *applyButton = new QPushButton("应用", this);
    hotKeyLayout->addWidget(applyButton);
    layout->addLayout(hotKeyLayout);
    hotKeyStatus = new QLabel(this);
    layout->addWidget(hotKeyStatus);
    connect(applyButton, &QPushButton::clicked, this, &MainWindow::applyHotKey);

    // 注册快捷键
    registeredHotKey = QKeySequence(Qt::AltModifier | Qt::Key_P);
    if (auto *application = QCoreApplication::instance())
        application->installNativeEventFilter(this);
    applyHotKey();
}

MainWindow::~MainWindow()
{
    if (auto *application = QCoreApplication::instance())
        application->removeNativeEventFilter(this);
    if (hotKeyRegistered)
    {
        if (!UnregisterHotKey(nullptr, SearchBarHotKeyId))
            STD_DEBUG(GlobalSearch/mainWindow.cpp) << "无法注销系统全局快捷键"
                << registeredHotKey.toString(QKeySequence::NativeText)
                << "错误码：" << GetLastError();
    }
}

bool MainWindow::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result)
{
    Q_UNUSED(eventType);
    auto *nativeMessage = static_cast<MSG *>(message);
    if (nativeMessage->message == WM_HOTKEY &&
        nativeMessage->wParam == static_cast<WPARAM>(SearchBarHotKeyId))
    {
        if (result)
            *result = 0;
        showSearchBar();
        return true;
    }
    return false;
}

bool MainWindow::toWindowsHotKey(const QKeySequence &sequence, unsigned int &modifiers, unsigned int &virtualKey)
{
    if (sequence.count() != 1)  // 只支持单个按键组合
        return false;

    // 忽略非修饰键
    const QKeyCombination combination = sequence[0];
    const Qt::KeyboardModifiers keyModifiers = combination.keyboardModifiers();
    if (keyModifiers.testFlag(Qt::KeypadModifier) ||
        keyModifiers.testFlag(Qt::GroupSwitchModifier))
        return false;

    // 忽略重复按键
    modifiers = MOD_NOREPEAT;
    if (keyModifiers.testFlag(Qt::AltModifier))
        modifiers |= MOD_ALT;
    if (keyModifiers.testFlag(Qt::ControlModifier))
        modifiers |= MOD_CONTROL;
    if (keyModifiers.testFlag(Qt::ShiftModifier))
        modifiers |= MOD_SHIFT;
    if (keyModifiers.testFlag(Qt::MetaModifier))
        modifiers |= MOD_WIN;
    if (modifiers == MOD_NOREPEAT)
        return false;

    // 转换为虚拟键码
    const int key = combination.key();
    if (key >= Qt::Key_A && key <= Qt::Key_Z)
    {
        virtualKey = static_cast<UINT>('A' + key - Qt::Key_A);
        return true;
    }
    if (key >= Qt::Key_0 && key <= Qt::Key_9)
    {
        virtualKey = static_cast<UINT>('0' + key - Qt::Key_0);
        return true;
    }
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24)
    {
        virtualKey = static_cast<UINT>(VK_F1 + key - Qt::Key_F1);
        return true;
    }

    // 其他常用按键
    switch (key)
    {
    case Qt::Key_Space: virtualKey = VK_SPACE; break;
    case Qt::Key_Tab: virtualKey = VK_TAB; break;
    case Qt::Key_Backspace: virtualKey = VK_BACK; break;
    case Qt::Key_Return:
    case Qt::Key_Enter: virtualKey = VK_RETURN; break;
    case Qt::Key_Escape: virtualKey = VK_ESCAPE; break;
    case Qt::Key_Delete: virtualKey = VK_DELETE; break;
    case Qt::Key_Insert: virtualKey = VK_INSERT; break;
    case Qt::Key_Home: virtualKey = VK_HOME; break;
    case Qt::Key_End: virtualKey = VK_END; break;
    case Qt::Key_PageUp: virtualKey = VK_PRIOR; break;
    case Qt::Key_PageDown: virtualKey = VK_NEXT; break;
    case Qt::Key_Left: virtualKey = VK_LEFT; break;
    case Qt::Key_Up: virtualKey = VK_UP; break;
    case Qt::Key_Right: virtualKey = VK_RIGHT; break;
    case Qt::Key_Down: virtualKey = VK_DOWN; break;
    default: return false;
    }
    return true;
}

void MainWindow::showSearchBar()
{
    // 还原并激活搜索栏，确保焦点转移到搜索栏
    searchBar->showNormal();
    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    if (screen)
    {
        const QRect screenGeometry = screen->availableGeometry();
        const int x = screenGeometry.left() + qMax(0, (screenGeometry.width() - searchBar->width()) / 2);
        const int preferredY = screenGeometry.top() + screenGeometry.height() / 4;
        const int maxY = qMax(screenGeometry.top(), screenGeometry.bottom() + 1 - searchBar->height());
        searchBar->move(x, qMin(preferredY, maxY));
    }
    searchBar->raise();
    searchBar->activateWindow();
    searchBar->setFocus(Qt::OtherFocusReason);
}

void MainWindow::applyHotKey()
{
    // 获取当前快捷键
    const QKeySequence requestedHotKey = hotKeyEdit->keySequence();
    UINT modifiers = 0;
    UINT virtualKey = 0;
    if (!MainWindow::toWindowsHotKey(requestedHotKey, modifiers, virtualKey))   // 无效快捷键
    {
        hotKeyStatus->setText("快捷键需包含修饰键，并使用单个字母、数字、功能键或常用按键。");
        hotKeyEdit->setKeySequence(registeredHotKey);
        return;
    }

    if (hotKeyRegistered && requestedHotKey == registeredHotKey)
    {
        hotKeyStatus->setText("当前全局快捷键：" + registeredHotKey.toString(QKeySequence::NativeText));
        return;
    }

    const QKeySequence previousHotKey = registeredHotKey;
    const bool hadRegisteredHotKey = hotKeyRegistered;
    if (hadRegisteredHotKey)    // 注销当前快捷键
    {
        if (!UnregisterHotKey(nullptr, SearchBarHotKeyId))
        {
            hotKeyStatus->setText(QString("无法注销当前快捷键，错误码：%1").arg(GetLastError()));
            hotKeyEdit->setKeySequence(previousHotKey);
            return;
        }
        hotKeyRegistered = false;
    }

    if (!RegisterHotKey(nullptr, SearchBarHotKeyId, modifiers, virtualKey)) // 注册新快捷键失败
    {
        const DWORD registrationError = GetLastError();
        bool previousHotKeyRestored = false;
        if (hadRegisteredHotKey)    // 恢复之前的快捷键
        {
            UINT previousModifiers = 0;
            UINT previousVirtualKey = 0;
            if (toWindowsHotKey(previousHotKey, previousModifiers, previousVirtualKey) &&
                RegisterHotKey(nullptr, SearchBarHotKeyId, previousModifiers, previousVirtualKey))
            {
                hotKeyRegistered = true;
                previousHotKeyRestored = true;
            }
            else
            {
                STD_DEBUG(GlobalSearch/mainwindow.cpp) << "无法恢复之前的全局快捷键，错误码：" << GetLastError();
            }
        }
        hotKeyStatus->setText(QString("快捷键注册失败，错误码：%1%2")
                                  .arg(registrationError)
                                  .arg(hadRegisteredHotKey && !previousHotKeyRestored ? "；之前的快捷键也未能恢复" : ""));
        hotKeyEdit->setKeySequence(previousHotKey);
        return;
    }

    hotKeyRegistered = true;
    registeredHotKey = requestedHotKey;
    hotKeyStatus->setText("当前全局快捷键：" + registeredHotKey.toString(QKeySequence::NativeText));
}