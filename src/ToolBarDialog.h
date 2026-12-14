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
#include <QList>
#include <QStringList>

class QAction;
class QListWidget;
class QListWidgetItem;

// Lets the user choose which commands the tool bar shows and in what order.
// Items are action object names; "|" stands for a separator.
class ToolBarDialog : public QDialog
{
    Q_OBJECT

public:
    ToolBarDialog(const QList<QAction *> &actions, const QStringList &current,
                  const QStringList &defaults, QWidget *parent = nullptr);

    QStringList items() const;

private:
    QListWidgetItem *itemFor(const QString &id) const;
    void fill(const QStringList &ids);
    void addSelected();
    void removeSelected();
    void move(int delta);

    QList<QAction *> actions;
    QStringList defaults;
    QListWidget *available;
    QListWidget *chosen;
};
