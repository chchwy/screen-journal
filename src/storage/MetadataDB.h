#pragma once

#include <QString>
#include <QVector>
#include <sqlite3.h>
#include <memory>

struct ScreenshotMetadata;

/**
 * SQLite database interface for storing screenshot metadata.
 * Manages table creation, queries, and maintenance.
 */
class MetadataDB {
public:
    MetadataDB();
    ~MetadataDB();

    /**
     * Open or create database file.
     * @param databasePath Path to sqlite database file
     * @return true if successful
     */
    bool open(const QString& databasePath);

    /**
     * Close the database.
     */
    void close();

    /**
     * Insert a new screenshot record.
     * @param timestamp Unix timestamp (seconds)
     * @param filePath Path to screenshot file
     * @param windowTitle Window title
     * @return true if successful
     */
    bool insertScreenshot(qint64 timestamp, const QString& filePath, const QString& windowTitle);

    /**
     * Query screenshots for a specific date range.
     * @param year Year
     * @param month Month (1-12)
     * @param day Day (1-31)
     * @return Vector of screenshot metadata
     */
    QVector<ScreenshotMetadata> queryByDate(int year, int month, int day);

    /**
     * Query screenshot at specific timestamp.
     * @param timestamp Unix timestamp
     * @return Screenshot metadata if found
     */
    ScreenshotMetadata queryByTimestamp(qint64 timestamp);

    /**
     * Search by window title.
     * @param title Substring to search for
     * @param startTimestamp Range start (0 for no limit)
     * @param endTimestamp Range end (0 for no limit)
     * @return Vector of matching screenshots
     */
    QVector<ScreenshotMetadata> searchByTitle(
        const QString& title,
        qint64 startTimestamp = 0,
        qint64 endTimestamp = 0);

    /**
     * List file paths for records older than the specified timestamp.
     * @param olderThanTimestamp Select all records with timestamp < this value
     * @return File paths for matching records
     */
    QVector<QString> getFilePathsOlderThan(qint64 olderThanTimestamp);

    /**
     * Delete records older than specified timestamp.
     * @param olderThanTimestamp Delete all records with timestamp < this value
     * @return Number of rows deleted
     */
    int deleteOlderThan(qint64 olderThanTimestamp);

    /**
     * Get count of total records.
     */
    int getRecordCount();

    /**
     * Run VACUUM command to compact database.
     */
    void vacuum();

private:
    sqlite3* mDatabase;

    /**
     * Initialize database schema if needed.
     * @return true if successful
     */
    bool initializeSchema();

    /**
     * Execute SQL query.
     * @param sql SQL statement
     * @return true if successful
     */
    bool executeSql(const QString& sql);
};
