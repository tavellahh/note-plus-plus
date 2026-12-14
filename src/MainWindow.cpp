// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "MainWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QInputDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPrintDialog>
#include <QPrinter>
#include <QProcess>
#include <QSaveFile>
#include <QScreen>
#include <QWidgetAction>
#include <QListWidget>
#include <QSettings>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTextDocument>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include "Alerts.h"
#include "Compare.h"
#include "ColumnDialog.h"
#include "Editor.h"
#include "FindBar.h"
#include "FindInFiles.h"
#include "FindReplaceDialog.h"
#include "Icons.h"
#include "Languages.h"
#include "Scintilla.h"
#include "Themes.h"
#include "ToolBarDialog.h"

// A status bar label that reacts to a click (the INS / OVR field).
class ClickableLabel : public QLabel
{
public:
    using QLabel::QLabel;
    std::function<void()> onClick;

protected:
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (onClick && event->button() == Qt::LeftButton) {
            onClick();
        }
    }
};

namespace
{

const QColor SavedColour(40, 110, 220);

// Tool bar colours, in the spirit of the classic Windows editors: green to
// create, amber to open, blue to save, red to close.
QIcon toolIcon(const QString &name)
{
    struct Look { const char *name; QColor stroke; QColor fill; };
    static const Look looks[] = {
        {"file-plus",       QColor(30, 140, 60),  QColor(255, 255, 255)},
        {"folder-open",     QColor(190, 120, 0),  QColor(255, 205, 80)},
        {"save",            QColor(30, 90, 190),  QColor(120, 170, 240)},
        {"save-all",        QColor(30, 90, 190),  QColor(120, 170, 240)},
        {"x",               QColor(200, 40, 40),  QColor()},
        {"circle-x",        QColor(200, 40, 40),  QColor(255, 200, 200)},
        {"scissors",        QColor(90, 90, 110),  QColor()},
        {"copy",            QColor(60, 100, 160), QColor(255, 255, 255)},
        {"clipboard-paste", QColor(140, 90, 40),  QColor(240, 215, 170)},
        {"undo-2",          QColor(40, 140, 70),  QColor()},
        {"redo-2",          QColor(40, 140, 70),  QColor()},
        {"search",          QColor(50, 50, 60),   QColor(200, 225, 255)},
        {"replace",         QColor(30, 90, 190),  QColor()},
        {"zoom-in",         QColor(30, 120, 160), QColor(210, 235, 250)},
        {"zoom-out",        QColor(30, 120, 160), QColor(210, 235, 250)},
        {"wrap-text",       QColor(30, 90, 190),  QColor()},
        {"pilcrow",         QColor(30, 90, 190),  QColor()},
        {"indent-increase", QColor(30, 90, 190),  QColor()},
        {"folder-search",   QColor(190, 120, 0),  QColor(255, 205, 80)},
        {"printer",         QColor(70, 70, 80),   QColor(225, 225, 230)},
        {"arrow-down-to-line", QColor(30, 90, 190), QColor()},
        {"hash",            QColor(40, 140, 70),  QColor()},
        {"maximize",        QColor(70, 70, 80),   QColor()},
        {"columns-2",       QColor(30, 90, 190),  QColor(210, 228, 250)},
        {"folder-tree",     QColor(190, 120, 0),  QColor()},
        {"arrow-down-a-z",  QColor(30, 90, 190),  QColor()},
        {"copy-plus",       QColor(40, 140, 70),  QColor(255, 255, 255)},
        {"text-select",     QColor(30, 90, 190),  QColor()},
        {"list-x",          QColor(200, 40, 40),  QColor()},
        {"highlighter",     QColor(200, 150, 0),  QColor(255, 235, 120)},
        {"bookmark",        QColor(30, 90, 190),  QColor(120, 170, 240)},
        {"git-compare",     QColor(120, 60, 190), QColor()},
        {"arrow-down",      QColor(120, 60, 190), QColor()},
        {"arrow-up",        QColor(120, 60, 190), QColor()},
        {"circle-slash",    QColor(120, 60, 190), QColor()},
    };
    const bool dark = Themes::current().dark;
    for (const Look &look : looks) {
        if (name == QLatin1String(look.name)) {
            if (!dark) {
                return Icons::get(name, look.stroke, look.fill);
            }
            // On a dark tool bar the lines need to be light enough to see, and
            // the fills dimmer so they do not glare.
            QColor stroke = look.stroke;
            if (stroke.lightness() < 150) {
                stroke = QColor::fromHsl(stroke.hslHue(), qMin(stroke.hslSaturation(), 200), 170);
            }
            QColor fill = look.fill;
            if (fill.isValid()) {
                fill.setAlphaF(0.35);
            }
            return Icons::get(name, stroke, fill);
        }
    }
    return Icons::get(name, dark ? QColor(200, 200, 200) : QColor());
}
const QColor UnsavedColour(220, 40, 40);
const int MaxRecent = 15;

// The cross on each tab's close button: grey, red while the mouse is on it.
QIcon closeCrossIcon()
{
    static QIcon icon;
    if (!icon.isNull()) {
        return icon;
    }

    auto draw = [](const QColor &colour) {
        const int side = 14;
        QPixmap pixmap(side * 2, side * 2);
        pixmap.setDevicePixelRatio(2.0);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(colour, 1.4, Qt::SolidLine, Qt::RoundCap));
        const qreal margin = side * 0.28;
        painter.drawLine(QPointF(margin, margin), QPointF(side - margin, side - margin));
        painter.drawLine(QPointF(side - margin, margin), QPointF(margin, side - margin));
        return pixmap;
    };

    icon.addPixmap(draw(QColor(110, 110, 110)), QIcon::Normal);
    icon.addPixmap(draw(QColor(232, 17, 35)), QIcon::Active);
    return icon;
}

QString chromeStyleSheet(const Theme &t)
{
    QString css = QStringLiteral(R"(
QMainWindow, QMainWindow::separator { background: @chrome; }
QMenuBar { background: @chrome; color: @text; border-bottom: 1px solid @border; }
QMenuBar::item { padding: 3px 8px; background: transparent; color: @text; }
QMenuBar::item:selected { background: rgba(0, 120, 215, 60); border-radius: 3px; }
QToolBar#mainToolBar { background: @chrome; border: none; border-bottom: 1px solid @border; spacing: 1px; padding: 2px; }
QToolBar#mainToolBar::separator { background: @border; width: 1px; margin: 4px 4px; }
QToolBar#mainToolBar QToolButton { padding: 3px; border: 1px solid transparent; border-radius: 4px; }
QToolBar#mainToolBar QToolButton:hover { background: rgba(0, 120, 215, 40); border-color: rgba(0, 120, 215, 140); }
QToolBar#mainToolBar QToolButton:pressed { background: rgba(0, 120, 215, 80); border-color: rgba(0, 120, 215, 200); }
QToolBar#mainToolBar QToolButton:checked { background: rgba(0, 120, 215, 65); border-color: rgba(0, 120, 215, 160); }
QToolButton#tabClose { border: 1px solid transparent; border-radius: 3px; padding: 0px; margin: 0px; }
QToolButton#tabClose:hover { background: rgba(232, 17, 35, 40); border-color: rgba(232, 17, 35, 150); }
QToolButton#tabClose:pressed { background: rgba(232, 17, 35, 80); border-color: rgba(232, 17, 35, 200); }
QSplitter { background: @chrome; }
QSplitter::handle { background: @border; }
QTabWidget::pane { border: none; border-top: 1px solid @border; }
QTabWidget::tab-bar { alignment: left; }
QTabBar { background: @chrome; }
QTabBar::tab {
    background: @tab; color: @tabtext;
    border: 1px solid @border; border-bottom: none;
    border-top-left-radius: 3px; border-top-right-radius: 3px;
    padding: 4px 4px 4px 8px; margin: 3px 1px 0px 0px; min-height: 18px;
}
QTabBar::tab:hover:!selected { background: @tabhover; }
QTabBar::tab:selected {
    background: @background; color: @foreground;
    border-top: 3px solid @accent; margin-top: 1px;
}
QTabBar::tab:first { margin-left: 2px; }
QTabBar::scroller { width: 20px; }
QStatusBar { background: @chrome; color: @text; border-top: 1px solid @border; }
QStatusBar QLabel { color: @text; padding: 0px 8px; border-left: 1px solid @border; }
QDockWidget { color: @text; }
QDockWidget::title { background: @chrome; padding: 4px; border-bottom: 1px solid @border; }
QDockWidget QTreeView, QDockWidget QTreeWidget { background: @background; color: @foreground; border: none; }
QDockWidget QLabel { color: @text; background: @chrome; }
QDockWidget QTreeView::item { padding: 1px 0px; }
QDockWidget QTreeView::item:selected { background: @selection; color: @foreground; }
QDockWidget QTreeView::item:hover:!selected { background: @hover; }
)");
    css.replace(QStringLiteral("@chrome"), t.chrome.name());
    css.replace(QStringLiteral("@text"), t.chromeText.name());
    css.replace(QStringLiteral("@border"), t.border.name());
    css.replace(QStringLiteral("@tabtext"), t.tabText.name());
    css.replace(QStringLiteral("@tabhover"), (t.dark ? t.tab.lighter(125) : t.tab.lighter(110)).name());
    css.replace(QStringLiteral("@tab"), t.tab.name());
    css.replace(QStringLiteral("@accent"), t.accent.name());
    css.replace(QStringLiteral("@selection"), t.selection.name());
    css.replace(QStringLiteral("@hover"), t.caretLine.name());
    css.replace(QStringLiteral("@background"), t.background.name());
    css.replace(QStringLiteral("@foreground"), t.foreground.name());
    return css;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    prefs = Preferences::load();
    Themes::loadFolders(themeFolders());
    Themes::setCurrent(prefs.theme);

    primaryTabs = createTabWidget();
    secondaryTabs = createTabWidget();
    secondaryTabs->hide();
    activeTabs = primaryTabs;

    splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(primaryTabs);
    splitter->addWidget(secondaryTabs);
    splitter->setChildrenCollapsible(false);

    findBar = new FindBar(this);
    findBar->hide();

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(splitter, 1);
    layout->addWidget(findBar);
    setCentralWidget(central);

    watcher = new QFileSystemWatcher(this);
    connect(watcher, &QFileSystemWatcher::fileChanged, this, &MainWindow::onFileChanged);

    setAcceptDrops(true);
    setUnifiedTitleAndToolBarOnMac(false);

    buildActions();
    buildMenus();
    buildToolBar();
    buildStatusBar();
    buildDocks();

    compareTimer = new QTimer(this);
    compareTimer->setSingleShot(true);
    compareTimer->setInterval(400);
    connect(compareTimer, &QTimer::timeout, this, [this]() {
        if (compareLeft && compareRight) {
            runCompare();
        }
    });

    connect(findBar, &FindBar::findRequested, this, &MainWindow::quickFind);
    connect(findBar, &FindBar::closed, this, [this]() {
        if (Editor *editor = currentEditor()) {
            editor->QWidget::setFocus();
        }
    });

    // The view that last had the keyboard is the one menu commands act on.
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget *, QWidget *now) {
        if (auto *editor = qobject_cast<Editor *>(now)) {
            if (QTabWidget *where = tabsOf(editor); where && where != activeTabs) {
                activeTabs = where;
                refreshWindow();
                refreshStatus();
            }
        }
    });

    QSettings settings;
    recentFiles = settings.value(QStringLiteral("recent/files")).toStringList();
    rebuildRecentMenu();

    resize(1000, 700);
    applyPreferences();
    applyTheme(prefs.theme);
}

// ---------------------------------------------------------------- building

QTabWidget *MainWindow::createTabWidget()
{
    auto *tabs = new QTabWidget(this);
    tabs->setDocumentMode(false);
    tabs->setMovable(true);
    tabs->setTabsClosable(false);   // our own close buttons, see addEditor()
    tabs->setElideMode(Qt::ElideNone);
    tabs->setUsesScrollButtons(true);
    tabs->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    tabs->tabBar()->installEventFilter(this);
    tabs->installEventFilter(this);   // the strip right of the last tab belongs to the tab widget

    connect(tabs, &QTabWidget::currentChanged, this, [this, tabs]() {
        activeTabs = tabs;
        refreshWindow();
        refreshStatus();
    });
    connect(tabs->tabBar(), &QWidget::customContextMenuRequested, this, [this, tabs](const QPoint &position) {
        showTabMenu(tabs, position);
    });
    return tabs;
}

QAction *MainWindow::action(const QString &text, const QKeySequence &shortcut, const std::function<void()> &slot)
{
    auto *created = new QAction(text, this);
    if (!shortcut.isEmpty()) {
        created->setShortcut(shortcut);
    }
    connect(created, &QAction::triggered, this, [slot]() { slot(); });
    registerAction(created);
    return created;
}

void MainWindow::setToolIcon(QAction *target, const QString &icon)
{
    target->setProperty("iconName", icon);
    target->setIcon(toolIcon(icon));
}

void MainWindow::registerAction(QAction *created)
{
    // A stable name from the text ("Find in Files..." -> "FindinFiles"), so
    // the tool bar layout can be saved and read back.
    QString id;
    for (const QChar c : created->text()) {
        if (c.isLetterOrNumber()) {
            id += c;
        }
    }
    QString unique = id;
    for (int n = 2; actionsById.contains(unique); ++n) {
        unique = id + QString::number(n);
    }
    created->setObjectName(unique);
    actionsById.insert(unique, created);
    registered << created;
}

