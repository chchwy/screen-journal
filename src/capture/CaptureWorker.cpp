#include "CaptureWorker.h"
#include "storage/StorageManager.h"
#include <QTimer>
#include <QDebug>
#include <QDateTime>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

QString detectActiveWindowTitle() {
#ifdef Q_OS_WIN
    HWND foregroundWindow = GetForegroundWindow();
    if (!foregroundWindow) {
        return QStringLiteral("Unknown Window");
    }

    wchar_t titleBuffer[512] = {};
    const int titleLength = GetWindowTextW(foregroundWindow, titleBuffer,
                                           static_cast<int>(std::size(titleBuffer)));
    if (titleLength <= 0) {
        return QStringLiteral("Unknown Window");
    }

    const QString title = QString::fromWCharArray(titleBuffer, titleLength).trimmed();
    return title.isEmpty() ? QStringLiteral("Unknown Window") : title;
#else
    return QStringLiteral("Unknown Window");
#endif
}

} // namespace

CaptureWorker::CaptureWorker(StorageManager* storageManager, int intervalMs)
    : mStorageManager(storageManager)
    , mIntervalMs(intervalMs)
    , mRunning(false)
    , mTimerId(-1) {
    mCapture = ScreenCapture::create();
    if (!mCapture) {
        emit captureError("Failed to initialize screen capture");
    }
}

CaptureWorker::~CaptureWorker() {
    stop();
}

void CaptureWorker::start() {
    if (mRunning) {
        return;
    }

    if (!mCapture) {
        mCapture = ScreenCapture::create();
        if (!mCapture) {
            emit captureError("Failed to initialize screen capture");
            return;
        }
    }

    mRunning = true;
    emit statusChanged("Capture started");
    qDebug() << "CaptureWorker: Starting capture (interval:" << mIntervalMs << "ms)";

    // Start timer
    mTimerId = startTimer(mIntervalMs);
}

void CaptureWorker::stop() {
    if (!mRunning) {
        return;
    }

    mRunning = false;
    if (mTimerId != -1) {
        killTimer(mTimerId);
        mTimerId = -1;
    }

    emit statusChanged("Capture stopped");
    qDebug() << "CaptureWorker: Stopped";
}

void CaptureWorker::setInterval(int intervalMs) {
    if (intervalMs <= 0) {
        qWarning() << "Invalid interval:" << intervalMs;
        return;
    }

    if (mIntervalMs == intervalMs) {
        return;
    }

    mIntervalMs = intervalMs;

    if (mRunning && mTimerId != -1) {
        killTimer(mTimerId);
        mTimerId = startTimer(mIntervalMs);
        qDebug() << "CaptureWorker: Interval changed to" << mIntervalMs << "ms";
    }
}

void CaptureWorker::timerEvent(QTimerEvent* event) {
    if (event->timerId() != mTimerId || !mCapture || !mStorageManager) {
        return;
    }

    // Capture screenshot
    QPixmap pixmap = mCapture->captureScreen();
    if (pixmap.isNull()) {
        emit captureError("Failed to capture screen");
        return;
    }

    // Get current timestamp
    qint64 timestamp = QDateTime::currentMSecsSinceEpoch() / 1000;

    const QString windowTitle = detectActiveWindowTitle();

    // Save to storage
    QString filePath = mStorageManager->saveScreenshot(pixmap, timestamp, windowTitle);
    if (filePath.isEmpty()) {
        emit captureError("Failed to save screenshot");
        return;
    }

    emit screenshotCaptured(timestamp, filePath);
}
