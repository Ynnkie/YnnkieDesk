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
    struct ProgramEntry
    {
        QString name;
        QString path;
        bool isShortcut;
        QString abbreviation;
    };

    static QChar pinyinInitial(QChar character);
    QString initialsFor(const QString &text) const;
    void loadPrograms();
    void updateResults(const QString &query);
    void launchProgram(QListWidgetItem *item);

    QLineEdit *searchInput = nullptr;
    QListWidget *resultsList = nullptr;
    QVector<ProgramEntry> programs;
};
