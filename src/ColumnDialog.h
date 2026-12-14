// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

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
