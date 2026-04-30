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

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , mIsPlaying(false)
    , mStatusLabel(nullptr)
    , mTimestampLabel(nullptr)
    , mWindowTitleLabel(nullptr)
    , mPlayPauseButton(nullptr)
    , mSettingsButton(nullptr) {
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

    // Load today's screenshots
    QDateTime now = QDateTime::currentDateTime();
    mTimelineWidget->loadScreenshotsForDate(now.date().year(), now.date().month(), now.date().day());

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
    buttonLayout->addWidget(mPlayPauseButton);
    buttonLayout->addWidget(mSettingsButton);
    buttonLayout->addStretch();
    mainLayout->addLayout(buttonLayout);

    setCentralWidget(centralWidget);

    connect(mPlayPauseButton, &QPushButton::clicked, this, &MainWindow::onPlayPauseClicked);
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

void MainWindow::onScreenshotCaptured(qint64 timestamp, const QString& filePath) {
    qDebug() << "Screenshot captured:" << filePath;
    Q_UNUSED(timestamp);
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
