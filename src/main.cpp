#include "Application.h"
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    Application app(argc, argv);

    MainWindow window;
    window.restoreSession();

    // Files passed on the command line, then the ones macOS delivered while
    // the window was being built, then anything that arrives later on.
    const QStringList arguments = app.arguments().mid(1);
    for (const QString &argument : arguments) {
        if (!argument.startsWith(QLatin1Char('-'))) {
            window.openFile(argument);
        }
    }

    for (const QString &file : app.takePendingFiles()) {
        window.openFile(file);
    }
    QObject::connect(&app, &Application::fileOpenRequested, &window, &MainWindow::openFile);

    window.show();
    return app.exec();
}
