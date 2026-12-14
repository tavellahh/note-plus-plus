// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#pragma once

#include <QString>

class QWidget;

// Message windows in the style of macOS alerts: the application icon, a short
// bold message, an explanation underneath, and buttons named after what they
// do. They slide down from the window as a sheet.
namespace Alerts
{
    enum class SaveChoice { Save, DontSave, Cancel };

    // Returns true when the user picks the action button.
    bool confirm(QWidget *parent, const QString &message, const QString &detail,
                 const QString &action, bool destructive = false);

    SaveChoice askToSave(QWidget *parent, const QString &documentName);

    void warn(QWidget *parent, const QString &message, const QString &detail = QString());
    void about(QWidget *parent, const QString &title, const QString &html);
    void inform(QWidget *parent, const QString &message, const QString &detail = QString());
}
