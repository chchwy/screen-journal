#include "MainWindow.h"
#include "TrayIcon.h"
#include "TimelineWidget.h"
#include "../capture/CaptureWorker.h"
#include "../storage/StorageManager.h"
#include "../config/Config.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDateTime>
#include <QDebug>
#include <QApplication>
#include <QFrame>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QDesktopServices>
#include <QUrl>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , mIsPlaying(false)
    , mStatusLabel(nullptr)
    , mTimestampLabel(nullptr)
    , mWindowTitleLabel(nullptr)
    , mPlayPauseButton(nullptr)
    , mSettingsButton(nullptr)
    , mOpenFolderButton(nullptr) {
    setWindowTitle("ScreenJournal");
    setMinimumSize(980, 680);

    mStorageManager = std::make_unique<StorageManager>();
    mConfig = std::make_unique<Config>();

    createUI();
}

MainWindow::~MainWindow() = default;

bool MainWindow::initialize() {
    if (!mConfig->initialize()) {
        qWarning() << "Failed to initialize config";
        return false;
    }

    if (!mStorageManager->initialize(mConfig->getStoragePath())) {
        qWarning() << "Failed to initialize storage";
        return false;
    }

    mCaptureWorker = std::make_unique<CaptureWorker>(mStorageManager.get(), mConfig->getCaptureIntervalMs());

    mTrayIcon = std::make_unique<TrayIcon>(this, this);

    connectSignals();

    // Load today's screenshots from metadata storage.
    QDateTime now = QDateTime::currentDateTime();
    mTimelineWidget->setScreenshots(
        mStorageManager->getScreenshotsForDate(
            now.date().year(),
            now.date().month(),
            now.date().day()));

    // Start capture
    if (mConfig->getCaptureEnabled()) {
        startCapture();
    }

    qDebug() << "MainWindow initialized successfully";
    return true;
}

void MainWindow::createUI() {
    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    centralWidget->setStyleSheet(
        "QWidget { background: #f4f6fb; color: #0f172a; font-family: 'Segoe UI'; }"
        "QPushButton { background: #2659ff; color: white; border: 0; border-radius: 8px; padding: 8px 14px; font-weight: 600; }"
        "QPushButton:hover { background: #1f4be0; }"
        "QLabel#MetaLabel { color: #475569; font-size: 12px; }"
    );

    QLabel* title = new QLabel("ScreenJournal", this);
    title->setStyleSheet("font-size: 24px; font-weight: 700; color: #111827;");
    mainLayout->addWidget(title);

    // Timeline widget
    mTimelineWidget = std::make_unique<TimelineWidget>(centralWidget);
    mainLayout->addWidget(mTimelineWidget.get(), 1);

    // Status bar
    QHBoxLayout* statusLayout = new QHBoxLayout();
    mStatusLabel = new QLabel("Ready", this);
    mTimestampLabel = new QLabel("", this);
    mWindowTitleLabel = new QLabel("", this);
    mStatusLabel->setObjectName("MetaLabel");
    mTimestampLabel->setObjectName("MetaLabel");
    mWindowTitleLabel->setObjectName("MetaLabel");
    statusLayout->addWidget(mStatusLabel);
    statusLayout->addSpacing(18);
    statusLayout->addWidget(mWindowTitleLabel, 1);
    statusLayout->addStretch();
    statusLayout->addWidget(mTimestampLabel);
    mainLayout->addLayout(statusLayout);

    // Control buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    mPlayPauseButton = new QPushButton("Play Timeline", this);
    mSettingsButton = new QPushButton("Settings", this);
    mOpenFolderButton = new QPushButton("Open Screenshot Folder", this);
    buttonLayout->addWidget(mPlayPauseButton);
    buttonLayout->addWidget(mSettingsButton);
    buttonLayout->addWidget(mOpenFolderButton);
    buttonLayout->addStretch();
    mainLayout->addLayout(buttonLayout);

    setCentralWidget(centralWidget);

    connect(mPlayPauseButton, &QPushButton::clicked, this, &MainWindow::onPlayPauseClicked);
    connect(mSettingsButton, &QPushButton::clicked, this, &MainWindow::onSettingsClicked);
    connect(mOpenFolderButton, &QPushButton::clicked, this, &MainWindow::onOpenFolderClicked);
}

void MainWindow::connectSignals() {
    if (mCaptureWorker && mTimelineWidget) {
        connect(mCaptureWorker.get(), &CaptureWorker::screenshotCaptured, this, &MainWindow::onScreenshotCaptured);
        connect(mCaptureWorker.get(), &CaptureWorker::captureError, this, &MainWindow::onCaptureError);
        connect(
            mTimelineWidget.get(),
            &TimelineWidget::currentScreenshotChanged,
            this,
            [this](const ScreenshotMetadata& metadata) {
                mTimestampLabel->setText(QDateTime::fromSecsSinceEpoch(metadata.timestamp).toString("yyyy-MM-dd hh:mm:ss"));
                mWindowTitleLabel->setText(metadata.windowTitle.isEmpty() ? "Window: Unknown" : "Window: " + metadata.windowTitle);
            });
    }
}

