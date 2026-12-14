// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

// Generates the pictures in docs/screenshots.
//
//   cmake -S . -B build -DNOTE_TESTS=ON && cmake --build build
//   ./build/tests/note_screenshots docs/screenshots
//
// It copies the sample project in tests/demo to /tmp/note-demo, opens it in a
// real window (the window shows up on screen for a few seconds) and saves each
// picture with a macOS style frame around it. Settings go to a separate
// "NoteScreenshots" domain, so the user's own Note++ settings are not touched.

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDirIterator>
#include <QDockWidget>
#include <QFile>
#include <QLocale>
#include <QStyleHints>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <QSplitter>
#include <QTabWidget>
#include <QTest>
#include <QToolBar>
#include <QTreeView>
#include <QFileSystemModel>
#include <cstdio>

#include "Editor.h"
#include "FindInFiles.h"
#include "FindReplaceDialog.h"
#include "MainWindow.h"
#include "Themes.h"
#include "ToolBarDialog.h"

namespace
{

const QString DemoFolder = QStringLiteral("/tmp/note-demo");
QString outputFolder;
QStringList written;

void copyDemo()
{
    QDir(DemoFolder).removeRecursively();
    const QDir source(QStringLiteral(NOTE_SOURCE_DIR "/tests/demo"));
    QDirIterator it(source.path(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next();
        const QString target = DemoFolder + QLatin1Char('/') + source.relativeFilePath(file);
        QDir().mkpath(QFileInfo(target).absolutePath());
        QFile::copy(file, target);
    }
}

// The picture of a widget inside a window frame with a title bar, the three
// buttons and a soft shadow, on a transparent background.
QImage framed(QWidget *widget, const QString &title, const QColor &bar, const QColor &barText)
{
    const QPixmap content = widget->grab();
    const qreal dpr = content.devicePixelRatio();
    const QSizeF size = QSizeF(content.size()) / dpr;

    const qreal titleHeight = 28;
    const qreal margin = 36;
    const qreal radius = 10;
    const QRectF window(margin, margin - 8, size.width(), size.height() + titleHeight);

    QImage image(QSize(int((size.width() + margin * 2) * dpr), int((size.height() + titleHeight + margin * 2) * dpr)),
                 QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(dpr);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);

    // Shadow: a stack of faint rounded rectangles, growing outwards.
    for (int i = 28; i > 0; --i) {
        QColor shade(0, 0, 0, 2);
        painter.setPen(Qt::NoPen);
        painter.setBrush(shade);
        painter.drawRoundedRect(window.adjusted(-i, -i + 10, i, i + 10), radius + i, radius + i);
    }

    QPainterPath outline;
    outline.addRoundedRect(window, radius, radius);
    painter.save();
    painter.setClipPath(outline);
    painter.fillRect(window, bar);
    painter.drawPixmap(QPointF(window.left(), window.top() + titleHeight), content);

    // Traffic lights and the title.
    const QColor lights[] = {QColor("#ff5f57"), QColor("#febc2e"), QColor("#28c840")};
    for (int i = 0; i < 3; ++i) {
        painter.setBrush(lights[i]);
        painter.setPen(QPen(lights[i].darker(115), 0.6));
        painter.drawEllipse(QPointF(window.left() + 16 + i * 20, window.top() + titleHeight / 2), 6, 6);
    }
    QFont font = painter.font();
    font.setPointSizeF(12.5);
    font.setWeight(QFont::DemiBold);
    painter.setFont(font);
    painter.setPen(barText);
    painter.drawText(QRectF(window.left() + 80, window.top(), window.width() - 160, titleHeight), Qt::AlignCenter, title);
    painter.restore();

    painter.setPen(QPen(QColor(0, 0, 0, 60), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(window.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
    return image;
}

void save(const QImage &image, const QString &name)
{
    const QString path = QDir(outputFolder).filePath(name);
    if (image.save(path)) {
        written << path;
    }
    else {
        fprintf(stderr, "could not write %s\n", qPrintable(path));
    }
}

void shoot(MainWindow &window, const QString &name)
{
    QTest::qWait(250);
    const Theme &theme = Themes::current();
    QString title = window.windowTitle();
    title.remove(QStringLiteral("[*]"));
    save(framed(&window, title, theme.chrome, theme.chromeText), name);
}

void useTheme(MainWindow &window, const QString &name)
{
    for (QAction *action : window.findChildren<QAction *>()) {
        auto *menu = qobject_cast<QMenu *>(action->parent());
        if (action->isCheckable() && action->text() == name && menu && menu->title() == QObject::tr("Theme")) {
            action->trigger();
            QTest::qWait(150);
            return;
        }
    }
    fprintf(stderr, "theme %s not found\n", qPrintable(name));
}

QAction *command(MainWindow &window, const char *id)
{
    return window.findChild<QAction *>(QString::fromLatin1(id));
}

QString slug(const QString &name)
{
    return name.toLower().replace(QLatin1Char(' '), QLatin1Char('-'));
}

} // namespace

// The window is real and on screen while the pictures are taken: anything
// typed or clicked on the computer meanwhile would end up in them. Real
// (spontaneous) input is dropped; the generator drives the app itself.
class IgnoreUserInput : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->spontaneous()) {
            switch (event->type()) {
            case QEvent::KeyPress:
            case QEvent::KeyRelease:
            case QEvent::ShortcutOverride:
            case QEvent::InputMethod:
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
            case QEvent::MouseMove:
            case QEvent::Wheel:
                return true;
            default:
                break;
            }
        }
        return QObject::eventFilter(watched, event);
    }
};

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
    QApplication app(argc, argv);
    IgnoreUserInput ignoreUserInput;
    app.installEventFilter(&ignoreUserInput);
    // Pictures for an English page, in the light look the app ships with.
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
    QCoreApplication::setOrganizationName(QStringLiteral("Tavella"));
    QCoreApplication::setApplicationName(QStringLiteral("NoteScreenshots"));
    QSettings().clear();