QStringList MainWindow::defaultToolBar() const
{
    return {
        QStringLiteral("New"), QStringLiteral("Open"), QStringLiteral("Save"), QStringLiteral("SaveAll"),
        QStringLiteral("Close"), QStringLiteral("CloseAll"), QStringLiteral("|"),
        QStringLiteral("Cut"), QStringLiteral("Copy"), QStringLiteral("Paste"), QStringLiteral("|"),
        QStringLiteral("Undo"), QStringLiteral("Redo"), QStringLiteral("|"),
        QStringLiteral("Find"), QStringLiteral("Replace"), QStringLiteral("|"),
        QStringLiteral("ZoomIn"), QStringLiteral("ZoomOut"), QStringLiteral("|"),
        QStringLiteral("WordWrap"), QStringLiteral("ShowAllCharacters"), QStringLiteral("ShowIndentGuide"),
    };
}

void MainWindow::rebuildToolBar(const QStringList &items)
{
    toolBar->clear();
    for (const QString &id : items) {
        if (id == QLatin1String("|")) {
            toolBar->addSeparator();
        }
        else if (QAction *found = actionsById.value(id)) {
            toolBar->addAction(found);
        }
    }
}

QStringList MainWindow::toolBarItems() const
{
    QStringList items;
    for (QAction *item : toolBar->actions()) {
        items << (item->isSeparator() ? QStringLiteral("|") : item->objectName());
    }
    return items;
}

void MainWindow::customizeToolBar()
{
    ToolBarDialog dialog(registered, toolBarItems(), defaultToolBar(), this);
    if (dialog.exec() == QDialog::Accepted) {
        rebuildToolBar(dialog.items());
        QSettings().setValue(QStringLiteral("toolbar/items"), dialog.items());
    }
}

void MainWindow::buildActions()
{
    // On macOS Qt maps CTRL to Command and META to the physical Control key.
    auto onEditor = [this](void (Editor::*method)()) {
        return [this, method]() {
            if (Editor *editor = currentEditor()) {
                (editor->*method)();
            }
        };
    };

    newAction = action(tr("New"), QKeySequence::New, [this]() { newDocument(); });
    newAction->setShortcuts({QKeySequence::New, QKeySequence(Qt::CTRL | Qt::Key_T)});
    setToolIcon(newAction, QStringLiteral("file-plus"));

    openAction = action(tr("Open..."), QKeySequence::Open, [this]() { openWithDialog(); });
    setToolIcon(openAction, QStringLiteral("folder-open"));

    saveAction = action(tr("Save"), QKeySequence::Save, [this]() { save(currentEditor()); });
    setToolIcon(saveAction, QStringLiteral("save"));

    saveAllAction = action(tr("Save All"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_S), [this]() { saveAll(); });
    setToolIcon(saveAllAction, QStringLiteral("save-all"));

    closeAction = action(tr("Close"), QKeySequence::Close, [this]() { closeEditor(currentEditor()); });
    setToolIcon(closeAction, QStringLiteral("x"));

    closeAllAction = action(tr("Close All"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_W), [this]() { closeMany(editors()); });
    setToolIcon(closeAllAction, QStringLiteral("circle-x"));

    cutAction = action(tr("Cut"), QKeySequence::Cut, onEditor(&ScintillaEdit::cut));
    setToolIcon(cutAction, QStringLiteral("scissors"));
    copyAction = action(tr("Copy"), QKeySequence::Copy, onEditor(&ScintillaEdit::copy));
    setToolIcon(copyAction, QStringLiteral("copy"));
    pasteAction = action(tr("Paste"), QKeySequence::Paste, onEditor(&ScintillaEdit::paste));
    setToolIcon(pasteAction, QStringLiteral("clipboard-paste"));
    undoAction = action(tr("Undo"), QKeySequence::Undo, onEditor(&ScintillaEdit::undo));
    setToolIcon(undoAction, QStringLiteral("undo-2"));
    redoAction = action(tr("Redo"), QKeySequence(), onEditor(&ScintillaEdit::redo));
    redoAction->setShortcuts({QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z), QKeySequence(Qt::CTRL | Qt::Key_Y)});
    setToolIcon(redoAction, QStringLiteral("redo-2"));

    findAction = action(tr("Find..."), QKeySequence::Find, [this]() { openFind(false); });
    setToolIcon(findAction, QStringLiteral("search"));
    replaceAction = action(tr("Replace..."), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_F), [this]() { openFind(true); });
    setToolIcon(replaceAction, QStringLiteral("replace"));

    zoomInAction = action(tr("Zoom In"), QKeySequence(), [this]() { zoom = qMin(zoom + 1, 20); forEachEditor([this](Editor *e) { e->send(SCI_SETZOOM, zoom); }); });
    zoomInAction->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_Equal), QKeySequence(Qt::CTRL | Qt::Key_Plus)});
    setToolIcon(zoomInAction, QStringLiteral("zoom-in"));
    zoomOutAction = action(tr("Zoom Out"), QKeySequence(Qt::CTRL | Qt::Key_Minus), [this]() { zoom = qMax(zoom - 1, -10); forEachEditor([this](Editor *e) { e->send(SCI_SETZOOM, zoom); }); });
    setToolIcon(zoomOutAction, QStringLiteral("zoom-out"));

    auto toggle = [this](const QString &text, const QString &icon, const std::function<void(Editor *, bool)> &apply) {
        auto *created = new QAction(text, this);
        created->setCheckable(true);
        if (!icon.isEmpty()) {
            setToolIcon(created, icon);
        }
        connect(created, &QAction::toggled, this, [this, apply](bool on) {
            forEachEditor([apply, on](Editor *editor) { apply(editor, on); });
        });
        registerAction(created);
        return created;
    };

    wrapAction = toggle(tr("Word Wrap"), QStringLiteral("wrap-text"), [](Editor *e, bool on) { e->setWordWrap(on); });
    whitespaceAction = toggle(tr("Show Whitespace"), QString(), [](Editor *e, bool on) { e->setWhitespaceVisible(on); });
    eolAction = toggle(tr("Show End of Line"), QString(), [](Editor *e, bool on) { e->setLineEndingsVisible(on); });
    allCharsAction = new QAction(tr("Show All Characters"), this);
    allCharsAction->setCheckable(true);
    setToolIcon(allCharsAction, QStringLiteral("pilcrow"));
    registerAction(allCharsAction);
    connect(allCharsAction, &QAction::toggled, this, [this](bool on) {
        whitespaceAction->setChecked(on);
        eolAction->setChecked(on);
    });
    indentGuideAction = toggle(tr("Show Indent Guide"), QStringLiteral("indent-increase"), [](Editor *e, bool on) { e->setIndentGuidesVisible(on); });
    wrapSymbolAction = toggle(tr("Show Wrap Symbol"), QString(), [](Editor *e, bool on) { e->setWrapSymbolVisible(on); });
    lineNumbersAction = toggle(tr("Show Line Numbers"), QString(), [](Editor *e, bool on) { e->setLineNumbersVisible(on); });

    QSettings settings;
    wrapAction->setChecked(settings.value(QStringLiteral("view/wordWrap"), false).toBool());
    whitespaceAction->setChecked(settings.value(QStringLiteral("view/whitespace"), false).toBool());
    eolAction->setChecked(settings.value(QStringLiteral("view/eol"), false).toBool());
    indentGuideAction->setChecked(settings.value(QStringLiteral("view/indentGuide"), true).toBool());
    wrapSymbolAction->setChecked(settings.value(QStringLiteral("view/wrapSymbol"), false).toBool());
    lineNumbersAction->setChecked(settings.value(QStringLiteral("view/lineNumbers"), true).toBool());
    {
        const QSignalBlocker blocker(allCharsAction);
        allCharsAction->setChecked(whitespaceAction->isChecked() && eolAction->isChecked());
    }
}

