#include "StorageManager.h"
#include "MetadataDB.h"
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>

StorageManager::StorageManager()
    : mDatabase(std::make_unique<MetadataDB>()) {
}

StorageManager::~StorageManager() = default;

bool StorageManager::initialize(const QString& storagePath) {
    // Determine storage path
    if (!storagePath.isEmpty()) {
        mStoragePath = storagePath;
    } else {
        // Default: platform-specific application data directory
#if defined(Q_OS_WIN)
        mStoragePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#elif defined(Q_OS_MAC)
        mStoragePath = QStandardPaths::writableLocation(QStandardPaths::ApplicationSupportLocation);
#else
        mStoragePath = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/ScreenJournal";
#endif
    }

    // Create directories if they don't exist
    QDir dir(mStoragePath);
    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            qWarning() << "Failed to create storage directory:" << mStoragePath;
            return false;
        }
    }

    // Create captures subdirectory
    QString capturesPath = mStoragePath + "/captures";
    if (!QDir(capturesPath).exists()) {
        if (!QDir().mkpath(capturesPath)) {
            qWarning() << "Failed to create captures directory:" << capturesPath;
            return false;
        }
    }

    // Initialize database
    QString dbPath = mStoragePath + "/metadata.db";
    if (!mDatabase->open(dbPath)) {
        qWarning() << "Failed to open metadata database:" << dbPath;
        return false;
    }

    qDebug() << "StorageManager initialized:" << mStoragePath;
    return true;
}

QString StorageManager::saveScreenshot(const QPixmap& pixmap, qint64 timestamp, const QString& windowTitle) {
    if (pixmap.isNull()) {
        qWarning() << "Cannot save null pixmap";
        return "";
    }

    if (mStoragePath.isEmpty()) {
        qWarning() << "Storage not initialized";
        return "";
    }

    // Generate file path
    QString dateSubdir = getDateSubdirectory(timestamp);
    QString capturesPath = mStoragePath + "/captures";
    QString fullDir = capturesPath + "/" + dateSubdir;

    QDir().mkpath(fullDir);

    QString filename = generateFilename(timestamp);
    QString filePath = fullDir + "/" + filename;

    // Save screenshot (PNG format, quality ~75%)
    if (!pixmap.save(filePath, "PNG", 75)) {
        qWarning() << "Failed to save screenshot:" << filePath;
        return "";
    }

    // Record in database
    if (!mDatabase->insertScreenshot(timestamp, filePath, windowTitle)) {
        qWarning() << "Failed to insert screenshot metadata";
        QFile::remove(filePath);
        return "";
    }

    qDebug() << "Screenshot saved:" << filePath << "(" << windowTitle << ")";
    return filePath;
}

QVector<ScreenshotMetadata> StorageManager::getScreenshotsForDate(int year, int month, int day) {
    return mDatabase->queryByDate(year, month, day);
}

ScreenshotMetadata StorageManager::getScreenshot(qint64 timestamp) {
    return mDatabase->queryByTimestamp(timestamp);
}

QVector<ScreenshotMetadata> StorageManager::searchByWindowTitle(
    const QString& title,
    qint64 startTimestamp,
    qint64 endTimestamp) {
    return mDatabase->searchByTitle(title, startTimestamp, endTimestamp);
}

int StorageManager::deleteOlderThan(int ageInDays) {
    if (ageInDays <= 0) {
        qWarning() << "Invalid retention window:" << ageInDays;
        return 0;
    }

    qint64 now = QDateTime::currentSecsSinceEpoch();
    qint64 cutoffTime = now - (ageInDays * 86400);

    const QVector<QString> filePaths = mDatabase->getFilePathsOlderThan(cutoffTime);
    int deletedFiles = 0;
    for (const QString& filePath : filePaths) {
        if (QFile::remove(filePath)) {
            ++deletedFiles;
        }
    }

    // Delete from database
    int deleted = mDatabase->deleteOlderThan(cutoffTime);

    if (deleted > 0 || deletedFiles > 0) {
        qDebug() << "Retention cleanup removed" << deleted << "records and"
                 << deletedFiles << "files older than" << ageInDays << "days";
    }

    return deleted;
}

qint64 StorageManager::getTotalStorageUsed() {
    qint64 totalSize = 0;
    QString capturesPath = mStoragePath + "/captures";
    QDir dir(capturesPath);

    // Recursively sum file sizes
    QFileInfoList files = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::DirsFirst);
    for (const QFileInfo& fileInfo : files) {
        if (fileInfo.isDir()) {
            QDir subdir(fileInfo.filePath());
            QFileInfoList subfiles = subdir.entryInfoList(QDir::Files);
            for (const QFileInfo& subfile : subfiles) {
                totalSize += subfile.size();
            }
        } else {
            totalSize += fileInfo.size();
        }
    }

    return totalSize;
}

void StorageManager::compactDatabase() {
    mDatabase->vacuum();
}

QString StorageManager::getDateSubdirectory(qint64 timestamp) {
    QDateTime dt = QDateTime::fromSecsSinceEpoch(timestamp);
    return dt.toString("yyyy/MM/dd");
}

QString StorageManager::generateFilename(qint64 timestamp) {
    QDateTime dt = QDateTime::fromSecsSinceEpoch(timestamp);
    return dt.toString("mm_ss") + ".png";
}
