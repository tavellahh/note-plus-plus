// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "FindInFiles.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QTreeWidget>
#include <QVBoxLayout>

FindInFilesDialog::FindInFilesDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Find in Files"));

    textBox = new QComboBox(this);
    textBox->setEditable(true);
    textBox->setInsertPolicy(QComboBox::NoInsert);
    textBox->setMinimumWidth(380);

    patternEdit = new QLineEdit(this);
    patternEdit->setPlaceholderText(QStringLiteral("*.txt *.cpp *.h"));

    folderEdit = new QLineEdit(this);
    auto *browse = new QPushButton(tr("Choose..."), this);
    auto *folderRow = new QHBoxLayout;
    folderRow->addWidget(folderEdit, 1);
    folderRow->addWidget(browse);

    matchCase = new QCheckBox(tr("Match case"), this);
    wholeWord = new QCheckBox(tr("Match whole word only"), this);
    regex = new QCheckBox(tr("Regular expression"), this);
    subfolders = new QCheckBox(tr("In all subfolders"), this);
    subfolders->setChecked(true);
    hiddenFiles = new QCheckBox(tr("In hidden folders"), this);

    auto *form = new QFormLayout;
    form->addRow(tr("Find what:"), textBox);
    form->addRow(tr("Filters:"), patternEdit);
    form->addRow(tr("Directory:"), folderRow);

    auto *options = new QVBoxLayout;
    for (QCheckBox *box : {matchCase, wholeWord, regex, subfolders, hiddenFiles}) {
        options->addWidget(box);
    }

    auto *buttons = new QDialogButtonBox(this);
    buttons->addButton(tr("Find All"), QDialogButtonBox::AcceptRole)->setDefault(true);
    buttons->addButton(QDialogButtonBox::Close);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addLayout(options);
    layout->addWidget(buttons);

    connect(browse, &QPushButton::clicked, this, [this]() {
        const QString folder = QFileDialog::getExistingDirectory(this, tr("Directory"), folderEdit->text());
        if (!folder.isEmpty()) {
            folderEdit->setText(folder);
        }
    });
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        if (textBox->currentText().isEmpty() || folderEdit->text().isEmpty()) {
            return;
        }
        QSettings settings;
        settings.setValue(QStringLiteral("findInFiles/patterns"), patternEdit->text());
        settings.setValue(QStringLiteral("findInFiles/folder"), folderEdit->text());
        hide();
        emit searchRequested();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::hide);

    QSettings settings;
    patternEdit->setText(settings.value(QStringLiteral("findInFiles/patterns")).toString());
    folderEdit->setText(settings.value(QStringLiteral("findInFiles/folder")).toString());
}

void FindInFilesDialog::open(const QString &seed, const QString &folder)
{
    if (!seed.isEmpty() && !seed.contains(QLatin1Char('\n'))) {
        textBox->setCurrentText(seed);
    }
    if (!folder.isEmpty()) {
        folderEdit->setText(folder);
    }
    show();
    raise();
    activateWindow();
    textBox->setFocus();
}

FileSearch FindInFilesDialog::search() const
{
    FileSearch search;
    search.text = textBox->currentText();
    search.folder = folderEdit->text();
    search.patterns = patternEdit->text().split(QRegularExpression(QStringLiteral("[\\s;,]+")), Qt::SkipEmptyParts);
    search.matchCase = matchCase->isChecked();
    search.wholeWord = wholeWord->isChecked();
    search.regex = regex->isChecked();
    search.subfolders = subfolders->isChecked();
    search.hiddenFiles = hiddenFiles->isChecked();
    return search;
}

// ---------------------------------------------------------------- results

namespace
{

const int RolePath = Qt::UserRole;
const int RoleLine = Qt::UserRole + 1;
const int RoleColumn = Qt::UserRole + 2;
const int RoleLength = Qt::UserRole + 3;

const qint64 MaxFileSize = 20 * 1024 * 1024;

bool looksBinary(const QByteArray &bytes)
{
    return bytes.left(8000).contains('\0');
}

} // namespace

