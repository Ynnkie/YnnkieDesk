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
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

private:
    static constexpr int SearchBarHotKeyId = 0x5944;
    static bool toWindowsHotKey(const QKeySequence &sequence, unsigned int &modifiers, unsigned int &virtualKey);

    void showSearchBar();
    void applyHotKey();

    SearchBar *searchBar = nullptr;
    QKeySequenceEdit *hotKeyEdit = nullptr;
    QLabel *hotKeyStatus = nullptr;
    QKeySequence registeredHotKey;
    bool hotKeyRegistered = false;
};
