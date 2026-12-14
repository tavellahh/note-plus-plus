#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QMimeData>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "Editor.h"
#include "Languages.h"
#include "Themes.h"
#include "MainWindow.h"
#include "FindInFiles.h"
#include <QToolBar>
#include <QTreeWidget>
#include <QLabel>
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
