#include "FindBar.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QToolButton>

FindBar::FindBar(QWidget *parent)
    : QWidget(parent)
{
    input = new QLineEdit(this);
    input->setPlaceholderText(tr("Find"));
    input->setClearButtonEnabled(true);
    input->installEventFilter(this);

    caseBox = new QCheckBox(tr("Match case"), this);

    auto *previous = new QToolButton(this);
    previous->setText(QStringLiteral("▲"));
    previous->setToolTip(tr("Find previous (Shift+Return)"));

    auto *next = new QToolButton(this);
    next->setText(QStringLiteral("▼"));
    next->setToolTip(tr("Find next (Return)"));

    auto *close = new QToolButton(this);
    close->setText(QStringLiteral("✕"));
    close->setToolTip(tr("Close (Escape)"));

    status = new QLabel(this);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 4, 8, 4);
    layout->addWidget(input, 1);
    layout->addWidget(previous);
    layout->addWidget(next);
    layout->addWidget(caseBox);
    layout->addWidget(status);
    layout->addWidget(close);

    connect(previous, &QToolButton::clicked, this, [this]() { emit findRequested(false); });
    connect(next, &QToolButton::clicked, this, [this]() { emit findRequested(true); });
    connect(close, &QToolButton::clicked, this, [this]() {
        hide();
        emit closed();
    });
    connect(input, &QLineEdit::textChanged, this, [this]() { status->clear(); });
}

void FindBar::open(const QString &seed)
{
    if (!seed.isEmpty()) {
        input->setText(seed);
    }
    show();
    input->setFocus();
    input->selectAll();
}

QString FindBar::text() const
{
    return input->text();
}

bool FindBar::matchCase() const
{
    return caseBox->isChecked();
}

void FindBar::showResult(bool found)
{
    status->setText(found ? QString() : tr("Not found"));
}

bool FindBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == input && event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);

        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
            emit findRequested(!(key->modifiers() & Qt::ShiftModifier));
            return true;
        }
        if (key->key() == Qt::Key_Escape) {
            hide();
            emit closed();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
