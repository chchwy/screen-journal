#pragma once

#include <QSystemTrayIcon>
#include <QMenu>
#include <memory>

class MainWindow;
class CaptureWorker;

/**
 * System tray icon and menu for the application.
 * Provides quick access to show/hide window, settings, and quit.
 */
class TrayIcon : public QSystemTrayIcon {
    Q_OBJECT

public:
    explicit TrayIcon(MainWindow* mainWindow, QObject* parent = nullptr);
    ~TrayIcon();

    /**
     * Set the capture running status (changes icon appearance).
     */
    void setCapturingStatus(bool isCapturing);

private slots:
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);
    void onShowAction();
    void onHideAction();
    void onSettingsAction();
    void onQuitAction();

private:
    MainWindow* mMainWindow;
    std::unique_ptr<QMenu> mTrayMenu;

    void createMenu();
    void updateIcon();
};
