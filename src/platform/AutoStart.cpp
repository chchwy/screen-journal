#include "AutoStart.h"

#include <QString>

#ifdef Q_OS_WIN
#include <QDir>
#include <QSettings>
#endif

namespace {

const QString kAppName = QStringLiteral("ScreenJournal");

}

namespace AutoStart {

bool apply(bool enabled, const QString& applicationPath, QString* errorMessage) {
#ifdef Q_OS_WIN
    if (applicationPath.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Application path is empty.");
        }
        return false;
    }

    QSettings runKey(
        QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
        QSettings::NativeFormat);

    if (enabled) {
        const QString nativePath = QDir::toNativeSeparators(applicationPath);
        runKey.setValue(kAppName, QStringLiteral("\"") + nativePath + QStringLiteral("\""));
    } else {
        runKey.remove(kAppName);
    }

    runKey.sync();
    if (runKey.status() != QSettings::NoError) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Failed to update the Windows Run registry key.");
        }
        return false;
    }

    return true;
#else
    Q_UNUSED(enabled);
    Q_UNUSED(applicationPath);
    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
#endif
}

}