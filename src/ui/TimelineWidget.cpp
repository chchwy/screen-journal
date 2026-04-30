#include "TimelineWidget.h"
#include "../storage/StorageManager.h"
#include <QPainter>
#include <QMouseEvent>
#include <QDebug>
#include <QPixmap>
#include <QDateTime>

TimelineWidget::TimelineWidget(QWidget* parent)
    : QWidget(parent)
    , mCurrentIndex(0)
    , mPlaybackTimerId(-1)
    , mPlaybackFps(5) {
    setMinimumHeight(300);
    setStyleSheet("background-color: #2b2b2b; color: white;");

    mPreviewLabel = new QLabel(this);
    mPreviewLabel->setAlignment(Qt::AlignCenter);
    mPreviewLabel->setGeometry(0, 0, width(), height());
}

TimelineWidget::~TimelineWidget() {
    if (mPlaybackTimerId != -1) {
        killTimer(mPlaybackTimerId);
    }
}

void TimelineWidget::loadScreenshotsForDate(int year, int month, int day) {
    // TODO: Query storage manager for screenshots
    mCurrentIndex = 0;
    updatePreview();
}

void TimelineWidget::setCurrentPosition(int index) {
    if (index >= 0 && index < mScreenshots.size()) {
        mCurrentIndex = index;
        updatePreview();
    }
}

ScreenshotMetadata TimelineWidget::getCurrentScreenshot() const {
    if (mCurrentIndex >= 0 && mCurrentIndex < mScreenshots.size()) {
        return mScreenshots[mCurrentIndex];
    }
    return ScreenshotMetadata();
}

void TimelineWidget::playAtSpeed(int fps) {
    if (fps <= 0) {
        return;
    }

    mPlaybackFps = fps;
    if (mPlaybackTimerId != -1) {
        killTimer(mPlaybackTimerId);
    }

    int intervalMs = 1000 / fps;
    mPlaybackTimerId = startTimer(intervalMs);
}

void TimelineWidget::stopPlayback() {
    if (mPlaybackTimerId != -1) {
        killTimer(mPlaybackTimerId);
        mPlaybackTimerId = -1;
    }
}

void TimelineWidget::paintEvent(QPaintEvent* event) {
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Draw timeline scrubber bar at bottom
    int timelineHeight = 40;
    int timelineY = height() - timelineHeight;

    // Background
    painter.fillRect(0, timelineY, width(), timelineHeight, QColor(60, 60, 60));

    // Draw screenshot markers along timeline
    if (mScreenshots.size() > 0) {
        int markerWidth = std::max(1, static_cast<int>(width() / mScreenshots.size()));
        
        for (int i = 0; i < mScreenshots.size(); ++i) {
            int x = (i * width()) / mScreenshots.size();
            
            // Highlight current position
            if (i == mCurrentIndex) {
                painter.fillRect(x, timelineY, markerWidth, timelineHeight, QColor(255, 100, 100));
            } else {
                painter.fillRect(x, timelineY, markerWidth, timelineHeight, QColor(100, 100, 100));
            }
        }
    }

    // Draw border
    painter.setPen(QPen(QColor(150, 150, 150), 1));
    painter.drawRect(0, timelineY, width(), timelineHeight);
}

void TimelineWidget::mousePressEvent(QMouseEvent* event) {
    if (mScreenshots.size() == 0) {
        return;
    }

    int timelineHeight = 40;
    int timelineY = height() - timelineHeight;

    if (event->y() >= timelineY) {
        int index = pixelToScreenshotIndex(event->x());
        setCurrentPosition(index);
        stopPlayback();
    }
}

void TimelineWidget::mouseMoveEvent(QMouseEvent* event) {
    // Could implement scrubbing here
}

void TimelineWidget::timerEvent(QTimerEvent* event) {
    if (event->timerId() != mPlaybackTimerId) {
        return;
    }

    // Advance to next screenshot
    mCurrentIndex++;
    if (mCurrentIndex >= mScreenshots.size()) {
        mCurrentIndex = 0; // Loop
        emit playbackFinished();
    }

    updatePreview();
}

void TimelineWidget::updatePreview() {
    if (mCurrentIndex >= 0 && mCurrentIndex < mScreenshots.size()) {
        const ScreenshotMetadata& metadata = mScreenshots[mCurrentIndex];
        
        // Load and display pixmap
        QPixmap pixmap(metadata.filePath);
        if (!pixmap.isNull()) {
            // Scale to fit widget
            QPixmap scaled = pixmap.scaledToHeight(height() - 50, Qt::SmoothTransformation);
            mPreviewLabel->setPixmap(scaled);
            emit currentScreenshotChanged(metadata);
        }
    }

    update(); // Trigger repaint
}

int TimelineWidget::pixelToScreenshotIndex(int x) const {
    if (mScreenshots.size() == 0) {
        return 0;
    }

    int index = (x * static_cast<int>(mScreenshots.size())) / width();
    return std::min(index, static_cast<int>(mScreenshots.size()) - 1);
}
