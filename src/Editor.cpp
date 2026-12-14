// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "Editor.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QUrl>
#include <algorithm>

#include "ILexer.h"
#include "Lexilla.h"
#include "Compare.h"
#include "Languages.h"
#include "Scintilla.h"
#include "Themes.h"

namespace
{

constexpr unsigned int rgb(int r, int g, int b)
{
    return static_cast<unsigned int>(r | (g << 8) | (b << 16));
}

constexpr unsigned int opaque(unsigned int colour)
{
    return 0xFF000000 | colour;
}

const char *EditorFont = "Menlo";

// Margins
const int MarginNumbers = 0;
const int MarginBookmarks = 1;
const int MarginFolding = 2;

// Markers and indicators
const int MarkerBookmark = 24;
const int IndicatorMarkFirst = 8;      // styles 1 to 3 use 8, 9 and 10
const int IndicatorOccurrences = 11;   // automatic highlight of the selected word
const int IndicatorCompareSpan = 12;   // characters that differ in a changed line

// Comparison markers: a sign in the bookmark margin and a line background.
const int MarkerAddedSign = 17;
const int MarkerRemovedSign = 18;
const int MarkerChangedSign = 19;
const int MarkerAddedLine = 20;
const int MarkerRemovedLine = 21;
const int MarkerChangedLine = 22;
const int StylePadding = 250;          // style of the blank lines that keep sides level

unsigned int sci(const QColor &c)
{
    return rgb(c.red(), c.green(), c.blue());
}

// The languages are written with the Classic palette; each of its colours
// stands for one idea (comment, keyword...) and is swapped for the colour the
// current theme gives that idea.
unsigned int themed(unsigned int colour)
{
    const Theme &t = Themes::current();
    switch (colour) {
    case rgb(0, 128, 0): return sci(t.comment);
    case rgb(0, 0, 255): return sci(t.keyword);
    case rgb(128, 0, 255): return sci(t.type);
    case rgb(128, 128, 128): return sci(t.string);
    case rgb(255, 128, 0): return sci(t.number);
    case rgb(0, 0, 128): return sci(t.op);
    case rgb(128, 64, 0): return sci(t.preprocessor);
    case rgb(255, 0, 0): return sci(t.attribute);
    case rgb(200, 0, 0): return sci(t.removed);
    default: return colour;
    }
}

const unsigned int MarkColours[] = {rgb(0, 200, 255), rgb(255, 128, 0), rgb(255, 230, 0)};

} // namespace

Editor::Editor(QWidget *parent)
    : ScintillaEdit(parent)
{
    setCodePage(SC_CP_UTF8);
    setTabWidth(4);
    setUseTabs(false);
    send(SCI_SETINDENTATIONGUIDES, SC_IV_LOOKBOTH);
    send(SCI_SETSCROLLWIDTHTRACKING, 1);
    send(SCI_SETSCROLLWIDTH, 1);
    send(SCI_SETMULTIPLESELECTION, 1);
    send(SCI_SETADDITIONALSELECTIONTYPING, 1);
    send(SCI_SETMULTIPASTE, SC_MULTIPASTE_EACH);
    send(SCI_SETVIRTUALSPACEOPTIONS, SCVS_RECTANGULARSELECTION);
    send(SCI_SETENDATLASTLINE, 0);
    send(SCI_SETWRAPVISUALFLAGSLOCATION, SC_WRAPVISUALFLAGLOC_DEFAULT);

    setLanguage(Languages::plainText());

    connect(this, &ScintillaEditBase::linesAdded, this, [this](Scintilla::Position) {
        updateLineNumberMargin();
    });
    connect(this, &ScintillaEditBase::marginClicked, this,
            [this](Scintilla::Position position, Scintilla::KeyMod, int margin) {
        onMarginClicked(position, margin);
    });
    connect(this, &ScintillaEditBase::charAdded, this, &Editor::onCharAdded);
    connect(this, &ScintillaEditBase::updateUi, this, [this](Scintilla::Update) { onUpdateUi(); });
}

// ---------------------------------------------------------------- appearance

void Editor::applyBaseStyle()
{
    const Theme &t = Themes::current();

    send(SCI_STYLERESETDEFAULT);
    styleSetFont(STYLE_DEFAULT, EditorFont);
    styleSetSize(STYLE_DEFAULT, fontSize);
    styleSetFore(STYLE_DEFAULT, sci(t.foreground));
    send(SCI_STYLESETBACK, STYLE_DEFAULT, sci(t.background));
    send(SCI_STYLECLEARALL);

    send(SCI_STYLESETFORE, STYLE_LINENUMBER, sci(t.lineNumbers));
    send(SCI_STYLESETBACK, STYLE_LINENUMBER, sci(t.margin));
    send(SCI_STYLESETFORE, STYLE_INDENTGUIDE, sci(t.indentGuide));
    send(SCI_STYLESETBACK, STYLE_INDENTGUIDE, sci(t.background));
    send(SCI_STYLESETFORE, STYLE_BRACELIGHT, sci(t.attribute));
    send(SCI_STYLESETBACK, STYLE_BRACELIGHT, sci(t.braceMatch));
    send(SCI_STYLESETBOLD, STYLE_BRACELIGHT, 1);
    send(SCI_STYLESETFORE, STYLE_BRACEBAD, sci(t.removed));
    send(SCI_STYLESETBOLD, STYLE_BRACEBAD, 1);

    setCaretLineVisible(true);
    send(SCI_SETCARETLINEVISIBLEALWAYS, 1);
    send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET, opaque(sci(t.caret)));
    send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK, opaque(sci(t.caretLine)));
    send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_BACK, opaque(sci(t.selection)));
    send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_ADDITIONAL_BACK, opaque(sci(t.selection.lighter(108))));
    send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_INACTIVE_BACK, opaque(sci(t.selection)));
    send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_WHITE_SPACE, opaque(sci(t.whitespace)));

    setUpMargins();
}

