#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "TrayIcon.h"
#include "TimelineWidget.h"
#include "capture/CaptureWorker.h"
#include "storage/StorageManager.h"
#include "platform/AutoStart.h"
#include "config/Config.h"
#include <QDateTime>
#include <QCoreApplication>
#include <QDebug>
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
#include <QKeyEvent>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , mIsPlaying(false)
    , mCurrentDate(QDate::currentDate()) {
    ui->setupUi(this);

    // Speed combo data values (not expressible in .ui files)
    ui->speedCombo->setItemData(0, 1);
    ui->speedCombo->setItemData(1, 5);
    ui->speedCombo->setItemData(2, 10);
    ui->speedCombo->setCurrentIndex(1);

    // Clamp next-day button to today
    ui->dateEdit->setMaximumDate(QDate::currentDate());

    mStorageManager = std::make_unique<StorageManager>();
    mConfig = std::make_unique<Config>();

    // Wire up the timeline widget from .ui
    mTimelineWidget.reset(ui->timelineWidget);

    connectUISignals();
}

MainWindow::~MainWindow() {
    // timelineWidget is owned by the ui layout — release our handle before ui deletes it
    mTimelineWidget.release();
    delete ui;
}

bool MainWindow::initialize() {
    if (!mConfig->initialize()) {
        qWarning() << "Failed to initialize config";
        return false;
    }

    if (!mStorageManager->initialize(mConfig->getStoragePath())) {
        qWarning() << "Failed to initialize storage";
        return false;
    }

    mStorageManager->deleteOlderThan(mConfig->getRetentionDays());

    QString autoStartError;
    if (!AutoStart::apply(mConfig->getAutoStartEnabled(), QCoreApplication::applicationFilePath(), &autoStartError)) {
        qWarning() << "Failed to apply auto-start on startup:" << autoStartError;
    }

    mCaptureWorker = std::make_unique<CaptureWorker>(mStorageManager.get(), mConfig->getCaptureIntervalMs());
    mTrayIcon = std::make_unique<TrayIcon>(this, this);

    connectCaptureSignals();

    mCurrentDate = QDate::currentDate();
    ui->dateEdit->setDate(mCurrentDate);
    reloadScreenshots();

    if (mConfig->getCaptureEnabled()) {
        startCapture();
    }

    qDebug() << "MainWindow initialized successfully";
    return true;
}

// ── signal wiring ────────────────────────────────────────────────────────────

void MainWindow::connectUISignals() {
    connect(ui->playPauseButton,  &QPushButton::clicked,  this, &MainWindow::onPlayPauseClicked);
    connect(ui->settingsButton,   &QPushButton::clicked,  this, &MainWindow::onSettingsClicked);
    connect(ui->openFolderButton, &QPushButton::clicked,  this, &MainWindow::onOpenFolderClicked);
    connect(ui->dateEdit,  &QDateEdit::dateChanged,   this, &MainWindow::onDateChanged);
    connect(ui->searchEdit, &QLineEdit::textChanged,  this, &MainWindow::onSearchChanged);
    connect(ui->speedCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSpeedChanged);

    connect(ui->prevDayButton, &QPushButton::clicked, this, [this]() {
        ui->dateEdit->setDate(ui->dateEdit->date().addDays(-1));
    });
    connect(ui->nextDayButton, &QPushButton::clicked, this, [this]() {
        QDate next = ui->dateEdit->date().addDays(1);
        if (next <= QDate::currentDate()) ui->dateEdit->setDate(next);
    });
}

void MainWindow::connectCaptureSignals() {
    if (mCaptureWorker) {
        connect(mCaptureWorker.get(), &CaptureWorker::screenshotCaptured,
                this, &MainWindow::onScreenshotCaptured);
        connect(mCaptureWorker.get(), &CaptureWorker::captureError,
                this, &MainWindow::onCaptureError);
    }

    connect(ui->timelineWidget, &TimelineWidget::currentScreenshotChanged,
            this, [this](const ScreenshotMetadata& metadata) {
                ui->timestampLabel->setText(
                    QDateTime::fromSecsSinceEpoch(metadata.timestamp).toString("hh:mm:ss"));
                ui->windowTitleLabel->setText(metadata.windowTitle);
            });

    connect(ui->timelineWidget, &TimelineWidget::playbackFinished,
            this, [this]() {
                mIsPlaying = false;
                ui->playPauseButton->setText("Play");
            });
}

