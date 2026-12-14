// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "ColumnDialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>

ColumnDialog::ColumnDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Column Mode"));

    textMode = new QRadioButton(tr("Text to insert"), this);
    textMode->setChecked(true);
    auto *numberMode = new QRadioButton(tr("Number to insert"), this);

    textEdit = new QLineEdit(this);
    firstBox = new QSpinBox(this);
    firstBox->setRange(-1000000000, 1000000000);
    firstBox->setValue(1);
    stepBox = new QSpinBox(this);
    stepBox->setRange(-1000000, 1000000);
    stepBox->setValue(1);
    zeros = new QCheckBox(tr("Leading zeros"), this);

    auto *numbers = new QFormLayout;
    numbers->addRow(tr("Initial number:"), firstBox);
    numbers->addRow(tr("Increase by:"), stepBox);
    numbers->addRow(QString(), zeros);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(textMode);
    layout->addWidget(textEdit);
    layout->addSpacing(8);
    layout->addWidget(numberMode);
    layout->addLayout(numbers);
    layout->addWidget(buttons);

    auto sync = [this]() {
        const bool text = textMode->isChecked();
        textEdit->setEnabled(text);
        firstBox->setEnabled(!text);
        stepBox->setEnabled(!text);
        zeros->setEnabled(!text);
    };
    connect(textMode, &QRadioButton::toggled, this, sync);
    sync();

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

bool ColumnDialog::insertsText() const { return textMode->isChecked(); }
QString ColumnDialog::text() const { return textEdit->text(); }
qint64 ColumnDialog::first() const { return firstBox->value(); }
qint64 ColumnDialog::step() const { return stepBox->value(); }
bool ColumnDialog::leadingZeros() const { return zeros->isChecked(); }
