#include "MetadataDB.h"
#include "StorageManager.h"
#include <QDebug>
#include <QDateTime>
#include <cstring>

MetadataDB::MetadataDB() : mDatabase(nullptr) {
}

MetadataDB::~MetadataDB() {
    close();
}

bool MetadataDB::open(const QString& databasePath) {
    int rc = sqlite3_open(databasePath.toUtf8().constData(), &mDatabase);
    if (rc) {
        qWarning() << "Failed to open database:" << sqlite3_errmsg(mDatabase);
        return false;
    }

    if (!initializeSchema()) {
        close();
        return false;
    }

    qDebug() << "Metadata database opened:" << databasePath;
    return true;
}

void MetadataDB::close() {
    if (mDatabase) {
        sqlite3_close(mDatabase);
        mDatabase = nullptr;
    }
}

bool MetadataDB::initializeSchema() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS screenshots (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp INTEGER NOT NULL UNIQUE,
            file_path TEXT NOT NULL,
            window_title TEXT,
            duration INTEGER DEFAULT 0,
            monitor_id INTEGER DEFAULT 0,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        );

        CREATE INDEX IF NOT EXISTS idx_timestamp ON screenshots(timestamp);
        CREATE INDEX IF NOT EXISTS idx_window_title ON screenshots(window_title);
        CREATE INDEX IF NOT EXISTS idx_created_at ON screenshots(created_at);
    )";

    char* errMsg = nullptr;
    int rc = sqlite3_exec(mDatabase, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        qWarning() << "Failed to initialize database schema:" << errMsg;
        sqlite3_free(errMsg);
        return false;
    }

    return true;
}

bool MetadataDB::executeSql(const QString& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(mDatabase, sql.toUtf8().constData(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        qWarning() << "SQL error:" << errMsg;
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool MetadataDB::insertScreenshot(qint64 timestamp, const QString& filePath, const QString& windowTitle) {
    const char* sql = "INSERT OR REPLACE INTO screenshots (timestamp, file_path, window_title) VALUES (?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(mDatabase, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qWarning() << "Failed to prepare statement:" << sqlite3_errmsg(mDatabase);
        return false;
    }

    sqlite3_bind_int64(stmt, 1, timestamp);
    sqlite3_bind_text(stmt, 2, filePath.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, windowTitle.toUtf8().constData(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        qWarning() << "Failed to insert screenshot:" << sqlite3_errmsg(mDatabase);
        return false;
    }

    return true;
}

QVector<ScreenshotMetadata> MetadataDB::queryByDate(int year, int month, int day) {
    QVector<ScreenshotMetadata> results;

    // Create start and end timestamps for the day
    QDateTime start(QDate(year, month, day), QTime(0, 0, 0));
    QDateTime end(QDate(year, month, day), QTime(23, 59, 59));

    qint64 startTimestamp = start.toSecsSinceEpoch();
    qint64 endTimestamp = end.toSecsSinceEpoch();

    const char* sql = "SELECT timestamp, file_path, window_title FROM screenshots WHERE timestamp >= ? AND timestamp <= ? ORDER BY timestamp ASC;";
    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(mDatabase, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qWarning() << "Failed to prepare statement:" << sqlite3_errmsg(mDatabase);
        return results;
    }

    sqlite3_bind_int64(stmt, 1, startTimestamp);
    sqlite3_bind_int64(stmt, 2, endTimestamp);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ScreenshotMetadata metadata;
        metadata.timestamp = sqlite3_column_int64(stmt, 0);
        metadata.filePath = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        metadata.windowTitle = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        metadata.duration = 0;
        metadata.monitorId = 0;
        results.append(metadata);
    }

    sqlite3_finalize(stmt);
    return results;
}

ScreenshotMetadata MetadataDB::queryByTimestamp(qint64 timestamp) {
    ScreenshotMetadata metadata;

    const char* sql = "SELECT timestamp, file_path, window_title FROM screenshots WHERE timestamp = ?;";
    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(mDatabase, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qWarning() << "Failed to prepare statement:" << sqlite3_errmsg(mDatabase);
        return metadata;
    }

    sqlite3_bind_int64(stmt, 1, timestamp);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        metadata.timestamp = sqlite3_column_int64(stmt, 0);
        metadata.filePath = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        metadata.windowTitle = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        metadata.duration = 0;
        metadata.monitorId = 0;
    }

    sqlite3_finalize(stmt);
    return metadata;
}

QVector<ScreenshotMetadata> MetadataDB::searchByTitle(
    const QString& title,
    qint64 startTimestamp,
    qint64 endTimestamp) {
    QVector<ScreenshotMetadata> results;

    QString sql = "SELECT timestamp, file_path, window_title FROM screenshots WHERE window_title LIKE ?";
    
    if (startTimestamp > 0) {
        sql += " AND timestamp >= " + QString::number(startTimestamp);
    }
    if (endTimestamp > 0) {
        sql += " AND timestamp <= " + QString::number(endTimestamp);
    }
    
    sql += " ORDER BY timestamp ASC;";

    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(mDatabase, sql.toUtf8().constData(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qWarning() << "Failed to prepare statement:" << sqlite3_errmsg(mDatabase);
        return results;
    }

    QString searchPattern = "%" + title + "%";
    sqlite3_bind_text(stmt, 1, searchPattern.toUtf8().constData(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ScreenshotMetadata metadata;
        metadata.timestamp = sqlite3_column_int64(stmt, 0);
        metadata.filePath = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        metadata.windowTitle = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        metadata.duration = 0;
        metadata.monitorId = 0;
        results.append(metadata);
    }

    sqlite3_finalize(stmt);
    return results;
}

QVector<QString> MetadataDB::getFilePathsOlderThan(qint64 olderThanTimestamp) {
    QVector<QString> filePaths;

    const char* sql = "SELECT file_path FROM screenshots WHERE timestamp < ?;";
    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(mDatabase, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qWarning() << "Failed to prepare statement:" << sqlite3_errmsg(mDatabase);
        return filePaths;
    }

    sqlite3_bind_int64(stmt, 1, olderThanTimestamp);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const auto* filePath = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        if (filePath) {
            filePaths.append(QString::fromUtf8(filePath));
        }
    }

    sqlite3_finalize(stmt);
    return filePaths;
}

int MetadataDB::deleteOlderThan(qint64 olderThanTimestamp) {
    const char* sql = "DELETE FROM screenshots WHERE timestamp < ?;";
    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(mDatabase, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qWarning() << "Failed to prepare statement:" << sqlite3_errmsg(mDatabase);
        return 0;
    }

    sqlite3_bind_int64(stmt, 1, olderThanTimestamp);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        qWarning() << "Failed to delete old screenshots:" << sqlite3_errmsg(mDatabase);
        return 0;
    }

    return sqlite3_changes(mDatabase);
}

int MetadataDB::getRecordCount() {
    const char* sql = "SELECT COUNT(*) FROM screenshots;";
    sqlite3_stmt* stmt = nullptr;

    int count = 0;
    int rc = sqlite3_prepare_v2(mDatabase, sql, -1, &stmt, nullptr);
    if (rc == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            count = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }

    return count;
}

void MetadataDB::vacuum() {
    executeSql("VACUUM;");
}