void MainWindow::startCapture() {
    if (mCaptureWorker) {
        mCaptureWorker->start();
        mStatusLabel->setText("Capturing...");
        mTrayIcon->setCapturingStatus(true);
    }
}

void MainWindow::stopCapture() {
    if (mCaptureWorker) {
        mCaptureWorker->stop();
        mStatusLabel->setText("Paused");
        mTrayIcon->setCapturingStatus(false);
    }
}

void MainWindow::onPlayPauseClicked() {
    mIsPlaying = !mIsPlaying;
    if (mIsPlaying) {
        mPlayPauseButton->setText("Pause Timeline");
        mTimelineWidget->playAtSpeed(5); // 5 fps
    } else {
        mPlayPauseButton->setText("Play Timeline");
        mTimelineWidget->stopPlayback();
    }
}

void MainWindow::onSettingsClicked() {
    showSettingsDialog();
}

void MainWindow::onOpenFolderClicked() {
    openScreenshotDirectory();
}

void MainWindow::showSettingsDialog() {
    if (!mConfig) {
        QMessageBox::warning(this, "Settings", "Configuration is not initialized yet.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Settings");
    dialog.setMinimumWidth(520);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QFormLayout* formLayout = new QFormLayout();

    QSpinBox* intervalSpin = new QSpinBox(&dialog);
    intervalSpin->setRange(5, 600);
    intervalSpin->setValue(std::max(5, mConfig->getCaptureIntervalMs() / 1000));
    intervalSpin->setSuffix(" sec");

    QSpinBox* retentionSpin = new QSpinBox(&dialog);
    retentionSpin->setRange(1, 3650);
    retentionSpin->setValue(mConfig->getRetentionDays());
    retentionSpin->setSuffix(" days");

    QCheckBox* captureCheck = new QCheckBox("Capture screenshots automatically on startup", &dialog);
    captureCheck->setChecked(mConfig->getCaptureEnabled());

    QLineEdit* storageEdit = new QLineEdit(mConfig->getStoragePath(), &dialog);
    QPushButton* browseButton = new QPushButton("Browse", &dialog);
    QHBoxLayout* storageLayout = new QHBoxLayout();
    storageLayout->setContentsMargins(0, 0, 0, 0);
    storageLayout->addWidget(storageEdit);
    storageLayout->addWidget(browseButton);

    QWidget* storageRow = new QWidget(&dialog);
    storageRow->setLayout(storageLayout);

    connect(browseButton, &QPushButton::clicked, &dialog, [this, storageEdit]() {
        QString selected = QFileDialog::getExistingDirectory(
            this,
            "Select Storage Folder",
            storageEdit->text());
        if (!selected.isEmpty()) {
            storageEdit->setText(selected);
        }
    });

    formLayout->addRow("Capture Interval", intervalSpin);
    formLayout->addRow("Retention", retentionSpin);
    formLayout->addRow("Storage Path", storageRow);
    formLayout->addRow("", captureCheck);

    layout->addLayout(formLayout);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    mConfig->setCaptureIntervalMs(intervalSpin->value() * 1000);
    mConfig->setRetentionDays(retentionSpin->value());
    mConfig->setCaptureEnabled(captureCheck->isChecked());
    mConfig->setStoragePath(storageEdit->text());
    mConfig->sync();

    if (mCaptureWorker) {
        mCaptureWorker->setInterval(mConfig->getCaptureIntervalMs());
    }

    mStatusLabel->setText("Settings saved");
}

void MainWindow::openScreenshotDirectory() {
    if (!mStorageManager) {
        QMessageBox::warning(this, "Open Folder", "Storage is not initialized yet.");
        return;
    }

    const QString capturesPath = mStorageManager->getStoragePath() + "/captures";
    QDir().mkpath(capturesPath);

    const bool opened = QDesktopServices::openUrl(QUrl::fromLocalFile(capturesPath));
    if (!opened) {
        QMessageBox::warning(this, "Open Folder", "Could not open screenshot folder:\n" + capturesPath);
    }
}

void MainWindow::onScreenshotCaptured(qint64 timestamp, const QString& filePath) {
    qDebug() << "Screenshot captured:" << filePath;
    QDateTime dt = QDateTime::fromSecsSinceEpoch(timestamp);
    mTimelineWidget->setScreenshots(
        mStorageManager->getScreenshotsForDate(
            dt.date().year(),
            dt.date().month(),
            dt.date().day()));
    mStatusLabel->setText("Capture saved");
}

void MainWindow::onCaptureError(const QString& errorMessage) {
    qWarning() << "Capture error:" << errorMessage;
    mStatusLabel->setText("Error: " + errorMessage);
}

void MainWindow::changeEvent(QEvent* event) {
    if (event->type() == QEvent::WindowStateChange) {
        if (windowState() & Qt::WindowMinimized) {
            hide();
            event->ignore();
        }
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (mTrayIcon && mTrayIcon->isVisible()) {
        hide();
        event->ignore();
    } else {
        event->accept();
    }
}
