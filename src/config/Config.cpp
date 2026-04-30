#include "Config.h"
#include <QStandardPaths>
#include <QDebug>

Config::Config() = default;

Config::~Config() {
    if (mSettings) {
        mSettings->sync();
    }
}

bool Config::initialize() {
    try {
        mSettings = std::make_unique<QSettings>(
            QSettings::IniFormat,
            QSettings::UserScope,
            "ScreenJournal",
            "ScreenJournal",
            nullptr
        );

        // Create default values if they don't exist
        if (!mSettings->contains("captureIntervalMs")) {
            setDefaults();
        }

        qDebug() << "Config initialized:" << mSettings->fileName();
        return true;
    } catch (const std::exception& e) {
        qWarning() << "Failed to initialize config:" << e.what();
        return false;
    }
}

int Config::getCaptureIntervalMs() const {
    return mSettings ? mSettings->value("captureIntervalMs", 30000).toInt() : 30000;
}

QString Config::getStoragePath() const {
    if (!mSettings) {
        return "";
    }

    QString path = mSettings->value("storagePath", "").toString();
    if (path.isEmpty()) {
        // Return default path
#if defined(Q_OS_WIN)
        path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#elif defined(Q_OS_MAC)
        path = QStandardPaths::writableLocation(QStandardPaths::ApplicationSupportLocation);
#else
        path = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/ScreenJournal";
#endif
    }
    return path;
}

int Config::getRetentionDays() const {
    return mSettings ? mSettings->value("retentionDays", 30).toInt() : 30;
}

bool Config::getAutoStartEnabled() const {
    return mSettings ? mSettings->value("autoStartEnabled", false).toBool() : false;
}

bool Config::getCaptureEnabled() const {
    return mSettings ? mSettings->value("captureEnabled", true).toBool() : true;
}

void Config::setCaptureIntervalMs(int intervalMs) {
    if (mSettings && intervalMs > 0) {
        mSettings->setValue("captureIntervalMs", intervalMs);
    }
}

void Config::setStoragePath(const QString& path) {
    if (mSettings && !path.isEmpty()) {
        mSettings->setValue("storagePath", path);
    }
}

void Config::setRetentionDays(int days) {
    if (mSettings && days > 0) {
        mSettings->setValue("retentionDays", days);
    }
}

void Config::setAutoStartEnabled(bool enabled) {
    if (mSettings) {
        mSettings->setValue("autoStartEnabled", enabled);
    }
}

void Config::setCaptureEnabled(bool enabled) {
    if (mSettings) {
        mSettings->setValue("captureEnabled", enabled);
    }
}

void Config::sync() {
    if (mSettings) {
        mSettings->sync();
    }
}

void Config::resetToDefaults() {
    if (!mSettings) {
        return;
    }

    mSettings->clear();
    setDefaults();
    mSettings->sync();
}

void Config::setDefaults() {
    if (!mSettings) {
        return;
    }

    mSettings->setValue("captureIntervalMs", 30000);        // 30 seconds
    mSettings->setValue("retentionDays", 30);               // 30 days
    mSettings->setValue("autoStartEnabled", false);
    mSettings->setValue("captureEnabled", true);
    mSettings->sync();

    qDebug() << "Config defaults set";
}