void MainWindow::buildMenus()
{
    auto onEditor = [this](void (Editor::*method)()) {
        return [this, method]() {
            if (Editor *editor = currentEditor()) {
                (editor->*method)();
            }
        };
    };
    auto add = [this](QMenu *menu, const QString &text, const QKeySequence &shortcut, const std::function<void()> &slot) {
        QAction *created = action(text, shortcut, slot);
        menu->addAction(created);
        return created;
    };

    // ------------------------------------------------ File
    QMenu *file = menuBar()->addMenu(tr("&File"));
    file->addAction(newAction);
    file->addAction(openAction);
    QMenu *openIn = file->addMenu(tr("Open Containing Folder"));
    add(openIn, tr("Finder"), QKeySequence(), [this]() {
        if (Editor *e = currentEditor(); e && e->hasFile()) {
            QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-R"), e->filePath()});
        }
    });
    add(openIn, tr("Terminal"), QKeySequence(), [this]() {
        if (Editor *e = currentEditor(); e && e->hasFile()) {
            QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-a"), QStringLiteral("Terminal"), QFileInfo(e->filePath()).absolutePath()});
        }
    });
    add(file, tr("Open Folder as Workspace..."), QKeySequence(), [this]() { openFolderAsWorkspace(); });
    add(file, tr("Reload from Disk"), QKeySequence(), [this]() { reload(currentEditor()); });
    file->addSeparator();
    file->addAction(saveAction);
    add(file, tr("Save As..."), QKeySequence::SaveAs, [this]() { saveAs(currentEditor()); });
    add(file, tr("Save a Copy As..."), QKeySequence(), [this]() { saveCopyAs(currentEditor()); });
    file->addAction(saveAllAction);
    add(file, tr("Rename..."), QKeySequence(), [this]() { rename(currentEditor()); });
    file->addSeparator();
    file->addAction(closeAction);
    file->addAction(closeAllAction);
    QMenu *closeMore = file->addMenu(tr("Close More"));
    add(closeMore, tr("Close All Except Active Document"), QKeySequence(), [this]() {
        QList<Editor *> list = editors();
        list.removeAll(currentEditor());
        closeMany(list);
    });
    add(closeMore, tr("Close All to the Left"), QKeySequence(), [this]() {
        QList<Editor *> list;
        for (int i = 0; i < activeTabs->currentIndex(); ++i) {
            list << qobject_cast<Editor *>(activeTabs->widget(i));
        }
        closeMany(list);
    });
    add(closeMore, tr("Close All to the Right"), QKeySequence(), [this]() {
        QList<Editor *> list;
        for (int i = activeTabs->currentIndex() + 1; i < activeTabs->count(); ++i) {
            list << qobject_cast<Editor *>(activeTabs->widget(i));
        }
        closeMany(list);
    });
    add(file, tr("Move to Trash..."), QKeySequence(), [this]() { moveToTrash(currentEditor()); });
    file->addSeparator();
    recentMenu = file->addMenu(tr("Recent Files"));
    add(file, tr("Restore Recently Closed File"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_T), [this]() { restoreClosed(); });
    file->addSeparator();
    QMenu *exportMenu = file->addMenu(tr("Export As"));
    add(exportMenu, tr("Export as HTML..."), QKeySequence(), [this]() { exportAs(true); });
    add(exportMenu, tr("Export as RTF..."), QKeySequence(), [this]() { exportAs(false); });
    add(file, tr("Print..."), QKeySequence::Print, [this]() { print(); });
    file->addSeparator();
    QAction *quit = add(file, tr("Quit"), QKeySequence::Quit, [this]() { close(); });
    quit->setMenuRole(QAction::QuitRole);

    // ------------------------------------------------ Edit
    QMenu *edit = menuBar()->addMenu(tr("&Edit"));
    edit->addAction(undoAction);
    edit->addAction(redoAction);
    edit->addSeparator();
    edit->addAction(cutAction);
    edit->addAction(copyAction);
    edit->addAction(pasteAction);
    add(edit, tr("Delete"), QKeySequence(), onEditor(&ScintillaEdit::clear));
    add(edit, tr("Select All"), QKeySequence::SelectAll, onEditor(&ScintillaEdit::selectAll));
    add(edit, tr("Select Next Instance"), QKeySequence(Qt::CTRL | Qt::Key_D), onEditor(&Editor::selectNextInstance));
    edit->addSeparator();

    QMenu *clipboard = edit->addMenu(tr("Copy to Clipboard"));
    add(clipboard, tr("Copy Full Path"), QKeySequence(), [this]() {
        if (Editor *e = currentEditor()) {
            QApplication::clipboard()->setText(e->hasFile() ? e->filePath() : e->title());
        }
    });
    add(clipboard, tr("Copy File Name"), QKeySequence(), [this]() {
        if (Editor *e = currentEditor()) {
            QApplication::clipboard()->setText(e->title());
        }
    });
    add(clipboard, tr("Copy File Directory"), QKeySequence(), [this]() {
        if (Editor *e = currentEditor(); e && e->hasFile()) {
            QApplication::clipboard()->setText(QFileInfo(e->filePath()).absolutePath());
        }
    });

    QMenu *indent = edit->addMenu(tr("Indent"));
    add(indent, tr("Increase Indent"), QKeySequence(), onEditor(&Editor::increaseIndent));
    add(indent, tr("Decrease Indent"), QKeySequence(), onEditor(&Editor::decreaseIndent));

    QMenu *caseMenu = edit->addMenu(tr("Convert Case"));
    add(caseMenu, tr("UPPER CASE"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_U), onEditor(&Editor::toUpperCase));
    add(caseMenu, tr("lower case"), QKeySequence(Qt::CTRL | Qt::Key_U), onEditor(&Editor::toLowerCase));

    QMenu *lines = edit->addMenu(tr("Line Operations"));
    add(lines, tr("Duplicate Current Line"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D), onEditor(&Editor::duplicateLine));
    add(lines, tr("Delete Current Line"), QKeySequence(), onEditor(&Editor::deleteLine));
    add(lines, tr("Split Lines"), QKeySequence(), onEditor(&Editor::splitLines));
    add(lines, tr("Join Lines"), QKeySequence(Qt::CTRL | Qt::Key_J), onEditor(&Editor::joinLines));
    add(lines, tr("Move Selected Lines Up"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Up), onEditor(&Editor::moveLinesUp));
    add(lines, tr("Move Selected Lines Down"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Down), onEditor(&Editor::moveLinesDown));
    lines->addSeparator();
    add(lines, tr("Remove Empty Lines"), QKeySequence(), onEditor(&Editor::removeEmptyLines));
    add(lines, tr("Remove Duplicate Lines"), QKeySequence(), onEditor(&Editor::removeDuplicateLines));
    add(lines, tr("Remove Consecutive Duplicate Lines"), QKeySequence(), onEditor(&Editor::removeConsecutiveDuplicateLines));
    add(lines, tr("Reverse Line Order"), QKeySequence(), onEditor(&Editor::reverseLines));
    lines->addSeparator();
    add(lines, tr("Sort Lines Ascending"), QKeySequence(), [this]() { if (auto *e = currentEditor()) e->sortLines(false, true); });
    add(lines, tr("Sort Lines Ascending (Case-Insensitive)"), QKeySequence(), [this]() { if (auto *e = currentEditor()) e->sortLines(false, false); });
    add(lines, tr("Sort Lines by Length Ascending"), QKeySequence(), [this]() { if (auto *e = currentEditor()) e->sortLinesByLength(false); });
    add(lines, tr("Sort Lines Descending"), QKeySequence(), [this]() { if (auto *e = currentEditor()) e->sortLines(true, true); });
    add(lines, tr("Sort Lines Descending (Case-Insensitive)"), QKeySequence(), [this]() { if (auto *e = currentEditor()) e->sortLines(true, false); });
    add(lines, tr("Sort Lines by Length Descending"), QKeySequence(), [this]() { if (auto *e = currentEditor()) e->sortLinesByLength(true); });

    QMenu *comment = edit->addMenu(tr("Comment/Uncomment"));
    add(comment, tr("Toggle Single Line Comment"), QKeySequence(Qt::CTRL | Qt::Key_Slash), onEditor(&Editor::toggleComment));
    add(comment, tr("Single Line Comment"), QKeySequence(Qt::CTRL | Qt::Key_K), onEditor(&Editor::comment));
    add(comment, tr("Single Line Uncomment"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_K), onEditor(&Editor::uncomment));

    QMenu *blank = edit->addMenu(tr("Blank Operations"));
    add(blank, tr("Trim Trailing Space"), QKeySequence(), onEditor(&Editor::trimTrailingSpace));

    QMenu *eol = edit->addMenu(tr("EOL Conversion"));
    add(eol, tr("Windows (CR LF)"), QKeySequence(), [this]() { if (auto *e = currentEditor()) { e->convertLineEndings(SC_EOL_CRLF); refreshStatus(); } });
    add(eol, tr("Unix (LF)"), QKeySequence(), [this]() { if (auto *e = currentEditor()) { e->convertLineEndings(SC_EOL_LF); refreshStatus(); } });
    add(eol, tr("Macintosh (CR)"), QKeySequence(), [this]() { if (auto *e = currentEditor()) { e->convertLineEndings(SC_EOL_CR); refreshStatus(); } });

    QMenu *encoding = edit->addMenu(tr("Encoding/Decoding"));
    add(encoding, tr("Base 64 Encode"), QKeySequence(), onEditor(&Editor::base64Encode));
    add(encoding, tr("Base 64 Decode"), QKeySequence(), onEditor(&Editor::base64Decode));
    add(encoding, tr("URL Encode"), QKeySequence(), onEditor(&Editor::urlEncode));
    add(encoding, tr("URL Decode"), QKeySequence(), onEditor(&Editor::urlDecode));

    QMenu *copyAsMenu = edit->addMenu(tr("Copy As"));
    add(copyAsMenu, tr("Copy as HTML"), QKeySequence(), [this]() { copyAs(true); });
    add(copyAsMenu, tr("Copy as RTF"), QKeySequence(), [this]() { copyAs(false); });

    edit->addSeparator();
    add(edit, tr("Column Mode..."), QKeySequence(), [this]() {
        Editor *editor = currentEditor();
        if (editor == nullptr) {
            return;
        }
        ColumnDialog dialog(this);
        if (dialog.exec() == QDialog::Accepted) {
            if (dialog.insertsText()) {
                editor->insertInColumn(dialog.text());
            }
            else {
                editor->insertNumbersInColumn(dialog.first(), dialog.step(), dialog.leadingZeros());
            }
        }
    });

    // ------------------------------------------------ Search
    QMenu *search = menuBar()->addMenu(tr("&Search"));
    search->addAction(findAction);
    add(search, tr("Find in Files..."), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), [this]() {
        Editor *editor = currentEditor();
        QString folder;
        if (workspaceModel != nullptr && workspaceDock->isVisible()) {
            folder = workspaceModel->rootPath();
        }
        else if (editor && editor->hasFile()) {
            folder = QFileInfo(editor->filePath()).absolutePath();
        }
        findInFilesDialog->open(editor ? editor->wordOrSelection() : QString(), folder);
    });
    QAction *next = add(search, tr("Find Next"), QKeySequence(), [this]() { findNext(true); });
    next->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_G), QKeySequence(Qt::Key_F3)});
    QAction *previous = add(search, tr("Find Previous"), QKeySequence(), [this]() { findNext(false); });
    previous->setShortcuts({QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_G), QKeySequence(Qt::SHIFT | Qt::Key_F3)});
    add(search, tr("Select and Find Next"), QKeySequence(Qt::CTRL | Qt::Key_F3), [this]() { selectAndFind(true); });
    add(search, tr("Select and Find Previous"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F3), [this]() { selectAndFind(false); });
    search->addAction(replaceAction);
    add(search, tr("Quick Find"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_I), [this]() { openQuickFind(); });
    add(search, tr("Go to Line..."), QKeySequence(Qt::CTRL | Qt::Key_L), [this]() { goToLine(); });
    search->addSeparator();

    QMenu *mark = search->addMenu(tr("Mark All Occurrences"));
    QMenu *clearMarks = search->addMenu(tr("Clear Marks"));
    for (int style = 1; style <= 3; ++style) {
        add(mark, tr("Mark Style %1").arg(style), QKeySequence(), [this, style]() { if (auto *e = currentEditor()) e->markAllOccurrences(style); });
        add(clearMarks, tr("Clear Style %1").arg(style), QKeySequence(), [this, style]() { if (auto *e = currentEditor()) e->clearMarks(style); });
    }
    add(clearMarks, tr("Clear All Styles"), QKeySequence(), onEditor(&Editor::clearAllMarks));

    QMenu *bookmarks = search->addMenu(tr("Bookmark"));
    add(bookmarks, tr("Toggle Bookmark"), QKeySequence(Qt::CTRL | Qt::Key_F2), onEditor(&Editor::toggleBookmark));
    add(bookmarks, tr("Next Bookmark"), QKeySequence(Qt::Key_F2), onEditor(&Editor::nextBookmark));
    add(bookmarks, tr("Previous Bookmark"), QKeySequence(Qt::SHIFT | Qt::Key_F2), onEditor(&Editor::previousBookmark));
    add(bookmarks, tr("Clear Bookmarks"), QKeySequence(), onEditor(&Editor::clearBookmarks));
    add(bookmarks, tr("Invert Bookmarks"), QKeySequence(), onEditor(&Editor::invertBookmarks));
    add(bookmarks, tr("Search and Bookmark Lines..."), QKeySequence(), [this]() { searchAndBookmark(); });
    bookmarks->addSeparator();
    add(bookmarks, tr("Cut Bookmarked Lines"), QKeySequence(), [this]() {
        if (auto *e = currentEditor()) {
            QApplication::clipboard()->setText(e->bookmarkedText());
            e->deleteBookmarkedLines();
        }
    });
    add(bookmarks, tr("Copy Bookmarked Lines"), QKeySequence(), [this]() {
        if (auto *e = currentEditor()) {
            QApplication::clipboard()->setText(e->bookmarkedText());
        }
    });
    add(bookmarks, tr("Delete Bookmarked Lines"), QKeySequence(), onEditor(&Editor::deleteBookmarkedLines));

    // ------------------------------------------------ View
    QMenu *view = menuBar()->addMenu(tr("&View"));
    add(view, tr("Full Screen"), QKeySequence(Qt::CTRL | Qt::META | Qt::Key_F), [this]() { toggleFullScreen(); });
    view->addSeparator();
    QMenu *symbols = view->addMenu(tr("Show Symbol"));
    symbols->addAction(allCharsAction);
    symbols->addAction(whitespaceAction);
    symbols->addAction(eolAction);
    symbols->addAction(indentGuideAction);
    symbols->addAction(wrapSymbolAction);
    view->addAction(lineNumbersAction);
    view->addAction(wrapAction);
    QMenu *zoomMenu = view->addMenu(tr("Zoom"));
    zoomMenu->addAction(zoomInAction);
    zoomMenu->addAction(zoomOutAction);
    add(zoomMenu, tr("Reset Zoom"), QKeySequence(Qt::CTRL | Qt::Key_0), [this]() { zoom = 0; forEachEditor([](Editor *e) { e->send(SCI_SETZOOM, 0); }); });
    view->addSeparator();

    add(view, tr("Fold All"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_0), onEditor(&Editor::foldAll));
    add(view, tr("Unfold All"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::META | Qt::Key_0), onEditor(&Editor::unfoldAll));
    QMenu *fold = view->addMenu(tr("Fold Level"));
    QMenu *unfold = view->addMenu(tr("Unfold Level"));
    for (int level = 1; level <= 9; ++level) {
        const auto key = static_cast<Qt::Key>(Qt::Key_0 + level);
        add(fold, tr("Fold Level %1").arg(level), QKeySequence(Qt::CTRL | Qt::ALT | key), [this, level]() { if (auto *e = currentEditor()) e->foldLevel(level, true); });
        add(unfold, tr("Unfold Level %1").arg(level), QKeySequence(Qt::CTRL | Qt::ALT | Qt::META | key), [this, level]() { if (auto *e = currentEditor()) e->foldLevel(level, false); });
    }
    view->addSeparator();
    add(view, tr("Split Horizontal"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Right), [this]() { moveToOtherView(Qt::Horizontal); });
    add(view, tr("Split Vertical"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Down), [this]() { moveToOtherView(Qt::Vertical); });
    view->addSeparator();
    QMenu *panels = view->addMenu(tr("Panels"));
    toolBarAction = panels->addAction(tr("Tool Bar"));
    toolBarAction->setCheckable(true);
    statusBarAction = panels->addAction(tr("Status Bar"));
    statusBarAction->setCheckable(true);
    add(panels, tr("Customize Tool Bar..."), QKeySequence(), [this]() { customizeToolBar(); });
    connect(toolBarAction, &QAction::toggled, this, [this](bool on) { toolBar->setVisible(on); prefs.showToolBar = on; prefs.save(); });
    connect(statusBarAction, &QAction::toggled, this, [this](bool on) { statusBar()->setVisible(on); prefs.showStatusBar = on; prefs.save(); });

    // ------------------------------------------------ Compare
    QMenu *compare = menuBar()->addMenu(tr("&Compare"));
    QAction *compareAction = add(compare, tr("Compare"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_C), [this]() {
        Editor *current = currentEditor();
        if (Editor *other = pickCompareTarget(current)) {
            compareWith(current, other);
        }
    });
    setToolIcon(compareAction, QStringLiteral("git-compare"));
    add(compare, tr("Compare with File..."), QKeySequence(), [this]() {
        Editor *current = currentEditor();
        const QString start = current && current->hasFile() ? QFileInfo(current->filePath()).absolutePath() : QString();
        const QString path = QFileDialog::getOpenFileName(this, tr("Compare with File"), start);
        if (path.isEmpty()) {
            return;
        }
        Editor *other = findOpen(path);
        if (other == nullptr) {
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly)) {
                Alerts::warn(this, tr("The file \"%1\" could not be opened.").arg(QFileInfo(path).fileName()), file.errorString());
                return;
            }
            other = openFile(path);
        }
        if (other != nullptr && current != nullptr && other != current) {
            compareWith(current, other);
        }
    });
    add(compare, tr("Compare to Saved Version"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_D), [this]() {
        Editor *current = currentEditor();
        if (current == nullptr || !current->hasFile()) {
            Alerts::inform(this, tr("This document has never been saved."), tr("There is no saved version to compare it with."));
            return;
        }
        QFile file(current->filePath());
        if (!file.open(QIODevice::ReadOnly)) {
            Alerts::warn(this, tr("The saved file could not be read."), file.errorString());
            return;
        }
        Editor *saved = temporaryDocument(tr("%1 (saved)").arg(current->title()), file.readAll(), current->language());
        compareWith(current, saved);
    });
    add(compare, tr("Compare with Clipboard"), QKeySequence(), [this]() {
        Editor *current = currentEditor();
        const QString text = QApplication::clipboard()->text();
        if (current == nullptr || text.isEmpty()) {
            Alerts::inform(this, tr("The clipboard has no text."));
            return;
        }
        Editor *clip = temporaryDocument(tr("Clipboard"), text.toUtf8(), current->language());
        compareWith(clip, current);
    });
    compare->addSeparator();
    QAction *nextDiff = add(compare, tr("Next Difference"), QKeySequence(Qt::Key_F7), [this]() { jumpToDifference(1); });
    setToolIcon(nextDiff, QStringLiteral("arrow-down"));
    QAction *previousDiff = add(compare, tr("Previous Difference"), QKeySequence(Qt::SHIFT | Qt::Key_F7), [this]() { jumpToDifference(-1); });
    setToolIcon(previousDiff, QStringLiteral("arrow-up"));
    add(compare, tr("First Difference"), QKeySequence(), [this]() { jumpToDifference(2); });
    add(compare, tr("Last Difference"), QKeySequence(), [this]() { jumpToDifference(-2); });
    compare->addSeparator();
    QAction *clearAction = add(compare, tr("Clear Compare"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_X), [this]() { clearCompare(); });
    setToolIcon(clearAction, QStringLiteral("circle-slash"));
    compare->addSeparator();

    QSettings compareSettings;
    auto option = [this, compare, &compareSettings](const QString &text, const QString &key, bool fallback, bool *target) {
        QAction *item = compare->addAction(text);
        item->setCheckable(true);
        item->setChecked(compareSettings.value(key, fallback).toBool());
        if (target != nullptr) {
            *target = item->isChecked();
        }
        connect(item, &QAction::toggled, this, [this, key, target](bool on) {
            QSettings().setValue(key, on);
            if (target != nullptr) {
                *target = on;
                if (compareLeft && compareRight) {
                    runCompare();
                }
            }
        });
        return item;
    };
    option(tr("Ignore Whitespace"), QStringLiteral("compare/ignoreWhitespace"), false, &compareOptions.ignoreWhitespace);
    option(tr("Ignore Case"), QStringLiteral("compare/ignoreCase"), false, &compareOptions.ignoreCase);
    option(tr("Ignore Empty Lines"), QStringLiteral("compare/ignoreEmptyLines"), false, &compareOptions.ignoreEmptyLines);
    compare->addSeparator();
    syncScrollAction = option(tr("Synchronized Scrolling"), QStringLiteral("compare/syncScroll"), true, nullptr);
    autoRecompareAction = option(tr("Compare Again After Edits"), QStringLiteral("compare/auto"), true, nullptr);

    // ------------------------------------------------ Language
    menuBar()->addMenu(buildLanguageMenu());

    // ------------------------------------------------ Settings
    QMenu *settingsMenu = menuBar()->addMenu(tr("Se&ttings"));
    QAction *preferences = add(settingsMenu, tr("Preferences..."), QKeySequence::Preferences, [this]() {
        PreferencesDialog dialog(prefs, this);
        if (dialog.exec() == QDialog::Accepted) {
            prefs = dialog.preferences();
            prefs.save();
            applyPreferences();
        }
    });
    preferences->setMenuRole(QAction::PreferencesRole);

    themeMenu = settingsMenu->addMenu(tr("Theme"));
    rebuildThemeMenu();

    // ------------------------------------------------ Window
    QMenu *window = menuBar()->addMenu(tr("&Window"));
    add(window, tr("Minimize"), QKeySequence(Qt::CTRL | Qt::Key_M), [this]() { showMinimized(); });
    add(window, tr("Zoom"), QKeySequence(), [this]() { isMaximized() ? showNormal() : showMaximized(); });
    window->addSeparator();
    add(window, tr("Next Tab"), QKeySequence(Qt::META | Qt::Key_Tab), [this]() {
        if (activeTabs->count() > 1) {
            activeTabs->setCurrentIndex((activeTabs->currentIndex() + 1) % activeTabs->count());
        }
    });
    add(window, tr("Previous Tab"), QKeySequence(Qt::META | Qt::SHIFT | Qt::Key_Tab), [this]() {
        if (activeTabs->count() > 1) {
            activeTabs->setCurrentIndex((activeTabs->currentIndex() + activeTabs->count() - 1) % activeTabs->count());
        }
    });

    // ------------------------------------------------ Help
    QMenu *help = menuBar()->addMenu(tr("&Help"));
    QAction *about = add(help, tr("About Note++"), QKeySequence(), [this]() {
        Alerts::about(this, tr("About Note++"),
            tr("<h3>Note++ %1</h3>"
               "<p>A text editor for macOS.</p>"
               "<p>Copyright 2026 Hernan Tavella and the Note++ contributors.<br>"
               "Free software, released under the GNU General Public License, version 3.</p>"
               "<p><a href=\"https://github.com/tavellahh/note-plus-plus\">github.com/tavellahh/note-plus-plus</a></p>"
               "<p>Text editing by Scintilla and Lexilla, copyright Neil Hodgson.<br>"
               "Icons by Lucide, ISC license.</p>")
                .arg(QApplication::applicationVersion()));
    });
    about->setMenuRole(QAction::AboutRole);
    QAction *aboutQt = add(help, tr("About Qt"), QKeySequence(), []() { QApplication::aboutQt(); });
    aboutQt->setMenuRole(QAction::AboutQtRole);
}

