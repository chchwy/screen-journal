#pragma once

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QCloseEvent>
#include <QDateEdit>
#include <QLineEdit>
#include <QComboBox>
#include <QVector>
#include <memory>
#include "../storage/StorageManager.h"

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
    std::unique_ptr<TimelineWidget> mTimelineWidget;
    std::unique_ptr<CaptureWorker> mCaptureWorker;
    std::unique_ptr<StorageManager> mStorageManager;
    std::unique_ptr<Config> mConfig;

    // UI elements
    QLabel* mStatusLabel;
    QLabel* mTimestampLabel;
    QLabel* mWindowTitleLabel;
    QPushButton* mPlayPauseButton;
    QPushButton* mSettingsButton;
    QPushButton* mOpenFolderButton;
    QDateEdit* mDateEdit;
    QLineEdit* mSearchEdit;
    QComboBox* mSpeedCombo;

    bool mIsPlaying;
    QDate mCurrentDate;
    QVector<ScreenshotMetadata> mAllScreenshots; // unfiltered list for search

    void reloadScreenshots();
    void applySearchFilter(const QString& text);

    void createUI();
    void connectSignals();
    void startCapture();
    void stopCapture();
};
