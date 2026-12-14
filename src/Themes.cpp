// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "Themes.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace
{

QColor hex(const char *value)
{
    return QColor(QString::fromLatin1(value));
}

QList<Theme> build()
{
    QList<Theme> themes;

    auto light = [](const QString &name) {
        Theme t;
        t.name = name;
        t.background = hex("#ffffff");
        t.foreground = hex("#000000");
        t.caret = hex("#000000");
        t.caretLine = hex("#e8e8ff");
        t.selection = hex("#c0c0c0");
        t.lineNumbers = hex("#808080");
        t.margin = hex("#f0f0f0");
        t.foldMargin = hex("#f8f8f8");
        t.indentGuide = hex("#c8c8c8");
        t.braceMatch = hex("#dcf0ff");
        t.whitespace = hex("#ff8c00");
        t.comment = hex("#008000");
        t.keyword = hex("#0000ff");
        t.type = hex("#8000ff");
        t.string = hex("#808080");
        t.number = hex("#ff8000");
        t.op = hex("#000080");
        t.preprocessor = hex("#804000");
        t.attribute = hex("#ff0000");
        t.removed = hex("#c80000");
        t.chrome = hex("#f6f6f6");
        t.chromeText = hex("#202020");
        t.tab = hex("#c8c8c8");
        t.tabText = hex("#505050");
        t.accent = hex("#f08a00");
        t.border = hex("#a8a8a8");
        return t;
    };

    auto dark = [](const QString &name) {
        Theme t;
        t.name = name;
        t.dark = true;
        t.chromeText = hex("#e0e0e0");
        t.tabText = hex("#a8a8a8");
        t.whitespace = hex("#6a6a6a");
        return t;
    };

    // Light themes
    themes << light(QStringLiteral("Classic"));

    Theme paper = light(QStringLiteral("Paper"));
    paper.background = hex("#fbf7ee");
    paper.foreground = hex("#3b3228");
    paper.caret = hex("#3b3228");
    paper.caretLine = hex("#f2ead8");
    paper.selection = hex("#e3d6b8");
    paper.lineNumbers = hex("#a8987c");
    paper.margin = hex("#f3ecdc");
    paper.foldMargin = hex("#f7f1e4");
    paper.indentGuide = hex("#e2d8c2");
    paper.braceMatch = hex("#ead9b0");
    paper.comment = hex("#8a8f5c");
    paper.keyword = hex("#9c3d1f");
    paper.type = hex("#6b4c9a");
    paper.string = hex("#3f7a4a");
    paper.number = hex("#b5651d");
    paper.op = hex("#5a4632");
    paper.preprocessor = hex("#8c5a2b");
    paper.attribute = hex("#a8323a");
    paper.removed = hex("#b02a2a");
    paper.chrome = hex("#efe7d6");
    paper.chromeText = hex("#3b3228");
    paper.tab = hex("#dccfb4");
    paper.tabText = hex("#6b5d48");
    paper.accent = hex("#c0662b");
    paper.border = hex("#c4b594");
    themes << paper;

    Theme mint = light(QStringLiteral("Mint"));
    mint.background = hex("#f6fbf8");
    mint.foreground = hex("#1f2d27");
    mint.caretLine = hex("#e4f3ea");
    mint.selection = hex("#bfe3cf");
    mint.lineNumbers = hex("#7d9a8b");
    mint.margin = hex("#eaf4ee");
    mint.foldMargin = hex("#f0f8f3");
    mint.indentGuide = hex("#cfe3d7");
    mint.braceMatch = hex("#cdeedd");
    mint.comment = hex("#7a9488");
    mint.keyword = hex("#00796b");
    mint.type = hex("#5e35b1");
    mint.string = hex("#c2185b");
    mint.number = hex("#ef6c00");
    mint.op = hex("#37474f");
    mint.preprocessor = hex("#6d4c41");
    mint.attribute = hex("#d84315");
    mint.chrome = hex("#eef6f1");
    mint.tab = hex("#cfe1d6");
    mint.tabText = hex("#4a6357");
    mint.accent = hex("#14a37f");
    mint.border = hex("#a9c6b6");
    themes << mint;

    Theme contrast = light(QStringLiteral("High Contrast"));
    contrast.caretLine = hex("#fff6bf");
    contrast.selection = hex("#9cc3ff");
    contrast.lineNumbers = hex("#000000");
    contrast.margin = hex("#e6e6e6");
    contrast.comment = hex("#006400");
    contrast.keyword = hex("#0000c0");
    contrast.type = hex("#6a00c0");
    contrast.string = hex("#a00000");
    contrast.number = hex("#b04000");
    contrast.op = hex("#000000");
    contrast.chromeText = hex("#000000");
    contrast.tabText = hex("#000000");
    contrast.accent = hex("#0050e0");
    contrast.border = hex("#606060");
    themes << contrast;

    // Dark themes
    Theme midnight = dark(QStringLiteral("Midnight"));
    midnight.background = hex("#141a26");
    midnight.foreground = hex("#d3dae6");
    midnight.caret = hex("#ffcc66");
    midnight.caretLine = hex("#1c2433");
    midnight.selection = hex("#2f4266");
    midnight.lineNumbers = hex("#56627a");
    midnight.margin = hex("#111622");
    midnight.foldMargin = hex("#141a26");
    midnight.indentGuide = hex("#263043");
    midnight.braceMatch = hex("#34476b");
    midnight.comment = hex("#5f6f8c");
    midnight.keyword = hex("#7aa2f7");
    midnight.type = hex("#bb9af7");
    midnight.string = hex("#9ece6a");
    midnight.number = hex("#ff9e64");
    midnight.op = hex("#89ddff");
    midnight.preprocessor = hex("#e0af68");
    midnight.attribute = hex("#f7768e");
    midnight.removed = hex("#f7768e");
    midnight.chrome = hex("#0f141e");
    midnight.tab = hex("#1a2130");
    midnight.accent = hex("#7aa2f7");
    midnight.border = hex("#263043");
    themes << midnight;

    Theme charcoal = dark(QStringLiteral("Charcoal"));
    charcoal.background = hex("#1e1e1e");
    charcoal.foreground = hex("#d4d4d4");
    charcoal.caret = hex("#ffffff");
    charcoal.caretLine = hex("#282828");
    charcoal.selection = hex("#3e4a5a");
    charcoal.lineNumbers = hex("#6e6e6e");
    charcoal.margin = hex("#1a1a1a");
    charcoal.foldMargin = hex("#1e1e1e");
    charcoal.indentGuide = hex("#333333");
    charcoal.braceMatch = hex("#3a3d41");
    charcoal.comment = hex("#6a9955");
    charcoal.keyword = hex("#569cd6");
    charcoal.type = hex("#4ec9b0");
    charcoal.string = hex("#ce9178");
    charcoal.number = hex("#b5cea8");
    charcoal.op = hex("#d4d4d4");
    charcoal.preprocessor = hex("#c586c0");
    charcoal.attribute = hex("#9cdcfe");
    charcoal.removed = hex("#f44747");
    charcoal.chrome = hex("#252526");
    charcoal.tab = hex("#2d2d2d");
    charcoal.accent = hex("#f08a00");
    charcoal.border = hex("#3c3c3c");
    themes << charcoal;

    Theme ember = dark(QStringLiteral("Ember"));
    ember.background = hex("#221a17");
    ember.foreground = hex("#ead8c6");
    ember.caret = hex("#ffb454");
    ember.caretLine = hex("#2c221e");
    ember.selection = hex("#4d3529");
    ember.lineNumbers = hex("#7d6656");
    ember.margin = hex("#1d1613");
    ember.foldMargin = hex("#221a17");
    ember.indentGuide = hex("#3a2d27");
    ember.braceMatch = hex("#5a3e2f");
    ember.comment = hex("#8a7462");
    ember.keyword = hex("#ff8a4c");
    ember.type = hex("#e6b450");
    ember.string = hex("#b8cc52");
    ember.number = hex("#f29668");
    ember.op = hex("#f0c9a8");
    ember.preprocessor = hex("#d2a6ff");
    ember.attribute = hex("#ff6e5e");
    ember.removed = hex("#ff6e5e");
    ember.chrome = hex("#1a1411");
    ember.tab = hex("#2a201c");
    ember.accent = hex("#ff8a4c");
    ember.border = hex("#3a2d27");
    themes << ember;

    Theme ocean = dark(QStringLiteral("Ocean"));
    ocean.background = hex("#0f2229");
    ocean.foreground = hex("#cfe3e6");
    ocean.caret = hex("#5ce1e6");
    ocean.caretLine = hex("#152d35");
    ocean.selection = hex("#1f4a57");
    ocean.lineNumbers = hex("#4d7580");
    ocean.margin = hex("#0c1c22");
    ocean.foldMargin = hex("#0f2229");
    ocean.indentGuide = hex("#1d3a43");
    ocean.braceMatch = hex("#24576a");
    ocean.comment = hex("#5e8a92");
    ocean.keyword = hex("#5ce1e6");
    ocean.type = hex("#a3a0ff");
    ocean.string = hex("#f5c26b");
    ocean.number = hex("#ff9f80");
    ocean.op = hex("#9fd8df");
    ocean.preprocessor = hex("#c792ea");
    ocean.attribute = hex("#ff7a90");
    ocean.removed = hex("#ff7a90");
    ocean.chrome = hex("#0b1a20");
    ocean.tab = hex("#14303a");
    ocean.accent = hex("#5ce1e6");
    ocean.border = hex("#1d3a43");
    themes << ocean;

    return themes;
}

QString currentName;

QList<Theme> &themeList()
{
    static QList<Theme> themes = build();
    return themes;
}

int builtInCount()
{
    static const int count = static_cast<int>(build().size());
    return count;
}

// Every colour of a theme with the key it has in a theme file.
QList<QPair<const char *, QColor Theme::*>> colourFields()
{
    return {
        {"background", &Theme::background}, {"foreground", &Theme::foreground},
        {"caret", &Theme::caret}, {"caretLine", &Theme::caretLine},
        {"selection", &Theme::selection}, {"lineNumbers", &Theme::lineNumbers},
        {"margin", &Theme::margin}, {"foldMargin", &Theme::foldMargin},
        {"indentGuide", &Theme::indentGuide}, {"braceMatch", &Theme::braceMatch},
        {"whitespace", &Theme::whitespace},
        {"comment", &Theme::comment}, {"keyword", &Theme::keyword}, {"type", &Theme::type},
        {"string", &Theme::string}, {"number", &Theme::number}, {"operator", &Theme::op},
        {"preprocessor", &Theme::preprocessor}, {"attribute", &Theme::attribute},
        {"removed", &Theme::removed},
        {"chrome", &Theme::chrome}, {"chromeText", &Theme::chromeText},
        {"tab", &Theme::tab}, {"tabText", &Theme::tabText},
        {"accent", &Theme::accent}, {"border", &Theme::border},
    };
}

} // namespace