QMenu *MainWindow::buildLanguageMenu()
{
    auto *menu = new QMenu(tr("&Language"), this);
    languageGroup = new QActionGroup(this);
    languageGroup->setExclusive(true);

    for (const Language &language : Languages::all()) {
        QAction *created = menu->addAction(language.name);
        created->setCheckable(true);
        created->setData(language.name);
        languageGroup->addAction(created);
    }

    connect(languageGroup, &QActionGroup::triggered, this, [this](QAction *chosen) {
        if (Editor *editor = currentEditor()) {
            editor->setLanguage(Languages::byName(chosen->data().toString()));
            refreshStatus();
        }
    });
    return menu;
}

void MainWindow::buildToolBar()
{
    toolBar = addToolBar(tr("Tool Bar"));
    toolBar->setObjectName(QStringLiteral("mainToolBar"));
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(20, 20));

    // Icons for commands that are not on the tool bar at first but can be
    // added to it.
    const std::pair<const char *, const char *> extraIcons[] = {
        {"FindinFiles", "folder-search"}, {"Print", "printer"}, {"GotoLine", "arrow-down-to-line"},
        {"ToggleSingleLineComment", "hash"}, {"FullScreen", "maximize"}, {"SplitHorizontal", "columns-2"},
        {"OpenFolderasWorkspace", "folder-tree"}, {"SortLinesAscending", "arrow-down-a-z"},
        {"DuplicateCurrentLine", "copy-plus"}, {"SelectNextInstance", "text-select"},
        {"RemoveEmptyLines", "list-x"}, {"MarkStyle1", "highlighter"}, {"ToggleBookmark", "bookmark"},
    };
    for (const auto &[id, icon] : extraIcons) {
        if (QAction *found = actionsById.value(QString::fromLatin1(id))) {
            setToolIcon(found, QString::fromLatin1(icon));
        }
    }

    const QStringList saved = QSettings().value(QStringLiteral("toolbar/items")).toStringList();
    rebuildToolBar(saved.isEmpty() ? defaultToolBar() : saved);

    // Right click on the tool bar to change it.
    toolBar->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(toolBar, &QWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        QMenu menu(this);
        menu.addAction(tr("Customize Tool Bar..."), this, &MainWindow::customizeToolBar);
        menu.addAction(tr("Reset Tool Bar"), this, [this]() {
            rebuildToolBar(defaultToolBar());
            QSettings().remove(QStringLiteral("toolbar/items"));
        });
        menu.exec(toolBar->mapToGlobal(position));
    });
}

void MainWindow::buildStatusBar()
{
    auto label = [this](int minimumWidth) {
        auto *created = new QLabel(this);
        created->setMinimumWidth(minimumWidth);
        return created;
    };

    // The language and the line endings open a menu when clicked, to change them.
    auto popup = [this](ClickableLabel *owner, const std::function<void(QMenu *)> &fill) {
        owner->setCursor(Qt::PointingHandCursor);
        owner->onClick = [this, owner, fill]() {
            QMenu menu(this);
            fill(&menu);
            const QSize size = menu.sizeHint();
            menu.exec(owner->mapToGlobal(QPoint(0, -size.height())));
        };
    };

    typeLabel = new ClickableLabel(this);
    typeLabel->setToolTip(tr("Click to change the language"));
    popup(typeLabel, [this](QMenu *menu) {
        menu->addActions(languageGroup->actions());
    });
    sizeLabel = label(190);
    positionLabel = label(230);
    eolLabel = new ClickableLabel(this);
    eolLabel->setMinimumWidth(110);
    eolLabel->setToolTip(tr("Click to convert the line endings"));
    popup(eolLabel, [this](QMenu *menu) {
        Editor *editor = currentEditor();
        const auto mode = editor ? editor->send(SCI_GETEOLMODE) : SC_EOL_LF;
        const std::pair<int, QString> modes[] = {
            {SC_EOL_CRLF, tr("Windows (CR LF)")}, {SC_EOL_LF, tr("Unix (LF)")}, {SC_EOL_CR, tr("Macintosh (CR)")}};
        for (const auto &[value, name] : modes) {
            QAction *item = menu->addAction(name, this, [this, value]() {
                if (Editor *e = currentEditor()) {
                    e->convertLineEndings(value);
                    refreshStatus();
                }
            });
            item->setCheckable(true);
            item->setChecked(value == mode);
        }
    });
    encodingLabel = label(60);
    overtypeLabel = new ClickableLabel(this);
    overtypeLabel->setMinimumWidth(36);
    overtypeLabel->setToolTip(tr("Click to switch between insert and overtype"));
    overtypeLabel->onClick = [this]() {
        if (Editor *editor = currentEditor()) {
            editor->toggleOvertype();
            refreshStatus();
        }
    };

    statusBar()->addWidget(typeLabel);
    statusBar()->addWidget(new QWidget(this), 1);
    compareLabel = new QLabel(this);
    compareLabel->hide();
    statusBar()->addPermanentWidget(compareLabel);
    statusBar()->addPermanentWidget(sizeLabel);
    statusBar()->addPermanentWidget(positionLabel);
    statusBar()->addPermanentWidget(eolLabel);
    statusBar()->addPermanentWidget(encodingLabel);
    statusBar()->addPermanentWidget(overtypeLabel);
}

void MainWindow::buildDocks()
{
    findDialog = new FindReplaceDialog(this);
    connect(findDialog, &FindReplaceDialog::findNext, this, [this](bool forward) {
        lastFindText = findDialog->findText();
        lastFindFlags = findDialog->flags();
        Editor *editor = currentEditor();
        if (editor == nullptr) {
            return;
        }
        if (editor->find(lastFindText, forward, lastFindFlags, findDialog->wrapAround())) {
            findDialog->showMessage(QString());
        }
        else {
            findDialog->showMessage(tr("Can't find the text \"%1\"").arg(lastFindText), true);
        }
    });
    connect(findDialog, &FindReplaceDialog::count, this, [this]() {
        if (Editor *editor = currentEditor()) {
            const int count = editor->countMatches(findDialog->findText(), findDialog->flags());
            findDialog->showMessage(tr("Count: %1 matches").arg(count), count == 0);
        }
    });
    connect(findDialog, &FindReplaceDialog::markAll, this, [this]() {
        if (Editor *editor = currentEditor()) {
            const int count = editor->markMatches(findDialog->findText(), findDialog->flags(), 1, true);
            findDialog->showMessage(tr("Mark: %1 matches").arg(count), count == 0);
        }
    });
    connect(findDialog, &FindReplaceDialog::replace, this, [this]() {
        lastFindText = findDialog->findText();
        lastFindFlags = findDialog->flags();
        if (Editor *editor = currentEditor()) {
            if (!editor->replaceCurrent(lastFindText, findDialog->replaceText(), lastFindFlags, findDialog->wrapAround())) {
                findDialog->showMessage(tr("No more occurrences"), true);
            }
            else {
                findDialog->showMessage(QString());
            }
        }
    });
    connect(findDialog, &FindReplaceDialog::replaceAll, this, [this]() {
        if (Editor *editor = currentEditor()) {
            const int count = editor->replaceAll(findDialog->findText(), findDialog->replaceText(),
                                                 findDialog->flags(), findDialog->inSelection());
            findDialog->showMessage(tr("Replace All: %1 occurrences were replaced").arg(count), count == 0);
        }
    });

    findInFilesDialog = new FindInFilesDialog(this);
    resultsDock = new SearchResultsDock(this);
    addDockWidget(Qt::BottomDockWidgetArea, resultsDock);
    resultsDock->hide();
    connect(findInFilesDialog, &FindInFilesDialog::searchRequested, this, [this]() {
        resultsDock->run(findInFilesDialog->search());
    });
    connect(resultsDock, &SearchResultsDock::openRequested, this, &MainWindow::openLocation);

    workspaceDock = new QDockWidget(tr("Folder as Workspace"), this);
    workspaceDock->setObjectName(QStringLiteral("Workspace"));
    workspaceModel = new QFileSystemModel(this);
    workspaceModel->setReadOnly(true);
    workspaceTree = new QTreeView(workspaceDock);
    workspaceTree->setModel(workspaceModel);
    workspaceTree->setHeaderHidden(true);
    for (int column = 1; column < workspaceModel->columnCount(); ++column) {
        workspaceTree->hideColumn(column);
    }
    workspaceDock->setWidget(workspaceTree);
    addDockWidget(Qt::LeftDockWidgetArea, workspaceDock);
    workspaceDock->hide();
    connect(workspaceTree, &QTreeView::activated, this, [this](const QModelIndex &index) {
        if (!workspaceModel->isDir(index)) {
            openFile(workspaceModel->filePath(index));
        }
    });
}

// ---------------------------------------------------------------- documents

