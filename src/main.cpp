#include "ui/mainwindow.h"
#include "version.h"
#include <QApplication>

int main(int argc, char *argv[]){
    QApplication a(argc, argv);

    a.setApplicationName("Miot Launcher");
    a.setApplicationVersion(PROJECT_VERSION_STR);
    a.setQuitOnLastWindowClosed(false);

    MainWindow w;
    w.show();

    return a.exec();
}
