#include "AppLogger.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageLogContext>
#include <QMutex>
#include <QMutexLocker>
#include <QStandardPaths>
#include <QTextStream>

namespace {

QMutex gLogMutex;
QFile gLogFile;
constexpr qint64 kMaxLogSizeBytes = 2 * 1024 * 1024;

QString logLevelName(QtMsgType type) {
    switch (type) {
    case QtDebugMsg:
        return QStringLiteral("DEBUG");
    case QtInfoMsg:
        return QStringLiteral("INFO");
    case QtWarningMsg:
        return QStringLiteral("WARN");
    case QtCriticalMsg:
        return QStringLiteral("ERROR");
    case QtFatalMsg:
        return QStringLiteral("FATAL");
    }

    return QStringLiteral("LOG");
}

QString defaultLogDirectory() {
    QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (basePath.isEmpty()) {
        basePath = QDir::homePath() + QStringLiteral("/ScreenJournal");
    }

    return basePath + QStringLiteral("/logs");
}

QString logFilePath() {
    return defaultLogDirectory() + QStringLiteral("/screenjournal.log");
}

void rotateLogIfNeeded(const QString& filePath) {
    QFileInfo fileInfo(filePath);
    if (!fileInfo.exists() || fileInfo.size() < kMaxLogSizeBytes) {
        return;
    }

    const QString rotatedPath = filePath + QStringLiteral(".1");
    QFile::remove(rotatedPath);
    QFile::rename(filePath, rotatedPath);
}

void messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    QMutexLocker locker(&gLogMutex);
    if (!gLogFile.isOpen()) {
        return;
    }

    QTextStream stream(&gLogFile);
    stream << QDateTime::currentDateTime().toString(Qt::ISODateWithMs)
           << ' ' << logLevelName(type)
           << ' ' << message;

    if (context.file && context.line > 0) {
        stream << " [" << context.file << ':' << context.line << ']';
    }

    stream << '\n';
    stream.flush();

    if (type == QtFatalMsg) {
        abort();
    }
}

}

namespace AppLogger {

bool initialize(QString* errorMessage) {
    QMutexLocker locker(&gLogMutex);
    const QString filePath = logFilePath();
    const QFileInfo fileInfo(filePath);

    QDir directory(fileInfo.dir());
    if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Failed to create log directory: ") + directory.path();
        }
        return false;
    }

    rotateLogIfNeeded(filePath);

    gLogFile.setFileName(filePath);
    if (!gLogFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Failed to open log file: ") + filePath;
        }
        return false;
    }

    qInstallMessageHandler(messageHandler);

    QTextStream stream(&gLogFile);
    stream << QDateTime::currentDateTime().toString(Qt::ISODateWithMs)
           << " INFO Logging initialized at " << filePath << '\n';
    stream.flush();

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}

void shutdown() {
    QMutexLocker locker(&gLogMutex);
    qInstallMessageHandler(nullptr);
    if (gLogFile.isOpen()) {
        QTextStream stream(&gLogFile);
        stream << QDateTime::currentDateTime().toString(Qt::ISODateWithMs)
               << " INFO Logging stopped\n";
        stream.flush();
        gLogFile.close();
    }
}

}