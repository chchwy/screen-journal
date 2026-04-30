#include "TimelineWidget.h"
#include "../storage/StorageManager.h"
#include <QPainter>
#include <QMouseEvent>
#include <QDebug>
#include <QPixmap>
#include <QDateTime>

namespace {
constexpr int kTimelineHeight = 44;
constexpr int kPreviewMargin = 14;
}

TimelineWidget::TimelineWidget(QWidget* parent)
    : QWidget(parent)
    , mCurrentIndex(0)
    , mPlaybackTimerId(-1)
    , mPlaybackFps(5) {
    setMinimumHeight(360);

    mPreviewLabel = new QLabel(this);
    mPreviewLabel->setAlignment(Qt::AlignCenter);
    mPreviewLabel->setText("No screenshots yet.\nScreenJournal will show captures here.");
    mPreviewLabel->setStyleSheet("color: #4b5563; font-size: 14px;");
    mPreviewLabel->setGeometry(
        kPreviewMargin,
        kPreviewMargin,
        width() - (kPreviewMargin * 2),
        height() - kTimelineHeight - (kPreviewMargin * 2));
}

TimelineWidget::~TimelineWidget() {
    if (mPlaybackTimerId != -1) {
        killTimer(mPlaybackTimerId);
    }
}

void TimelineWidget::setScreenshots(const QVector<ScreenshotMetadata>& screenshots) {
    mScreenshots = screenshots;
    mCurrentIndex = 0;
    updatePreview();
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
    if (fps <= 0 || mScreenshots.isEmpty()) {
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

void TimelineWidget::stepForward() {
    if (mScreenshots.isEmpty()) return;
    mCurrentIndex = std::min(mCurrentIndex + 1, static_cast<int>(mScreenshots.size()) - 1);
    updatePreview();
}

void TimelineWidget::stepBackward() {
    if (mScreenshots.isEmpty()) return;
    mCurrentIndex = std::max(mCurrentIndex - 1, 0);
    updatePreview();
}

void TimelineWidget::paintEvent(QPaintEvent* event) {
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Draw panel background and timeline track.
    int timelineY = height() - kTimelineHeight;
    painter.fillRect(rect(), QColor(246, 248, 252));
    painter.fillRect(0, timelineY, width(), kTimelineHeight, QColor(229, 233, 240));

    // Draw screenshot markers along timeline.
    if (mScreenshots.size() > 0) {
        int markerWidth = std::max(2, static_cast<int>(width() / mScreenshots.size()));

        for (int i = 0; i < mScreenshots.size(); ++i) {
            int x = (i * width()) / mScreenshots.size();

            if (i == mCurrentIndex) {
                painter.fillRect(x, timelineY + 3, markerWidth, kTimelineHeight - 6, QColor(38, 96, 255));
            } else {
                painter.fillRect(x, timelineY + 9, markerWidth, kTimelineHeight - 18, QColor(130, 146, 170));
            }
        }
    } else {
        painter.setPen(QColor(107, 114, 128));
        painter.drawText(
            QRect(0, timelineY, width(), kTimelineHeight),
            Qt::AlignCenter,
            "No captures for this day");
    }

    painter.setPen(QPen(QColor(194, 203, 216), 1));
    painter.drawLine(0, timelineY, width(), timelineY);
}

void TimelineWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);

    mPreviewLabel->setGeometry(
        kPreviewMargin,
        kPreviewMargin,
        width() - (kPreviewMargin * 2),
        height() - kTimelineHeight - (kPreviewMargin * 2));
}

void TimelineWidget::mousePressEvent(QMouseEvent* event) {
    if (mScreenshots.size() == 0) {
        return;
    }

    int timelineY = height() - kTimelineHeight;

    if (event->y() >= timelineY) {
        int index = pixelToScreenshotIndex(event->x());
        setCurrentPosition(index);
        stopPlayback();
    }
}

void TimelineWidget::mouseMoveEvent(QMouseEvent* event) {
    if (!(event->buttons() & Qt::LeftButton)) return;
    if (mScreenshots.isEmpty()) return;

    int timelineY = height() - kTimelineHeight;
    if (event->y() >= timelineY) {
        int index = pixelToScreenshotIndex(event->x());
        if (index != mCurrentIndex) {
            setCurrentPosition(index);
        }
    }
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
            QPixmap scaled = pixmap.scaled(
                mPreviewLabel->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation);
            mPreviewLabel->setPixmap(scaled);
            mPreviewLabel->setText("");
            emit currentScreenshotChanged(metadata);
        }
    } else {
        mPreviewLabel->setPixmap(QPixmap());
        mPreviewLabel->setText("No screenshots yet.\nScreenJournal will show captures here.");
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