void Editor::setUpMargins()
{
    updateLineNumberMargin();

    // Bookmarks: a blue marker in a narrow margin, toggled by clicking it.
    setMarginTypeN(MarginBookmarks, SC_MARGIN_COLOUR);
    setMarginWidthN(MarginBookmarks, 14);
    send(SCI_SETMARGINMASKN, MarginBookmarks, (1 << MarkerBookmark) | (1 << MarkerAddedSign) | (1 << MarkerRemovedSign) | (1 << MarkerChangedSign));
    send(SCI_SETMARGINSENSITIVEN, MarginBookmarks, 1);
    send(SCI_MARKERDEFINE, MarkerBookmark, SC_MARK_BOOKMARK);
    send(SCI_MARKERSETFORE, MarkerBookmark, rgb(0, 80, 200));
    send(SCI_MARKERSETBACK, MarkerBookmark, rgb(80, 150, 255));

    // Folding: boxed plus and minus with connecting lines.
    setMarginTypeN(MarginFolding, SC_MARGIN_SYMBOL);
    send(SCI_SETMARGINMASKN, MarginFolding, SC_MASK_FOLDERS);
    send(SCI_SETMARGINSENSITIVEN, MarginFolding, 1);
    setMarginWidthN(MarginFolding, 14);
    const Theme &theme = Themes::current();
    send(SCI_SETFOLDMARGINCOLOUR, 1, sci(theme.foldMargin));
    send(SCI_SETFOLDMARGINHICOLOUR, 1, sci(theme.foldMargin));
    send(SCI_SETMARGINBACKN, MarginBookmarks, sci(theme.margin));

    const std::pair<int, int> markers[] = {
        {SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS},
        {SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS},
        {SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE},
        {SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER},
        {SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED},
        {SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED},
        {SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER},
    };
    for (const auto &[number, symbol] : markers) {
        send(SCI_MARKERDEFINE, number, symbol);
        send(SCI_MARKERSETFORE, number, sci(theme.foldMargin));
        send(SCI_MARKERSETBACK, number, sci(theme.lineNumbers));
    }

    send(SCI_SETAUTOMATICFOLD, SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE);
    send(SCI_SETFOLDFLAGS, SC_FOLDFLAG_LINEAFTER_CONTRACTED);

    // Indicators for the three mark styles and the automatic highlight.
    for (int i = 0; i < 3; ++i) {
        const int indicator = IndicatorMarkFirst + i;
        send(SCI_INDICSETSTYLE, indicator, INDIC_ROUNDBOX);
        send(SCI_INDICSETFORE, indicator, MarkColours[i]);
        send(SCI_INDICSETALPHA, indicator, 100);
        send(SCI_INDICSETOUTLINEALPHA, indicator, 200);
        send(SCI_INDICSETUNDER, indicator, 1);
    }
    // Comparison colours, softer on dark themes.
    const bool dark = theme.dark;
    const struct { int sign; int line; char symbol; QColor back; QColor ink; } kinds[] = {
        {MarkerAddedSign, MarkerAddedLine, '+', dark ? QColor(30, 70, 40) : QColor(214, 245, 214), QColor(30, 150, 60)},
        {MarkerRemovedSign, MarkerRemovedLine, '-', dark ? QColor(85, 35, 38) : QColor(255, 220, 220), QColor(200, 40, 40)},
        {MarkerChangedSign, MarkerChangedLine, '~', dark ? QColor(80, 70, 30) : QColor(255, 243, 196), QColor(190, 130, 0)},
    };
    for (const auto &kind : kinds) {
        send(SCI_MARKERDEFINE, kind.sign, SC_MARK_CHARACTER + kind.symbol);
        send(SCI_MARKERSETFORE, kind.sign, sci(kind.ink));
        send(SCI_MARKERSETBACK, kind.sign, sci(theme.margin));
        send(SCI_MARKERDEFINE, kind.line, SC_MARK_BACKGROUND);
        send(SCI_MARKERSETBACK, kind.line, sci(kind.back));
    }
    send(SCI_INDICSETSTYLE, IndicatorCompareSpan, INDIC_FULLBOX);
    send(SCI_INDICSETFORE, IndicatorCompareSpan, sci(dark ? QColor(200, 160, 40) : QColor(255, 190, 60)));
    send(SCI_INDICSETALPHA, IndicatorCompareSpan, dark ? 90 : 120);
    send(SCI_INDICSETOUTLINEALPHA, IndicatorCompareSpan, 0);
    send(SCI_INDICSETUNDER, IndicatorCompareSpan, 1);

    // Padding lines: an empty band in a neutral colour.
    send(SCI_STYLESETBACK, StylePadding, sci(dark ? theme.background.lighter(130) : QColor(236, 236, 236)));
    send(SCI_STYLESETFORE, StylePadding, sci(theme.lineNumbers));
    send(SCI_ANNOTATIONSETVISIBLE, ANNOTATION_STANDARD);

    send(SCI_INDICSETSTYLE, IndicatorOccurrences, INDIC_ROUNDBOX);
    send(SCI_INDICSETFORE, IndicatorOccurrences, rgb(0, 200, 0));
    send(SCI_INDICSETALPHA, IndicatorOccurrences, 70);
    send(SCI_INDICSETOUTLINEALPHA, IndicatorOccurrences, 160);
    send(SCI_INDICSETUNDER, IndicatorOccurrences, 1);
}

void Editor::updateLineNumberMargin()
{
    if (!lineNumbersVisible) {
        setMarginWidthN(MarginNumbers, 0);
        return;
    }

    const QByteArray sample = "_" + QByteArray::number(qMax<qint64>(999, send(SCI_GETLINECOUNT)));
    const auto width = send(SCI_TEXTWIDTH, STYLE_LINENUMBER, reinterpret_cast<sptr_t>(sample.constData()));
    setMarginTypeN(MarginNumbers, SC_MARGIN_NUMBER);
    setMarginWidthN(MarginNumbers, width + 8);
}

void Editor::setLanguage(const Language *language)
{
    currentLanguage = language ? language : Languages::plainText();

    applyBaseStyle();

    if (currentLanguage->lexer != nullptr) {
        Scintilla::ILexer5 *lexer = CreateLexer(currentLanguage->lexer);
        setILexer(reinterpret_cast<sptr_t>(lexer));

        for (const auto &keywords : currentLanguage->keywords) {
            setKeyWords(keywords.first, keywords.second);
        }
        for (const StyleSpec &spec : currentLanguage->styles) {
            styleSetFore(spec.style, themed(spec.colour));
            send(SCI_STYLESETBOLD, spec.style, spec.bold ? 1 : 0);
            send(SCI_STYLESETITALIC, spec.style, spec.italic ? 1 : 0);
        }

        // Folding is worked out by the lexer, which reads these properties.
        for (const char *property : {"fold", "fold.compact", "fold.comment", "fold.preprocessor", "fold.html", "fold.xml.at.tag.open"}) {
            const char *value = qstrcmp(property, "fold.compact") == 0 ? "0" : "1";
            send(SCI_SETPROPERTY, reinterpret_cast<uptr_t>(property), reinterpret_cast<sptr_t>(value));
        }
    }
    else {
        setILexer(0);
    }

    send(SCI_COLOURISE, 0, -1);
}

// ---------------------------------------------------------------- files