    outputFolder = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("screenshots");
    QDir().mkpath(outputFolder);
    copyDemo();

    // The themes in the repository, as if the user had imported them.
    QDir(Themes::userFolder()).removeRecursively();
    QDir().mkpath(Themes::userFolder());
    for (const QFileInfo &file : QDir(QStringLiteral(NOTE_SOURCE_DIR "/themes")).entryInfoList({QStringLiteral("*.json")})) {
        QFile::copy(file.filePath(), QDir(Themes::userFolder()).filePath(file.fileName()));
    }

    MainWindow window;
    window.restoreSession();
    window.resize(1180, 720);
    window.move(80, 60);
    window.show();
    QTest::qWait(400);

    // --demo: frames for the animated picture in the README (themes, then a
    // comparison), with how long each one stays, for ffmpeg's concat format.
    if (QCoreApplication::arguments().contains(QStringLiteral("--demo"))) {
        window.resize(980, 600);
        for (const char *file : {"README.md", "config.json", "src/server.js", "src/inventory.py"}) {
            window.openFile(DemoFolder + QLatin1Char('/') + QLatin1String(file));
        }
        for (Editor *editor : window.findChildren<Editor *>()) {
            if (editor->title() == QStringLiteral("inventory.py")) {
                editor->goToLine(8);
                editor->setFirstVisibleLine(0);
            }
        }
        QString list;
        int frame = 0;
        auto still = [&](double seconds) {
            const QString name = QStringLiteral("frame-%1.png").arg(frame++, 3, 10, QLatin1Char('0'));
            shoot(window, name);
            list += QStringLiteral("file '%1'\nduration %2\n").arg(name).arg(seconds);
        };
        for (const char *name : {"Classic", "Midnight", "Outrun Neon", "Final Fight", "Ninja Turtles",
                                 "Super Mario Bros", "Game Boy", "Matrix", "Commodore 64", "Pac-Man"}) {
            useTheme(window, QString::fromLatin1(name));
            still(1.1);
        }

        useTheme(window, QStringLiteral("Classic"));
        command(window, "CloseAll")->trigger();
        {
            QFile current(DemoFolder + QStringLiteral("/src/inventory.py"));
            current.open(QIODevice::ReadOnly);
            QByteArray old = current.readAll();
            old.replace("    tags: list[str] = field(default_factory=list)\n", "");
            old.replace("threshold: int = 5", "threshold: int = 3");
            old.replace("        # TODO: let callers choose the sort order\n", "");
            old.replace("duplicate SKU", "SKU already exists");
            old.replace("    def value(self) -> Decimal:", "    def total(self) -> Decimal:");
            QDir().mkpath(QStringLiteral("/tmp/note-demo-previous"));
            QFile previous(QStringLiteral("/tmp/note-demo-previous/inventory.py"));
            previous.open(QIODevice::WriteOnly);
            previous.write(old);
        }
        window.openFile(QStringLiteral("/tmp/note-demo-previous/inventory.py"));
        window.openFile(DemoFolder + QStringLiteral("/src/inventory.py"));
        still(1.2);   // the two files, before comparing
        command(window, "Compare")->trigger();
        QTest::qWait(300);
        still(1.6);
        for (int i = 0; i < 3; ++i) {
            command(window, "NextDifference")->trigger();
            still(1.1);
        }
        list += QStringLiteral("file 'frame-%1.png'\n").arg(frame - 1, 3, 10, QLatin1Char('0'));   // concat needs the last one twice
        QFile listFile(QDir(outputFolder).filePath(QStringLiteral("frames.txt")));
        listFile.open(QIODevice::WriteOnly);
        listFile.write(list.toUtf8());
        command(window, "ClearCompare")->trigger();
        QDir(QStringLiteral("/tmp/note-demo-previous")).removeRecursively();
        QSettings().clear();
        QDir(Themes::userFolder()).removeRecursively();
        return 0;
    }

