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

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QTabBar;

// The Find and Replace window: one dialog with two tabs, like the classic
// Windows editors. It does not search by itself; it asks the main window,
// which knows which document is current.
class FindReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Mode { Find, Replace };

    explicit FindReplaceDialog(QWidget *parent = nullptr);

    void open(Mode mode, const QString &seed);

    QString findText() const;
    QString replaceText() const;
    int flags() const;
    bool wrapAround() const;
    bool inSelection() const;

    void showMessage(const QString &message, bool problem = false);
    void remember();

signals:
    void findNext(bool forward);
    void count();
    void markAll();
    void replace();
    void replaceAll();

private:
    void setMode(Mode mode);

    QTabBar *modeTabs;
    QComboBox *findBox;
    QComboBox *replaceBox;
    QLabel *replaceLabel;
    QCheckBox *matchCase;
    QCheckBox *wholeWord;
    QCheckBox *regex;
    QCheckBox *wrap;
    QCheckBox *selectionOnly;
    QCheckBox *bookmarkLines;
    QPushButton *replaceButton;
    QPushButton *replaceAllButton;
    QPushButton *markButton;
    QLabel *message;
};