bool Editor::loadFile(const QString &filePath, QString *error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) {
            *error = file.errorString();
        }
        return false;
    }

    const QByteArray bytes = file.readAll();
    file.close();

    // Keep the line endings the file already uses.
    int mode = SC_EOL_LF;
    if (bytes.contains("\r\n")) {
        mode = SC_EOL_CRLF;
    }
    else if (bytes.contains('\r')) {
        mode = SC_EOL_CR;
    }
    send(SCI_SETEOLMODE, mode);

    send(SCI_SETUNDOCOLLECTION, 0);
    send(SCI_CLEARALL);
    send(SCI_APPENDTEXT, bytes.size(), reinterpret_cast<sptr_t>(bytes.constData()));
    send(SCI_SETUNDOCOLLECTION, 1);
    send(SCI_EMPTYUNDOBUFFER);
    send(SCI_SETSAVEPOINT);
    send(SCI_GOTOPOS, 0);

    path = QFileInfo(filePath).absoluteFilePath();
    diskTime = QFileInfo(path).lastModified();
    forcedDirty = false;
    setLanguage(Languages::forFile(path));
    return true;
}

bool Editor::writeCopy(const QString &filePath, QString *error)
{
    // QSaveFile writes to a temporary file and swaps it in, so a failed save
    // never leaves a half written file behind.
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) {
            *error = file.errorString();
        }
        return false;
    }

    const auto length = send(SCI_GETLENGTH);
    const char *text = reinterpret_cast<const char *>(send(SCI_GETCHARACTERPOINTER));
    file.write(text, length);

    if (!file.commit()) {
        if (error) {
            *error = file.errorString();
        }
        return false;
    }
    return true;
}

bool Editor::saveFile(const QString &filePath, QString *error)
{
    if (!writeCopy(filePath, error)) {
        return false;
    }

    send(SCI_SETSAVEPOINT);
    forcedDirty = false;
    setFilePath(filePath);
    diskTime = QFileInfo(path).lastModified();
    return true;
}

void Editor::setFilePath(const QString &filePath)
{
    const QString newPath = QFileInfo(filePath).absoluteFilePath();
    if (newPath != path) {
        path = newPath;
        setLanguage(Languages::forFile(path));
    }
}

QString Editor::title() const
{
    return hasFile() ? QFileInfo(path).fileName() : untitledName;
}

bool Editor::isDirty()
{
    return forcedDirty || send(SCI_GETMODIFY) != 0;
}

bool Editor::isBlankUntitled()
{
    return !hasFile() && !isDirty() && send(SCI_GETLENGTH) == 0;
}

// ---------------------------------------------------------------- status

QString Editor::lineEndingName()
{
    switch (send(SCI_GETEOLMODE)) {
    case SC_EOL_CRLF:
        return QStringLiteral("Windows (CR LF)");
    case SC_EOL_CR:
        return QStringLiteral("Macintosh (CR)");
    default:
        return QStringLiteral("Unix (LF)");
    }
}

QString Editor::eolString()
{
    switch (send(SCI_GETEOLMODE)) {
    case SC_EOL_CRLF:
        return QStringLiteral("\r\n");
    case SC_EOL_CR:
        return QStringLiteral("\r");
    default:
        return QStringLiteral("\n");
    }
}

int Editor::currentLine()
{
    return static_cast<int>(lineFromPosition(send(SCI_GETCURRENTPOS))) + 1;
}

int Editor::currentColumn()
{
    return static_cast<int>(send(SCI_GETCOLUMN, send(SCI_GETCURRENTPOS))) + 1;
}

qint64 Editor::documentLength()
{
    return send(SCI_GETLENGTH);
}

int Editor::lineCount()
{
    return static_cast<int>(send(SCI_GETLINECOUNT));
}

qint64 Editor::selectedCharacters()
{
    qint64 total = 0;
    const auto selections = send(SCI_GETSELECTIONS);
    for (sptr_t i = 0; i < selections; ++i) {
        total += send(SCI_COUNTCHARACTERS, send(SCI_GETSELECTIONNSTART, i), send(SCI_GETSELECTIONNEND, i));
    }
    return total;
}

int Editor::selectedLines()
{
    const auto start = send(SCI_GETSELECTIONSTART);
    const auto end = send(SCI_GETSELECTIONEND);
    if (start == end) {
        return 0;
    }
    return static_cast<int>(lineFromPosition(end) - lineFromPosition(start)) + 1;
}

bool Editor::isOvertype()
{
    return send(SCI_GETOVERTYPE) != 0;
}

// ---------------------------------------------------------------- view

void Editor::setWordWrap(bool on)
{
    setWrapMode(on ? SC_WRAP_WORD : SC_WRAP_NONE);
}

void Editor::setWhitespaceVisible(bool on)
{
    send(SCI_SETVIEWWS, on ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE);
}

void Editor::setLineEndingsVisible(bool on)
{
    send(SCI_SETVIEWEOL, on ? 1 : 0);
}

void Editor::setIndentGuidesVisible(bool on)
{
    send(SCI_SETINDENTATIONGUIDES, on ? SC_IV_LOOKBOTH : SC_IV_NONE);
}

void Editor::setWrapSymbolVisible(bool on)
{
    send(SCI_SETWRAPVISUALFLAGS, on ? SC_WRAPVISUALFLAG_END : SC_WRAPVISUALFLAG_NONE);
}

void Editor::setLineNumbersVisible(bool on)
{
    lineNumbersVisible = on;
    updateLineNumberMargin();
}

// ---------------------------------------------------------------- automatic behaviour

void Editor::onMarginClicked(Scintilla::Position position, int margin)
{
    if (margin == MarginBookmarks || margin == MarginNumbers) {
        const auto line = lineFromPosition(position);
        if (send(SCI_MARKERGET, line) & (1 << MarkerBookmark)) {
            send(SCI_MARKERDELETE, line, MarkerBookmark);
        }
        else {
            send(SCI_MARKERADD, line, MarkerBookmark);
        }
    }
}

void Editor::onCharAdded(int character)
{
    // Carry the indentation of the previous line over to a new one.
    if (character != '\n' && character != '\r') {
        return;
    }
    if (character == '\r' && send(SCI_GETEOLMODE) == SC_EOL_CRLF) {
        return;   // the '\n' that follows will do it
    }

    const auto line = lineFromPosition(send(SCI_GETCURRENTPOS));
    if (line == 0) {
        return;
    }

    const auto indentation = send(SCI_GETLINEINDENTATION, line - 1);
    if (indentation > 0 && send(SCI_GETLINEINDENTATION, line) == 0) {
        send(SCI_SETLINEINDENTATION, line, indentation);
        send(SCI_GOTOPOS, send(SCI_GETLINEINDENTPOSITION, line));
    }
}

void Editor::onUpdateUi()
{
    highlightMatchingBrace();
    highlightOccurrences();
}

