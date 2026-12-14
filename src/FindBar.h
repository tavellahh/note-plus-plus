#pragma once

#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;

// Search strip along the bottom of the window. Return looks forward,
// Shift+Return looks back, Escape closes it.
class FindBar : public QWidget
{
    Q_OBJECT

public:
    explicit FindBar(QWidget *parent = nullptr);

    void open(const QString &seed);
    QString text() const;
    bool matchCase() const;
    void showResult(bool found);

signals:
    void findRequested(bool forward);
    void closed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QLineEdit *input;
    QCheckBox *caseBox;
    QLabel *status;
};
