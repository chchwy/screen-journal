#pragma once

#include <QMainWindow>
#include <QCloseEvent>
#include <QDate>
#include <QVector>
#include <memory>
#include "../storage/StorageManager.h"

namespace Ui { class MainWindow; }

class TrayIcon;
class TimelineWidget;
class CaptureWorker;
class StorageManager;
class Config;

/**
 * Main viewer window for displaying and navigating screenshots.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

    /**
     * Initialize the main window after application setup.
     */
    bool initialize();

    /**
     * Open the settings dialog.
     */
    void showSettingsDialog();

    /**
     * Open screenshot folder in system file explorer.
     */
    void openScreenshotDirectory();

    /**
     * Hide to tray and release the UI object tree to reclaim memory.
     */
    void hideToTray();

    /**
     * Recreate UI (if needed) and show window from tray.
     */
    void showFromTray();

protected:
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onPlayPauseClicked();
    void onSettingsClicked();
    void onOpenFolderClicked();
    void onDateChanged(const QDate& date);
    void onSearchChanged(const QString& text);
    void onSpeedChanged(int index);
    void onScreenshotCaptured(qint64 timestamp, const QString& filePath);
    void onCaptureError(const QString& errorMessage);

private:
    std::unique_ptr<TrayIcon> mTrayIcon;
    std::unique_ptr<CaptureWorker> mCaptureWorker;
    std::unique_ptr<StorageManager> mStorageManager;
    std::unique_ptr<Config> mConfig;
    Ui::MainWindow* ui;

    bool mIsPlaying;
    QDate mCurrentDate;
    QVector<ScreenshotMetadata> mAllScreenshots; // unfiltered list for search

    void reloadScreenshots();
    void applySearchFilter(const QString& text);

    void createUi();
    void destroyUi();
    void connectUISignals();
    void connectTimelineSignals();
    void connectCaptureSignals();
    void startCapture();
    void stopCapture();
};
