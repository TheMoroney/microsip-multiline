#include "MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("MicroSIP");
    QApplication::setApplicationName("MicroSIP Universal");

    MainWindow window;
    window.show();
    return app.exec();
}
