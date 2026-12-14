// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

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