Editor *MainWindow::newDocument(QTabWidget *where)
{
    auto *editor = new Editor(this);
    editor->setUntitledName(tr("new %1").arg(++untitledCounter));
    addEditor(where ? where : activeTabs, editor);
    return editor;
}

void MainWindow::addEditor(QTabWidget *where, Editor *editor, int index)
{
    editor->setWordWrap(wrapAction->isChecked());
    editor->setWhitespaceVisible(whitespaceAction->isChecked());
    editor->setLineEndingsVisible(eolAction->isChecked());
    editor->setIndentGuidesVisible(indentGuideAction->isChecked());
    editor->setWrapSymbolVisible(wrapSymbolAction->isChecked());
    editor->setLineNumbersVisible(lineNumbersAction->isChecked());
    editor->setIndentation(prefs.tabWidth, prefs.useTabs);
    if (editor->QObject::property("fontApplied").isNull()) {
        editor->setFontSize(prefs.fontSize);
        editor->QObject::setProperty("fontApplied", true);
    }
    editor->send(SCI_SETZOOM, zoom);

    if (editor->QObject::property("connected").isNull()) {
        editor->QObject::setProperty("connected", true);
        connect(editor, &ScintillaEditBase::savePointChanged, this, [this, editor](bool) {
            refreshTab(editor);
            refreshWindow();
        });
        connect(editor, &ScintillaEditBase::updateUi, this, [this, editor](Scintilla::Update) {
            if (editor == currentEditor()) {
                refreshStatus();
            }
        });
        connect(editor, &ScintillaEditBase::modified, this, [this, editor](Scintilla::ModificationFlags, Scintilla::Position, Scintilla::Position, Scintilla::Position, const QByteArray &, Scintilla::Position, Scintilla::FoldLevel, Scintilla::FoldLevel) {
            if (editor == currentEditor()) {
                refreshStatus();
            }
        });
    }

    index = index < 0 ? where->addTab(editor, editor->title()) : where->insertTab(index, editor, editor->title());

    auto *close = new QToolButton(where);
    close->setObjectName(QStringLiteral("tabClose"));
    close->setAutoRaise(true);
    close->setIcon(closeCrossIcon());
    close->setIconSize(QSize(14, 14));
    close->setFixedSize(18, 18);
    close->setFocusPolicy(Qt::NoFocus);
    close->setToolTip(tr("Close"));
    connect(close, &QToolButton::clicked, this, [this, editor]() { closeEditor(editor); });
    where->tabBar()->setTabButton(index, QTabBar::RightSide, close);

    where->show();
    where->setCurrentIndex(index);
    activeTabs = where;
    refreshTab(editor);
    editor->QWidget::setFocus();
}

Editor *MainWindow::currentEditor() const
{
    auto *editor = qobject_cast<Editor *>(activeTabs->currentWidget());
    if (editor == nullptr) {
        editor = qobject_cast<Editor *>(primaryTabs->currentWidget());
    }
    return editor;
}

QTabWidget *MainWindow::tabsOf(Editor *editor) const
{
    if (primaryTabs->indexOf(editor) >= 0) {
        return primaryTabs;
    }
    if (secondaryTabs->indexOf(editor) >= 0) {
        return secondaryTabs;
    }
    return nullptr;
}

QList<Editor *> MainWindow::editors() const
{
    QList<Editor *> list;
    for (QTabWidget *tabs : {primaryTabs, secondaryTabs}) {
        for (int i = 0; i < tabs->count(); ++i) {
            if (auto *editor = qobject_cast<Editor *>(tabs->widget(i))) {
                list << editor;
            }
        }
    }
    return list;
}

void MainWindow::forEachEditor(const std::function<void(Editor *)> &call)
{
    for (Editor *editor : editors()) {
        call(editor);
    }
}

Editor *MainWindow::findOpen(const QString &path) const
{
    const QString target = QFileInfo(path).absoluteFilePath();
    for (Editor *editor : editors()) {
        if (editor->filePath() == target) {
            return editor;
        }
    }
    return nullptr;
}

void MainWindow::activate(Editor *editor)
{
    if (QTabWidget *where = tabsOf(editor)) {
        where->setCurrentWidget(editor);
        activeTabs = where;
        editor->QWidget::setFocus();
        refreshWindow();
        refreshStatus();
    }
}

// ---------------------------------------------------------------- files

Editor *MainWindow::openFile(const QString &path)
{
    if (Editor *existing = findOpen(path)) {
        activate(existing);
        return existing;
    }

    if (QFileInfo(path).isDir()) {
        openFolderAsWorkspace(path);
        return nullptr;
    }

    // Reuse a blank "new" tab instead of leaving it behind, empty.
    Editor *editor = currentEditor();
    const bool reuse = editor != nullptr && editor->isBlankUntitled() && activeTabs->count() == 1;
    if (!reuse) {
        editor = new Editor(this);
    }

    QString error;
    if (!editor->loadFile(path, &error)) {
        Alerts::warn(this, tr("The file \"%1\" could not be opened.").arg(QFileInfo(path).fileName()), error);
        if (!reuse) {
            editor->deleteLater();
        }
        return nullptr;
    }

    if (!reuse) {
        addEditor(activeTabs, editor);
    }

    watch(editor);
    addRecent(editor->filePath());
    refreshTab(editor);
    activate(editor);
    return editor;
}

void MainWindow::openWithDialog()
{
    QString start;
    if (Editor *editor = currentEditor(); editor && editor->hasFile()) {
        start = QFileInfo(editor->filePath()).absolutePath();
    }

    const QStringList files = QFileDialog::getOpenFileNames(this, tr("Open"), start);
    for (const QString &file : files) {
        openFile(file);
    }
}

bool MainWindow::save(Editor *editor)
{
    if (editor == nullptr) {
        return false;
    }
    if (!editor->hasFile()) {
        return saveAs(editor);
    }

    watcher->removePath(editor->filePath());
    QString error;
    const bool saved = editor->saveFile(editor->filePath(), &error);
    watch(editor);
    if (!saved) {
        Alerts::warn(this, tr("The file \"%1\" could not be saved.").arg(editor->title()), error);
        return false;
    }
    refreshTab(editor);
    refreshWindow();
    refreshStatus();
    return true;
}

bool MainWindow::saveAs(Editor *editor)
{
    if (editor == nullptr) {
        return false;
    }

    const QString suggested = editor->hasFile() ? editor->filePath() : editor->title() + QStringLiteral(".txt");
    const QString path = QFileDialog::getSaveFileName(this, tr("Save As"), suggested);
    if (path.isEmpty()) {
        return false;
    }

    if (editor->hasFile()) {
        watcher->removePath(editor->filePath());
    }
    QString error;
    if (!editor->saveFile(path, &error)) {
        Alerts::warn(this, tr("The file \"%1\" could not be saved.").arg(QFileInfo(path).fileName()), error);
        return false;
    }

    watch(editor);
    addRecent(editor->filePath());
    refreshTab(editor);
    refreshWindow();
    refreshStatus();
    return true;
}

void MainWindow::saveCopyAs(Editor *editor)
{
    if (editor == nullptr) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, tr("Save a Copy As"), editor->hasFile() ? editor->filePath() : editor->title());
    if (path.isEmpty()) {
        return;
    }
    QString error;
    if (!editor->writeCopy(path, &error)) {
        Alerts::warn(this, tr("The copy \"%1\" could not be saved.").arg(QFileInfo(path).fileName()), error);
    }
}

void MainWindow::saveAll()
{
    for (Editor *editor : editors()) {
        if (editor->isDirty()) {
            save(editor);
        }
    }
}

void MainWindow::reload(Editor *editor)
{
    if (editor == nullptr || !editor->hasFile()) {
        return;
    }
    if (editor->isDirty()) {
        if (!Alerts::confirm(this, tr("Reload \"%1\" from disk?").arg(editor->title()),
                             tr("The changes made here will be lost."), tr("Reload"), true)) {
            return;
        }
    }

    const int line = editor->currentLine();
    QString error;
    if (!editor->loadFile(editor->filePath(), &error)) {
        Alerts::warn(this, tr("The file \"%1\" could not be reloaded.").arg(editor->title()), error);
        return;
    }
    editor->goToLine(line);
    refreshTab(editor);
    refreshWindow();
    refreshStatus();
}

void MainWindow::rename(Editor *editor)
{
    if (editor == nullptr) {
        return;
    }
    if (!editor->hasFile()) {
        // An untitled document only has a tab name to change.
        bool ok = false;
        const QString name = QInputDialog::getText(this, tr("Rename"), tr("New name:"), QLineEdit::Normal, editor->title(), &ok);
        if (ok && !name.trimmed().isEmpty()) {
            editor->setUntitledName(name.trimmed());
            refreshTab(editor);
            refreshWindow();
        }
        return;
    }

    const QFileInfo info(editor->filePath());
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Rename"), tr("New name:"), QLineEdit::Normal, info.fileName(), &ok);
    if (!ok || name.isEmpty() || name == info.fileName()) {
        return;
    }

    const QString target = info.dir().filePath(name);
    if (QFileInfo::exists(target)) {
        Alerts::warn(this, tr("The name \"%1\" is already taken.").arg(name), tr("Please choose a different name."));
        return;
    }

    watcher->removePath(editor->filePath());
    if (!QFile::rename(editor->filePath(), target)) {
        Alerts::warn(this, tr("The file \"%1\" could not be renamed.").arg(info.fileName()));
        watch(editor);
        return;
    }
    editor->setFilePath(target);
    editor->diskTime = QFileInfo(target).lastModified();
    watch(editor);
    addRecent(target);
    refreshTab(editor);
    refreshWindow();
    refreshStatus();
}

void MainWindow::moveToTrash(Editor *editor)
{
    if (editor == nullptr || !editor->hasFile()) {
        return;
    }
    if (!Alerts::confirm(this, tr("Move \"%1\" to the Trash?").arg(editor->title()),
                         tr("The tab will be closed. You can get the file back from the Trash."),
                         tr("Move to Trash"), true)) {
        return;
    }

    watcher->removePath(editor->filePath());
    if (!QFile::moveToTrash(editor->filePath())) {
        Alerts::warn(this, tr("\"%1\" could not be moved to the Trash.").arg(editor->title()));
        watch(editor);
        return;
    }
    closeEditor(editor, false);
}

void MainWindow::exportAs(bool html)
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }

    const QString base = editor->hasFile() ? editor->filePath() : editor->title();
    const QString suggested = base + (html ? QStringLiteral(".html") : QStringLiteral(".rtf"));
    const QString path = QFileDialog::getSaveFileName(this, html ? tr("Export as HTML") : tr("Export as RTF"), suggested);
    if (path.isEmpty()) {
        return;
    }

    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(html ? editor->toHtml(false).toUtf8() : editor->toRtf(false));
        if (file.commit()) {
            return;
        }
    }
    Alerts::warn(this, tr("\"%1\" could not be written.").arg(QFileInfo(path).fileName()), file.errorString());
}

void MainWindow::copyAs(bool html)
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }
    const bool selection = !editor->selectionEmpty();
    auto *data = new QMimeData;
    if (html) {
        data->setHtml(editor->toHtml(selection));
    }
    else {
        data->setData(QStringLiteral("text/rtf"), editor->toRtf(selection));
        data->setData(QStringLiteral("application/rtf"), editor->toRtf(selection));
    }
    data->setText(selection ? QString::fromUtf8(editor->getSelText())
                            : QString::fromUtf8(editor->getText(editor->documentLength() + 1)));
    QApplication::clipboard()->setMimeData(data);
}

void MainWindow::print()
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }

    QPrinter printer(QPrinter::HighResolution);
    printer.setDocName(editor->title());
    QPrintDialog dialog(&printer, this);
    if (!editor->selectionEmpty()) {
        dialog.setOption(QAbstractPrintDialog::PrintSelection);
    }
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    // Printing goes through the HTML export, so the page keeps the colours.
    QTextDocument document;
    document.setHtml(editor->toHtml(printer.printRange() == QPrinter::Selection));
    document.print(&printer);
}

// ---------------------------------------------------------------- closing

bool MainWindow::confirmDiscard(Editor *editor)
{
    if (!editor->isDirty()) {
        return true;
    }

    activate(editor);
    switch (Alerts::askToSave(this, editor->title())) {
    case Alerts::SaveChoice::Save:
        return save(editor);
    case Alerts::SaveChoice::DontSave:
        return true;
    default:
        return false;
    }
}

bool MainWindow::closeEditor(Editor *editor, bool askToSave)
{
    if (editor == nullptr) {
        return false;
    }
    if (askToSave && !confirmDiscard(editor)) {
        return false;
    }

    if (editor == compareLeft || editor == compareRight) {
        clearCompare();
        if (!editors().contains(editor)) {
            return true;   // it was a temporary document and is gone already
        }
    }

    QTabWidget *where = tabsOf(editor);
    if (editor->hasFile()) {
        watcher->removePath(editor->filePath());
        recentlyClosed.removeAll(editor->filePath());
        recentlyClosed.append(editor->filePath());
    }
    if (where != nullptr) {
        where->removeTab(where->indexOf(editor));
    }
    editor->deleteLater();

    // The second view goes away when it runs out of tabs; the first one never
    // stays empty.
    if (secondaryTabs->count() == 0) {
        secondaryTabs->hide();
        activeTabs = primaryTabs;
    }
    if (primaryTabs->count() == 0) {
        if (secondaryTabs->count() > 0) {
            while (secondaryTabs->count() > 0) {
                auto *moved = qobject_cast<Editor *>(secondaryTabs->widget(0));
                secondaryTabs->removeTab(0);
                addEditor(primaryTabs, moved);
            }
            secondaryTabs->hide();
        }
        else if (!quitting) {
            newDocument(primaryTabs);
        }
        activeTabs = primaryTabs;
    }

    refreshWindow();
    refreshStatus();
    return true;
}

