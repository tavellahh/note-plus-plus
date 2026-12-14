// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "FindReplaceDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTabBar>
#include <QVBoxLayout>

#include "Editor.h"

namespace
{

void addToHistory(QComboBox *box)
{
    const QString text = box->currentText();
    if (text.isEmpty()) {
        return;
    }
    const int existing = box->findText(text);
    if (existing >= 0) {
        box->removeItem(existing);
    }
    box->insertItem(0, text);
    box->setCurrentIndex(0);
    while (box->count() > 15) {
        box->removeItem(box->count() - 1);
    }
}

QComboBox *historyBox(QWidget *parent)
{
    auto *box = new QComboBox(parent);
    box->setEditable(true);
    box->setInsertPolicy(QComboBox::NoInsert);
    box->setMinimumWidth(320);
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return box;
}

} // namespace

FindReplaceDialog::FindReplaceDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Find"));

    modeTabs = new QTabBar(this);
    modeTabs->addTab(tr("Find"));
    modeTabs->addTab(tr("Replace"));
    modeTabs->setDrawBase(false);

    findBox = historyBox(this);
    replaceBox = historyBox(this);
    replaceLabel = new QLabel(tr("Replace with:"), this);

    matchCase = new QCheckBox(tr("Match case"), this);
    wholeWord = new QCheckBox(tr("Match whole word only"), this);
    regex = new QCheckBox(tr("Regular expression"), this);
    wrap = new QCheckBox(tr("Wrap around"), this);
    wrap->setChecked(true);
    selectionOnly = new QCheckBox(tr("In selection"), this);
    bookmarkLines = new QCheckBox(tr("Bookmark lines"), this);

    auto *fields = new QGridLayout;
    fields->addWidget(new QLabel(tr("Find what:"), this), 0, 0);
    fields->addWidget(findBox, 0, 1);
    fields->addWidget(replaceLabel, 1, 0);
    fields->addWidget(replaceBox, 1, 1);

    auto *options = new QVBoxLayout;
    for (QCheckBox *box : {matchCase, wholeWord, regex, wrap, selectionOnly, bookmarkLines}) {
        options->addWidget(box);
    }
    options->addStretch();

    auto *nextButton = new QPushButton(tr("Find Next"), this);
    nextButton->setDefault(true);
    auto *previousButton = new QPushButton(tr("Find Previous"), this);
    auto *countButton = new QPushButton(tr("Count"), this);
    markButton = new QPushButton(tr("Mark All"), this);
    replaceButton = new QPushButton(tr("Replace"), this);
    replaceAllButton = new QPushButton(tr("Replace All"), this);
    auto *closeButton = new QPushButton(tr("Close"), this);

    auto *buttons = new QVBoxLayout;
    for (QPushButton *button : {nextButton, previousButton, countButton, markButton, replaceButton, replaceAllButton}) {
        buttons->addWidget(button);
    }
    buttons->addStretch();
    buttons->addWidget(closeButton);

    message = new QLabel(this);
    message->setMinimumHeight(20);

    auto *left = new QVBoxLayout;
    left->addLayout(fields);
    left->addLayout(options);

    auto *body = new QHBoxLayout;
    body->addLayout(left, 1);
    body->addLayout(buttons);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(modeTabs);
    layout->addLayout(body);
    layout->addWidget(message);

    connect(modeTabs, &QTabBar::currentChanged, this, [this](int index) {
        setMode(index == 0 ? Mode::Find : Mode::Replace);
    });
    connect(nextButton, &QPushButton::clicked, this, [this]() { remember(); emit findNext(true); });
    connect(previousButton, &QPushButton::clicked, this, [this]() { remember(); emit findNext(false); });
    connect(countButton, &QPushButton::clicked, this, [this]() { remember(); emit count(); });
    connect(markButton, &QPushButton::clicked, this, [this]() { remember(); emit markAll(); });
    connect(replaceButton, &QPushButton::clicked, this, [this]() { remember(); emit replace(); });
    connect(replaceAllButton, &QPushButton::clicked, this, [this]() { remember(); emit replaceAll(); });
    connect(closeButton, &QPushButton::clicked, this, &QDialog::hide);
    connect(findBox, &QComboBox::editTextChanged, this, [this]() { message->clear(); });

    // Remember the options between runs.
    QSettings settings;
    matchCase->setChecked(settings.value(QStringLiteral("find/matchCase"), false).toBool());
    wholeWord->setChecked(settings.value(QStringLiteral("find/wholeWord"), false).toBool());
    regex->setChecked(settings.value(QStringLiteral("find/regex"), false).toBool());
    wrap->setChecked(settings.value(QStringLiteral("find/wrap"), true).toBool());
    findBox->addItems(settings.value(QStringLiteral("find/history")).toStringList());
    replaceBox->addItems(settings.value(QStringLiteral("find/replaceHistory")).toStringList());
    findBox->setCurrentText(QString());
    replaceBox->setCurrentText(QString());

    setMode(Mode::Find);
}

void FindReplaceDialog::setMode(Mode mode)
{
    const bool replacing = mode == Mode::Replace;
    modeTabs->setCurrentIndex(replacing ? 1 : 0);
    setWindowTitle(replacing ? tr("Replace") : tr("Find"));
    replaceLabel->setVisible(replacing);
    replaceBox->setVisible(replacing);
    replaceButton->setVisible(replacing);
    replaceAllButton->setVisible(replacing);
    selectionOnly->setVisible(replacing);
    markButton->setVisible(!replacing);
    bookmarkLines->setVisible(!replacing);
    adjustSize();
}

void FindReplaceDialog::open(Mode mode, const QString &seed)
{
    setMode(mode);
    if (!seed.isEmpty() && !seed.contains(QLatin1Char('\n'))) {
        findBox->setCurrentText(seed);
    }
    message->clear();
    show();
    raise();
    activateWindow();
    findBox->setFocus();
    findBox->lineEdit()->selectAll();
}

QString FindReplaceDialog::findText() const
{
    return findBox->currentText();
}

QString FindReplaceDialog::replaceText() const
{
    return replaceBox->currentText();
}

int FindReplaceDialog::flags() const
{
    return Editor::searchFlags(matchCase->isChecked(), wholeWord->isChecked(), regex->isChecked());
}

bool FindReplaceDialog::wrapAround() const
{
    return wrap->isChecked();
}

bool FindReplaceDialog::inSelection() const
{
    return selectionOnly->isVisible() && selectionOnly->isChecked();
}

void FindReplaceDialog::showMessage(const QString &text, bool problem)
{
    message->setStyleSheet(problem ? QStringLiteral("color:#c00000;") : QStringLiteral("color:#006000;"));
    message->setText(text);
}

void FindReplaceDialog::remember()
{
    addToHistory(findBox);
    if (replaceBox->isVisible()) {
        addToHistory(replaceBox);
    }

    auto items = [](QComboBox *box) {
        QStringList list;
        for (int i = 0; i < box->count(); ++i) {
            list << box->itemText(i);
        }
        return list;
    };

    QSettings settings;
    settings.setValue(QStringLiteral("find/matchCase"), matchCase->isChecked());
    settings.setValue(QStringLiteral("find/wholeWord"), wholeWord->isChecked());
    settings.setValue(QStringLiteral("find/regex"), regex->isChecked());
    settings.setValue(QStringLiteral("find/wrap"), wrap->isChecked());
    settings.setValue(QStringLiteral("find/history"), items(findBox));
    settings.setValue(QStringLiteral("find/replaceHistory"), items(replaceBox));
}