    // 1. The main picture: the project open as a workspace, several tabs.
    window.openFile(DemoFolder);
    for (const char *file : {"README.md", "config.json", "styles.css", "src/stock.rs", "src/server.js", "src/inventory.py"}) {
        window.openFile(DemoFolder + QLatin1Char('/') + QLatin1String(file));
    }
    auto *workspace = window.findChild<QDockWidget *>(QStringLiteral("Workspace"));
    auto *tree = workspace->findChild<QTreeView *>();
    auto *model = tree ? qobject_cast<QFileSystemModel *>(tree->model()) : nullptr;
    if (model != nullptr) {
        QTest::qWait(400);
        tree->expand(model->index(DemoFolder + QStringLiteral("/src")));
        tree->setCurrentIndex(model->index(DemoFolder + QStringLiteral("/src/inventory.py")));
    }
    if (auto *dock = window.findChild<QDockWidget *>(QStringLiteral("Workspace"))) {
        window.resizeDocks({dock}, {210}, Qt::Horizontal);
    }
    for (Editor *editor : window.findChildren<Editor *>()) {
        if (editor->title() == QStringLiteral("inventory.py")) {
            editor->goToLine(28);
            editor->setFirstVisibleLine(0);
        }
    }
    shoot(window, QStringLiteral("hero.png"));

    // 2. Every theme on the same file, without the side panel.
    window.findChild<QDockWidget *>(QStringLiteral("Workspace"))->hide();
    window.resize(980, 600);
    QTest::qWait(200);
    // A few themes as a sample; the README shows the theme menu for the rest.
    // Pass --all-themes to render every one (to check a new theme, not for the repo).
    QStringList themeNames = {QStringLiteral("Classic"), QStringLiteral("Midnight"),
                              QStringLiteral("Outrun Neon"), QStringLiteral("Final Fight")};
    if (QCoreApplication::arguments().contains(QStringLiteral("--all-themes"))) {
        themeNames.clear();
        for (const Theme &theme : Themes::all()) {
            themeNames << theme.name;
        }
    }
    for (const QString &name : themeNames) {
        useTheme(window, name);
        shoot(window, QStringLiteral("theme-%1.png").arg(slug(name)));
    }

    // 3. Find in Files, with the results under the text.
    useTheme(window, QStringLiteral("Charcoal"));
    window.resize(1180, 720);
    FileSearch search;
    search.text = QStringLiteral("TODO");
    search.folder = DemoFolder;
    auto *results = window.findChild<SearchResultsDock *>();
    results->run(search);
    window.resizeDocks({results}, {190}, Qt::Vertical);
    shoot(window, QStringLiteral("find-in-files.png"));
    results->hide();

