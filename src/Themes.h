// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#pragma once

#include <QColor>
#include <QList>
#include <QString>

// A colour scheme for the text area and the window around it.
struct Theme
{
    QString name;
    QString category;   // menu section; empty means Light or Dark
    bool dark = false;

    QString section() const { return !category.isEmpty() ? category : dark ? QStringLiteral("Dark") : QStringLiteral("Light"); }

    // Text area
    QColor background;
    QColor foreground;
    QColor caret;
    QColor caretLine;
    QColor selection;
    QColor lineNumbers;
    QColor margin;
    QColor foldMargin;
    QColor indentGuide;
    QColor braceMatch;
    QColor whitespace;

    // Syntax
    QColor comment;
    QColor keyword;
    QColor type;
    QColor string;
    QColor number;
    QColor op;
    QColor preprocessor;
    QColor attribute;
    QColor removed;

    // Window
    QColor chrome;        // menu bar, tool bar, status bar, tab strip
    QColor chromeText;
    QColor tab;           // inactive tab
    QColor tabText;
    QColor accent;        // edge of the active tab
    QColor border;
};

namespace Themes
{
    // Built-in themes followed by the ones read from theme files.
    const QList<Theme> &all();

    // Theme files: JSON with a name, an optional "category" (the menu section),
    // "dark": true or false, and a "colors"
    // object whose keys are the field names above. Missing colours are taken
    // from Classic for a light theme and Charcoal for a dark one.
    bool fromJson(const QByteArray &json, Theme *theme, QString *error);
    QByteArray toJson(const Theme &theme);

    // Reads every *.json in the folders, replacing what was read before.
    // Returns the files that could not be read, with the reason.
    QStringList loadFolders(const QStringList &folders);
    QString userFolder();
    const Theme &byName(const QString &name);   // the first theme if not found
    const Theme &current();
    void setCurrent(const QString &name);
}