void Editor::highlightMatchingBrace()
{
    auto isBrace = [this](sptr_t position) {
        const int c = static_cast<int>(send(SCI_GETCHARAT, position));
        return c == '(' || c == ')' || c == '[' || c == ']' || c == '{' || c == '}';
    };

    auto caret = send(SCI_GETCURRENTPOS);
    sptr_t brace = -1;
    if (caret > 0 && isBrace(caret - 1)) {
        brace = caret - 1;
    }
    else if (isBrace(caret)) {
        brace = caret;
    }

    if (brace < 0) {
        send(SCI_BRACEHIGHLIGHT, -1, -1);
        return;
    }

    const auto match = send(SCI_BRACEMATCH, brace, 0);
    if (match < 0) {
        send(SCI_BRACEBADLIGHT, brace);
    }
    else {
        send(SCI_BRACEHIGHLIGHT, brace, match);
    }
}

void Editor::highlightOccurrences()
{
    send(SCI_SETINDICATORCURRENT, IndicatorOccurrences);
    send(SCI_INDICATORCLEARRANGE, 0, send(SCI_GETLENGTH));

    // Only for a single selection that is exactly one whole word.
    const auto start = send(SCI_GETSELECTIONSTART);
    const auto end = send(SCI_GETSELECTIONEND);
    if (start == end || send(SCI_GETSELECTIONS) != 1) {
        return;
    }
    if (send(SCI_WORDSTARTPOSITION, start, 1) != start || send(SCI_WORDENDPOSITION, start, 1) != end) {
        return;
    }

    const QByteArray word = getSelText();
    if (word.isEmpty() || word.contains('\n')) {
        return;
    }

    const auto length = send(SCI_GETLENGTH);
    sptr_t from = 0;
    while (searchRange(word, from, length, SCFIND_MATCHCASE | SCFIND_WHOLEWORD)) {
        const auto foundStart = send(SCI_GETTARGETSTART);
        const auto foundEnd = send(SCI_GETTARGETEND);
        send(SCI_SETINDICATORCURRENT, IndicatorOccurrences);
        send(SCI_INDICATORFILLRANGE, foundStart, foundEnd - foundStart);
        from = foundEnd;
    }
}

// ---------------------------------------------------------------- lines

void Editor::lineRange(int *first, int *last)
{
    const auto start = send(SCI_GETSELECTIONSTART);
    const auto end = send(SCI_GETSELECTIONEND);

    if (start == end) {
        *first = 0;
        *last = lineCount() - 1;
        return;
    }

    *first = static_cast<int>(lineFromPosition(start));
    *last = static_cast<int>(lineFromPosition(end));

    // A selection that ends at the very start of a line does not include it.
    if (*last > *first && send(SCI_POSITIONFROMLINE, *last) == end) {
        --*last;
    }
}

void Editor::transformLines(const std::function<QStringList(QStringList)> &transform, bool wholeDocumentAlways)
{
    int first = 0;
    int last = lineCount() - 1;
    if (!wholeDocumentAlways) {
        lineRange(&first, &last);
    }

    const auto start = send(SCI_POSITIONFROMLINE, first);
    const auto end = send(SCI_GETLINEENDPOSITION, last);
    const QString eol = eolString();

    const QByteArray original = textRange(start, end);
    const QStringList lines = QString::fromUtf8(original).split(eol);
    const QByteArray result = transform(lines).join(eol).toUtf8();

    if (result == original) {
        return;
    }

    send(SCI_BEGINUNDOACTION);
    send(SCI_SETTARGETRANGE, start, end);
    send(SCI_REPLACETARGET, result.size(), reinterpret_cast<sptr_t>(result.constData()));
    send(SCI_ENDUNDOACTION);
}

void Editor::duplicateLine()
{
    send(SCI_LINEDUPLICATE);
}

void Editor::deleteLine()
{
    send(SCI_LINEDELETE);
}

void Editor::moveLinesUp()
{
    send(SCI_MOVESELECTEDLINESUP);
}

void Editor::moveLinesDown()
{
    send(SCI_MOVESELECTEDLINESDOWN);
}

void Editor::joinLines()
{
    int first = 0;
    int last = 0;
    lineRange(&first, &last);
    if (send(SCI_GETSELECTIONSTART) == send(SCI_GETSELECTIONEND)) {
        // Nothing selected: join the current line with the next one.
        first = currentLine() - 1;
        last = qMin(first + 1, lineCount() - 1);
    }

    send(SCI_BEGINUNDOACTION);
    send(SCI_SETTARGETRANGE, send(SCI_POSITIONFROMLINE, first), send(SCI_GETLINEENDPOSITION, last));
    send(SCI_LINESJOIN);
    send(SCI_ENDUNDOACTION);
}

void Editor::splitLines()
{
    send(SCI_BEGINUNDOACTION);
    send(SCI_TARGETFROMSELECTION);
    send(SCI_LINESSPLIT, 0);
    send(SCI_ENDUNDOACTION);
}

void Editor::sortLines(bool descending, bool caseSensitive)
{
    transformLines([=](QStringList lines) {
        const Qt::CaseSensitivity sensitivity = caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
        std::stable_sort(lines.begin(), lines.end(), [=](const QString &a, const QString &b) {
            const int order = a.compare(b, sensitivity);
            return descending ? order > 0 : order < 0;
        });
        return lines;
    });
}

void Editor::sortLinesByLength(bool descending)
{
    transformLines([=](QStringList lines) {
        std::stable_sort(lines.begin(), lines.end(), [=](const QString &a, const QString &b) {
            return descending ? a.length() > b.length() : a.length() < b.length();
        });
        return lines;
    });
}

void Editor::reverseLines()
{
    transformLines([](QStringList lines) {
        std::reverse(lines.begin(), lines.end());
        return lines;
    });
}

void Editor::removeDuplicateLines()
{
    transformLines([](const QStringList &lines) {
        QStringList unique;
        QSet<QString> seen;
        for (const QString &line : lines) {
            if (!seen.contains(line)) {
                seen.insert(line);
                unique << line;
            }
        }
        return unique;
    });
}

void Editor::removeConsecutiveDuplicateLines()
{
    transformLines([](const QStringList &lines) {
        QStringList result;
        for (const QString &line : lines) {
            if (result.isEmpty() || result.last() != line) {
                result << line;
            }
        }
        return result;
    });
}

void Editor::removeEmptyLines()
{
    transformLines([](const QStringList &lines) {
        QStringList result;
        for (const QString &line : lines) {
            if (!line.isEmpty()) {
                result << line;
            }
        }
        return result;
    });
}

void Editor::trimTrailingSpace()
{
    transformLines([](const QStringList &lines) {
        QStringList result;
        for (QString line : lines) {
            qsizetype end = line.size();
            while (end > 0 && (line.at(end - 1) == QLatin1Char(' ') || line.at(end - 1) == QLatin1Char('\t'))) {
                --end;
            }
            line.truncate(end);
            result << line;
        }
        return result;
    }, true);
}

void Editor::increaseIndent()
{
    send(SCI_TAB);
}

void Editor::decreaseIndent()
{
    send(SCI_BACKTAB);
}

