#pragma once

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QTabBar;

// The Find and Replace window: one dialog with two tabs, like the classic
// Windows editors. It does not search by itself; it asks the main window,
// which knows which document is current.
class FindReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Mode { Find, Replace };

    explicit FindReplaceDialog(QWidget *parent = nullptr);

    void open(Mode mode, const QString &seed);

    QString findText() const;
    QString replaceText() const;
    int flags() const;
    bool wrapAround() const;
    bool inSelection() const;

    void showMessage(const QString &message, bool problem = false);
    void remember();

signals:
    void findNext(bool forward);
    void count();
    void markAll();
    void replace();
    void replaceAll();

private:
    void setMode(Mode mode);

    QTabBar *modeTabs;
    QComboBox *findBox;
    QComboBox *replaceBox;
    QLabel *replaceLabel;
    QCheckBox *matchCase;
    QCheckBox *wholeWord;
    QCheckBox *regex;
    QCheckBox *wrap;
    QCheckBox *selectionOnly;
    QCheckBox *bookmarkLines;
    QPushButton *replaceButton;
    QPushButton *replaceAllButton;
    QPushButton *markButton;
    QLabel *message;
};
