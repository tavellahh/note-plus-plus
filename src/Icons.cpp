// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "Icons.h"

#include <QFile>
#include <QHash>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

QIcon Icons::get(const QString &name, const QColor &colour, const QColor &fill)
{
    static QHash<QString, QIcon> cache;

    const QString key = name + QLatin1Char('|') + (colour.isValid() ? colour.name() : QString()) + QLatin1Char('|') + (fill.isValid() ? fill.name(QColor::HexArgb) : QString());
    if (const auto found = cache.constFind(key); found != cache.constEnd()) {
        return found.value();
    }

    QFile file(QStringLiteral(":/icons/%1.svg").arg(name));
    if (!file.open(QIODevice::ReadOnly)) {
        return QIcon();
    }

    QByteArray svg = file.readAll();
    if (colour.isValid()) {
        svg.replace("#3a3a3a", colour.name().toLatin1());
    }
    if (fill.isValid()) {
        svg.replace("fill=\"none\"", "fill=\"" + fill.name().toLatin1() + "\" fill-opacity=\""
                    + QByteArray::number(fill.alphaF(), 'f', 2) + "\"");
    }

    // Drawn once at each size the tool bar and the tabs ask for, at twice the
    // resolution so it stays sharp on a Retina screen.
    QSvgRenderer renderer(svg);
    QIcon icon;
    for (const int side : {16, 20, 24, 32}) {
        QPixmap pixmap(side * 2, side * 2);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        painter.end();
        pixmap.setDevicePixelRatio(2.0);
        icon.addPixmap(pixmap);
    }

    cache.insert(key, icon);
    return icon;
}
