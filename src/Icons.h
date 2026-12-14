#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

namespace Icons
{
    // An icon from resources/icons, optionally drawn in another colour.
    QIcon get(const QString &name, const QColor &colour = QColor());
}
