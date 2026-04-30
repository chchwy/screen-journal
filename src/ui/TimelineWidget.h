#pragma once

#include <QWidget>
#include <QLabel>
#include <QPixmap>
#include <QVector>
#include <memory>
#include "../storage/StorageManager.h"

/**
 * Timeline scrubber widget for navigating through screenshots.
 * Displays a horizontal timeline and allows clicking to seek to specific time.
 */
class TimelineWidget : public QWidget {
    Q_OBJECT

public:
    explicit TimelineWidget(QWidget* parent = nullptr);
    ~TimelineWidget();

    /**
     * Replace timeline frames with provided screenshot metadata.
     */
    void setScreenshots(const QVector<ScreenshotMetadata>& screenshots);

    /**
     * Load screenshots for a specific date.
     * @param year Year (e.g., 2026)
     * @param month Month (1-12)
     * @param day Day (1-31)
     */
    void loadScreenshotsForDate(int year, int month, int day);

    /**
     * Set the current position in the timeline.
     * @param index Index into the screenshots list (0-based)
     */
    void setCurrentPosition(int index);

    /**
     * Get the current screenshot being displayed.
     * @return Current screenshot metadata, or null if none
     */
    ScreenshotMetadata getCurrentScreenshot() const;

    /**
     * Get total number of screenshots for current date.
     */
    int getScreenshotCount() const { return mScreenshots.size(); }

    /**
     * Play through screenshots at specified speed (frames per second).
     * @param fps Frames per second (1, 5, 10, etc.)
     */
    void playAtSpeed(int fps);

    /**
     * Stop playback.
     */
    void stopPlayback();

    /** Step one frame forward (stops playback). */
    void stepForward();

    /** Step one frame backward (stops playback). */
    void stepBackward();

signals:
    /**
     * Emitted when current screenshot changes.
     */
    void currentScreenshotChanged(const ScreenshotMetadata& metadata);

    /**
     * Emitted when playback finishes.
     */
    void playbackFinished();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void timerEvent(QTimerEvent* event) override;

private:
    QVector<ScreenshotMetadata> mScreenshots;
    int mCurrentIndex;
    int mPlaybackTimerId;
    int mPlaybackFps;
    QLabel* mPreviewLabel;

    void updatePreview();
    int pixelToScreenshotIndex(int x) const;
};
