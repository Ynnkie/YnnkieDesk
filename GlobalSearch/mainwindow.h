#pragma once

#include <QAbstractNativeEventFilter>
#include <QKeySequence>
#include <QWidget>

class QLabel;
class QKeySequenceEdit;
class SearchBar;

class MainWindow : public QWidget, public QAbstractNativeEventFilter
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;   // 快捷键唤醒搜索框

private:
    static constexpr int SearchBarHotKeyId = 0x5944;    // 热键ID
    static bool toWindowsHotKey(const QKeySequence &sequence, unsigned int &modifiers, unsigned int &virtualKey);   // 将QKeySequence转换为Windows热键

    void showSearchBar();   // 显示搜索栏
    void applyHotKey(); // 应用热键

    SearchBar *searchBar = nullptr; // 搜索栏
    QKeySequenceEdit *hotKeyEdit = nullptr; // 热键编辑框
    QLabel *hotKeyStatus = nullptr; // 热键状态标签
    QKeySequence registeredHotKey;  // 注册的热键
    bool hotKeyRegistered = false;  // 热键是否已注册
};