// ---------------------------------------------------------------- text

void Editor::toUpperCase()
{
    send(SCI_UPPERCASE);
}

void Editor::toLowerCase()
{
    send(SCI_LOWERCASE);
}

void Editor::convertLineEndings(int mode)
{
    send(SCI_BEGINUNDOACTION);
    send(SCI_CONVERTEOLS, mode);
    send(SCI_ENDUNDOACTION);
    send(SCI_SETEOLMODE, mode);
}

void Editor::comment()
{
    const Language *language = currentLanguage;
    if (language->lineComment.isEmpty() && language->blockStart.isEmpty()) {
        return;
    }

    transformLines([language](const QStringList &lines) {
        QStringList result;
        for (const QString &line : lines) {
            if (line.trimmed().isEmpty()) {
                result << line;
                continue;
            }
            const qsizetype indent = line.size() - QString(line).remove(QRegularExpression(QStringLiteral("^[ \\t]+"))).size();
            const QString head = line.left(indent);
            const QString body = line.mid(indent);
            if (!language->lineComment.isEmpty()) {
                result << head + language->lineComment + QLatin1Char(' ') + body;
            }
            else {
                result << head + language->blockStart + QLatin1Char(' ') + body + QLatin1Char(' ') + language->blockEnd;
            }
        }
        return result;
    });
}

void Editor::uncomment()
{
    const Language *language = currentLanguage;

    transformLines([language](const QStringList &lines) {
        QStringList result;
        for (const QString &line : lines) {
            const qsizetype indent = line.size() - QString(line).remove(QRegularExpression(QStringLiteral("^[ \\t]+"))).size();
            const QString head = line.left(indent);
            QString body = line.mid(indent);

            if (!language->lineComment.isEmpty() && body.startsWith(language->lineComment)) {
                body.remove(0, language->lineComment.size());
                if (body.startsWith(QLatin1Char(' '))) {
                    body.remove(0, 1);
                }
            }
            else if (!language->blockStart.isEmpty() && body.startsWith(language->blockStart) && body.endsWith(language->blockEnd)) {
                body = body.mid(language->blockStart.size(), body.size() - language->blockStart.size() - language->blockEnd.size());
                if (body.startsWith(QLatin1Char(' '))) {
                    body.remove(0, 1);
                }
                if (body.endsWith(QLatin1Char(' '))) {
                    body.chop(1);
                }
            }
            result << head + body;
        }
        return result;
    });
}

void Editor::toggleComment()
{
    const Language *language = currentLanguage;
    if (language->lineComment.isEmpty() && language->blockStart.isEmpty()) {
        return;
    }

    // If every non blank line in the range is already commented, uncomment;
    // otherwise comment them all, so a mixed block ends up consistent.
    int first = 0;
    int last = 0;
    lineRange(&first, &last);
    if (send(SCI_GETSELECTIONSTART) == send(SCI_GETSELECTIONEND)) {
        first = last = currentLine() - 1;
    }

    const QString marker = language->lineComment.isEmpty() ? language->blockStart : language->lineComment;
    bool allCommented = true;
    for (int line = first; line <= last; ++line) {
        const QString text = QString::fromUtf8(getLine(line)).trimmed();
        if (!text.isEmpty() && !text.startsWith(marker)) {
            allCommented = false;
            break;
        }
    }

    // The single line case works on the current line only.
    const auto start = send(SCI_GETSELECTIONSTART);
    const auto end = send(SCI_GETSELECTIONEND);
    if (start == end) {
        send(SCI_SETSEL, send(SCI_POSITIONFROMLINE, first), send(SCI_GETLINEENDPOSITION, first));
    }

    if (allCommented) {
        uncomment();
    }
    else {
        comment();
    }

    if (start == end) {
        send(SCI_GOTOPOS, send(SCI_GETLINEENDPOSITION, first));
    }
}

void Editor::replaceSelectionWith(const std::function<QByteArray(const QByteArray &)> &transform)
{
    if (send(SCI_GETSELECTIONSTART) == send(SCI_GETSELECTIONEND)) {
        return;
    }

    const QByteArray selected = getSelText();
    const QByteArray result = transform(selected);
    if (result == selected) {
        return;
    }

    const auto start = send(SCI_GETSELECTIONSTART);
    send(SCI_REPLACESEL, 0, reinterpret_cast<sptr_t>(result.constData()));
    send(SCI_SETSEL, start, start + result.size());
}

void Editor::base64Encode()
{
    replaceSelectionWith([](const QByteArray &text) { return text.toBase64(); });
}

void Editor::base64Decode()
{
    replaceSelectionWith([](const QByteArray &text) {
        const auto decoded = QByteArray::fromBase64Encoding(text.trimmed(), QByteArray::AbortOnBase64DecodingErrors);
        return decoded ? *decoded : text;
    });
}

void Editor::urlEncode()
{
    replaceSelectionWith([](const QByteArray &text) { return QUrl::toPercentEncoding(QString::fromUtf8(text)); });
}

void Editor::urlDecode()
{
    replaceSelectionWith([](const QByteArray &text) { return QByteArray::fromPercentEncoding(text); });
}

// ---------------------------------------------------------------- navigation

void Editor::goToLine(int line)
{
    const int target = qBound(0, line - 1, lineCount() - 1);
    send(SCI_ENSUREVISIBLEENFORCEPOLICY, target);
    send(SCI_GOTOLINE, target);
    send(SCI_VERTICALCENTRECARET);
}

void Editor::selectNextInstance()
{
    send(SCI_TARGETWHOLEDOCUMENT);
    send(SCI_SETSEARCHFLAGS, SCFIND_MATCHCASE);

    if (send(SCI_GETSELECTIONEMPTY)) {
        // First press selects the word under the caret.
        const auto caret = send(SCI_GETCURRENTPOS);
        send(SCI_SETSEL, send(SCI_WORDSTARTPOSITION, caret, 1), send(SCI_WORDENDPOSITION, caret, 1));
        return;
    }
    send(SCI_MULTIPLESELECTADDNEXT);
}

QString Editor::wordOrSelection()
{
    if (!send(SCI_GETSELECTIONEMPTY)) {
        return QString::fromUtf8(getSelText());
    }
    const auto caret = send(SCI_GETCURRENTPOS);
    return QString::fromUtf8(textRange(send(SCI_WORDSTARTPOSITION, caret, 1), send(SCI_WORDENDPOSITION, caret, 1)));
}

// ---------------------------------------------------------------- search

bool Editor::searchRange(const QByteArray &needle, sptr_t from, sptr_t to, int flags)
{
    send(SCI_SETSEARCHFLAGS, flags);
    send(SCI_SETTARGETRANGE, from, to);
    return send(SCI_SEARCHINTARGET, needle.size(), reinterpret_cast<sptr_t>(needle.constData())) >= 0;
}

