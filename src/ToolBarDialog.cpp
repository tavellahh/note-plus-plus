// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "ToolBarDialog.h"

#include <QAction>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{

const QString Separator = QStringLiteral("|");
const int RoleId = Qt::UserRole;

QString plainText(const QAction *action)
{
    QString text = action->text();
    text.remove(QLatin1Char('&'));
    return text;
}

} // namespace

ToolBarDialog::ToolBarDialog(const QList<QAction *> &allActions, const QStringList &current,
                             const QStringList &defaultItems, QWidget *parent)
    : QDialog(parent)
    , actions(allActions)
    , defaults(defaultItems)
{
    setWindowTitle(tr("Customize Tool Bar"));
    resize(640, 480);

    auto *filter = new QLineEdit(this);
    filter->setPlaceholderText(tr("Filter commands"));
    filter->setClearButtonEnabled(true);

    available = new QListWidget(this);
    available->setSelectionMode(QAbstractItemView::ExtendedSelection);
    chosen = new QListWidget(this);
    chosen->setSelectionMode(QAbstractItemView::ExtendedSelection);

    // The commands that have an icon, sorted by name.
    QList<QAction *> sorted = actions;
    std::stable_sort(sorted.begin(), sorted.end(), [](QAction *a, QAction *b) {
        if (a->icon().isNull() != b->icon().isNull()) {
            return !a->icon().isNull();
        }
        return plainText(a).compare(plainText(b), Qt::CaseInsensitive) < 0;
    });
    for (QAction *action : sorted) {
        if (action->icon().isNull()) {
            continue;   // only commands that look like a tool bar button
        }
        auto *item = new QListWidgetItem(action->icon(), plainText(action), available);
        item->setData(RoleId, action->objectName());
        if (!action->shortcut().isEmpty()) {
            item->setToolTip(action->shortcut().toString(QKeySequence::NativeText));
        }
    }

    auto *addButton = new QPushButton(tr("Add  →"), this);
    auto *removeButton = new QPushButton(tr("←  Remove"), this);
    auto *separatorButton = new QPushButton(tr("Add Separator"), this);
    auto *upButton = new QPushButton(tr("Move Up"), this);
    auto *downButton = new QPushButton(tr("Move Down"), this);
    auto *resetButton = new QPushButton(tr("Reset"), this);

    auto *middle = new QVBoxLayout;
    middle->addStretch();
    for (QPushButton *button : {addButton, removeButton, separatorButton, upButton, downButton}) {
        middle->addWidget(button);
    }
    middle->addSpacing(16);
    middle->addWidget(resetButton);
    middle->addStretch();

    auto *left = new QVBoxLayout;
    left->addWidget(new QLabel(tr("Available commands:"), this));
    left->addWidget(filter);
    left->addWidget(available);

    auto *right = new QVBoxLayout;
    right->addWidget(new QLabel(tr("Tool bar:"), this));
    right->addWidget(chosen);

    auto *columns = new QHBoxLayout;
    columns->addLayout(left, 1);
    columns->addLayout(middle);
    columns->addLayout(right, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(columns);
    layout->addWidget(buttons);

    connect(filter, &QLineEdit::textChanged, this, [this](const QString &text) {
        for (int i = 0; i < available->count(); ++i) {
            available->item(i)->setHidden(!available->item(i)->text().contains(text, Qt::CaseInsensitive));
        }
    });
    connect(addButton, &QPushButton::clicked, this, &ToolBarDialog::addSelected);
    connect(available, &QListWidget::itemDoubleClicked, this, &ToolBarDialog::addSelected);
    connect(removeButton, &QPushButton::clicked, this, &ToolBarDialog::removeSelected);
    connect(chosen, &QListWidget::itemDoubleClicked, this, &ToolBarDialog::removeSelected);
    connect(separatorButton, &QPushButton::clicked, this, [this]() {
        const int row = chosen->currentRow() < 0 ? chosen->count() : chosen->currentRow() + 1;
        chosen->insertItem(row, itemFor(Separator));
        chosen->setCurrentRow(row);
    });
    connect(upButton, &QPushButton::clicked, this, [this]() { move(-1); });
    connect(downButton, &QPushButton::clicked, this, [this]() { move(1); });
    connect(resetButton, &QPushButton::clicked, this, [this]() { fill(defaults); });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    fill(current);
}

QListWidgetItem *ToolBarDialog::itemFor(const QString &id) const
{
    if (id == Separator) {
        auto *item = new QListWidgetItem(QStringLiteral("──────  ") + tr("Separator"));
        item->setData(RoleId, Separator);
        return item;
    }
    for (QAction *action : actions) {
        if (action->objectName() == id) {
            auto *item = new QListWidgetItem(action->icon(), plainText(action));
            item->setData(RoleId, id);
            return item;
        }
    }
    return nullptr;
}

void ToolBarDialog::fill(const QStringList &ids)
{
    chosen->clear();
    for (const QString &id : ids) {
        if (QListWidgetItem *item = itemFor(id)) {
            chosen->addItem(item);
        }
    }
}

void ToolBarDialog::addSelected()
{
    int row = chosen->currentRow() < 0 ? chosen->count() : chosen->currentRow() + 1;
    for (QListWidgetItem *selected : available->selectedItems()) {
        if (QListWidgetItem *item = itemFor(selected->data(RoleId).toString())) {
            chosen->insertItem(row++, item);
        }
    }
    chosen->setCurrentRow(row - 1);
}

void ToolBarDialog::removeSelected()
{
    qDeleteAll(chosen->selectedItems());
}

void ToolBarDialog::move(int delta)
{
    const int row = chosen->currentRow();
    const int target = row + delta;
    if (row < 0 || target < 0 || target >= chosen->count()) {
        return;
    }
    QListWidgetItem *item = chosen->takeItem(row);
    chosen->insertItem(target, item);
    chosen->setCurrentRow(target);
}

QStringList ToolBarDialog::items() const
{
    QStringList ids;
    for (int i = 0; i < chosen->count(); ++i) {
        ids << chosen->item(i)->data(RoleId).toString();
    }
    return ids;
}
