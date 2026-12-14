// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#pragma once

#include <QHash>
#include <QList>
#include <QMainWindow>
#include <QStringList>
#include <functional>

#include "Compare.h"
#include "PreferencesDialog.h"

#include <QPointer>

class QActionGroup;
class QDockWidget;
class QFileSystemModel;
class QFileSystemWatcher;
class QLabel;
class QMenu;
class QSplitter;
class QTabWidget;
class QToolBar;
class QTreeView;
class QTimer;
struct Language;
class ClickableLabel;
class Editor;
class FindBar;
class FindInFilesDialog;
class FindReplaceDialog;
class SearchResultsDock;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    Editor *openFile(const QString &path);
    void restoreSession();

protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // Building the window
    void buildActions();
    void buildMenus();
    void buildToolBar();
    void buildStatusBar();
    void buildDocks();
    QMenu *buildLanguageMenu();
    QTabWidget *createTabWidget();
    QAction *action(const QString &text, const QKeySequence &shortcut, const std::function<void()> &slot);
    void registerAction(QAction *created);
    QStringList defaultToolBar() const;
    QStringList toolBarItems() const;
    void rebuildToolBar(const QStringList &items);
    void customizeToolBar();
    void setToolIcon(QAction *target, const QString &icon);
    void applyTheme(const QString &name);
    void rebuildThemeMenu();
    QStringList themeFolders() const;

    // Documents and tabs
    Editor *newDocument(QTabWidget *where = nullptr);
    void addEditor(QTabWidget *where, Editor *editor, int index = -1);
    Editor *currentEditor() const;
    QTabWidget *tabsOf(Editor *editor) const;
    QList<Editor *> editors() const;
    Editor *findOpen(const QString &path) const;
    void activate(Editor *editor);
    void forEachEditor(const std::function<void(Editor *)> &call);

    // Files
    void openWithDialog();
    bool save(Editor *editor);
    bool saveAs(Editor *editor);
    void saveCopyAs(Editor *editor);
    void saveAll();
    void reload(Editor *editor);
    void rename(Editor *editor);
    void moveToTrash(Editor *editor);
    void exportAs(bool html);
    void copyAs(bool html);
    void print();

    // Closing
    bool closeEditor(Editor *editor, bool askToSave = true);
    void closeMany(const QList<Editor *> &list);
    bool confirmDiscard(Editor *editor);
    void restoreClosed();

    // Recent files
    void addRecent(const QString &path);
    void rebuildRecentMenu();

    // Watching files for outside changes
    void watch(Editor *editor);
    void onFileChanged(const QString &path);

    // Display
    void refreshTab(Editor *editor);
    void refreshWindow();
    void refreshStatus();
    void showTabMenu(QTabWidget *where, const QPoint &position);

    // Search
    void openFind(bool replacing);
    void findNext(bool forward);
    void selectAndFind(bool forward);
    void openQuickFind();
    void quickFind(bool forward);
    void searchAndBookmark();
    void goToLine();
    void openLocation(const QString &path, int line, int column, int length);

    // Views
    void moveToOtherView(Qt::Orientation orientation);
    void openFolderAsWorkspace(const QString &folder = QString());
    void applyPreferences();
    void toggleFullScreen();

    // Comparing two documents
    void compareWith(Editor *right, Editor *left);
    void runCompare();
    void clearCompare();
    void jumpToDifference(int where);   // 1 next, -1 previous, 2 first, -2 last
    Editor *pickCompareTarget(Editor *current);
    Editor *temporaryDocument(const QString &title, const QByteArray &text, const Language *language);
    void placeInView(Editor *editor, QTabWidget *where);
    void syncScroll(Editor *from);

    // Session
    void saveSession();
    QString sessionFolder() const;

    QSplitter *splitter;
    QTabWidget *primaryTabs;
    QTabWidget *secondaryTabs;
    QTabWidget *activeTabs;
    FindBar *findBar;
    QToolBar *toolBar;

    FindReplaceDialog *findDialog = nullptr;
    FindInFilesDialog *findInFilesDialog = nullptr;
    SearchResultsDock *resultsDock = nullptr;
    QDockWidget *workspaceDock = nullptr;
    QTreeView *workspaceTree = nullptr;
    QFileSystemModel *workspaceModel = nullptr;
    QFileSystemWatcher *watcher = nullptr;

    ClickableLabel *typeLabel;
    QLabel *sizeLabel;
    QLabel *positionLabel;
    ClickableLabel *eolLabel;
    QLabel *encodingLabel;
    ClickableLabel *overtypeLabel;

    QActionGroup *languageGroup = nullptr;
    QMenu *recentMenu = nullptr;
    QMenu *themeMenu = nullptr;
    QAction *wrapAction = nullptr;
    QAction *whitespaceAction = nullptr;
    QAction *eolAction = nullptr;
    QAction *allCharsAction = nullptr;
    QAction *indentGuideAction = nullptr;
    QAction *wrapSymbolAction = nullptr;
    QAction *lineNumbersAction = nullptr;
    QAction *toolBarAction = nullptr;
    QAction *statusBarAction = nullptr;

    // Actions shared by the menus and the tool bar
    QAction *newAction, *openAction, *saveAction, *saveAllAction, *closeAction, *closeAllAction;
    QAction *cutAction, *copyAction, *pasteAction, *undoAction, *redoAction;
    QAction *findAction, *replaceAction, *zoomInAction, *zoomOutAction;

    QHash<QString, QAction *> actionsById;
    QList<QAction *> registered;
    QPointer<Editor> compareLeft;
    QPointer<Editor> compareRight;
    QList<QPointer<Editor>> compareTemporary;
    QList<QMetaObject::Connection> compareConnections;
    CompareResult compareResult;
    CompareOptions compareOptions;
    QTimer *compareTimer = nullptr;
    QLabel *compareLabel = nullptr;
    QAction *syncScrollAction = nullptr;
    QAction *autoRecompareAction = nullptr;
    bool syncingScroll = false;
    Preferences prefs;
    QStringList recentFiles;
    QStringList recentlyClosed;
    QString lastFindText;
    int lastFindFlags = 0;
    int untitledCounter = 0;
    int zoom = 0;
    bool quitting = false;
};