int Editor::searchFlags(bool matchCase, bool wholeWord, bool regex)
{
    return (matchCase ? SCFIND_MATCHCASE : 0)
         | (wholeWord ? SCFIND_WHOLEWORD : 0)
         | (regex ? SCFIND_REGEXP | SCFIND_CXX11REGEX : 0);
}

bool Editor::find(const QString &text, bool forward, int flags, bool wrap)
{
    if (text.isEmpty()) {
        return false;
    }

    const QByteArray needle = text.toUtf8();
    const auto length = send(SCI_GETLENGTH);

    // Search from the edge of the selection, so repeating the search moves on,
    // and wrap around the document once.
    const auto anchor = forward ? send(SCI_GETSELECTIONEND) : send(SCI_GETSELECTIONSTART);
    bool found = forward ? searchRange(needle, anchor, length, flags) : searchRange(needle, anchor, 0, flags);
    if (!found && wrap) {
        found = forward ? searchRange(needle, 0, anchor, flags) : searchRange(needle, length, anchor, flags);
    }
    if (!found) {
        return false;
    }

    const auto start = send(SCI_GETTARGETSTART);
    const auto end = send(SCI_GETTARGETEND);
    send(SCI_ENSUREVISIBLEENFORCEPOLICY, lineFromPosition(start));
    send(SCI_SETSEL, start, end);
    send(SCI_SCROLLCARET);
    return true;
}

bool Editor::replaceCurrent(const QString &text, const QString &replacement, int flags, bool wrap)
{
    // Replace the selection only if it is itself a match, then move on.
    const auto start = send(SCI_GETSELECTIONSTART);
    const auto end = send(SCI_GETSELECTIONEND);

    if (start != end && searchRange(text.toUtf8(), start, end, flags)
        && send(SCI_GETTARGETSTART) == start && send(SCI_GETTARGETEND) == end) {
        const QByteArray with = replacement.toUtf8();
        const int message = (flags & SCFIND_REGEXP) ? SCI_REPLACETARGETRE : SCI_REPLACETARGET;
        send(message, with.size(), reinterpret_cast<sptr_t>(with.constData()));
        const auto after = send(SCI_GETTARGETEND);
        send(SCI_SETSEL, after, after);
    }
    return find(text, true, flags, wrap);
}

int Editor::replaceAll(const QString &text, const QString &replacement, int flags, bool selectionOnly)
{
    if (text.isEmpty()) {
        return 0;
    }

    const QByteArray needle = text.toUtf8();
    const QByteArray with = replacement.toUtf8();
    const int message = (flags & SCFIND_REGEXP) ? SCI_REPLACETARGETRE : SCI_REPLACETARGET;

    sptr_t from = 0;
    sptr_t to = send(SCI_GETLENGTH);
    if (selectionOnly && !send(SCI_GETSELECTIONEMPTY)) {
        from = send(SCI_GETSELECTIONSTART);
        to = send(SCI_GETSELECTIONEND);
    }

    int count = 0;
    send(SCI_BEGINUNDOACTION);
    while (from <= to && searchRange(needle, from, to, flags)) {
        const auto matchStart = send(SCI_GETTARGETSTART);
        const auto matchEnd = send(SCI_GETTARGETEND);
        const auto replaced = send(message, with.size(), reinterpret_cast<sptr_t>(with.constData()));
        to += replaced - (matchEnd - matchStart);
        from = matchStart + replaced;
        if (matchEnd == matchStart) {
            ++from;   // an empty match must not repeat forever
        }
        ++count;
    }
    send(SCI_ENDUNDOACTION);
    return count;
}

int Editor::countMatches(const QString &text, int flags)
{
    if (text.isEmpty()) {
        return 0;
    }

    const QByteArray needle = text.toUtf8();
    const auto length = send(SCI_GETLENGTH);
    int count = 0;
    sptr_t from = 0;
    while (from <= length && searchRange(needle, from, length, flags)) {
        const auto start = send(SCI_GETTARGETSTART);
        const auto end = send(SCI_GETTARGETEND);
        from = end > start ? end : end + 1;
        ++count;
    }
    return count;
}

int Editor::markMatches(const QString &text, int flags, int style, bool bookmarkLines)
{
    if (text.isEmpty()) {
        return 0;
    }

    const QByteArray needle = text.toUtf8();
    const auto length = send(SCI_GETLENGTH);
    int count = 0;
    sptr_t from = 0;
    while (from <= length && searchRange(needle, from, length, flags)) {
        const auto start = send(SCI_GETTARGETSTART);
        const auto end = send(SCI_GETTARGETEND);
        if (style >= 1 && style <= 3 && end > start) {
            send(SCI_SETINDICATORCURRENT, IndicatorMarkFirst + style - 1);
            send(SCI_INDICATORFILLRANGE, start, end - start);
        }
        if (bookmarkLines) {
            send(SCI_MARKERADD, lineFromPosition(start), MarkerBookmark);
        }
        from = end > start ? end : end + 1;
        ++count;
    }
    return count;
}

// ---------------------------------------------------------------- export

void Editor::exportRange(sptr_t *start, sptr_t *end, bool selectionOnly)
{
    *start = 0;
    *end = send(SCI_GETLENGTH);
    if (selectionOnly && !send(SCI_GETSELECTIONEMPTY)) {
        *start = send(SCI_GETSELECTIONSTART);
        *end = send(SCI_GETSELECTIONEND);
    }
    send(SCI_COLOURISE, 0, -1);
}

namespace
{

QString cssColour(sptr_t colour)
{
    return QStringLiteral("#%1%2%3")
        .arg(colour & 0xFF, 2, 16, QLatin1Char('0'))
        .arg((colour >> 8) & 0xFF, 2, 16, QLatin1Char('0'))
        .arg((colour >> 16) & 0xFF, 2, 16, QLatin1Char('0'));
}

} // namespace

QString Editor::toHtml(bool selectionOnly)
{
    sptr_t start = 0;
    sptr_t end = 0;
    exportRange(&start, &end, selectionOnly);

    QString body;
    sptr_t position = start;
    while (position < end) {
        // A run of characters that share one style becomes one span.
        const int style = static_cast<int>(send(SCI_GETSTYLEAT, position));
        sptr_t runEnd = position + 1;
        while (runEnd < end && send(SCI_GETSTYLEAT, runEnd) == style) {
            ++runEnd;
        }

        QString text = QString::fromUtf8(textRange(position, runEnd)).toHtmlEscaped();
        text.replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace(QLatin1Char('\r'), QLatin1Char('\n'));
        text.replace(QLatin1Char('\t'), QString(send(SCI_GETTABWIDTH), QLatin1Char(' ')));

        QString css = QStringLiteral("color:%1;").arg(cssColour(send(SCI_STYLEGETFORE, style)));
        if (send(SCI_STYLEGETBOLD, style)) {
            css += QStringLiteral("font-weight:bold;");
        }
        if (send(SCI_STYLEGETITALIC, style)) {
            css += QStringLiteral("font-style:italic;");
        }
        body += QStringLiteral("<span style=\"%1\">%2</span>").arg(css, text);
        position = runEnd;
    }

    return QStringLiteral(
        "<!DOCTYPE html>\n<html>\n<head>\n<meta charset=\"utf-8\">\n<title>%1</title>\n</head>\n"
        "<body style=\"background:#ffffff;\">\n"
        "<pre style=\"font-family:%2,monospace;font-size:%3pt;\">%4</pre>\n</body>\n</html>\n")
        .arg(title().toHtmlEscaped(), QString::fromLatin1(EditorFont))
        .arg(fontSize)
        .arg(body);
}

