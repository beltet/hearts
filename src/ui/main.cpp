// Application entry point for Hearts 3.1.

#include "mainwindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Hearts31"));
    app.setApplicationName(QStringLiteral("hearts31"));
    app.setApplicationDisplayName(QStringLiteral("Hearts 3.1"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/hearts31.png")));

    ui::MainWindow window;
    window.show();
    return app.exec();
}