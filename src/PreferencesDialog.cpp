// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "PreferencesDialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

Preferences Preferences::load()
{
    QSettings settings;
    Preferences p;
    p.tabWidth = settings.value(QStringLiteral("prefs/tabWidth"), p.tabWidth).toInt();
    p.useTabs = settings.value(QStringLiteral("prefs/useTabs"), p.useTabs).toBool();
    p.fontSize = settings.value(QStringLiteral("prefs/fontSize"), p.fontSize).toInt();
    p.restoreSession = settings.value(QStringLiteral("prefs/restoreSession"), p.restoreSession).toBool();
    p.reloadSilently = settings.value(QStringLiteral("prefs/reloadSilently"), p.reloadSilently).toBool();
    p.showToolBar = settings.value(QStringLiteral("prefs/showToolBar"), p.showToolBar).toBool();
    p.showStatusBar = settings.value(QStringLiteral("prefs/showStatusBar"), p.showStatusBar).toBool();
    p.menuInWindow = settings.value(QStringLiteral("prefs/menuInWindow"), p.menuInWindow).toBool();
    p.theme = settings.value(QStringLiteral("prefs/theme"), p.theme).toString();
    return p;
}

void Preferences::save() const
{
    QSettings settings;
    settings.setValue(QStringLiteral("prefs/tabWidth"), tabWidth);
    settings.setValue(QStringLiteral("prefs/useTabs"), useTabs);
    settings.setValue(QStringLiteral("prefs/fontSize"), fontSize);
    settings.setValue(QStringLiteral("prefs/restoreSession"), restoreSession);
    settings.setValue(QStringLiteral("prefs/reloadSilently"), reloadSilently);
    settings.setValue(QStringLiteral("prefs/showToolBar"), showToolBar);
    settings.setValue(QStringLiteral("prefs/showStatusBar"), showStatusBar);
    settings.setValue(QStringLiteral("prefs/menuInWindow"), menuInWindow);
    settings.setValue(QStringLiteral("prefs/theme"), theme);
}

PreferencesDialog::PreferencesDialog(const Preferences &current, QWidget *parent)
    : QDialog(parent)
    , theme(current.theme)
{
    setWindowTitle(tr("Preferences"));

    tabWidth = new QSpinBox(this);
    tabWidth->setRange(1, 16);
    tabWidth->setValue(current.tabWidth);
    useTabs = new QCheckBox(tr("Indent with tab characters"), this);
    useTabs->setChecked(current.useTabs);
    fontSize = new QSpinBox(this);
    fontSize->setRange(6, 48);
    fontSize->setValue(current.fontSize);
    restoreSession = new QCheckBox(tr("Remember open files and unsaved changes between runs"), this);
    restoreSession->setChecked(current.restoreSession);
    reloadSilently = new QCheckBox(tr("Reload files changed outside without asking"), this);
    reloadSilently->setChecked(current.reloadSilently);
    showToolBar = new QCheckBox(tr("Show the tool bar"), this);
    showToolBar->setChecked(current.showToolBar);
    showStatusBar = new QCheckBox(tr("Show the status bar"), this);
    showStatusBar->setChecked(current.showStatusBar);

    menuInWindow = new QCheckBox(tr("Menus inside the window, above the tool bar (after restarting)"), this);
    menuInWindow->setChecked(current.menuInWindow);

    auto *form = new QFormLayout;
    form->addRow(tr("Tab size:"), tabWidth);
    form->addRow(QString(), useTabs);
    form->addRow(tr("Font size:"), fontSize);
    form->addRow(QString(), restoreSession);
    form->addRow(QString(), reloadSilently);
    form->addRow(QString(), showToolBar);
    form->addRow(QString(), showStatusBar);
    form->addRow(QString(), menuInWindow);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

Preferences PreferencesDialog::preferences() const
{
    Preferences p;
    p.tabWidth = tabWidth->value();
    p.useTabs = useTabs->isChecked();
    p.fontSize = fontSize->value();
    p.restoreSession = restoreSession->isChecked();
    p.reloadSilently = reloadSilently->isChecked();
    p.showToolBar = showToolBar->isChecked();
    p.showStatusBar = showStatusBar->isChecked();
    p.menuInWindow = menuInWindow->isChecked();
    p.theme = theme;
    return p;
}