SearchResultsDock::SearchResultsDock(QWidget *parent)
    : QDockWidget(tr("Search Results"), parent)
{
    setObjectName(QStringLiteral("SearchResults"));

    auto *content = new QWidget(this);
    tree = new QTreeWidget(content);
    tree->setHeaderHidden(true);
    tree->setUniformRowHeights(true);
    tree->setFont(QFont(QStringLiteral("Menlo"), 12));
    summary = new QLabel(content);
    summary->setContentsMargins(4, 2, 4, 2);

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(summary);
    layout->addWidget(tree);
    setWidget(content);

    connect(tree, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem *item) {
        const QString path = item->data(0, RolePath).toString();
        if (!path.isEmpty()) {
            emit openRequested(path, item->data(0, RoleLine).toInt(),
                               item->data(0, RoleColumn).toInt(), item->data(0, RoleLength).toInt());
        }
    });
}

void SearchResultsDock::run(const FileSearch &search)
{
    tree->clear();
    show();
    raise();

    QRegularExpression pattern;
    if (search.regex) {
        pattern.setPattern(search.text);
    }
    else {
        pattern.setPattern(QRegularExpression::escape(search.text));
    }
    if (search.wholeWord) {
        pattern.setPattern(QStringLiteral("\\b(?:%1)\\b").arg(pattern.pattern()));
    }
    if (!search.matchCase) {
        pattern.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
    }
    if (!pattern.isValid()) {
        summary->setText(tr("Invalid regular expression: %1").arg(pattern.errorString()));
        return;
    }

    QDir::Filters filters = QDir::Files | QDir::NoDotAndDotDot;
    if (search.hiddenFiles) {
        filters |= QDir::Hidden;
    }
    QDirIterator it(search.folder, search.patterns, filters,
                    search.subfolders ? QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags);

    int fileCount = 0;
    int matchCount = 0;
    int scanned = 0;

    summary->setText(tr("Searching..."));

    while (it.hasNext()) {
        const QString path = it.next();
        if (!search.hiddenFiles && path.contains(QStringLiteral("/."))) {
            continue;
        }

        if (++scanned % 50 == 0) {
            QApplication::processEvents();   // keep the window responsive
        }

        QFile file(path);
        if (file.size() > MaxFileSize || !file.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QByteArray bytes = file.readAll();
        if (looksBinary(bytes)) {
            continue;
        }

        const QStringList lines = QString::fromUtf8(bytes).split(QLatin1Char('\n'));
        QTreeWidgetItem *fileItem = nullptr;
        int inFile = 0;

        for (int i = 0; i < lines.size(); ++i) {
            QString line = lines.at(i);
            if (line.endsWith(QLatin1Char('\r'))) {
                line.chop(1);
            }
            auto match = pattern.match(line);
            if (!match.hasMatch()) {
                continue;
            }

            if (fileItem == nullptr) {
                fileItem = new QTreeWidgetItem(tree);
                fileItem->setData(0, RolePath, QString());
                ++fileCount;
            }

            auto *lineItem = new QTreeWidgetItem(fileItem);
            lineItem->setText(0, QStringLiteral("Line %1:  %2").arg(i + 1).arg(line.trimmed().left(300)));
            lineItem->setData(0, RolePath, path);
            lineItem->setData(0, RoleLine, i + 1);
            lineItem->setData(0, RoleColumn, QStringView(line).left(match.capturedStart()).toUtf8().size());
            lineItem->setData(0, RoleLength, match.captured().toUtf8().size());

            // Count every match on the line, as the total does.
            auto all = pattern.globalMatch(line);
            while (all.hasNext()) {
                all.next();
                ++inFile;
            }
        }

        if (fileItem != nullptr) {
            matchCount += inFile;
            fileItem->setText(0, QStringLiteral("%1 (%2 hits)").arg(QDir::toNativeSeparators(path)).arg(inFile));
            fileItem->setExpanded(true);
        }
    }

    summary->setText(tr("Search \"%1\" (%2 hits in %3 files of %4 searched)")
                         .arg(search.text).arg(matchCount).arg(fileCount).arg(scanned));
}
