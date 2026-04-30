#include <QApplication>
#include <QDebug>
#include <iostream>
#include "logging/AppLogger.h"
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

    QString logInitError;
    if (!AppLogger::initialize(&logInitError)) {
        std::cerr << "Logging initialization failed: " << logInitError.toStdString() << std::endl;
    }

    qDebug() << "Starting ScreenJournal v0.1.0";

    // Create and initialize main window
    MainWindow mainWindow;
    if (!mainWindow.initialize()) {
        qCritical() << "Failed to initialize main window";
        AppLogger::shutdown();
        return 1;
    }

    // Show window
    mainWindow.show();

    const int exitCode = app.exec();
    qDebug() << "ScreenJournal exiting with code" << exitCode;
    AppLogger::shutdown();
    return exitCode;
}
