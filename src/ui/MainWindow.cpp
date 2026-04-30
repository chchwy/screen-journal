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
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QDesktopServices>
#include <QUrl>
#include <QKeyEvent>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , mIsPlaying(false)
    , mStatusLabel(nullptr)
    , mTimestampLabel(nullptr)
    , mWindowTitleLabel(nullptr)
    , mPlayPauseButton(nullptr)
    , mSettingsButton(nullptr)
    , mOpenFolderButton(nullptr)
    , mDateEdit(nullptr)
    , mSearchEdit(nullptr)
    , mSpeedCombo(nullptr)
    , mCurrentDate(QDate::currentDate()) {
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

    mCurrentDate = QDate::currentDate();
    mDateEdit->setDate(mCurrentDate);
    reloadScreenshots();

    if (mConfig->getCaptureEnabled()) {
        startCapture();
    }

    qDebug() << "MainWindow initialized successfully";
    return true;
}

void MainWindow::createUI() {
    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(16, 12, 16, 12);
    mainLayout->setSpacing(10);

    centralWidget->setStyleSheet(
        "QWidget { background: #f4f6fb; color: #0f172a; font-family: 'Segoe UI'; }"
        "QPushButton { background: #2659ff; color: white; border: 0; border-radius: 8px;"
        "              padding: 7px 14px; font-weight: 600; }"
        "QPushButton:hover { background: #1f4be0; }"
        "QPushButton#SecondaryButton { background: #e5e7eb; color: #111827; }"
        "QPushButton#SecondaryButton:hover { background: #d1d5db; }"
        "QLabel#MetaLabel { color: #475569; font-size: 12px; }"
        "QLineEdit { background: white; border: 1px solid #d1d5db; border-radius: 8px; padding: 6px 10px; }"
        "QComboBox { background: white; border: 1px solid #d1d5db; border-radius: 8px; padding: 5px 10px; }"
        "QDateEdit { background: white; border: 1px solid #d1d5db; border-radius: 8px; padding: 5px 8px; }"
    );

    // --- Top header bar ---
    QHBoxLayout* headerLayout = new QHBoxLayout();
    QLabel* title = new QLabel("ScreenJournal", this);
    title->setStyleSheet("font-size: 22px; font-weight: 700; color: #111827; background: transparent;");
    headerLayout->addWidget(title);
    headerLayout->addStretch();

    QLabel* dateLabel = new QLabel("Date:", this);
    dateLabel->setStyleSheet("color: #475569; background: transparent;");
    mDateEdit = new QDateEdit(QDate::currentDate(), this);
    mDateEdit->setCalendarPopup(true);
    mDateEdit->setDisplayFormat("yyyy-MM-dd");
    mDateEdit->setMaximumDate(QDate::currentDate());
    mDateEdit->setFixedWidth(130);

    QPushButton* prevDayBtn = new QPushButton("◀", this);
    QPushButton* nextDayBtn = new QPushButton("▶", this);
    prevDayBtn->setObjectName("SecondaryButton");
    nextDayBtn->setObjectName("SecondaryButton");
    prevDayBtn->setFixedWidth(34);
    nextDayBtn->setFixedWidth(34);
    prevDayBtn->setToolTip("Previous day");
    nextDayBtn->setToolTip("Next day");

    headerLayout->addWidget(dateLabel);
    headerLayout->addWidget(prevDayBtn);
    headerLayout->addWidget(mDateEdit);
    headerLayout->addWidget(nextDayBtn);
    mainLayout->addLayout(headerLayout);

    // --- Search bar ---
    mSearchEdit = new QLineEdit(this);
    mSearchEdit->setPlaceholderText("  Filter by window title...");
    mSearchEdit->setClearButtonEnabled(true);
    mainLayout->addWidget(mSearchEdit);

    // --- Timeline (main area) ---
    mTimelineWidget = std::make_unique<TimelineWidget>(centralWidget);
    mTimelineWidget->setFocusPolicy(Qt::StrongFocus);
    mainLayout->addWidget(mTimelineWidget.get(), 1);

    // --- Metadata row ---
    QHBoxLayout* statusLayout = new QHBoxLayout();
    mStatusLabel = new QLabel("Ready", this);
    mWindowTitleLabel = new QLabel("", this);
    mTimestampLabel = new QLabel("", this);
    mStatusLabel->setObjectName("MetaLabel");
    mWindowTitleLabel->setObjectName("MetaLabel");
    mTimestampLabel->setObjectName("MetaLabel");
    statusLayout->addWidget(mStatusLabel);
    statusLayout->addSpacing(12);
    statusLayout->addWidget(mWindowTitleLabel, 1);
    statusLayout->addWidget(mTimestampLabel);
    mainLayout->addLayout(statusLayout);

    // --- Control row ---
    QHBoxLayout* buttonLayout = new QHBoxLayout();

    mPlayPauseButton = new QPushButton("Play", this);
    mPlayPauseButton->setFixedWidth(100);

    QLabel* speedLabel = new QLabel("Speed:", this);
    speedLabel->setStyleSheet("color: #475569; background: transparent;");
    mSpeedCombo = new QComboBox(this);
    mSpeedCombo->addItem("1x",  1);
    mSpeedCombo->addItem("5x",  5);
    mSpeedCombo->addItem("10x", 10);
    mSpeedCombo->setCurrentIndex(1);
    mSpeedCombo->setFixedWidth(70);

    mSettingsButton = new QPushButton("Settings", this);
    mSettingsButton->setObjectName("SecondaryButton");

    mOpenFolderButton = new QPushButton("Open Folder", this);
    mOpenFolderButton->setObjectName("SecondaryButton");

    QLabel* shortcutHint = new QLabel("  Keyboard: Left/Right = step  |  Space = play/pause", this);
    shortcutHint->setStyleSheet("color: #94a3b8; font-size: 11px; background: transparent;");

    buttonLayout->addWidget(mPlayPauseButton);
    buttonLayout->addSpacing(6);
    buttonLayout->addWidget(speedLabel);
    buttonLayout->addWidget(mSpeedCombo);
    buttonLayout->addSpacing(12);
    buttonLayout->addWidget(mSettingsButton);
    buttonLayout->addWidget(mOpenFolderButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(shortcutHint);
    mainLayout->addLayout(buttonLayout);

    setCentralWidget(centralWidget);

    connect(mPlayPauseButton,  &QPushButton::clicked,  this, &MainWindow::onPlayPauseClicked);
    connect(mSettingsButton,   &QPushButton::clicked,  this, &MainWindow::onSettingsClicked);
    connect(mOpenFolderButton, &QPushButton::clicked,  this, &MainWindow::onOpenFolderClicked);
    connect(mDateEdit,  &QDateEdit::dateChanged,   this, &MainWindow::onDateChanged);
    connect(mSearchEdit, &QLineEdit::textChanged,  this, &MainWindow::onSearchChanged);
    connect(mSpeedCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSpeedChanged);

    connect(prevDayBtn, &QPushButton::clicked, this, [this]() {
        mDateEdit->setDate(mDateEdit->date().addDays(-1));
    });
    connect(nextDayBtn, &QPushButton::clicked, this, [this]() {
        QDate next = mDateEdit->date().addDays(1);
        if (next <= QDate::currentDate()) mDateEdit->setDate(next);
    });
}

void MainWindow::connectSignals() {
    if (mCaptureWorker && mTimelineWidget) {
        connect(mCaptureWorker.get(), &CaptureWorker::screenshotCaptured,
                this, &MainWindow::onScreenshotCaptured);
        connect(mCaptureWorker.get(), &CaptureWorker::captureError,
                this, &MainWindow::onCaptureError);
    }

    if (mTimelineWidget) {
        connect(mTimelineWidget.get(), &TimelineWidget::currentScreenshotChanged,
                this, [this](const ScreenshotMetadata& metadata) {
                    mTimestampLabel->setText(
                        QDateTime::fromSecsSinceEpoch(metadata.timestamp)
                            .toString("hh:mm:ss"));
                    mWindowTitleLabel->setText(metadata.windowTitle);
                });
        connect(mTimelineWidget.get(), &TimelineWidget::playbackFinished,
                this, [this]() {
                    mIsPlaying = false;
                    mPlayPauseButton->setText("Play");
                });
    }
}

// ── private helpers ──────────────────────────────────────────────────────────

void MainWindow::reloadScreenshots() {
    if (!mStorageManager) return;

    mAllScreenshots = mStorageManager->getScreenshotsForDate(
        mCurrentDate.year(), mCurrentDate.month(), mCurrentDate.day());

    applySearchFilter(mSearchEdit ? mSearchEdit->text() : "");

    mStatusLabel->setText(
        QString("%1 captures on %2")
            .arg(mAllScreenshots.size())
            .arg(mCurrentDate.toString("yyyy-MM-dd")));
}

void MainWindow::applySearchFilter(const QString& text) {
    if (text.trimmed().isEmpty()) {
        mTimelineWidget->setScreenshots(mAllScreenshots);
        return;
    }

    QVector<ScreenshotMetadata> filtered;
    for (const auto& m : mAllScreenshots) {
        if (m.windowTitle.contains(text, Qt::CaseInsensitive)) {
            filtered.append(m);
        }
    }
    mTimelineWidget->setScreenshots(filtered);

    mStatusLabel->setText(
        QString("%1 of %2 captures match \"%3\"")
            .arg(filtered.size()).arg(mAllScreenshots.size()).arg(text));
}

void MainWindow::startCapture() {
    if (mCaptureWorker) {
        mCaptureWorker->start();
        mStatusLabel->setText("Capturing...");
        if (mTrayIcon) mTrayIcon->setCapturingStatus(true);
    }
}

void MainWindow::stopCapture() {
    if (mCaptureWorker) {
        mCaptureWorker->stop();
        mStatusLabel->setText("Paused");
        if (mTrayIcon) mTrayIcon->setCapturingStatus(false);
    }
}

// ── slots ────────────────────────────────────────────────────────────────────

void MainWindow::onPlayPauseClicked() {
    mIsPlaying = !mIsPlaying;
    if (mIsPlaying) {
        int fps = mSpeedCombo->currentData().toInt();
        mPlayPauseButton->setText("Pause");
        mTimelineWidget->playAtSpeed(fps);
    } else {
        mPlayPauseButton->setText("Play");
        mTimelineWidget->stopPlayback();
    }
}

void MainWindow::onSettingsClicked()  { showSettingsDialog(); }
void MainWindow::onOpenFolderClicked(){ openScreenshotDirectory(); }

void MainWindow::onDateChanged(const QDate& date) {
    mCurrentDate = date;
    if (mIsPlaying) {
        mIsPlaying = false;
        mPlayPauseButton->setText("Play");
        mTimelineWidget->stopPlayback();
    }
    reloadScreenshots();
}

void MainWindow::onSearchChanged(const QString& text) {
    applySearchFilter(text);
}

void MainWindow::onSpeedChanged(int /*index*/) {
    if (mIsPlaying) {
        mTimelineWidget->playAtSpeed(mSpeedCombo->currentData().toInt());
    }
}

void MainWindow::onScreenshotCaptured(qint64 timestamp, const QString& /*filePath*/) {
    QDateTime dt = QDateTime::fromSecsSinceEpoch(timestamp);
    if (mCurrentDate == dt.date()) {
        mAllScreenshots = mStorageManager->getScreenshotsForDate(
            dt.date().year(), dt.date().month(), dt.date().day());
        applySearchFilter(mSearchEdit ? mSearchEdit->text() : "");
        mStatusLabel->setText("Capture saved");
    }
}

void MainWindow::onCaptureError(const QString& errorMessage) {
    qWarning() << "Capture error:" << errorMessage;
    mStatusLabel->setText("Error: " + errorMessage);
}

// ── keyboard shortcuts ───────────────────────────────────────────────────────

void MainWindow::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
    case Qt::Key_Space:
        onPlayPauseClicked();
        break;
    case Qt::Key_Left:
        mTimelineWidget->stopPlayback();
        mIsPlaying = false;
        mPlayPauseButton->setText("Play");
        mTimelineWidget->stepBackward();
        break;
    case Qt::Key_Right:
        mTimelineWidget->stopPlayback();
        mIsPlaying = false;
        mPlayPauseButton->setText("Play");
        mTimelineWidget->stepForward();
        break;
    default:
        QMainWindow::keyPressEvent(event);
    }
}