    // 4. Two files side by side.
    useTheme(window, QStringLiteral("Paper"));
    command(window, "CloseAll")->trigger();
    window.openFile(DemoFolder + QStringLiteral("/src/inventory.py"));
    window.openFile(DemoFolder + QStringLiteral("/src/server.js"));
    command(window, "SplitHorizontal")->trigger();
    for (Editor *editor : window.findChildren<Editor *>()) {
        if (editor->title() == QStringLiteral("inventory.py")) {
            editor->goToLine(28);
            editor->setFirstVisibleLine(0);
        }
    }
    if (auto *splitter = window.findChild<QSplitter *>()) {
        splitter->setSizes({1, 1});
    }
    shoot(window, QStringLiteral("split-view.png"));

    // 5. Dialogs, in the light theme.
    useTheme(window, QStringLiteral("Classic"));
    auto *find = window.findChild<FindReplaceDialog *>();
    find->open(FindReplaceDialog::Mode::Replace, QStringLiteral("stock"));
    QTest::qWait(300);
    save(framed(find, find->windowTitle(), QColor("#ececec"), QColor("#303030")), QStringLiteral("find-replace.png"));
    find->hide();

    QList<QAction *> commands;
    for (QAction *action : window.findChildren<QAction *>()) {
        if (!action->objectName().isEmpty() && !action->objectName().startsWith(QStringLiteral("qt_"))
            && !action->text().isEmpty() && !action->icon().isNull()) {
            commands << action;
        }
    }
    QStringList current;
    for (QAction *action : window.findChild<QToolBar *>(QStringLiteral("mainToolBar"))->actions()) {
        current << (action->isSeparator() ? QStringLiteral("|") : action->objectName());
    }
    ToolBarDialog customize(commands, current, current, &window);
    customize.show();
    QTest::qWait(300);
    save(framed(&customize, customize.windowTitle(), QColor("#ececec"), QColor("#303030")), QStringLiteral("customize-toolbar.png"));
    customize.hide();

    // 6. Comparing an older version of a file with the current one.
    useTheme(window, QStringLiteral("Classic"));
    command(window, "CloseAll")->trigger();
    {
        QFile current(DemoFolder + QStringLiteral("/src/inventory.py"));
        current.open(QIODevice::ReadOnly);
        QByteArray old = current.readAll();
        old.replace("    tags: list[str] = field(default_factory=list)\n", "");
        old.replace("threshold: int = 5", "threshold: int = 3");
        old.replace("        # TODO: let callers choose the sort order\n", "");
        old.replace("duplicate SKU", "SKU already exists");
        old.replace("    def value(self) -> Decimal:", "    def total(self) -> Decimal:");
        QDir().mkpath(QStringLiteral("/tmp/note-demo-previous"));
        QFile previous(QStringLiteral("/tmp/note-demo-previous/inventory.py"));
        previous.open(QIODevice::WriteOnly);
        previous.write(old);
    }
    window.openFile(QStringLiteral("/tmp/note-demo-previous/inventory.py"));
    window.openFile(DemoFolder + QStringLiteral("/src/inventory.py"));
    command(window, "Compare")->trigger();
    QTest::qWait(300);
    shoot(window, QStringLiteral("compare.png"));
    command(window, "ClearCompare")->trigger();
    QDir(QStringLiteral("/tmp/note-demo-previous")).removeRecursively();

    // 7. The theme menu, with its sections and scrolling.
    useTheme(window, QStringLiteral("Classic"));
    for (QMenu *menu : window.findChildren<QMenu *>()) {
        if (menu->title() == QStringLiteral("&Theme") || menu->title() == QStringLiteral("Theme")) {
            emit menu->aboutToShow();
            menu->popup(window.mapToGlobal(QPoint(300, 60)));
            QTest::qWait(400);
            save(menu->grab().toImage(), QStringLiteral("theme-menu.png"));
            menu->hide();
        }
    }

    QSettings().clear();
    QDir(Themes::userFolder()).removeRecursively();
    for (const QString &path : std::as_const(written)) {
        printf("%s\n", qPrintable(path));
    }
    return 0;
}
