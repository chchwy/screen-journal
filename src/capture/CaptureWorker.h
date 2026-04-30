#pragma once

#include <QObject>
#include <QThread>
#include <QTimerEvent>
#include <memory>
#include "ScreenCapture.h"

class StorageManager;

/**
 * Background worker that periodically captures screenshots and saves them to storage.
 * Runs in a separate thread to avoid blocking the UI.
 */
class CaptureWorker : public QObject {
    Q_OBJECT

public:
    explicit CaptureWorker(StorageManager* storageManager, int intervalMs = 30000);
    ~CaptureWorker();

    /**
     * Start the capture worker (begins periodic captures).
     */
    void start();

    /**
     * Stop the capture worker.
     */
    void stop();

    /**
     * Set capture interval in milliseconds.
     */
    void setInterval(int intervalMs);

    /**
     * Check if currently capturing.
     */
    bool isRunning() const { return mRunning; }

protected:
    void timerEvent(QTimerEvent* event) override;

signals:
    /**
     * Emitted when a screenshot is successfully captured and saved.
     * @param timestamp Unix timestamp of the capture
     * @param filePath Path to saved screenshot
     */
    void screenshotCaptured(qint64 timestamp, const QString& filePath);

    /**
     * Emitted when an error occurs during capture.
     * @param errorMessage Description of the error
     */
    void captureError(const QString& errorMessage);

    /**
     * Emitted when status changes.
     */
    void statusChanged(const QString& status);

private:
    StorageManager* mStorageManager;
    std::unique_ptr<ScreenCapture> mCapture;
    int mIntervalMs;
    bool mRunning;
    int mTimerId;
};
