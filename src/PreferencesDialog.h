#pragma once

#include <QDialog>

class QCheckBox;
class QSpinBox;

struct Preferences
{
    int tabWidth = 4;
    bool useTabs = false;
    int fontSize = 13;
    bool restoreSession = true;
    bool reloadSilently = false;
    bool showToolBar = true;
    bool showStatusBar = true;
    bool menuInWindow = true;
    QString theme = QStringLiteral("Classic");

    static Preferences load();
    void save() const;
};

class PreferencesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PreferencesDialog(const Preferences &current, QWidget *parent = nullptr);
    Preferences preferences() const;

private:
    QSpinBox *tabWidth;
    QCheckBox *useTabs;
    QSpinBox *fontSize;
    QCheckBox *restoreSession;
    QCheckBox *reloadSilently;
    QCheckBox *showToolBar;
    QCheckBox *showStatusBar;
    QCheckBox *menuInWindow;
    QString theme;
};
