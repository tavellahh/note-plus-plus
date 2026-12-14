// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#pragma once

#include <QApplication>
#include <QStringList>

// Catches the files macOS hands over (Open With, a drop on the Dock icon,
// a double click in Finder). They can arrive before the window exists, so
// they wait in a queue until someone takes them.
class Application : public QApplication
{
    Q_OBJECT

public:
    Application(int &argc, char **argv);

    QStringList takePendingFiles();

signals:
    void fileOpenRequested(const QString &path);

protected:
    bool event(QEvent *event) override;

private:
    QStringList pending;
    bool delivering = false;

};