// ── private helpers ──────────────────────────────────────────────────────────

void MainWindow::reloadScreenshots() {
    if (!mStorageManager) return;

    mAllScreenshots = mStorageManager->getScreenshotsForDate(
        mCurrentDate.year(), mCurrentDate.month(), mCurrentDate.day());

    applySearchFilter(ui->searchEdit->text());

    ui->statusLabel->setText(
        QString("%1 captures on %2")
            .arg(mAllScreenshots.size())
            .arg(mCurrentDate.toString("yyyy-MM-dd")));
}

void MainWindow::applySearchFilter(const QString& text) {
    if (text.trimmed().isEmpty()) {
        ui->timelineWidget->setScreenshots(mAllScreenshots);
        return;
    }

    QVector<ScreenshotMetadata> filtered;
    for (const auto& m : mAllScreenshots) {
        if (m.windowTitle.contains(text, Qt::CaseInsensitive))
            filtered.append(m);
    }
    ui->timelineWidget->setScreenshots(filtered);

    ui->statusLabel->setText(
        QString("%1 of %2 captures match \"%3\"")
            .arg(filtered.size()).arg(mAllScreenshots.size()).arg(text));
}

void MainWindow::startCapture() {
    if (mCaptureWorker) {
        mCaptureWorker->start();
        ui->statusLabel->setText("Capturing...");
        if (mTrayIcon) mTrayIcon->setCapturingStatus(true);
    }
}

void MainWindow::stopCapture() {
    if (mCaptureWorker) {
        mCaptureWorker->stop();
        ui->statusLabel->setText("Paused");
        if (mTrayIcon) mTrayIcon->setCapturingStatus(false);
    }
}

// ── public actions ───────────────────────────────────────────────────────────

void MainWindow::showSettingsDialog() {
    if (!mConfig) {
        QMessageBox::warning(this, "Settings", "Configuration not initialized.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Settings");
    dialog.setMinimumWidth(520);

    QVBoxLayout* layout    = new QVBoxLayout(&dialog);
    QFormLayout* formLayout = new QFormLayout();

    QSpinBox* intervalSpin = new QSpinBox(&dialog);
    intervalSpin->setRange(5, 600);
    intervalSpin->setValue(std::max(5, mConfig->getCaptureIntervalMs() / 1000));
    intervalSpin->setSuffix(" sec");

    QSpinBox* retentionSpin = new QSpinBox(&dialog);
    retentionSpin->setRange(1, 3650);
    retentionSpin->setValue(mConfig->getRetentionDays());
    retentionSpin->setSuffix(" days");

    QCheckBox* autoStartCheck = new QCheckBox("Start ScreenJournal when I sign in", &dialog);
    autoStartCheck->setChecked(mConfig->getAutoStartEnabled());

    QCheckBox* captureCheck = new QCheckBox("Capture screenshots automatically on startup", &dialog);
    captureCheck->setChecked(mConfig->getCaptureEnabled());

    QLineEdit* storageEdit  = new QLineEdit(mConfig->getStoragePath(), &dialog);
    QPushButton* browseButton = new QPushButton("Browse...", &dialog);
    QHBoxLayout* storageRow = new QHBoxLayout();
    storageRow->setContentsMargins(0, 0, 0, 0);
    storageRow->addWidget(storageEdit);
    storageRow->addWidget(browseButton);
    QWidget* storageWidget = new QWidget(&dialog);
    storageWidget->setLayout(storageRow);

    connect(browseButton, &QPushButton::clicked, &dialog, [this, storageEdit]() {
        QString sel = QFileDialog::getExistingDirectory(
            this, "Select Storage Folder", storageEdit->text());
        if (!sel.isEmpty()) storageEdit->setText(sel);
    });

    formLayout->addRow("Capture Interval", intervalSpin);
    formLayout->addRow("Retention",        retentionSpin);
    formLayout->addRow("Storage Path",     storageWidget);
    formLayout->addRow("",                 autoStartCheck);
    formLayout->addRow("",                 captureCheck);
    layout->addLayout(formLayout);

    QDialogButtonBox* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) return;

    const bool autoStartEnabled = autoStartCheck->isChecked();
    QString autoStartError;
    if (!AutoStart::apply(autoStartEnabled, QCoreApplication::applicationFilePath(), &autoStartError)) {
        qWarning() << "Failed to update auto-start setting:" << autoStartError;
        QMessageBox::warning(this, "Settings", "Failed to update auto-start: " + autoStartError);
        return;
    }

    mConfig->setCaptureIntervalMs(intervalSpin->value() * 1000);
    mConfig->setRetentionDays(retentionSpin->value());
    mConfig->setAutoStartEnabled(autoStartEnabled);
    mConfig->setCaptureEnabled(captureCheck->isChecked());
    mConfig->setStoragePath(storageEdit->text());
    mConfig->sync();

    mStorageManager->deleteOlderThan(mConfig->getRetentionDays());

    if (mCaptureWorker) mCaptureWorker->setInterval(mConfig->getCaptureIntervalMs());
    ui->statusLabel->setText("Settings saved");
}

