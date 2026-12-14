// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <functional>

#include "ScintillaEdit.h"

struct Language;
enum class LineKind;

// One document: the text, where it lives on disk and how it is shown.
class Editor : public ScintillaEdit
{
    Q_OBJECT

public:
    explicit Editor(QWidget *parent = nullptr);

    // Files
    bool loadFile(const QString &path, QString *error);
    bool saveFile(const QString &path, QString *error);
    bool writeCopy(const QString &path, QString *error);
    void setFilePath(const QString &path);
    void forgetFilePath() { path.clear(); }
    QString filePath() const { return path; }
    bool hasFile() const { return !path.isEmpty(); }
    void setUntitledName(const QString &name) { untitledName = name; }
    QString title() const;
    bool isDirty();
    // Marks the document unsaved even though Scintilla thinks otherwise: used
    // for unsaved work brought back from the last session and for files that
    // were deleted from disk while open.
    void setForcedDirty(bool on) { forcedDirty = on; }
    QDateTime diskTime;   // modification time of the file when last read or written
    bool isBlankUntitled();

    // Language
    const Language *language() const { return currentLanguage; }
    void setLanguage(const Language *language);

    // Status information
    QString lineEndingName();
    int currentLine();
    int currentColumn();
    qint64 documentLength();
    int lineCount();
    qint64 selectedCharacters();
    int selectedLines();
    bool isOvertype();

    // View
    void setWordWrap(bool on);
    void setWhitespaceVisible(bool on);
    void setLineEndingsVisible(bool on);
    void setIndentGuidesVisible(bool on);
    void setWrapSymbolVisible(bool on);
    void setLineNumbersVisible(bool on);

    // Lines
    void duplicateLine();
    void deleteLine();
    void moveLinesUp();
    void moveLinesDown();
    void joinLines();
    void splitLines();
    void sortLines(bool descending, bool caseSensitive);
    void sortLinesByLength(bool descending);
    void reverseLines();
    void removeDuplicateLines();
    void removeConsecutiveDuplicateLines();
    void removeEmptyLines();
    void trimTrailingSpace();
    void increaseIndent();
    void decreaseIndent();

    // Text
    void toUpperCase();
    void toLowerCase();
    void convertLineEndings(int mode);
    void toggleComment();
    void comment();
    void uncomment();
    void base64Encode();
    void base64Decode();
    void urlEncode();
    void urlDecode();

    // Navigation and selection
    void goToLine(int line);
    void selectNextInstance();
    QString wordOrSelection();

    // Search
    static int searchFlags(bool matchCase, bool wholeWord, bool regex);
    bool find(const QString &text, bool forward, int flags, bool wrap = true);
    bool replaceCurrent(const QString &text, const QString &replacement, int flags, bool wrap = true);
    int replaceAll(const QString &text, const QString &replacement, int flags, bool selectionOnly = false);
    int countMatches(const QString &text, int flags);
    int markMatches(const QString &text, int flags, int style, bool bookmarkLines);

    // Export with the colours of the syntax highlighting
    QString toHtml(bool selectionOnly);
    QByteArray toRtf(bool selectionOnly);

    // Column editing: insert the same text, or a counting number, on every
    // line the selection touches, at the selection's column.
    void insertInColumn(const QString &text);
    void insertNumbersInColumn(qint64 first, qint64 step, bool leadingZeros);

    // Preferences
    void setIndentation(int width, bool useTabs);
    void setFontSize(int points);

    // Bookmarks
    void toggleBookmark();
    void nextBookmark();
    void previousBookmark();
    void clearBookmarks();
    void invertBookmarks();

    QString bookmarkedText();
    void deleteBookmarkedLines();

    // Highlighting marks (styles 1 to 3)
    void markAllOccurrences(int style);
    void clearMarks(int style);
    void clearAllMarks();

    // Folding
    void foldAll();
    void unfoldAll();
    void foldLevel(int level, bool fold);

    void toggleOvertype();

    // Showing a comparison: coloured lines, a sign in the margin, blank space
    // to keep the two sides level, and the characters that changed.
    void clearCompare();
    void markCompareLine(int line, LineKind kind);
    void addComparePadding(int underLine, int lines);
    void markCompareSpan(int line, int start, int end);
    bool hasCompareMarks() const { return compareShown; }

private:
    void applyBaseStyle();
    void setUpMargins();
    void updateLineNumberMargin();
    void onMarginClicked(Scintilla::Position position, int margin);
    void onCharAdded(int character);
    void onUpdateUi();
    void highlightMatchingBrace();
    void highlightOccurrences();

    // Line range the line operations act on: the selected lines, or the whole
    // document when nothing is selected.
    void lineRange(int *first, int *last);
    void transformLines(const std::function<QStringList(QStringList)> &transform, bool wholeDocumentAlways = false);
    void replaceSelectionWith(const std::function<QByteArray(const QByteArray &)> &transform);
    QString eolString();
    bool searchRange(const QByteArray &needle, sptr_t from, sptr_t to, int flags);
    void exportRange(sptr_t *start, sptr_t *end, bool selectionOnly);
    int fontSize = 13;

    QString path;
    QString untitledName;
    const Language *currentLanguage = nullptr;
    bool lineNumbersVisible = true;
    bool forcedDirty = false;
    bool compareShown = false;
};
