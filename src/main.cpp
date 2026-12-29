#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("Modstation");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("Modstation");

    MainWindow window;
    window.show();

    return app.exec();
}