void MainWindow::openScreenshotDirectory() {
    if (!mStorageManager) {
        QMessageBox::warning(this, "Open Folder", "Storage not initialized.");
        return;
    }
    const QString capturesPath = mStorageManager->getStoragePath() + "/captures";
    QDir().mkpath(capturesPath);
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(capturesPath)))
        QMessageBox::warning(this, "Open Folder", "Could not open:\n" + capturesPath);
}

// ── slots ────────────────────────────────────────────────────────────────────

void MainWindow::onPlayPauseClicked() {
    mIsPlaying = !mIsPlaying;
    if (mIsPlaying) {
        ui->playPauseButton->setText("Pause");
        ui->timelineWidget->playAtSpeed(ui->speedCombo->currentData().toInt());
    } else {
        ui->playPauseButton->setText("Play");
        ui->timelineWidget->stopPlayback();
    }
}

void MainWindow::onSettingsClicked()   { showSettingsDialog(); }
void MainWindow::onOpenFolderClicked() { openScreenshotDirectory(); }

void MainWindow::onDateChanged(const QDate& date) {
    mCurrentDate = date;
    if (mIsPlaying) {
        mIsPlaying = false;
        ui->playPauseButton->setText("Play");
        ui->timelineWidget->stopPlayback();
    }
    reloadScreenshots();
}

void MainWindow::onSearchChanged(const QString& text) { applySearchFilter(text); }

void MainWindow::onSpeedChanged(int) {
    if (mIsPlaying)
        ui->timelineWidget->playAtSpeed(ui->speedCombo->currentData().toInt());
}

void MainWindow::onScreenshotCaptured(qint64 timestamp, const QString&) {
    mStorageManager->deleteOlderThan(mConfig->getRetentionDays());

    QDateTime dt = QDateTime::fromSecsSinceEpoch(timestamp);
    if (mCurrentDate == dt.date()) {
        mAllScreenshots = mStorageManager->getScreenshotsForDate(
            dt.date().year(), dt.date().month(), dt.date().day());
        applySearchFilter(ui->searchEdit->text());
        ui->statusLabel->setText("Capture saved");
    }
}

void MainWindow::onCaptureError(const QString& msg) {
    qWarning() << "Capture error:" << msg;
    ui->statusLabel->setText("Error: " + msg);
}

// ── keyboard shortcuts ───────────────────────────────────────────────────────

void MainWindow::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
    case Qt::Key_Space:
        onPlayPauseClicked();
        break;
    case Qt::Key_Left:
        ui->timelineWidget->stopPlayback();
        mIsPlaying = false;
        ui->playPauseButton->setText("Play");
        ui->timelineWidget->stepBackward();
        break;
    case Qt::Key_Right:
        ui->timelineWidget->stopPlayback();
        mIsPlaying = false;
        ui->playPauseButton->setText("Play");
        ui->timelineWidget->stepForward();
        break;
    default:
        QMainWindow::keyPressEvent(event);
    }
}

// ── window management ────────────────────────────────────────────────────────

void MainWindow::changeEvent(QEvent* event) {
    if (event->type() == QEvent::WindowStateChange)
        if (windowState() & Qt::WindowMinimized) { hide(); event->ignore(); return; }
    QMainWindow::changeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (mTrayIcon && mTrayIcon->isVisible()) { hide(); event->ignore(); }
    else event->accept();
}
