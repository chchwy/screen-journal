#pragma once

#include <QString>
#include <QPixmap>
#include <QVector>
#include <memory>

class MetadataDB;

struct ScreenshotMetadata {
    qint64 timestamp;        // Unix timestamp (seconds)
    QString filePath;        // Path to screenshot file
    QString windowTitle;     // Window title at time of capture
    qint64 duration;         // Duration on screen (seconds, for future use)
    int monitorId;           // Monitor ID (0 for primary, for multi-monitor support)
};

/**
 * Manages screenshot storage on the filesystem and metadata in SQLite database.
 * Organizes screenshots by date: captures/YYYY/MM/DD/HH/MM_SS_timestamp.png
 */
class StorageManager {
public:
    StorageManager();
    ~StorageManager();

    /**
     * Initialize storage system (create directories, open database).
     * @param storagePath Custom storage path, or empty for default location
     * @return true if initialization successful
     */
    bool initialize(const QString& storagePath = "");

    /**
     * Save a screenshot to disk and record metadata in database.
     * @param pixmap Screenshot pixmap
     * @param timestamp Unix timestamp (seconds)
     * @param windowTitle Title of active window
     * @return File path of saved screenshot, or empty string if failed
     */
    QString saveScreenshot(const QPixmap& pixmap, qint64 timestamp, const QString& windowTitle);

    /**
     * Get all screenshots for a given date.
     * @param year Year (e.g., 2026)
     * @param month Month (1-12)
     * @param day Day (1-31)
     * @return Vector of screenshot metadata for that day
     */
    QVector<ScreenshotMetadata> getScreenshotsForDate(int year, int month, int day);

    /**
     * Get screenshot at a specific timestamp.
     * @param timestamp Unix timestamp
     * @return Screenshot metadata, or empty if not found
     */
    ScreenshotMetadata getScreenshot(qint64 timestamp);

    /**
     * Search screenshots by window title.
     * @param title Window title substring to search for
     * @param startTimestamp Start of search range (0 for no limit)
     * @param endTimestamp End of search range (0 for no limit)
     * @return Vector of matching screenshots
     */
    QVector<ScreenshotMetadata> searchByWindowTitle(
        const QString& title,
        qint64 startTimestamp = 0,
        qint64 endTimestamp = 0);

    /**
     * Delete screenshots older than specified age.
     * @param ageInDays Age threshold in days
     * @return Number of screenshots deleted
     */
    int deleteOlderThan(int ageInDays);

    /**
     * Get total disk space used by screenshots.
     * @return Size in bytes
     */
    qint64 getTotalStorageUsed();

    /**
     * Get the base storage directory path.
     */
    QString getStoragePath() const { return mStoragePath; }

    /**
     * Compact the metadata database (VACUUM).
     */
    void compactDatabase();

private:
    QString mStoragePath;
    std::unique_ptr<MetadataDB> mDatabase;

    /**
     * Get the date-based directory path for a timestamp.
     * @param timestamp Unix timestamp
     * @return Subdirectory path (e.g., "2026/04/30/12")
     */
    QString getDateSubdirectory(qint64 timestamp);

    /**
     * Generate filename for screenshot.
     * @param timestamp Unix timestamp
     * @return Filename (e.g., "1545_32.png" for MM_SS format)
     */
    QString generateFilename(qint64 timestamp);
};
