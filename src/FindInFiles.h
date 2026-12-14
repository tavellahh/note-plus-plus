#pragma once

#include <QDialog>
#include <QDockWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QTreeWidget;

struct FileSearch
{
    QString text;
    QString folder;
    QStringList patterns;   // "*.cpp", "*.h"... empty means every file
    bool matchCase = false;
    bool wholeWord = false;
    bool regex = false;
    bool subfolders = true;
    bool hiddenFiles = false;
};

class FindInFilesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FindInFilesDialog(QWidget *parent = nullptr);

    void open(const QString &seed, const QString &folder);
    FileSearch search() const;

signals:
    void searchRequested();

private:
    QComboBox *textBox;
    QLineEdit *patternEdit;
    QLineEdit *folderEdit;
    QCheckBox *matchCase;
    QCheckBox *wholeWord;
    QCheckBox *regex;
    QCheckBox *subfolders;
    QCheckBox *hiddenFiles;
};

// The list of matches, grouped by file. Double clicking a line opens the file
// at that line.
class SearchResultsDock : public QDockWidget
{
    Q_OBJECT

public:
    explicit SearchResultsDock(QWidget *parent = nullptr);

    void run(const FileSearch &search);

signals:
    void openRequested(const QString &path, int line, int column, int length);

private:
    QTreeWidget *tree;
    QLabel *summary;
};
