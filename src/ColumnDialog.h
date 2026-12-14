#pragma once

#include <QDialog>

class QCheckBox;
class QLineEdit;
class QRadioButton;
class QSpinBox;

// Column editor: puts text or a counting sequence of numbers on every line
// of the selection, at the column where the selection starts.
class ColumnDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ColumnDialog(QWidget *parent = nullptr);

    bool insertsText() const;
    QString text() const;
    qint64 first() const;
    qint64 step() const;
    bool leadingZeros() const;

private:
    QRadioButton *textMode;
    QLineEdit *textEdit;
    QSpinBox *firstBox;
    QSpinBox *stepBox;
    QCheckBox *zeros;
};
