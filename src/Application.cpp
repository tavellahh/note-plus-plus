#include "Application.h"

#include <QFileOpenEvent>

Application::Application(int &argc, char **argv)
    : QApplication(argc, argv)
{
    setApplicationName(QStringLiteral("Note++"));
    setOrganizationName(QStringLiteral("Tavella"));
    setOrganizationDomain(QStringLiteral("tavella.com"));
    setApplicationVersion(QStringLiteral(APP_VERSION));
}

QStringList Application::takePendingFiles()
{
    delivering = true;
    QStringList files = pending;
    pending.clear();
    return files;
}

bool Application::event(QEvent *event)
{
    if (event->type() == QEvent::FileOpen) {
        const QString path = static_cast<QFileOpenEvent *>(event)->file();

        if (delivering) {
            emit fileOpenRequested(path);
        }
        else {
            pending << path;
        }
        return true;
    }
    return QApplication::event(event);
}
