#include <QApplication>
#include <QDebug>
#include <iostream>
#include "ui/MainWindow.h"

int main(int argc, char* argv[]) {
    // Enable high-DPI scaling
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication app(argc, argv);

    // Set application metadata
    app.setApplicationName("ScreenJournal");
    app.setApplicationVersion("0.1.0");
    app.setApplicationDisplayName("ScreenJournal");

    qDebug() << "Starting ScreenJournal v0.1.0";

    // Create and initialize main window
    MainWindow mainWindow;
    if (!mainWindow.initialize()) {
        qCritical() << "Failed to initialize main window";
        return 1;
    }

    // Show window
    mainWindow.show();

    return app.exec();
}
