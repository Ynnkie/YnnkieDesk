#pragma once

#include <QString>
#include <QVector>
#include <QWidget>

class QEvent;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

class SearchBar : public QWidget
{
public:
    explicit SearchBar(QWidget *parent = nullptr);

protected:
    bool event(QEvent *event) override;

private:
    struct ProgramEntry // 程序条目
    {
        QString name;   // 程序名称
        QString path;   // 程序路径
        bool isShortcut;    // 是否为快捷方式
        QString abbreviation;   // 拼音首字母
    };

    static QChar pinyinInitial(QChar character);    // 获取拼音首字母
    QString initialsFor(const QString &text) const; // 获取字符串的拼音首字母
    void loadPrograms();    // 搜索程序
    void updateResults(const QString &query);   // 更新搜索结果
    void launchProgram(QListWidgetItem *item);  // 启动程序

    QLineEdit *searchInput = nullptr;   // 搜索框
    QListWidget *resultsList = nullptr; // 结果列表
    QVector<ProgramEntry> programs; // 程序列表
};
