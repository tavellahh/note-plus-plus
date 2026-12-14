#pragma once

#include <QDialog>
#include <QList>
#include <QStringList>

class QAction;
class QListWidget;
class QListWidgetItem;

// Lets the user choose which commands the tool bar shows and in what order.
// Items are action object names; "|" stands for a separator.
class ToolBarDialog : public QDialog
{
    Q_OBJECT

public:
    ToolBarDialog(const QList<QAction *> &actions, const QStringList &current,
                  const QStringList &defaults, QWidget *parent = nullptr);

    QStringList items() const;

private:
    QListWidgetItem *itemFor(const QString &id) const;
    void fill(const QStringList &ids);
    void addSelected();
    void removeSelected();
    void move(int delta);

    QList<QAction *> actions;
    QStringList defaults;
    QListWidget *available;
    QListWidget *chosen;
};