// ── window management ────────────────────────────────────────────────────────

void MainWindow::showSettingsDialog() {
    if (!mConfig) {
        QMessageBox::warning(this, "Settings", "Configuration not initialized.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Settings");
    dialog.setMinimumWidth(520);

    QVBoxLayout* layout   = new QVBoxLayout(&dialog);
    QFormLayout* formLayout = new QFormLayout();

    QSpinBox* intervalSpin = new QSpinBox(&dialog);
    intervalSpin->setRange(5, 600);
    intervalSpin->setValue(std::max(5, mConfig->getCaptureIntervalMs() / 1000));
    intervalSpin->setSuffix(" sec");

    QSpinBox* retentionSpin = new QSpinBox(&dialog);
    retentionSpin->setRange(1, 3650);
    retentionSpin->setValue(mConfig->getRetentionDays());
    retentionSpin->setSuffix(" days");

    QCheckBox* captureCheck = new QCheckBox(
        "Capture screenshots automatically on startup", &dialog);
    captureCheck->setChecked(mConfig->getCaptureEnabled());

    QLineEdit* storageEdit  = new QLineEdit(mConfig->getStoragePath(), &dialog);
    QPushButton* browseButton = new QPushButton("Browse", &dialog);
    QHBoxLayout* storageLayout = new QHBoxLayout();
    storageLayout->setContentsMargins(0, 0, 0, 0);
    storageLayout->addWidget(storageEdit);
    storageLayout->addWidget(browseButton);
    QWidget* storageRow = new QWidget(&dialog);
    storageRow->setLayout(storageLayout);

    connect(browseButton, &QPushButton::clicked, &dialog, [this, storageEdit]() {
        QString sel = QFileDialog::getExistingDirectory(
            this, "Select Storage Folder", storageEdit->text());
        if (!sel.isEmpty()) storageEdit->setText(sel);
    });

    formLayout->addRow("Capture Interval", intervalSpin);
    formLayout->addRow("Retention",        retentionSpin);
    formLayout->addRow("Storage Path",     storageRow);
    formLayout->addRow("",                 captureCheck);
    layout->addLayout(formLayout);

    QDialogButtonBox* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) return;

    mConfig->setCaptureIntervalMs(intervalSpin->value() * 1000);
    mConfig->setRetentionDays(retentionSpin->value());
    mConfig->setCaptureEnabled(captureCheck->isChecked());
    mConfig->setStoragePath(storageEdit->text());
    mConfig->sync();

    if (mCaptureWorker) mCaptureWorker->setInterval(mConfig->getCaptureIntervalMs());
    mStatusLabel->setText("Settings saved");
}

void MainWindow::openScreenshotDirectory() {
    if (!mStorageManager) {
        QMessageBox::warning(this, "Open Folder", "Storage not initialized.");
        return;
    }

    const QString capturesPath = mStorageManager->getStoragePath() + "/captures";
    QDir().mkpath(capturesPath);

    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(capturesPath))) {
        QMessageBox::warning(this, "Open Folder",
            "Could not open folder:\n" + capturesPath);
    }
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