void MainWindow::closeMany(const QList<Editor *> &list)
{
    for (Editor *editor : list) {
        if (editor != nullptr && !closeEditor(editor)) {
            return;   // cancelled
        }
    }
}

void MainWindow::restoreClosed()
{
    while (!recentlyClosed.isEmpty()) {
        const QString path = recentlyClosed.takeLast();
        if (QFileInfo::exists(path)) {
            openFile(path);
            return;
        }
    }
}

// ---------------------------------------------------------------- recent files

void MainWindow::addRecent(const QString &path)
{
    recentFiles.removeAll(path);
    recentFiles.prepend(path);
    while (recentFiles.size() > MaxRecent) {
        recentFiles.removeLast();
    }
    QSettings().setValue(QStringLiteral("recent/files"), recentFiles);
    rebuildRecentMenu();
}

void MainWindow::rebuildRecentMenu()
{
    if (recentMenu == nullptr) {
        return;
    }
    recentMenu->clear();

    int number = 0;
    for (const QString &path : recentFiles) {
        QAction *item = recentMenu->addAction(QStringLiteral("%1: %2").arg(++number).arg(path));
        connect(item, &QAction::triggered, this, [this, path]() {
            if (QFileInfo::exists(path)) {
                openFile(path);
            }
            else {
                Alerts::inform(this, tr("\"%1\" no longer exists.").arg(QFileInfo(path).fileName()),
                               tr("It has been removed from the list of recent files."));
                recentFiles.removeAll(path);
                QSettings().setValue(QStringLiteral("recent/files"), recentFiles);
                rebuildRecentMenu();
            }
        });
    }

    recentMenu->addSeparator();
    QAction *openAll = recentMenu->addAction(tr("Open All Recent Files"));
    connect(openAll, &QAction::triggered, this, [this]() {
        const QStringList files = recentFiles;
        for (const QString &path : files) {
            if (QFileInfo::exists(path)) {
                openFile(path);
            }
        }
    });
    QAction *clear = recentMenu->addAction(tr("Clear Recent Files List"));
    connect(clear, &QAction::triggered, this, [this]() {
        recentFiles.clear();
        QSettings().setValue(QStringLiteral("recent/files"), recentFiles);
        rebuildRecentMenu();
    });
    openAll->setEnabled(!recentFiles.isEmpty());
    clear->setEnabled(!recentFiles.isEmpty());
}

// ---------------------------------------------------------------- outside changes

void MainWindow::watch(Editor *editor)
{
    if (editor->hasFile() && QFileInfo::exists(editor->filePath())) {
        watcher->addPath(editor->filePath());
    }
}

void MainWindow::onFileChanged(const QString &path)
{
    Editor *editor = findOpen(path);
    if (editor == nullptr) {
        return;
    }

    // Editors that save by replacing the file make the watcher drop it; give
    // the new file a moment to appear before deciding it was deleted.
    QTimer::singleShot(200, this, [this, editor, path]() {
        if (!editors().contains(editor) || editor->filePath() != path) {
            return;
        }

        const QFileInfo info(path);
        if (!info.exists()) {
            if (!editor->QObject::property("deletedNoticed").toBool()) {
                editor->QObject::setProperty("deletedNoticed", true);
                editor->setForcedDirty(true);
                refreshTab(editor);
                refreshWindow();
                statusBar()->showMessage(tr("\"%1\" was deleted from disk. Save it to keep it.").arg(path), 8000);
            }
            return;
        }

        editor->QObject::setProperty("deletedNoticed", QVariant());
        watcher->addPath(path);
        if (info.lastModified() == editor->diskTime) {
            return;   // our own save
        }
        editor->diskTime = info.lastModified();

        bool doReload = prefs.reloadSilently && !editor->isDirty();
        if (!doReload) {
            activate(editor);
            doReload = editor->isDirty()
                ? Alerts::confirm(this, tr("\"%1\" was changed by another program.").arg(editor->title()),
                                  tr("Reload it from disk? The changes made here will be lost."), tr("Reload"), true)
                : Alerts::confirm(this, tr("\"%1\" was changed by another program.").arg(editor->title()),
                                  tr("Do you want to reload it?"), tr("Reload"));
        }
        if (doReload) {
            const int line = editor->currentLine();
            QString error;
            if (editor->loadFile(path, &error)) {
                editor->goToLine(line);
                refreshTab(editor);
                refreshWindow();
                refreshStatus();
            }
        }
    });
}

// ---------------------------------------------------------------- display

void MainWindow::refreshTab(Editor *editor)
{
    QTabWidget *where = tabsOf(editor);
    if (where == nullptr) {
        return;
    }
    const int index = where->indexOf(editor);
    where->setTabText(index, editor->title());
    where->setTabIcon(index, Icons::get(QStringLiteral("save"), editor->isDirty() ? UnsavedColour : SavedColour, editor->isDirty() ? QColor(250, 170, 170) : QColor(170, 200, 245)));
    where->setTabToolTip(index, editor->hasFile() ? editor->filePath() : editor->title());
}

void MainWindow::refreshWindow()
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        setWindowTitle(QStringLiteral("Note++"));
        return;
    }

    // The [*] placeholder lets Qt show the unsaved state: on macOS, as the dot
    // in the window's close button.
    setWindowTitle((editor->hasFile() ? editor->filePath() : editor->title()) + QStringLiteral("[*]"));
    setWindowFilePath(editor->hasFile() ? editor->filePath() : QString());
    setWindowModified(editor->isDirty());
}

void MainWindow::refreshStatus()
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }

    const QLocale locale;
    typeLabel->setText(editor->language()->name);
    sizeLabel->setText(tr("Length: %1    Lines: %2")
                           .arg(locale.toString(editor->documentLength()), locale.toString(editor->lineCount())));
    positionLabel->setText(tr("Ln: %1    Col: %2    Sel: %3 | %4")
                               .arg(locale.toString(editor->currentLine()), locale.toString(editor->currentColumn()),
                                    locale.toString(editor->selectedCharacters()), locale.toString(editor->selectedLines())));
    eolLabel->setText(editor->lineEndingName());
    encodingLabel->setText(QStringLiteral("UTF-8"));
    overtypeLabel->setText(editor->isOvertype() ? QStringLiteral("OVR") : QStringLiteral("INS"));

    for (QAction *item : languageGroup->actions()) {
        if (item->data().toString() == editor->language()->name) {
            item->setChecked(true);
            break;
        }
    }
}

void MainWindow::showTabMenu(QTabWidget *where, const QPoint &position)
{
    const int index = where->tabBar()->tabAt(position);
    auto *editor = qobject_cast<Editor *>(where->widget(index));
    if (editor == nullptr) {
        return;
    }
    activate(editor);

    QMenu menu(this);
    menu.addAction(tr("Close"), this, [this, editor]() { closeEditor(editor); });
    menu.addAction(tr("Close All But This"), this, [this, editor]() {
        QList<Editor *> list = editors();
        list.removeAll(editor);
        closeMany(list);
    });
    menu.addAction(tr("Close All to the Left"), this, [this, where, editor]() {
        QList<Editor *> list;
        for (int i = 0; i < where->indexOf(editor); ++i) {
            list << qobject_cast<Editor *>(where->widget(i));
        }
        closeMany(list);
    });
    menu.addAction(tr("Close All to the Right"), this, [this, where, editor]() {
        QList<Editor *> list;
        for (int i = where->indexOf(editor) + 1; i < where->count(); ++i) {
            list << qobject_cast<Editor *>(where->widget(i));
        }
        closeMany(list);
    });
    menu.addSeparator();
    menu.addAction(tr("Save"), this, [this, editor]() { save(editor); });
    menu.addAction(tr("Save As..."), this, [this, editor]() { saveAs(editor); });
    menu.addAction(tr("Rename..."), this, [this, editor]() { rename(editor); });
    menu.addAction(tr("Reload"), this, [this, editor]() { reload(editor); })->setEnabled(editor->hasFile());
    menu.addAction(tr("Move to Trash..."), this, [this, editor]() { moveToTrash(editor); })->setEnabled(editor->hasFile());
    menu.addSeparator();
    menu.addAction(tr("Copy Full Path"), this, [editor]() { QApplication::clipboard()->setText(editor->hasFile() ? editor->filePath() : editor->title()); });
    menu.addAction(tr("Copy File Name"), this, [editor]() { QApplication::clipboard()->setText(editor->title()); });
    menu.addAction(tr("Copy File Directory"), this, [editor]() {
        QApplication::clipboard()->setText(QFileInfo(editor->filePath()).absolutePath());
    })->setEnabled(editor->hasFile());
    menu.addSeparator();
    menu.addAction(tr("Show in Finder"), this, [editor]() {
        QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-R"), editor->filePath()});
    })->setEnabled(editor->hasFile());
    menu.addAction(tr("Open Terminal Here"), this, [editor]() {
        QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-a"), QStringLiteral("Terminal"), QFileInfo(editor->filePath()).absolutePath()});
    })->setEnabled(editor->hasFile());
    menu.addSeparator();
    menu.addAction(where == primaryTabs ? tr("Move to Other View") : tr("Move Back to Main View"), this, [this]() {
        moveToOtherView(splitter->orientation());
    });
    menu.exec(where->tabBar()->mapToGlobal(position));
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // Middle click on a tab closes it; double click on the empty part of the
    // tab bar opens a new document, as in the classic Windows editors.
    if (auto *bar = qobject_cast<QTabBar *>(watched)) {
        auto *where = qobject_cast<QTabWidget *>(bar->parentWidget());
        if (where != nullptr && (event->type() == QEvent::MouseButtonRelease || event->type() == QEvent::MouseButtonDblClick)) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            const int index = bar->tabAt(mouse->position().toPoint());
            if (event->type() == QEvent::MouseButtonRelease && mouse->button() == Qt::MiddleButton && index >= 0) {
                closeEditor(qobject_cast<Editor *>(where->widget(index)));
                return true;
            }
            if (event->type() == QEvent::MouseButtonDblClick && mouse->button() == Qt::LeftButton && index < 0) {
                newDocument(where);
                return true;
            }
        }
    }
    // The tab bar is only as wide as its tabs: a double click further right,
    // on the same strip, reaches the tab widget instead.
    if (auto *where = qobject_cast<QTabWidget *>(watched); where != nullptr && (where == primaryTabs || where == secondaryTabs)
        && event->type() == QEvent::MouseButtonDblClick) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        const QRect bar = where->tabBar()->geometry();
        if (mouse->button() == Qt::LeftButton && mouse->position().y() >= bar.top() && mouse->position().y() <= bar.bottom()
            && mouse->position().x() > bar.right()) {
            newDocument(where);
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

// ---------------------------------------------------------------- search

void MainWindow::openFind(bool replacing)
{
    Editor *editor = currentEditor();
    const QString seed = editor && !editor->selectionEmpty() ? QString::fromUtf8(editor->getSelText()) : QString();
    findDialog->open(replacing ? FindReplaceDialog::Mode::Replace : FindReplaceDialog::Mode::Find, seed);
}

void MainWindow::findNext(bool forward)
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }
    if (lastFindText.isEmpty()) {
        openFind(false);
        return;
    }
    if (!editor->find(lastFindText, forward, lastFindFlags)) {
        statusBar()->showMessage(tr("Can't find the text \"%1\"").arg(lastFindText), 4000);
    }
}

void MainWindow::selectAndFind(bool forward)
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }
    const QString word = editor->wordOrSelection();
    if (word.isEmpty()) {
        return;
    }
    lastFindText = word;
    lastFindFlags = Editor::searchFlags(true, false, false);
    if (editor->selectionEmpty()) {
        // Start from the word itself, so the next one is found and not this.
        const auto caret = editor->currentPos();
        editor->setSel(editor->wordStartPosition(caret, true), editor->wordEndPosition(caret, true));
    }
    editor->find(lastFindText, forward, lastFindFlags);
}

void MainWindow::openQuickFind()
{
    Editor *editor = currentEditor();
    findBar->open(editor && !editor->selectionEmpty() ? QString::fromUtf8(editor->getSelText()) : QString());
}

void MainWindow::quickFind(bool forward)
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }
    lastFindText = findBar->text();
    lastFindFlags = Editor::searchFlags(findBar->matchCase(), false, false);
    findBar->showResult(editor->find(lastFindText, forward, lastFindFlags));
}

void MainWindow::searchAndBookmark()
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }
    bool ok = false;
    const QString text = QInputDialog::getText(this, tr("Search and Bookmark Lines"), tr("Bookmark every line containing:"),
                                               QLineEdit::Normal, editor->wordOrSelection(), &ok);
    if (ok && !text.isEmpty()) {
        const int count = editor->markMatches(text, 0, 0, true);
        statusBar()->showMessage(tr("%1 matches bookmarked").arg(count), 4000);
    }
}

void MainWindow::goToLine()
{
    Editor *editor = currentEditor();
    if (editor == nullptr) {
        return;
    }
    bool ok = false;
    const int line = QInputDialog::getInt(this, tr("Go to Line"),
                                          tr("Line number (1 - %1):").arg(editor->lineCount()),
                                          editor->currentLine(), 1, editor->lineCount(), 1, &ok);
    if (ok) {
        editor->goToLine(line);
    }
}

