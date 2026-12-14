// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "Application.h"

#include <QFileOpenEvent>

Application::Application(int &argc, char **argv)
    : QApplication(argc, argv)
{
    setApplicationName(QStringLiteral("Note++"));
    setOrganizationName(QStringLiteral("Tavella"));
    setOrganizationDomain(QStringLiteral("tavella.com"));
    setApplicationVersion(QStringLiteral(APP_VERSION));
}

QStringList Application::takePendingFiles()
{
    delivering = true;
    QStringList files = pending;
    pending.clear();
    return files;
}

bool Application::event(QEvent *event)
{
    if (event->type() == QEvent::FileOpen) {
        const QString path = static_cast<QFileOpenEvent *>(event)->file();

        if (delivering) {
            emit fileOpenRequested(path);
        }
        else {
            pending << path;
        }
        return true;
    }
    return QApplication::event(event);
}