const QList<Theme> &Themes::all()
{
    return themeList();
}

bool Themes::fromJson(const QByteArray &json, Theme *theme, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (!document.isObject()) {
        *error = parseError.error != QJsonParseError::NoError ? parseError.errorString() : QStringLiteral("not a JSON object");
        return false;
    }

    const QJsonObject root = document.object();
    const QString name = root.value(QStringLiteral("name")).toString().trimmed();
    if (name.isEmpty()) {
        *error = QStringLiteral("the theme has no \"name\"");
        return false;
    }

    const bool dark = root.value(QStringLiteral("dark")).toBool(false);
    Theme result = byName(dark ? QStringLiteral("Charcoal") : QStringLiteral("Classic"));
    result.name = name;
    result.dark = dark;
    result.category = root.value(QStringLiteral("category")).toString().trimmed();

    const QJsonObject colours = root.value(QStringLiteral("colors")).toObject();
    for (const auto &[key, field] : colourFields()) {
        const QString value = colours.value(QString::fromLatin1(key)).toString();
        if (value.isEmpty()) {
            continue;
        }
        const QColor colour(value);
        if (!colour.isValid()) {
            *error = QStringLiteral("\"%1\" is not a colour: %2").arg(QString::fromLatin1(key), value);
            return false;
        }
        result.*field = colour;
    }

    *theme = result;
    return true;
}

