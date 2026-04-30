#pragma once

#include <QString>
#include <QSettings>
#include <memory>

/**
 * Application configuration management.
 * Handles reading/writing settings persistently via QSettings.
 */
class Config {
public:
    Config();
    ~Config();

    /**
     * Initialize configuration (load from disk or set defaults).
     * @return true if successful
     */
    bool initialize();

    // Getters
    int getCaptureIntervalMs() const;
    QString getStoragePath() const;
    int getRetentionDays() const;
    bool getAutoStartEnabled() const;
    bool getCaptureEnabled() const;

    // Setters
    void setCaptureIntervalMs(int intervalMs);
    void setStoragePath(const QString& path);
    void setRetentionDays(int days);
    void setAutoStartEnabled(bool enabled);
    void setCaptureEnabled(bool enabled);

    /**
     * Sync settings to disk.
     */
    void sync();

    /**
     * Reset to default settings.
     */
    void resetToDefaults();

private:
    std::unique_ptr<QSettings> mSettings;

    /**
     * Set default values for first-time run.
     */
    void setDefaults();
};
