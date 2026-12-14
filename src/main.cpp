// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "Application.h"
#include "MainWindow.h"
#include "PreferencesDialog.h"

int main(int argc, char *argv[])
{
    Application app(argc, argv);

    // The menus live in the window, above the tool bar, as in the classic
    // Windows editors, unless the preference says otherwise.
    if (Preferences::load().menuInWindow) {
        QApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
    }

    MainWindow window;
    window.restoreSession();

    // Files passed on the command line, then the ones macOS delivered while
    // the window was being built, then anything that arrives later on.
    const QStringList arguments = app.arguments().mid(1);
    for (const QString &argument : arguments) {
        if (!argument.startsWith(QLatin1Char('-'))) {
            window.openFile(argument);
        }
    }

    for (const QString &file : app.takePendingFiles()) {
        window.openFile(file);
    }
    QObject::connect(&app, &Application::fileOpenRequested, &window, &MainWindow::openFile);

    window.show();
    return app.exec();
}
