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