QByteArray Editor::toRtf(bool selectionOnly)
{
    sptr_t start = 0;
    sptr_t end = 0;
    exportRange(&start, &end, selectionOnly);

    QList<sptr_t> colours;
    QByteArray body;
    sptr_t position = start;

    while (position < end) {
        const int style = static_cast<int>(send(SCI_GETSTYLEAT, position));
        sptr_t runEnd = position + 1;
        while (runEnd < end && send(SCI_GETSTYLEAT, runEnd) == style) {
            ++runEnd;
        }

        const sptr_t colour = send(SCI_STYLEGETFORE, style);
        qsizetype index = colours.indexOf(colour);
        if (index < 0) {
            colours << colour;
            index = colours.size() - 1;
        }

        const bool bold = send(SCI_STYLEGETBOLD, style) != 0;
        const bool italic = send(SCI_STYLEGETITALIC, style) != 0;
        body += "{\\cf" + QByteArray::number(index + 1) + (bold ? "\\b" : "") + (italic ? "\\i" : "") + " ";

        const QString text = QString::fromUtf8(textRange(position, runEnd));
        for (int i = 0; i < text.size(); ++i) {
            const QChar c = text.at(i);
            if (c == QLatin1Char('\r')) {
                if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('\n')) {
                    continue;
                }
                body += "\\par\n";
            }
            else if (c == QLatin1Char('\n')) {
                body += "\\par\n";
            }
            else if (c == QLatin1Char('\t')) {
                body += "\\tab ";
            }
            else if (c == QLatin1Char('\\') || c == QLatin1Char('{') || c == QLatin1Char('}')) {
                body += '\\';
                body += c.toLatin1();
            }
            else if (c.unicode() < 128) {
                body += c.toLatin1();
            }
            else {
                // RTF wants a signed 16 bit number for each UTF-16 unit.
                body += "\\u" + QByteArray::number(static_cast<qint16>(c.unicode())) + "?";
            }
        }
        body += "}";
        position = runEnd;
    }

    QByteArray table = "{\\colortbl ;";
    for (const sptr_t colour : colours) {
        table += "\\red" + QByteArray::number(colour & 0xFF)
               + "\\green" + QByteArray::number((colour >> 8) & 0xFF)
               + "\\blue" + QByteArray::number((colour >> 16) & 0xFF) + ";";
    }
    table += "}";

    return "{\\rtf1\\ansi\\deff0{\\fonttbl{\\f0\\fmodern " + QByteArray(EditorFont) + ";}}"
         + table + "\\f0\\fs" + QByteArray::number(fontSize * 2) + " " + body + "}";
}

// ---------------------------------------------------------------- column editing

void Editor::insertInColumn(const QString &text)
{
    const QByteArray bytes = text.toUtf8();
    const auto startLine = lineFromPosition(send(SCI_GETSELECTIONSTART));
    const auto endLine = lineFromPosition(send(SCI_GETSELECTIONEND));
    const auto column = send(SCI_GETCOLUMN, send(SCI_GETSELECTIONSTART));

    send(SCI_BEGINUNDOACTION);
    for (auto line = startLine; line <= endLine; ++line) {
        const auto lineEnd = send(SCI_GETLINEENDPOSITION, line);
        if (send(SCI_GETCOLUMN, lineEnd) < column) {
            // Pad short lines with spaces up to the column.
            const QByteArray padding(column - send(SCI_GETCOLUMN, lineEnd), ' ');
            send(SCI_INSERTTEXT, lineEnd, reinterpret_cast<sptr_t>(padding.constData()));
        }
        const auto at = send(SCI_FINDCOLUMN, line, column);
        send(SCI_INSERTTEXT, at, reinterpret_cast<sptr_t>(bytes.constData()));
    }
    send(SCI_ENDUNDOACTION);
}

void Editor::insertNumbersInColumn(qint64 first, qint64 step, bool leadingZeros)
{
    const auto startLine = lineFromPosition(send(SCI_GETSELECTIONSTART));
    const auto endLine = lineFromPosition(send(SCI_GETSELECTIONEND));
    const auto column = send(SCI_GETCOLUMN, send(SCI_GETSELECTIONSTART));
    const qint64 last = first + step * (endLine - startLine);
    const int width = static_cast<int>(qMax(QString::number(first).size(), QString::number(last).size()));

    send(SCI_BEGINUNDOACTION);
    qint64 value = first;
    for (auto line = startLine; line <= endLine; ++line, value += step) {
        const QByteArray number = (leadingZeros
            ? QStringLiteral("%1").arg(value, width, 10, QLatin1Char('0'))
            : QStringLiteral("%1").arg(value, width)).toUtf8();
        const auto lineEnd = send(SCI_GETLINEENDPOSITION, line);
        if (send(SCI_GETCOLUMN, lineEnd) < column) {
            const QByteArray padding(column - send(SCI_GETCOLUMN, lineEnd), ' ');
            send(SCI_INSERTTEXT, lineEnd, reinterpret_cast<sptr_t>(padding.constData()));
        }
        const auto at = send(SCI_FINDCOLUMN, line, column);
        send(SCI_INSERTTEXT, at, reinterpret_cast<sptr_t>(number.constData()));
    }
    send(SCI_ENDUNDOACTION);
}

// ---------------------------------------------------------------- preferences

void Editor::setIndentation(int width, bool tabs)
{
    setTabWidth(width);
    setUseTabs(tabs);
    send(SCI_SETINDENT, 0);
}

void Editor::setFontSize(int points)
{
    fontSize = points;
    setLanguage(currentLanguage);
}

// ---------------------------------------------------------------- bookmarks

void Editor::toggleBookmark()
{
    const auto line = currentLine() - 1;
    if (send(SCI_MARKERGET, line) & (1 << MarkerBookmark)) {
        send(SCI_MARKERDELETE, line, MarkerBookmark);
    }
    else {
        send(SCI_MARKERADD, line, MarkerBookmark);
    }
}

