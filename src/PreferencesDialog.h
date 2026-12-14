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
class QSpinBox;

struct Preferences
{
    int tabWidth = 4;
    bool useTabs = false;
    int fontSize = 13;
    bool restoreSession = true;
    bool reloadSilently = false;
    bool showToolBar = true;
    bool showStatusBar = true;
    bool menuInWindow = true;
    QString theme = QStringLiteral("Classic");

    static Preferences load();
    void save() const;
};

class PreferencesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PreferencesDialog(const Preferences &current, QWidget *parent = nullptr);
    Preferences preferences() const;

private:
    QSpinBox *tabWidth;
    QCheckBox *useTabs;
    QSpinBox *fontSize;
    QCheckBox *restoreSession;
    QCheckBox *reloadSilently;
    QCheckBox *showToolBar;
    QCheckBox *showStatusBar;
    QCheckBox *menuInWindow;
    QString theme;
};
