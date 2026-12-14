#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// One style of a lexer: which style number, in which colour, and how.
struct StyleSpec
{
    int style;
    unsigned int colour;   // Scintilla order: 0xBBGGRR
    bool bold = false;
    bool italic = false;
};

// Everything needed to highlight one language.
struct Language
{
    QString name;
    QStringList extensions;       // lower case, without the dot
    QStringList fileNames;        // whole names, lower case (Makefile, Dockerfile)
    const char *lexer = nullptr;  // Lexilla lexer name, nullptr for plain text
    QString lineComment;          // "//", "#", "--"... empty when there is none
    QString blockStart;           // used when there is no line comment
    QString blockEnd;
    QList<QPair<int, const char *>> keywords;
    QList<StyleSpec> styles;
};

namespace Languages
{
    const QList<Language> &all();
    const Language *plainText();
    const Language *forFile(const QString &fileName);
    const Language *byName(const QString &name);
}
