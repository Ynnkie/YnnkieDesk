#pragma once

#include <QString>
#include <QVector>
#include <QWidget>

class QEvent;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QNetworkAccessManager;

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
    void loadPrograms();    // 加载本地程序信息
    void updateResults(const QString &query);   // 更新搜索结果
    void handleReturnPressed(); // 处理回车键按下事件
    void requestSuggestions(const QString &query); // 获取联网搜索建议
    void showStatus(const QString &message); // 显示建议请求状态
    void launchProgram(QListWidgetItem *item);  // 启动程序

    QLineEdit *searchInput = nullptr;   // 搜索框
    QListWidget *resultsList = nullptr; // 结果列表
    QNetworkAccessManager *networkAccessManager = nullptr;  // 网络访问管理器
    QVector<ProgramEntry> programs; // 程序列表
    quint64 suggestionRequestId = 0;    // 建议请求ID
    bool suggestionsLoading = false;    // 建议是否正在加载
    int resultLimit = 8;    // 限制显示结果的数量
    int resultHeight = 72;  // 每个结果项的高度
};
