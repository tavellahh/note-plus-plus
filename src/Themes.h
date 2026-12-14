#pragma once

#include <QColor>
#include <QList>
#include <QString>

// A colour scheme for the text area and the window around it.
struct Theme
{
    QString name;
    bool dark = false;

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
    const QList<Theme> &all();
    const Theme &byName(const QString &name);   // the first theme if not found
    const Theme &current();
    void setCurrent(const QString &name);
}
