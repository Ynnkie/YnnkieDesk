#include "searchbar.h"

#include <algorithm>

#include <QDir>
#include <QDirIterator>
#include <QDesktopServices>
#include <QEvent>
#include <QFileInfo>
#include <QAbstractItemView>
#include <QDebug>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QProcess>
#include <QSet>
#include <QSizePolicy>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

SearchBar::SearchBar(QWidget *parent)
    // 使用顶层窗口标志，使搜索栏独立显示，同时由主窗口管理其生命周期
    : QWidget(parent, Qt::Window | Qt::FramelessWindowHint)
{
    setWindowTitle("搜索栏");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    searchInput = new QLineEdit(this);
    searchInput->setPlaceholderText("请输入搜索内容");
    searchInput->setMinimumSize(520, 48);
    searchInput->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    layout->addWidget(searchInput);

    resultsList = new QListWidget(this);
    resultsList->setSelectionMode(QAbstractItemView::SingleSelection);
    resultsList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    resultsList->hide();
    layout->addWidget(resultsList);

    setMinimumSize(520, 48);
    resize(520, 48);
    setFocusProxy(searchInput);

    connect(searchInput, &QLineEdit::textChanged, this, &SearchBar::updateResults);
    connect(searchInput, &QLineEdit::returnPressed, this, [this] {
        if (resultsList->count() > 0)
            launchProgram(resultsList->item(0));
    });
    connect(resultsList, &QListWidget::itemClicked, this, &SearchBar::launchProgram);

    loadPrograms();
}

bool SearchBar::event(QEvent *event)
{
    const bool result = QWidget::event(event);
    // 失去激活状态后隐藏，避免无边框窗口最小化后残留在屏幕角落
    if (event->type() == QEvent::WindowDeactivate)
        hide();
    return result;
}

QChar SearchBar::pinyinInitial(QChar character)
{
    const wchar_t wideCharacter = static_cast<wchar_t>(character.unicode());
    char encodedCharacter[2] = {};
    if (WideCharToMultiByte(936, 0, &wideCharacter, 1, encodedCharacter,
                            sizeof(encodedCharacter), nullptr, nullptr) != 2)
        return {};

    const ushort code = (static_cast<uchar>(encodedCharacter[0]) << 8) |
                        static_cast<uchar>(encodedCharacter[1]);
    // GB2312 的一级汉字按拼音首字母排列。
    if (code >= 0xB0A1 && code <= 0xB0C4) return QChar(u'A');
    if (code >= 0xB0C5 && code <= 0xB2C0) return QChar(u'B');
    if (code >= 0xB2C1 && code <= 0xB4ED) return QChar(u'C');
    if (code >= 0xB4EE && code <= 0xB6E9) return QChar(u'D');
    if (code >= 0xB6EA && code <= 0xB7A1) return QChar(u'E');
    if (code >= 0xB7A2 && code <= 0xB8C0) return QChar(u'F');
    if (code >= 0xB8C1 && code <= 0xB9FD) return QChar(u'G');
    if (code >= 0xB9FE && code <= 0xBBF6) return QChar(u'H');
    if (code >= 0xBBF7 && code <= 0xBFA5) return QChar(u'J');
    if (code >= 0xBFA6 && code <= 0xC0AB) return QChar(u'K');
    if (code >= 0xC0AC && code <= 0xC2E7) return QChar(u'L');
    if (code >= 0xC2E8 && code <= 0xC4C2) return QChar(u'M');
    if (code >= 0xC4C3 && code <= 0xC5B5) return QChar(u'N');
    if (code >= 0xC5B6 && code <= 0xC5BD) return QChar(u'O');
    if (code >= 0xC5BE && code <= 0xC6D9) return QChar(u'P');
    if (code >= 0xC6DA && code <= 0xC8BA) return QChar(u'Q');
    if (code >= 0xC8BB && code <= 0xC8F5) return QChar(u'R');
    if (code >= 0xC8F6 && code <= 0xCBF9) return QChar(u'S');
    if (code >= 0xCBFA && code <= 0xCDD9) return QChar(u'T');
    if (code >= 0xCDDA && code <= 0xCEF3) return QChar(u'W');
    if (code >= 0xCEF4 && code <= 0xD1B8) return QChar(u'X');
    if (code >= 0xD1B9 && code <= 0xD4D0) return QChar(u'Y');
    if (code >= 0xD4D1 && code <= 0xD7F9) return QChar(u'Z');
    return {};
}

QString SearchBar::initialsFor(const QString &text) const
{
    QString initials;
    bool insideAsciiWord = false;
    for (qsizetype index = 0; index < text.size(); ++index)
    {
        const QChar character = text.at(index);
        const QChar initial = pinyinInitial(character);
        if (!initial.isNull())
        {
            initials.append(initial);
            insideAsciiWord = false;
            continue;
        }

        if (character.unicode() < 128 && character.isLetterOrNumber())
        {
            const bool camelCaseBoundary =
                index > 0 && text.at(index - 1).isLower() && character.isUpper();
            if (!insideAsciiWord || camelCaseBoundary)
                initials.append(character.toUpper());
            insideAsciiWord = true;
        }
        else
        {
            insideAsciiWord = false;
        }
    }
    return initials;
}