void MainWindow::openLocation(const QString &path, int line, int column, int length)
{
    Editor *editor = openFile(path);
    if (editor == nullptr) {
        return;
    }
    editor->goToLine(line);
    const auto start = editor->positionFromLine(line - 1) + column;
    editor->setSel(start, start + length);
    editor->QWidget::setFocus();
}

// ---------------------------------------------------------------- views

void MainWindow::moveToOtherView(Qt::Orientation orientation)
{
    Editor *editor = currentEditor();
    QTabWidget *from = tabsOf(editor);
    if (editor == nullptr || from == nullptr) {
        return;
    }
    QTabWidget *to = from == primaryTabs ? secondaryTabs : primaryTabs;

    // The first view must keep at least one document.
    if (from == primaryTabs && primaryTabs->count() == 1) {
        newDocument(primaryTabs);
    }

    splitter->setOrientation(orientation);
    from->removeTab(from->indexOf(editor));
    addEditor(to, editor);
    if (secondaryTabs->count() == 0) {
        secondaryTabs->hide();
    }
    else {
        splitter->setSizes({1, 1});
    }
    activate(editor);
}

void MainWindow::openFolderAsWorkspace(const QString &chosen)
{
    QString folder = chosen;
    if (folder.isEmpty()) {
        folder = QFileDialog::getExistingDirectory(this, tr("Open Folder as Workspace"));
        if (folder.isEmpty()) {
            return;
        }
    }
    workspaceModel->setRootPath(folder);
    workspaceTree->setRootIndex(workspaceModel->index(folder));
    workspaceDock->setWindowTitle(QFileInfo(folder).fileName());
    workspaceDock->show();
    QSettings().setValue(QStringLiteral("session/workspace"), folder);
}

void MainWindow::applyPreferences()
{
    forEachEditor([this](Editor *editor) {
        editor->setIndentation(prefs.tabWidth, prefs.useTabs);
        editor->setFontSize(prefs.fontSize);
    });
    toolBar->setVisible(prefs.showToolBar);
    statusBar()->setVisible(prefs.showStatusBar);
    toolBarAction->setChecked(prefs.showToolBar);
    statusBarAction->setChecked(prefs.showStatusBar);
}

QStringList MainWindow::themeFolders() const
{
    // Themes shipped inside the application, then the user's own.
    return {QDir(QApplication::applicationDirPath()).filePath(QStringLiteral("../Resources/themes")),
            Themes::userFolder()};
}

void MainWindow::rebuildThemeMenu()
{
    themeMenu->clear();
    for (QAction *old : themeMenu->findChildren<QAction *>(Qt::FindDirectChildrenOnly)) {
        if (old->isCheckable()) {
            delete old;
        }
    }
    auto *group = new QActionGroup(themeMenu);

    // Sections in a fixed order, then any other category a theme file brings.
    QStringList sections = {QStringLiteral("Light"), QStringLiteral("Dark"), QStringLiteral("Retro Games"), QStringLiteral("Retro & Neon")};
    for (const Theme &theme : Themes::all()) {
        if (!sections.contains(theme.section())) {
            sections << theme.section();
        }
    }

    // The themes go in a list with its own scroll bar, so a long collection
    // does not cover the screen (a plain menu only scrolls past the screen edge).
    auto *list = new QListWidget;
    list->setObjectName(QStringLiteral("themeList"));
    list->setFrameShape(QFrame::NoFrame);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list->setMouseTracking(true);
    list->setFocusPolicy(Qt::NoFocus);
    list->setStyleSheet(QStringLiteral(
        "QListWidget { background: transparent; border: none; outline: none; color: palette(text); }"
        "QListWidget::item { padding: 2px 6px; border: none; border-radius: 4px; }"
        "QListWidget::item:hover:enabled, QListWidget::item:selected:enabled { background: palette(highlight); color: palette(highlighted-text); }"));

    // A check mark for the current theme, and the same blank width for the others.
    const int markSize = 14;
    QPixmap blank(markSize * 2, markSize * 2);
    blank.setDevicePixelRatio(2);
    blank.fill(Qt::transparent);
    QPixmap check = blank;
    {
        QPainter painter(&check);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(list->palette().color(QPalette::Text), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPolyline(QPolygonF({QPointF(3, 7.5), QPointF(6, 10.5), QPointF(11.5, 4)}));
    }
    list->setIconSize(QSize(markSize, markSize));

    QListWidgetItem *currentItem = nullptr;
    for (const QString &section : std::as_const(sections)) {
        QList<const Theme *> members;
        for (const Theme &theme : Themes::all()) {
            if (theme.section() == section) {
                members << &theme;
            }
        }
        if (members.isEmpty()) {
            continue;
        }
        auto *title = new QListWidgetItem(section, list);
        title->setFlags(Qt::NoItemFlags);
        QFont font = list->font();
        font.setBold(true);
        font.setPointSizeF(font.pointSizeF() * 0.85);
        title->setFont(font);
        if (list->count() > 1) {
            title->setSizeHint(QSize(0, list->fontMetrics().height() + 14));
            title->setTextAlignment(Qt::AlignLeft | Qt::AlignBottom);
        }

        for (const Theme *theme : std::as_const(members)) {
            // Each theme also has an action, used by the list and by anything
            // that switches themes by name.
            auto *action = new QAction(theme->name, themeMenu);
            action->setCheckable(true);
            action->setChecked(theme->name == Themes::current().name);
            group->addAction(action);
            const QString name = theme->name;
            connect(action, &QAction::triggered, this, [this, name]() { applyTheme(name); });

            auto *item = new QListWidgetItem(QIcon(action->isChecked() ? check : blank), theme->name, list);
            item->setData(Qt::UserRole, QVariant::fromValue(static_cast<QObject *>(action)));
            if (action->isChecked()) {
                currentItem = item;
            }
        }
    }

    int rowsHeight = 0;
    for (int i = 0; i < list->count(); ++i) {
        rowsHeight += list->sizeHintForRow(i) > 0 ? list->sizeHintForRow(i) : list->fontMetrics().height() + 6;
    }
    const QScreen *screen = this->screen() != nullptr ? this->screen() : QGuiApplication::primaryScreen();
    const int available = screen != nullptr ? screen->availableGeometry().height() : 800;
    const int maxHeight = qMin(440, available / 2);
    list->setFixedHeight(qMin(rowsHeight + 4, maxHeight));
    list->setMinimumWidth(list->sizeHintForColumn(0) + 36);

    connect(list, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (auto *action = qobject_cast<QAction *>(item->data(Qt::UserRole).value<QObject *>())) {
            // Close the whole menu chain first, then switch.
            for (QWidget *widget = themeMenu; widget != nullptr; widget = widget->parentWidget()) {
                if (auto *menu = qobject_cast<QMenu *>(widget)) {
                    menu->close();
                }
            }
            action->trigger();
        }
    });
    connect(list, &QListWidget::itemEntered, list, [list](QListWidgetItem *item) {
        if (item->flags() & Qt::ItemIsEnabled) {
            list->setCurrentItem(item);
        }
    });
    connect(themeMenu, &QMenu::aboutToShow, list, [list, currentItem]() {
        if (currentItem != nullptr) {
            list->scrollToItem(currentItem, QAbstractItemView::PositionAtCenter);
        }
        list->clearSelection();
    });

    auto *holder = new QWidgetAction(themeMenu);
    holder->setDefaultWidget(list);
    themeMenu->addAction(holder);
    themeMenu->addSeparator();

    themeMenu->addAction(tr("Import Theme..."), this, [this]() {
        const QString path = QFileDialog::getOpenFileName(this, tr("Import Theme"), QString(), tr("Theme files (*.json)"));
        if (path.isEmpty()) {
            return;
        }
        QFile input(path);
        Theme theme;
        QString error;
        if (!input.open(QIODevice::ReadOnly) || !Themes::fromJson(input.readAll(), &theme, &error)) {
            Alerts::warn(this, tr("\"%1\" is not a theme Note++ can read.").arg(QFileInfo(path).fileName()),
                         error.isEmpty() ? input.errorString() : error);
            return;
        }
        QDir().mkpath(Themes::userFolder());
        const QString target = QDir(Themes::userFolder()).filePath(QFileInfo(path).fileName());
        if (QFileInfo(target) != QFileInfo(path)) {
            QFile::remove(target);
            if (!QFile::copy(path, target)) {
                Alerts::warn(this, tr("The theme could not be copied to the themes folder."), Themes::userFolder());
                return;
            }
        }
        Themes::loadFolders(themeFolders());
        applyTheme(theme.name);
        rebuildThemeMenu();
    });
    themeMenu->addAction(tr("Export Current Theme..."), this, [this]() {
        const Theme &theme = Themes::current();
        const QString path = QFileDialog::getSaveFileName(this, tr("Export Theme"),
            QDir::home().filePath(theme.name.toLower().replace(QLatin1Char(' '), QLatin1Char('-')) + QStringLiteral(".json")),
            tr("Theme files (*.json)"));
        if (path.isEmpty()) {
            return;
        }
        QSaveFile output(path);
        if (!output.open(QIODevice::WriteOnly) || output.write(Themes::toJson(theme)) < 0 || !output.commit()) {
            Alerts::warn(this, tr("The theme could not be saved."), output.errorString());
        }
    });
    themeMenu->addAction(tr("Open Themes Folder"), this, []() {
        QDir().mkpath(Themes::userFolder());
        QProcess::startDetached(QStringLiteral("open"), {Themes::userFolder()});
    });
    themeMenu->addAction(tr("Reload Themes"), this, [this]() {
        const QStringList problems = Themes::loadFolders(themeFolders());
        rebuildThemeMenu();
        applyTheme(Themes::current().name);
        if (!problems.isEmpty()) {
            Alerts::warn(this, tr("Some theme files could not be read."), problems.join(QLatin1Char('\n')));
        }
    });
}

void MainWindow::applyTheme(const QString &name)
{
    Themes::setCurrent(name);
    prefs.theme = Themes::current().name;
    prefs.save();

    qApp->setStyleSheet(chromeStyleSheet(Themes::current()));
    if (themeMenu != nullptr) {
        // Moves the check mark. Later, because this can run from inside the list
        // or an action that the rebuild replaces.
        QTimer::singleShot(0, this, [this]() { rebuildThemeMenu(); });
    }

    // Icons are drawn for the theme, so they are made again.
    for (QAction *item : std::as_const(registered)) {
        const QString icon = item->property("iconName").toString();
        if (!icon.isEmpty()) {
            item->setIcon(toolIcon(icon));
        }
    }
    forEachEditor([this](Editor *editor) {
        editor->setLanguage(editor->language());
        refreshTab(editor);
    });
}

void MainWindow::toggleFullScreen()
{
    isFullScreen() ? showNormal() : showFullScreen();
}

// ---------------------------------------------------------------- compare

Editor *MainWindow::pickCompareTarget(Editor *current)
{
    if (current == nullptr) {
        return nullptr;
    }

    // Two views open: compare what each one shows.
    if (secondaryTabs->isVisible() && secondaryTabs->count() > 0) {
        QTabWidget *other = tabsOf(current) == primaryTabs ? secondaryTabs : primaryTabs;
        if (auto *editor = qobject_cast<Editor *>(other->currentWidget()); editor && editor != current) {
            return editor;
        }
    }

    QList<Editor *> candidates = editors();
    candidates.removeAll(current);
    for (const QPointer<Editor> &temporary : std::as_const(compareTemporary)) {
        candidates.removeAll(temporary.data());
    }
    if (candidates.isEmpty()) {
        Alerts::inform(this, tr("There is no other document to compare with."),
                       tr("Open a second file, or use Compare with File, Compare to Saved Version or Compare with Clipboard."));
        return nullptr;
    }
    if (candidates.size() == 1) {
        return candidates.first();
    }

    QStringList names;
    for (Editor *editor : std::as_const(candidates)) {
        names << (editor->hasFile() ? QStringLiteral("%1  —  %2").arg(editor->title(), QFileInfo(editor->filePath()).absolutePath())
                                    : editor->title());
    }
    bool ok = false;
    const QString chosen = QInputDialog::getItem(this, tr("Compare"), tr("Compare \"%1\" with:").arg(current->title()),
                                                 names, 0, false, &ok);
    if (!ok) {
        return nullptr;
    }
    return candidates.value(static_cast<int>(names.indexOf(chosen)));
}

Editor *MainWindow::temporaryDocument(const QString &title, const QByteArray &text, const Language *language)
{
    auto *editor = new Editor(this);
    editor->setUntitledName(title);
    editor->send(SCI_APPENDTEXT, text.size(), reinterpret_cast<sptr_t>(text.constData()));
    editor->send(SCI_EMPTYUNDOBUFFER);
    editor->send(SCI_SETSAVEPOINT);
    if (text.contains("\r\n")) {
        editor->send(SCI_SETEOLMODE, SC_EOL_CRLF);
    }
    editor->setLanguage(language);
    editor->send(SCI_SETREADONLY, 1);
    addEditor(activeTabs, editor);
    compareTemporary.append(editor);
    return editor;
}

void MainWindow::placeInView(Editor *editor, QTabWidget *where)
{
    QTabWidget *from = tabsOf(editor);
    if (from == nullptr || from == where) {
        return;
    }
    from->removeTab(from->indexOf(editor));
    addEditor(where, editor);
    if (primaryTabs->count() == 0) {
        newDocument(primaryTabs);
    }
}

