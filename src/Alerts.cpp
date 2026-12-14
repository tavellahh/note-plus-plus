// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "Alerts.h"

#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QMessageBox>
#include <QPushButton>

namespace
{

QIcon applicationIcon()
{
    static QIcon icon;
    if (icon.isNull()) {
        icon = QIcon(QDir(QApplication::applicationDirPath()).filePath(QStringLiteral("../Resources/NotePlusPlus.icns")));
        if (icon.isNull()) {
            icon = QApplication::windowIcon();
        }
    }
    return icon;
}

void prepare(QMessageBox &box, const QString &message, const QString &detail)
{
    box.setIconPixmap(applicationIcon().pixmap(64, 64));
    box.setText(QStringLiteral("<b>%1</b>").arg(message.toHtmlEscaped()));
    box.setTextFormat(Qt::RichText);
    box.setInformativeText(detail);
    box.setWindowModality(Qt::WindowModal);   // a sheet on macOS
}

} // namespace

bool Alerts::confirm(QWidget *parent, const QString &message, const QString &detail,
                     const QString &action, bool destructive)
{
    QMessageBox box(parent);
    prepare(box, message, detail);
    QPushButton *yes = box.addButton(action, destructive ? QMessageBox::DestructiveRole : QMessageBox::AcceptRole);
    QPushButton *cancel = box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(destructive ? cancel : yes);
    box.setEscapeButton(cancel);
    box.exec();
    return box.clickedButton() == yes;
}

Alerts::SaveChoice Alerts::askToSave(QWidget *parent, const QString &documentName)
{
    QMessageBox box(parent);
    prepare(box, QObject::tr("Do you want to save the changes made to \"%1\"?").arg(documentName),
            QObject::tr("Your changes will be lost if you don't save them."));
    QPushButton *save = box.addButton(QObject::tr("Save"), QMessageBox::AcceptRole);
    QPushButton *dontSave = box.addButton(QObject::tr("Don't Save"), QMessageBox::DestructiveRole);
    QPushButton *cancel = box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(save);
    box.setEscapeButton(cancel);
    box.exec();

    if (box.clickedButton() == save) {
        return SaveChoice::Save;
    }
    if (box.clickedButton() == dontSave) {
        return SaveChoice::DontSave;
    }
    return SaveChoice::Cancel;
}

void Alerts::warn(QWidget *parent, const QString &message, const QString &detail)
{
    QMessageBox box(parent);
    prepare(box, message, detail);
    box.addButton(QMessageBox::Ok);
    box.exec();
}

void Alerts::inform(QWidget *parent, const QString &message, const QString &detail)
{
    warn(parent, message, detail);
}

void Alerts::about(QWidget *parent, const QString &title, const QString &html)
{
    QMessageBox box(parent);
    box.setWindowTitle(title);
    box.setIconPixmap(applicationIcon().pixmap(96, 96));
    box.setTextFormat(Qt::RichText);
    box.setText(html);
    box.addButton(QMessageBox::Ok);
    box.exec();
}