void SearchBar::loadPrograms()
{
    QSet<QString> seenPaths;
    auto addProgram = [this, &seenPaths](const QFileInfo &fileInfo, bool isShortcut) {
        if (!fileInfo.isFile())
            return;

        const QString name = fileInfo.completeBaseName().trimmed();
        const QString path = QDir::cleanPath(fileInfo.absoluteFilePath());
        const QString normalizedPath = path.toCaseFolded();
        if (name.isEmpty() || seenPaths.contains(normalizedPath))
            return;

        seenPaths.insert(normalizedPath);
        programs.append({name, path, isShortcut, initialsFor(name)});
    };

    QStringList applicationDirectories =
        QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    const QString appData = qEnvironmentVariable("APPDATA");
    if (!appData.isEmpty())
        applicationDirectories.append(QDir(appData).filePath("Microsoft/Windows/Start Menu"));
    const QString programData = qEnvironmentVariable("ProgramData");
    if (!programData.isEmpty())
        applicationDirectories.append(QDir(programData).filePath("Microsoft/Windows/Start Menu"));

    QSet<QString> scannedDirectories;
    for (const QString &directory : applicationDirectories)
    {
        const QString normalizedDirectory = QDir::cleanPath(directory).toCaseFolded();
        if (scannedDirectories.contains(normalizedDirectory))
            continue;
        scannedDirectories.insert(normalizedDirectory);

        QDirIterator iterator(directory, {"*.lnk", "*.exe"},
                              QDir::Files | QDir::Hidden | QDir::System,
                              QDirIterator::Subdirectories);
        while (iterator.hasNext())
        {
            iterator.next();
            const QFileInfo fileInfo = iterator.fileInfo();
            addProgram(fileInfo, fileInfo.suffix().compare("lnk", Qt::CaseInsensitive) == 0);
        }
    }

    QStringList pathDirectories = qEnvironmentVariable("PATH").split(QDir::listSeparator(), Qt::SkipEmptyParts);
    const QString localAppData = qEnvironmentVariable("LOCALAPPDATA");
    if (!localAppData.isEmpty())
        pathDirectories.append(QDir(localAppData).filePath("Microsoft/WindowsApps"));
    for (const QString &directory : pathDirectories)
    {
        const QString normalizedDirectory = QDir::cleanPath(directory).toCaseFolded();
        if (scannedDirectories.contains(normalizedDirectory))
            continue;
        scannedDirectories.insert(normalizedDirectory);

        QDirIterator iterator(directory, {"*.exe"}, QDir::Files);
        while (iterator.hasNext())
        {
            iterator.next();
            addProgram(iterator.fileInfo(), false);
        }
    }

    std::sort(programs.begin(), programs.end(), [](const ProgramEntry &left, const ProgramEntry &right) {
        return QString::localeAwareCompare(left.name, right.name) < 0;
    });
}

void SearchBar::updateResults(const QString &query)
{
    resultsList->clear();
    const QString searchText = query.trimmed();
    if (searchText.isEmpty())
    {
        resultsList->hide();
        resize(width(), 48);
        return;
    }

    constexpr int resultLimit = 8;
    constexpr int resultHeight = 36;
    int matchedCount = 0;
    for (const ProgramEntry &program : programs)
    {
        if (!program.name.contains(searchText, Qt::CaseInsensitive) &&
            !program.abbreviation.contains(searchText, Qt::CaseInsensitive))
            continue;

        auto *item = new QListWidgetItem(program.name, resultsList);
        item->setData(Qt::UserRole, program.path);
        item->setData(Qt::UserRole + 1, program.isShortcut);
        item->setSizeHint(QSize(520, resultHeight));
        ++matchedCount;
    }

    if (matchedCount == 0)
    {
        auto *item = new QListWidgetItem("未找到匹配的程序", resultsList);
        item->setFlags(item->flags() & ~(Qt::ItemIsEnabled | Qt::ItemIsSelectable));
        item->setSizeHint(QSize(520, resultHeight));
    }

    resultsList->setFixedHeight(qMin(resultsList->count(), resultLimit) * resultHeight);
    resultsList->show();
    resize(qMax(width(), 520), 48 + resultsList->height());
}

void SearchBar::launchProgram(QListWidgetItem *item)
{
    if (!item || !item->data(Qt::UserRole).isValid())
        return;

    const QString path = item->data(Qt::UserRole).toString();
    const bool isShortcut = item->data(Qt::UserRole + 1).toBool();
    const bool started = isShortcut
        ? QDesktopServices::openUrl(QUrl::fromLocalFile(path))
        : QProcess::startDetached(path);
    if (!started)
    {
        qWarning() << "无法启动程序：" << path;
        return;
    }

    hide();
}