void MainWindow::compareWith(Editor *right, Editor *left)
{
    if (left == nullptr || right == nullptr || left == right) {
        return;
    }
    clearCompare();

    compareLeft = left;
    compareRight = right;

    // Original on the left, the other on the right, side by side.
    splitter->setOrientation(Qt::Horizontal);
    placeInView(left, primaryTabs);
    placeInView(right, secondaryTabs);
    primaryTabs->setCurrentWidget(left);
    secondaryTabs->setCurrentWidget(right);
    secondaryTabs->show();
    splitter->setSizes({1, 1});

    for (Editor *editor : {left, right}) {
        editor->setWordWrap(false);   // wrapped lines would break the alignment
        compareConnections << connect(editor, &ScintillaEditBase::updateUi, this, [this, editor](Scintilla::Update updated) {
            if (static_cast<int>(updated) & (SC_UPDATE_V_SCROLL | SC_UPDATE_H_SCROLL)) {
                syncScroll(editor);
            }
        });
        compareConnections << connect(editor, &ScintillaEditBase::modified, this,
            [this](Scintilla::ModificationFlags type, Scintilla::Position, Scintilla::Position, Scintilla::Position,
                   const QByteArray &, Scintilla::Position, Scintilla::FoldLevel, Scintilla::FoldLevel) {
                if ((static_cast<int>(type) & (SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT)) && autoRecompareAction->isChecked()) {
                    compareTimer->start();
                }
            });
    }

    runCompare();
    if (compareLeft && compareRight) {
        activate(right);
        jumpToDifference(2);
    }
}

void MainWindow::runCompare()
{
    if (!compareLeft || !compareRight) {
        return;
    }

    auto linesOf = [](Editor *editor) {
        QList<QByteArray> lines;
        const int count = editor->lineCount();
        lines.reserve(count);
        for (int i = 0; i < count; ++i) {
            lines << editor->textRange(editor->positionFromLine(i), editor->lineEndPosition(i));
        }
        return lines;
    };
    const QList<QByteArray> leftLines = linesOf(compareLeft);
    const QList<QByteArray> rightLines = linesOf(compareRight);
    compareResult = Compare::lines(leftLines, rightLines, compareOptions);

    if (compareResult.identical()) {
        const bool firstRun = !compareLeft->hasCompareMarks() && !compareRight->hasCompareMarks();
        const QString left = compareLeft->title();
        const QString right = compareRight->title();
        clearCompare();
        if (firstRun) {
            Alerts::inform(this, tr("The files are identical."),
                           tr("\"%1\" and \"%2\" have the same content%3.")
                               .arg(left, right,
                                    compareOptions.ignoreWhitespace || compareOptions.ignoreCase || compareOptions.ignoreEmptyLines
                                        ? tr(", with the selected Ignore options") : QString()));
        }
        else {
            statusBar()->showMessage(tr("The files are now identical."), 5000);
        }
        return;
    }

    for (Editor *editor : {compareLeft.data(), compareRight.data()}) {
        editor->clearCompare();
    }
    for (int i = 0; i < compareResult.left.size(); ++i) {
        compareLeft->markCompareLine(i, compareResult.left[i]);
        compareLeft->addComparePadding(i, compareResult.leftPadding[i]);
    }
    for (int i = 0; i < compareResult.right.size(); ++i) {
        compareRight->markCompareLine(i, compareResult.right[i]);
        compareRight->addComparePadding(i, compareResult.rightPadding[i]);
    }
    for (const auto &[left, right] : std::as_const(compareResult.changedPairs)) {
        int startA = 0, endA = 0, startB = 0, endB = 0;
        Compare::changedSpan(leftLines[left], rightLines[right], &startA, &endA, &startB, &endB);
        compareLeft->markCompareSpan(left, startA, endA);
        compareRight->markCompareSpan(right, startB, endB);
    }

    compareLabel->setText(tr("Compare: %1 added, %2 removed, %3 changed")
                              .arg(compareResult.added).arg(compareResult.removed).arg(compareResult.changed));
    compareLabel->show();
    syncScroll(currentEditor() == compareLeft ? compareLeft.data() : compareRight.data());
}

void MainWindow::clearCompare()
{
    compareTimer->stop();
    for (const QMetaObject::Connection &connection : std::as_const(compareConnections)) {
        disconnect(connection);
    }
    compareConnections.clear();

    for (Editor *editor : {compareLeft.data(), compareRight.data()}) {
        if (editor != nullptr) {
            editor->clearCompare();
            editor->setWordWrap(wrapAction->isChecked());
        }
    }
    compareLeft.clear();
    compareRight.clear();
    compareResult = CompareResult();
    compareLabel->hide();

    // The saved version and clipboard copies only existed for the comparison.
    const QList<QPointer<Editor>> temporary = compareTemporary;
    compareTemporary.clear();
    for (const QPointer<Editor> &editor : temporary) {
        if (editor) {
            closeEditor(editor, false);
        }
    }
}

void MainWindow::syncScroll(Editor *from)
{
    if (syncingScroll || !syncScrollAction->isChecked() || !compareLeft || !compareRight) {
        return;
    }
    Editor *to = from == compareLeft ? compareRight.data() : compareLeft.data();
    if (from != compareLeft && from != compareRight) {
        return;
    }

    // Padding that could not go above the first line shifts one side.
    const int fromTop = from == compareLeft ? compareResult.leftTopPadding : compareResult.rightTopPadding;
    const int toTop = from == compareLeft ? compareResult.rightTopPadding : compareResult.leftTopPadding;

    syncingScroll = true;
    to->send(SCI_SETFIRSTVISIBLELINE, qMax<sptr_t>(0, from->send(SCI_GETFIRSTVISIBLELINE) + fromTop - toTop));
    to->send(SCI_SETXOFFSET, from->send(SCI_GETXOFFSET));
    syncingScroll = false;
}

void MainWindow::jumpToDifference(int where)
{
    if (!compareLeft || !compareRight || compareResult.blocks.isEmpty()) {
        statusBar()->showMessage(tr("Nothing is being compared. Use Compare first."), 4000);
        return;
    }

    Editor *editor = currentEditor();
    if (editor != compareLeft && editor != compareRight) {
        editor = compareRight;
    }
    const bool left = editor == compareLeft;
    auto lineOf = [&](int block) { return left ? compareResult.blocks[block].first : compareResult.blocks[block].second; };

    const int count = static_cast<int>(compareResult.blocks.size());
    const int caretLine = editor->currentLine() - 1;
    int target = 0;
    if (where == 2) {
        target = 0;
    }
    else if (where == -2) {
        target = count - 1;
    }
    else if (where > 0) {
        target = 0;   // wraps to the first one
        for (int i = 0; i < count; ++i) {
            if (lineOf(i) > caretLine) {
                target = i;
                break;
            }
        }
    }
    else {
        target = count - 1;   // wraps to the last one
        for (int i = count - 1; i >= 0; --i) {
            if (lineOf(i) < caretLine) {
                target = i;
                break;
            }
        }
    }

    const int line = qMin(lineOf(target), editor->lineCount() - 1);
    editor->send(SCI_GOTOLINE, line);
    editor->send(SCI_SETFIRSTVISIBLELINE, qMax(0, static_cast<int>(editor->send(SCI_VISIBLEFROMDOCLINE, line)) - 5));
    activate(editor);
    syncScroll(editor);
    statusBar()->showMessage(tr("Difference %1 of %2").arg(target + 1).arg(count), 3000);
}

// ---------------------------------------------------------------- session

QString MainWindow::sessionFolder() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/session");
}

void MainWindow::saveSession()
{
    QSettings settings;
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    settings.setValue(QStringLiteral("window/state"), saveState());
    settings.setValue(QStringLiteral("view/wordWrap"), wrapAction->isChecked());
    settings.setValue(QStringLiteral("view/whitespace"), whitespaceAction->isChecked());
    settings.setValue(QStringLiteral("view/eol"), eolAction->isChecked());
    settings.setValue(QStringLiteral("view/indentGuide"), indentGuideAction->isChecked());
    settings.setValue(QStringLiteral("view/wrapSymbol"), wrapSymbolAction->isChecked());
    settings.setValue(QStringLiteral("view/lineNumbers"), lineNumbersAction->isChecked());
    settings.setValue(QStringLiteral("view/zoom"), zoom);
    settings.setValue(QStringLiteral("session/workspaceOpen"), workspaceDock->isVisible());

    // Each tab: its file, its place in the file, and for unsaved work a copy
    // of the text, so quitting never loses anything.
    QDir folder(sessionFolder());
    folder.removeRecursively();
    folder.mkpath(QStringLiteral("."));

    settings.remove(QStringLiteral("session/tabs"));
    settings.beginWriteArray(QStringLiteral("session/tabs"));
    int row = 0;
    const QList<Editor *> all = editors();
    for (Editor *editor : all) {
        if (editor->isBlankUntitled() || compareTemporary.contains(editor)) {
            continue;
        }
        settings.setArrayIndex(row);
        settings.setValue(QStringLiteral("path"), editor->filePath());
        settings.setValue(QStringLiteral("title"), editor->title());
        settings.setValue(QStringLiteral("secondary"), tabsOf(editor) == secondaryTabs);
        settings.setValue(QStringLiteral("current"), editor == currentEditor());
        settings.setValue(QStringLiteral("line"), editor->currentLine());
        settings.setValue(QStringLiteral("firstVisible"), static_cast<int>(editor->firstVisibleLine()));
        settings.setValue(QStringLiteral("language"), editor->language()->name);
        if (editor->isDirty()) {
            const QString backup = folder.filePath(QStringLiteral("tab-%1.txt").arg(row));
            QString error;
            editor->writeCopy(backup, &error);
            settings.setValue(QStringLiteral("backup"), backup);
        }
        else {
            settings.setValue(QStringLiteral("backup"), QString());
        }
        ++row;
    }
    settings.endArray();
    settings.setValue(QStringLiteral("session/orientation"), static_cast<int>(splitter->orientation()));
}

void MainWindow::restoreSession()
{
    QSettings settings;
    restoreGeometry(settings.value(QStringLiteral("window/geometry")).toByteArray());
    restoreState(settings.value(QStringLiteral("window/state")).toByteArray());
    zoom = settings.value(QStringLiteral("view/zoom"), 0).toInt();
    splitter->setOrientation(static_cast<Qt::Orientation>(settings.value(QStringLiteral("session/orientation"), Qt::Horizontal).toInt()));

    const QString workspace = settings.value(QStringLiteral("session/workspace")).toString();
    if (settings.value(QStringLiteral("session/workspaceOpen"), false).toBool() && QFileInfo(workspace).isDir()) {
        openFolderAsWorkspace(workspace);
    }
    else {
        workspaceDock->hide();
    }
    resultsDock->hide();

    Editor *current = nullptr;
    if (prefs.restoreSession) {
        const int count = settings.beginReadArray(QStringLiteral("session/tabs"));
        for (int row = 0; row < count; ++row) {
            settings.setArrayIndex(row);
            const QString path = settings.value(QStringLiteral("path")).toString();
            const QString backup = settings.value(QStringLiteral("backup")).toString();
            const bool secondary = settings.value(QStringLiteral("secondary")).toBool();

            auto *editor = new Editor(this);
            QString error;
            bool loaded = false;
            if (!backup.isEmpty() && QFileInfo::exists(backup)) {
                loaded = editor->loadFile(backup, &error);
                if (loaded) {
                    if (path.isEmpty()) {
                        editor->forgetFilePath();
                        editor->setUntitledName(settings.value(QStringLiteral("title")).toString());
                    }
                    else {
                        editor->setFilePath(path);
                        editor->diskTime = QFileInfo(path).lastModified();
                    }

                    // Unsaved only if the text really differs from the file.
                    QFile original(path);
                    QFile copy(backup);
                    const bool same = !path.isEmpty() && original.open(QIODevice::ReadOnly)
                                      && copy.open(QIODevice::ReadOnly) && original.readAll() == copy.readAll();
                    editor->setForcedDirty(!same);
                }
            }
            else if (!path.isEmpty() && QFileInfo::exists(path)) {
                loaded = editor->loadFile(path, &error);
            }

            if (!loaded) {
                delete editor;
                continue;
            }

            if (const Language *language = Languages::byName(settings.value(QStringLiteral("language")).toString())) {
                editor->setLanguage(language);
            }

            // Untitled names continue the count where it was.
            const QString title = editor->title();
            if (!editor->hasFile() && title.startsWith(QStringLiteral("new "))) {
                untitledCounter = qMax(untitledCounter, title.mid(4).toInt());
            }

            addEditor(secondary ? secondaryTabs : primaryTabs, editor);
            editor->goToLine(settings.value(QStringLiteral("line"), 1).toInt());
            editor->setFirstVisibleLine(settings.value(QStringLiteral("firstVisible"), 0).toInt());
            watch(editor);
            refreshTab(editor);
            if (settings.value(QStringLiteral("current")).toBool()) {
                current = editor;
            }
        }
        settings.endArray();
    }

    if (secondaryTabs->count() == 0) {
        secondaryTabs->hide();
    }
    if (primaryTabs->count() == 0) {
        newDocument(primaryTabs);
    }
    activate(current ? current : qobject_cast<Editor *>(primaryTabs->currentWidget()));
}

// ---------------------------------------------------------------- events

void MainWindow::closeEvent(QCloseEvent *event)
{
    // With the session kept, unsaved work is stored and comes back next time,
    // so there is nothing to ask. Without it, ask for each unsaved document.
    if (!prefs.restoreSession) {
        for (Editor *editor : editors()) {
            if (!confirmDiscard(editor)) {
                event->ignore();
                return;
            }
        }
    }

    quitting = true;
    saveSession();
    event->accept();
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent *event)
{
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            openFile(url.toLocalFile());
        }
    }
    event->acceptProposedAction();
}
