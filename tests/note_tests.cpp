// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QMimeData>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "Compare.h"
#include "Editor.h"
#include "Languages.h"
#include "Themes.h"
#include "MainWindow.h"
#include "FindInFiles.h"
#include <QToolBar>
#include <QTreeWidget>
#include <QLabel>
#include <QListWidget>
#include "Scintilla.h"

namespace
{

QString text(Editor &e)
{
    return QString::fromUtf8(e.getText(e.documentLength() + 1));
}

void setText(Editor &e, const QString &t)
{
    e.setText(t.toUtf8().constData());
    e.setSel(0, 0);
}

QString readFile(const QString &path)
{
    QFile f(path);
    f.open(QIODevice::ReadOnly);
    return QString::fromUtf8(f.readAll());
}

void writeFile(const QString &path, const QByteArray &bytes)
{
    QFile f(path);
    f.open(QIODevice::WriteOnly);
    f.write(bytes);
}

} // namespace

class NoteTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("NotePlusPlusTests"));
        QCoreApplication::setApplicationName(QStringLiteral("NotePlusPlusTests"));
        QSettings().clear();
    }

    // ------------------------------------------------ lines
    void sortAndUnique()
    {
        Editor e;
        setText(e, "pear\nApple\nbanana\napple\nbanana");
        e.sortLines(false, true);
        QCOMPARE(text(e), QString("Apple\napple\nbanana\nbanana\npear"));
        e.sortLines(true, false);
        QCOMPARE(text(e), QString("pear\nbanana\nbanana\nApple\napple"));
        e.removeConsecutiveDuplicateLines();
        QCOMPARE(text(e), QString("pear\nbanana\nApple\napple"));
        setText(e, "a\nb\na\nc\nb");
        e.removeDuplicateLines();
        QCOMPARE(text(e), QString("a\nb\nc"));
        setText(e, "ccc\na\nbb");
        e.sortLinesByLength(false);
        QCOMPARE(text(e), QString("a\nbb\nccc"));
        e.reverseLines();
        QCOMPARE(text(e), QString("ccc\nbb\na"));
        e.undo();
        QCOMPARE(text(e), QString("a\nbb\nccc"));
    }

    void sortOnlySelection()
    {
        Editor e;
        setText(e, "z\nc\nb\na\ny");
        e.setSel(e.positionFromLine(1), e.positionFromLine(4));   // lines c, b, a
        e.sortLines(false, true);
        QCOMPARE(text(e), QString("z\na\nb\nc\ny"));
    }

    void emptyLinesAndTrailingSpace()
    {
        Editor e;
        setText(e, "\na  \n\n\nb\t\n\n");
        e.removeEmptyLines();
        QCOMPARE(text(e), QString("a  \nb\t"));
        e.trimTrailingSpace();
        QCOMPARE(text(e), QString("a\nb"));
    }

    void crlfLines()
    {
        Editor e;
        e.send(SCI_SETEOLMODE, SC_EOL_CRLF);
        setText(e, "b\r\na\r\nc");
        e.sortLines(false, true);
        QCOMPARE(text(e), QString("a\r\nb\r\nc"));
        e.convertLineEndings(SC_EOL_LF);
        QCOMPARE(text(e), QString("a\nb\nc"));
        QCOMPARE(e.lineEndingName(), QString("Unix (LF)"));
    }

    void duplicateJoinMove()
    {
        Editor e;
        setText(e, "one\ntwo");
        e.duplicateLine();
        QCOMPARE(text(e), QString("one\none\ntwo"));
        setText(e, "one\ntwo\nthree");
        e.joinLines();
        QCOMPARE(text(e), QString("one two\nthree"));
        setText(e, "one\ntwo");
        e.gotoLine(1);
        e.moveLinesUp();
        QCOMPARE(text(e), QString("two\none"));
    }

    // ------------------------------------------------ comments
    void comments()
    {
        Editor e;
        e.setLanguage(Languages::byName("Python"));
        setText(e, "def f():\n    return 1");
        e.setSel(0, e.documentLength());
        e.toggleComment();
        QCOMPARE(text(e), QString("# def f():\n    # return 1"));
        e.setSel(0, e.documentLength());
        e.toggleComment();
        QCOMPARE(text(e), QString("def f():\n    return 1"));

        e.setLanguage(Languages::byName("C / C++"));
        setText(e, "int a;\nint b;");
        e.gotoLine(1);
        e.toggleComment();
        QCOMPARE(text(e), QString("int a;\n// int b;"));
        e.uncomment();
        QCOMPARE(text(e), QString("int a;\nint b;"));

        e.setLanguage(Languages::byName("CSS"));
        setText(e, "a { }");
        e.comment();
        QCOMPARE(text(e), QString("/* a { } */"));
        e.uncomment();
        QCOMPARE(text(e), QString("a { }"));
    }

    // ------------------------------------------------ search
    void findReplace()
    {
        Editor e;
        setText(e, "cat Cat cat concat");
        const int plain = Editor::searchFlags(false, false, false);
        QCOMPARE(e.countMatches("cat", plain), 4);
        QCOMPARE(e.countMatches("cat", Editor::searchFlags(true, false, false)), 3);
        QCOMPARE(e.countMatches("cat", Editor::searchFlags(false, true, false)), 3);

        QVERIFY(e.find("cat", true, plain));
        QCOMPARE(e.selectionStart(), 0);
        QVERIFY(e.find("cat", true, plain));
        QCOMPARE(e.selectionStart(), 4);
        QVERIFY(e.find("cat", false, plain));
        QCOMPARE(e.selectionStart(), 0);
        QVERIFY(e.find("cat", false, plain));   // wraps to the end
        QCOMPARE(e.selectionStart(), 15);
        QVERIFY(!e.find("dog", true, plain));

        e.setSel(0, 0);
        QVERIFY(e.find("cat", true, plain));
        e.replaceCurrent("cat", "dog", plain);
        QCOMPARE(text(e), QString("dog Cat cat concat"));

        QCOMPARE(e.replaceAll("cat", "x", Editor::searchFlags(true, true, false)), 1);
        QCOMPARE(text(e), QString("dog Cat x concat"));
    }

    void regexReplace()
    {
        Editor e;
        setText(e, "a1 b22 c333");
        QCOMPARE(e.replaceAll("([a-z])(\\d+)", "\\2\\1", Editor::searchFlags(true, false, true)), 3);
        QCOMPARE(text(e), QString("1a 22b 333c"));
        setText(e, "x\ny\nz");
        QCOMPARE(e.replaceAll("^", "> ", Editor::searchFlags(true, false, true)), 3);
        QCOMPARE(text(e), QString("> x\n> y\n> z"));
    }

    void replaceInSelection()
    {
        Editor e;
        setText(e, "aaa aaa aaa");
        e.setSel(4, 7);
        QCOMPARE(e.replaceAll("a", "b", 0, true), 3);
        QCOMPARE(text(e), QString("aaa bbb aaa"));
    }

    // ------------------------------------------------ bookmarks and marks
    void bookmarks()
    {
        Editor e;
        setText(e, "keep 1\ndrop\nkeep 2\ndrop");
        QCOMPARE(e.markMatches("keep", 0, 0, true), 2);
        QCOMPARE(e.bookmarkedText(), QString("keep 1\nkeep 2\n"));
        e.invertBookmarks();
        e.deleteBookmarkedLines();
        QCOMPARE(text(e), QString("keep 1\nkeep 2\n"));
        e.clearBookmarks();
        QCOMPARE(e.bookmarkedText(), QString());
        e.gotoLine(0);
        e.toggleBookmark();
        e.gotoLine(1);
        e.nextBookmark();
        QCOMPARE(e.currentLine(), 1);
    }

    // ------------------------------------------------ text conversions
    void conversions()
    {
        Editor e;
        setText(e, "Hello World");
        e.setSel(0, e.documentLength());
        e.base64Encode();
        QCOMPARE(text(e), QString("SGVsbG8gV29ybGQ="));
        e.base64Decode();
        QCOMPARE(text(e), QString("Hello World"));
        e.setSel(0, e.documentLength());
        e.urlEncode();
        QCOMPARE(text(e), QString("Hello%20World"));
        e.urlDecode();
        QCOMPARE(text(e), QString("Hello World"));
        e.setSel(0, e.documentLength());
        e.toUpperCase();
        QCOMPARE(text(e), QString("HELLO WORLD"));
        setText(e, "not base64 !!");
        e.setSel(0, e.documentLength());
        e.base64Decode();
        QCOMPARE(text(e), QString("not base64 !!"));
    }

    void columnMode()
    {
        Editor e;
        setText(e, "ab\nab\nab");
        e.setSel(1, e.positionFromLine(2) + 1);
        e.insertInColumn("|");
        QCOMPARE(text(e), QString("a|b\na|b\na|b"));
        setText(e, "x\nx\nx");
        e.setSel(0, e.positionFromLine(2));
        e.insertNumbersInColumn(8, 1, true);
        QCOMPARE(text(e), QString("08x\n09x\n10x"));
    }

    // ------------------------------------------------ export
    void exportFormats()
    {
        Editor e;
        e.setLanguage(Languages::byName("Python"));
        setText(e, "def f(): # <x>");
        const QString html = e.toHtml(false);
        QVERIFY(html.contains("&lt;x&gt;"));
        QVERIFY(html.contains("font-weight:bold"));
        const QByteArray rtf = e.toRtf(false);
        QVERIFY(rtf.startsWith("{\\rtf1"));
        QVERIFY(rtf.contains("\\colortbl"));
        QVERIFY(rtf.endsWith("}"));
    }

    // ------------------------------------------------ files
    void loadAndSaveKeepEndings()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("crlf.txt");
        writeFile(path, "uno\r\ndos\r\n");
        Editor e;
        QString error;
        QVERIFY(e.loadFile(path, &error));
        QCOMPARE(e.lineEndingName(), QString("Windows (CR LF)"));
        QVERIFY(!e.isDirty());
        e.appendText(3, "tre");
        QVERIFY(e.isDirty());
        QVERIFY(e.saveFile(path, &error));
        QVERIFY(!e.isDirty());
        QCOMPARE(readFile(path), QString("uno\r\ndos\r\ntre"));
        QCOMPARE(e.language()->name, QString("Plain Text"));

        const QString py = dir.filePath("x.py");
        writeFile(py, "print(1)\n");
        QVERIFY(e.loadFile(py, &error));
        QCOMPARE(e.language()->name, QString("Python"));
    }

    // ------------------------------------------------ the window
    void sessionKeepsUnsavedWork()
    {
        QTemporaryDir dir;
        const QString saved = dir.filePath("saved.txt");
        const QString edited = dir.filePath("edited.txt");
        writeFile(saved, "saved text\n");
        writeFile(edited, "original\n");

        {
            MainWindow window;
            window.restoreSession();
            Editor *a = window.openFile(saved);
            Editor *b = window.openFile(edited);
            QVERIFY(a && b && a != b);
            b->appendText(7, " edited");

            // A brand new untitled document with text in it.
            QAction *newAction = nullptr;
            for (QAction *action : window.findChildren<QAction *>()) {
                if (action->text() == "New") {
                    newAction = action;
                }
            }
            QVERIFY(newAction);
            newAction->trigger();
            Editor *untitled = nullptr;
            for (Editor *e : window.findChildren<Editor *>()) {
                if (!e->hasFile()) {
                    untitled = e;
                }
            }
            QVERIFY(untitled && !untitled->hasFile());
            untitled->setText("scratch notes");
            window.close();
        }

        // The files on disk are untouched...
        QCOMPARE(readFile(edited), QString("original\n"));

        // ...and everything comes back, unsaved work included.
        MainWindow window;
        window.restoreSession();
        QList<Editor *> all = window.findChildren<Editor *>();
        QCOMPARE(all.size(), 3);
        QStringList texts;
        int dirty = 0;
        for (Editor *e : all) {
            texts << text(*e);
            dirty += e->isDirty() ? 1 : 0;
        }
        QVERIFY(texts.contains("saved text\n"));
        QVERIFY(texts.contains("original\n edited"));
        QVERIFY(texts.contains("scratch notes"));
        QCOMPARE(dirty, 2);
    }

    void findInFiles()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("sub");
        writeFile(dir.filePath("a.txt"), "hola mundo\nnada\nHola otra vez hola\n");
        writeFile(dir.filePath("sub/b.py"), "print('hola')\n");
        writeFile(dir.filePath("c.bin"), QByteArray("hola\0\0binario", 14));

        SearchResultsDock dock;
        FileSearch search;
        search.text = "hola";
        search.folder = dir.path();
        dock.run(search);
        auto *tree = dock.findChild<QTreeWidget *>();
        QCOMPARE(tree->topLevelItemCount(), 2);   // the binary file is skipped
        QVERIFY(dock.findChild<QLabel *>()->text().contains("4 hits in 2 files"));

        search.matchCase = true;
        search.patterns = {"*.txt"};
        dock.run(search);
        QCOMPARE(tree->topLevelItemCount(), 1);
        QVERIFY(dock.findChild<QLabel *>()->text().contains("2 hits in 1 files"));

        search.subfolders = true;
        search.patterns = {};
        search.regex = true;
        search.text = "print\\(.*\\)";
        dock.run(search);
        QCOMPARE(tree->topLevelItemCount(), 1);
    }

    void toolBarIsCustomizable()
    {
        QSettings().clear();
        {
            MainWindow window;
            auto *bar = window.findChild<QToolBar *>("mainToolBar");
            QVERIFY(bar);
            int buttons = 0;
            for (QAction *a : bar->actions()) {
                buttons += a->isSeparator() ? 0 : 1;
                QVERIFY2(a->isSeparator() || !a->icon().isNull(), qPrintable(a->objectName()));
            }
            QCOMPARE(buttons, 18);   // every default id resolved to a command

            // Find in Files can be added and has its own icon.
            QAction *findInFiles = window.findChild<QAction *>("FindinFiles");
            QVERIFY(findInFiles && !findInFiles->icon().isNull());
            QSettings().setValue("toolbar/items", QStringList{"New", "|", "FindinFiles", "GotoLine"});
        }
        MainWindow window;
        auto *bar = window.findChild<QToolBar *>("mainToolBar");
        QStringList names;
        for (QAction *a : bar->actions()) {
            names << (a->isSeparator() ? QString("|") : a->objectName());
        }
        QCOMPARE(names, (QStringList{"New", "|", "FindinFiles", "GotoLine"}));
        QSettings().clear();
    }

    void themes()
    {
        QVERIFY(Themes::all().size() >= 8);
        for (const Theme &t : Themes::all()) {
            for (const QColor &c : {t.background, t.foreground, t.caret, t.caretLine, t.selection, t.lineNumbers,
                                    t.margin, t.foldMargin, t.indentGuide, t.braceMatch, t.whitespace, t.comment,
                                    t.keyword, t.type, t.string, t.number, t.op, t.preprocessor, t.attribute,
                                    t.removed, t.chrome, t.chromeText, t.tab, t.tabText, t.accent, t.border}) {
                QVERIFY2(c.isValid(), qPrintable(t.name));
            }
            // Text must stand out from the background.
            QVERIFY2(qAbs(t.foreground.lightness() - t.background.lightness()) > 120, qPrintable(t.name));
        }

        Editor e;
        e.setLanguage(Languages::byName("Python"));
        Themes::setCurrent("Midnight");
        e.setLanguage(e.language());
        const auto back = e.send(SCI_STYLEGETBACK, STYLE_DEFAULT);
        QCOMPARE(QColor(back & 0xFF, (back >> 8) & 0xFF, (back >> 16) & 0xFF), Themes::byName("Midnight").background);
        Themes::setCurrent("Classic");
    }

    void themeCategories()
    {
        Theme theme;
        QString error;
        QVERIFY(Themes::fromJson(R"({"name": "Arcade Test", "category": "Retro Games", "dark": true, "colors": {}})", &theme, &error));
        QCOMPARE(theme.category, QStringLiteral("Retro Games"));
        QCOMPARE(theme.section(), QStringLiteral("Retro Games"));
        QVERIFY(Themes::toJson(theme).contains("Retro Games"));
        QVERIFY(Themes::fromJson(R"({"name": "Plain Dark", "dark": true})", &theme, &error));
        QVERIFY(theme.category.isEmpty());
        QCOMPARE(theme.section(), QStringLiteral("Dark"));

        // Every theme shipped in themes/ is valid and has a unique name.
        QStringList names;
        for (const QFileInfo &file : QDir(QStringLiteral(NOTE_SOURCE_DIR "/themes")).entryInfoList({QStringLiteral("*.json")})) {
            QFile input(file.filePath());
            QVERIFY(input.open(QIODevice::ReadOnly));
            QVERIFY2(Themes::fromJson(input.readAll(), &theme, &error), qPrintable(file.fileName() + QStringLiteral(": ") + error));
            QVERIFY2(!names.contains(theme.name), qPrintable(theme.name));
            names << theme.name;
        }
        QVERIFY(names.size() >= 20);
    }

    void themeMenuList()
    {
        MainWindow window;
        auto *list = window.findChild<QListWidget *>(QStringLiteral("themeList"));
        QVERIFY(list != nullptr);
        QVERIFY(list->count() >= 10);   // the built-in themes and their section titles
        QVERIFY(list->height() <= 440);   // long lists scroll inside the menu
        QListWidgetItem *target = nullptr;
        for (int i = 0; i < list->count(); ++i) {
            if (list->item(i)->text() == QStringLiteral("Midnight")) {
                target = list->item(i);
            }
        }
        QVERIFY(target != nullptr);
        emit list->itemClicked(target);
        QCoreApplication::processEvents();
        QCOMPARE(Themes::current().name, QStringLiteral("Midnight"));
        // The rebuilt list puts the check mark on the new theme.
        list = window.findChild<QListWidget *>(QStringLiteral("themeList"));
        QVERIFY(list != nullptr);
        Themes::setCurrent(QStringLiteral("Classic"));
    }

    void doubleClickEmptyTabStripOpensNewTab()
    {
        MainWindow window;
        window.resize(900, 500);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        for (QAction *action : window.findChildren<QAction *>()) {
            if (action->objectName() == QStringLiteral("New")) {
                action->trigger();
                break;
            }
        }
        QTabWidget *tabs = nullptr;
        for (QTabWidget *candidate : window.findChildren<QTabWidget *>()) {
            if (candidate->isVisible() && candidate->count() > 0) {
                tabs = candidate;
                break;
            }
        }
        QVERIFY(tabs != nullptr);
        const int before = tabs->count();
        const QRect bar = tabs->tabBar()->geometry();
        QVERIFY(bar.right() < tabs->width() - 50);   // there is empty strip to click on
        // Qt delivers a double click as press, release, double click, release.
        const QPoint empty(tabs->width() - 30, bar.center().y());
        QTest::mouseDClick(tabs, Qt::LeftButton, Qt::NoModifier, empty);
        QCOMPARE(tabs->count(), before + 1);
        // And on the tab bar itself, past the last tab, as before.
        const QPoint onBar(tabs->tabBar()->width() - 2, tabs->tabBar()->height() / 2);
        if (tabs->tabBar()->tabAt(onBar) < 0) {
            QTest::mouseDClick(tabs->tabBar(), Qt::LeftButton, Qt::NoModifier, onBar);
            QCOMPARE(tabs->count(), before + 2);
        }
    }

    void compareLines()
    {
        auto split = [](const char *text) { return QByteArray(text).split('\n'); };

        QVERIFY(Compare::lines(split("a\nb\nc"), split("a\nb\nc"), {}).identical());

        // a changed into B, b removed, d added at the end.
        const CompareResult r = Compare::lines(split("a\nb\nc"), split("B\nc\nd"), {});
        QCOMPARE(r.changed, 1);
        QCOMPARE(r.removed, 1);
        QCOMPARE(r.added, 1);
        QCOMPARE(r.left[0], LineKind::Changed);
        QCOMPARE(r.left[1], LineKind::Removed);
        QCOMPARE(r.left[2], LineKind::Same);
        QCOMPARE(r.right[2], LineKind::Added);
        QCOMPARE(r.blocks.size(), 2);

        // Padding keeps both sides the same height.
        const CompareResult p = Compare::lines(split("1\n2\n3\n4\n5"), split("1\n5"), {});
        QCOMPARE(p.removed, 3);
        QCOMPARE(p.rightPadding[0], 3);
        int leftHeight = static_cast<int>(p.left.size()) + p.leftTopPadding;
        int rightHeight = static_cast<int>(p.right.size()) + p.rightTopPadding;
        for (int n : p.leftPadding) leftHeight += n;
        for (int n : p.rightPadding) rightHeight += n;
        QCOMPARE(leftHeight, rightHeight);

        // Inserted at the very top: the padding goes above the first line.
        const CompareResult top = Compare::lines(split("x"), split("new\nx"), {});
        QCOMPARE(top.added, 1);
        QCOMPARE(top.leftTopPadding, 1);

        int sa = 0, ea = 0, sb = 0, eb = 0;
        Compare::changedSpan("price = 10;", "price = 250;", &sa, &ea, &sb, &eb);
        QCOMPARE(sa, 8);
        QCOMPARE(ea, 9);
        QCOMPARE(sb, 8);
        QCOMPARE(eb, 10);

        // A larger check: matches go forward on both sides and really are equal.
        QVector<quint64> a, b;
        for (int i = 0; i < 400; ++i) { a << (i * 7919) % 13; b << (i * 104729) % 11; }
        const auto m = Compare::matches(a, b);
        QVERIFY(m.size() > 50);
        for (int i = 0; i < m.size(); ++i) {
            QCOMPARE(a[m[i].first], b[m[i].second]);
            if (i > 0) {
                QVERIFY(m[i].first > m[i - 1].first);
                QVERIFY(m[i].second > m[i - 1].second);
            }
        }
    }

    void compareOptions()
    {
        auto split = [](const char *text) { return QByteArray(text).split('\n'); };
        CompareOptions o;
        QVERIFY(!Compare::lines(split("int  x = 1;"), split("int x=1;"), o).identical());
        o.ignoreWhitespace = true;
        QVERIFY(Compare::lines(split("int  x = 1;"), split("int x=1;"), o).identical());
        o = {};
        o.ignoreCase = true;
        QVERIFY(Compare::lines(split("SELECT 1"), split("select 1"), o).identical());
        o = {};
        o.ignoreEmptyLines = true;
        QVERIFY(Compare::lines(split("a\n\nb"), split("a\nb\n"), o).identical());
    }

    void compareInTheWindow()
    {
        MainWindow window;
        QTemporaryDir dir;
        const QString one = dir.filePath(QStringLiteral("one.txt"));
        const QString two = dir.filePath(QStringLiteral("two.txt"));
        QFile f1(one); QVERIFY(f1.open(QIODevice::WriteOnly)); f1.write("alpha\nbeta\ngamma\n"); f1.close();
        QFile f2(two); QVERIFY(f2.open(QIODevice::WriteOnly)); f2.write("alpha\nBETA\ngamma\ndelta\n"); f2.close();
        window.openFile(one);
        window.openFile(two);
        QAction *compare = nullptr;
        QAction *clear = nullptr;
        for (QAction *action : window.findChildren<QAction *>()) {
            if (action->text() == QStringLiteral("Compare")) compare = action;
            if (action->text() == QStringLiteral("Clear Compare")) clear = action;
        }
        QVERIFY(compare && clear);
        compare->trigger();
        Editor *left = nullptr, *right = nullptr;
        for (Editor *e : window.findChildren<Editor *>()) {
            if (e->title() == QStringLiteral("one.txt")) left = e;
            if (e->title() == QStringLiteral("two.txt")) right = e;
        }
        QVERIFY(left && right);
        QVERIFY(left->hasCompareMarks());
        QVERIFY(right->hasCompareMarks());
        QVERIFY(right->send(SCI_MARKERGET, 1) != 0);   // BETA changed
        QVERIFY(right->send(SCI_MARKERGET, 3) != 0);   // delta added
        QCOMPARE(right->send(SCI_MARKERGET, 0), 0);    // alpha the same
        QVERIFY(left->send(SCI_ANNOTATIONGETLINES, 2) > 0);   // room for delta on the left
        clear->trigger();
        QVERIFY(!left->hasCompareMarks());
        QCOMPARE(right->send(SCI_MARKERGET, 1), 0);
    }

    void themeFiles()
    {
        // Every theme in the repository's themes folder must load.
        const QString folder = QStringLiteral(NOTE_SOURCE_DIR "/themes");
        QVERIFY(QDir(folder).entryList({"*.json"}).size() >= 2);
        const QStringList problems = Themes::loadFolders({folder});
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join("; ")));
        QCOMPARE(Themes::byName("Sunset").name, QString("Sunset"));
        QVERIFY(Themes::byName("Sunset").dark);
        QCOMPARE(Themes::byName("Lavender").accent, QColor("#7c5cff"));
        for (const Theme &t : Themes::all()) {
            QVERIFY2(qAbs(t.foreground.lightness() - t.background.lightness()) > 120, qPrintable(t.name));
        }

        // A short theme borrows the missing colours, a broken one is refused,
        // and export then import gives the same theme back.
        Theme small;
        QString error;
        QVERIFY(Themes::fromJson(R"({"name":"Tiny","dark":true,"colors":{"background":"#000000"}})", &small, &error));
        QCOMPARE(small.background, QColor("#000000"));
        QCOMPARE(small.keyword, Themes::byName("Charcoal").keyword);
        Theme broken;
        QVERIFY(!Themes::fromJson(R"({"name":"Bad","colors":{"keyword":"not a colour"}})", &broken, &error));
        QVERIFY(!Themes::fromJson(R"({"colors":{}})", &broken, &error));
        QVERIFY(!Themes::fromJson("not json", &broken, &error));
        Theme again;
        QVERIFY(Themes::fromJson(Themes::toJson(Themes::byName("Ocean")), &again, &error));
        QCOMPARE(again.selection, Themes::byName("Ocean").selection);
        QCOMPARE(again.op, Themes::byName("Ocean").op);

        Themes::loadFolders({});
        QCOMPARE(Themes::byName("Sunset").name, QString("Classic"));   // gone again
    }

    void openingTheSameFileTwiceReusesTheTab()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("one.txt");
        writeFile(path, "1");
        QSettings().clear();
        MainWindow window;
        window.restoreSession();
        Editor *first = window.openFile(path);
        Editor *second = window.openFile(path);
        QCOMPARE(first, second);
        QCOMPARE(window.findChildren<Editor *>().size(), 1);   // the blank tab was reused
        QVERIFY(!first->isDirty());
        const QString other = dir.filePath("two.json");
        writeFile(other, "{}");
        Editor *third = window.openFile(other);
        QVERIFY2(!third->isDirty(), "a file opened in a new tab must not look unsaved");
    }
};

QTEST_MAIN(NoteTests)
#include "note_tests.moc"
