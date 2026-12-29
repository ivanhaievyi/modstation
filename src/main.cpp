#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

#ifdef Q_OS_WIN
    app.setStyle("windowsvista");
#endif

    app.setApplicationName("Modstation");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("Modstation");

    MainWindow window;
    window.show();

    return app.exec();
}