void Editor::nextBookmark()
{
    const int mask = 1 << MarkerBookmark;
    auto line = send(SCI_MARKERNEXT, currentLine(), mask);
    if (line < 0) {
        line = send(SCI_MARKERNEXT, 0, mask);
    }
    if (line >= 0) {
        goToLine(static_cast<int>(line) + 1);
    }
}

void Editor::previousBookmark()
{
    const int mask = 1 << MarkerBookmark;
    auto line = send(SCI_MARKERPREVIOUS, currentLine() - 2, mask);
    if (line < 0) {
        line = send(SCI_MARKERPREVIOUS, lineCount() - 1, mask);
    }
    if (line >= 0) {
        goToLine(static_cast<int>(line) + 1);
    }
}

void Editor::clearBookmarks()
{
    send(SCI_MARKERDELETEALL, MarkerBookmark);
}

void Editor::invertBookmarks()
{
    for (int line = 0; line < lineCount(); ++line) {
        if (send(SCI_MARKERGET, line) & (1 << MarkerBookmark)) {
            send(SCI_MARKERDELETE, line, MarkerBookmark);
        }
        else {
            send(SCI_MARKERADD, line, MarkerBookmark);
        }
    }
}

QString Editor::bookmarkedText()
{
    QStringList lines;
    for (int line = 0; line < lineCount(); ++line) {
        if (send(SCI_MARKERGET, line) & (1 << MarkerBookmark)) {
            lines << QString::fromUtf8(textRange(send(SCI_POSITIONFROMLINE, line), send(SCI_GETLINEENDPOSITION, line)));
        }
    }
    return lines.isEmpty() ? QString() : lines.join(eolString()) + eolString();
}

void Editor::deleteBookmarkedLines()
{
    send(SCI_BEGINUNDOACTION);
    // Bottom up, so deleting a line does not move the ones still to visit.
    for (int line = lineCount() - 1; line >= 0; --line) {
        if (send(SCI_MARKERGET, line) & (1 << MarkerBookmark)) {
            const auto start = send(SCI_POSITIONFROMLINE, line);
            const auto end = send(SCI_POSITIONFROMLINE, line + 1);
            const auto stop = end > start ? end : send(SCI_GETLENGTH);
            send(SCI_DELETERANGE, start, stop - start);
        }
    }
    send(SCI_ENDUNDOACTION);
}

// ---------------------------------------------------------------- marks

void Editor::markAllOccurrences(int style)
{
    const QString text = wordOrSelection();
    if (text.isEmpty() || style < 1 || style > 3) {
        return;
    }

    const QByteArray needle = text.toUtf8();
    const int indicator = IndicatorMarkFirst + style - 1;
    const auto length = send(SCI_GETLENGTH);
    sptr_t from = 0;

    while (searchRange(needle, from, length, SCFIND_MATCHCASE)) {
        const auto start = send(SCI_GETTARGETSTART);
        const auto end = send(SCI_GETTARGETEND);
        send(SCI_SETINDICATORCURRENT, indicator);
        send(SCI_INDICATORFILLRANGE, start, end - start);
        from = end;
    }
}

void Editor::clearMarks(int style)
{
    send(SCI_SETINDICATORCURRENT, IndicatorMarkFirst + style - 1);
    send(SCI_INDICATORCLEARRANGE, 0, send(SCI_GETLENGTH));
}

void Editor::clearAllMarks()
{
    for (int style = 1; style <= 3; ++style) {
        clearMarks(style);
    }
}

// ---------------------------------------------------------------- folding

void Editor::foldAll()
{
    send(SCI_FOLDALL, SC_FOLDACTION_CONTRACT);
}

void Editor::unfoldAll()
{
    send(SCI_FOLDALL, SC_FOLDACTION_EXPAND);
}

void Editor::foldLevel(int level, bool fold)
{
    send(SCI_COLOURISE, 0, -1);   // the fold levels come from the lexer

    for (int line = 0; line < lineCount(); ++line) {
        const auto value = send(SCI_GETFOLDLEVEL, line);
        if (!(value & SC_FOLDLEVELHEADERFLAG)) {
            continue;
        }
        const int depth = static_cast<int>((value & SC_FOLDLEVELNUMBERMASK) - SC_FOLDLEVELBASE) + 1;
        if (depth == level) {
            send(SCI_FOLDLINE, line, fold ? SC_FOLDACTION_CONTRACT : SC_FOLDACTION_EXPAND);
        }
    }
}

void Editor::toggleOvertype()
{
    send(SCI_EDITTOGGLEOVERTYPE);
}

// ---------------------------------------------------------------- comparison

void Editor::clearCompare()
{
    for (const int marker : {MarkerAddedSign, MarkerRemovedSign, MarkerChangedSign,
                             MarkerAddedLine, MarkerRemovedLine, MarkerChangedLine}) {
        send(SCI_MARKERDELETEALL, marker);
    }
    send(SCI_SETINDICATORCURRENT, IndicatorCompareSpan);
    send(SCI_INDICATORCLEARRANGE, 0, send(SCI_GETLENGTH));
    send(SCI_ANNOTATIONCLEARALL);
    send(SCI_SETCARETLINEFRAME, 0);
    compareShown = false;
}

void Editor::markCompareLine(int line, LineKind kind)
{
    if (!compareShown) {
        // A frame instead of a filled line, so the comparison colours show through.
        send(SCI_SETCARETLINEFRAME, 2);
    }
    compareShown = true;
    switch (kind) {
    case LineKind::Added:
        send(SCI_MARKERADD, line, MarkerAddedSign);
        send(SCI_MARKERADD, line, MarkerAddedLine);
        break;
    case LineKind::Removed:
        send(SCI_MARKERADD, line, MarkerRemovedSign);
        send(SCI_MARKERADD, line, MarkerRemovedLine);
        break;
    case LineKind::Changed:
        send(SCI_MARKERADD, line, MarkerChangedSign);
        send(SCI_MARKERADD, line, MarkerChangedLine);
        break;
    case LineKind::Same:
        break;
    }
}

void Editor::addComparePadding(int underLine, int lines)
{
    if (lines <= 0) {
        return;
    }
    compareShown = true;
    QByteArray text(" ");
    for (int i = 1; i < lines; ++i) {
        text += "\n ";
    }
    send(SCI_ANNOTATIONSETTEXT, underLine, reinterpret_cast<sptr_t>(text.constData()));
    send(SCI_ANNOTATIONSETSTYLE, underLine, StylePadding);
}

void Editor::markCompareSpan(int line, int start, int end)
{
    if (end <= start) {
        return;
    }
    const auto from = send(SCI_POSITIONFROMLINE, line) + start;
    send(SCI_SETINDICATORCURRENT, IndicatorCompareSpan);
    send(SCI_INDICATORFILLRANGE, from, end - start);
}
