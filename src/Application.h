#pragma once

#include <QApplication>
#include <QStringList>

// Catches the files macOS hands over (Open With, a drop on the Dock icon,
// a double click in Finder). They can arrive before the window exists, so
// they wait in a queue until someone takes them.
class Application : public QApplication
{
    Q_OBJECT

public:
    Application(int &argc, char **argv);

    QStringList takePendingFiles();

signals:
    void fileOpenRequested(const QString &path);

protected:
    bool event(QEvent *event) override;

private:
    QStringList pending;
    bool delivering = false;

};