QByteArray Themes::toJson(const Theme &theme)
{
    QJsonObject colours;
    for (const auto &[key, field] : colourFields()) {
        colours.insert(QString::fromLatin1(key), (theme.*field).name());
    }
    QJsonObject root;
    root.insert(QStringLiteral("name"), theme.name);
    if (!theme.category.isEmpty()) {
        root.insert(QStringLiteral("category"), theme.category);
    }
    root.insert(QStringLiteral("dark"), theme.dark);
    root.insert(QStringLiteral("colors"), colours);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

QStringList Themes::loadFolders(const QStringList &folders)
{
    QList<Theme> &themes = themeList();
    themes = themes.mid(0, builtInCount());

    QStringList problems;
    for (const QString &folder : folders) {
        const QDir dir(folder);
        const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
        for (const QString &file : files) {
            QFile input(dir.filePath(file));
            Theme theme;
            QString error;
            if (!input.open(QIODevice::ReadOnly)) {
                problems << QStringLiteral("%1: %2").arg(file, input.errorString());
                continue;
            }
            if (!fromJson(input.readAll(), &theme, &error)) {
                problems << QStringLiteral("%1: %2").arg(file, error);
                continue;
            }
            // A later theme with the same name replaces the earlier one.
            bool replaced = false;
            for (Theme &existing : themes) {
                if (existing.name == theme.name) {
                    existing = theme;
                    replaced = true;
                }
            }
            if (!replaced) {
                themes << theme;
            }
        }
    }
    return problems;
}

QString Themes::userFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/themes");
}

const Theme &Themes::byName(const QString &name)
{
    for (const Theme &theme : all()) {
        if (theme.name == name) {
            return theme;
        }
    }
    return all().first();
}

const Theme &Themes::current()
{
    return byName(currentName);
}

void Themes::setCurrent(const QString &name)
{
    currentName = name;
}
