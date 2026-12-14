// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

namespace Icons
{
    // An icon from resources/icons, optionally drawn in another colour.
    // stroke recolours the lines, fill paints the inside of closed shapes.
    QIcon get(const QString &name, const QColor &stroke = QColor(), const QColor &fill = QColor());
}
