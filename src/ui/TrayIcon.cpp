#include "TrayIcon.h"
#include "MainWindow.h"
#include <QApplication>
#include <QStyle>
#include <QDebug>
#include <QPainter>
#include <QPen>

TrayIcon::TrayIcon(MainWindow* mainWindow, QObject* parent)
    : QSystemTrayIcon(parent)
    , mMainWindow(mainWindow)
    , mTrayMenu(std::make_unique<QMenu>()) {
    createMenu();
    setContextMenu(mTrayMenu.get());
    setToolTip("Screen Journal - Click to open");

    connect(this, &QSystemTrayIcon::activated, this, &TrayIcon::onTrayIconActivated);

    updateIcon();
    show();
}

TrayIcon::~TrayIcon() = default;

void TrayIcon::createMenu() {
    mTrayMenu->clear();

    QAction* showAction = mTrayMenu->addAction("Show");
    connect(showAction, &QAction::triggered, this, &TrayIcon::onShowAction);

    QAction* hideAction = mTrayMenu->addAction("Hide");
    connect(hideAction, &QAction::triggered, this, &TrayIcon::onHideAction);

    mTrayMenu->addSeparator();

    QAction* settingsAction = mTrayMenu->addAction("Settings");
    connect(settingsAction, &QAction::triggered, this, &TrayIcon::onSettingsAction);

    mTrayMenu->addSeparator();

    QAction* quitAction = mTrayMenu->addAction("Quit");
    connect(quitAction, &QAction::triggered, this, &TrayIcon::onQuitAction);
}

void TrayIcon::setCapturingStatus(bool isCapturing) {
    updateIcon();
}

void TrayIcon::updateIcon() {
    // Create a simple colored circle as icon
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    // Red circle for capturing
    painter.setBrush(QBrush(Qt::red));
    painter.setPen(Qt::darkRed);
    painter.drawEllipse(2, 2, 12, 12);

    painter.end();

    setIcon(QIcon(pixmap));
}

void TrayIcon::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::DoubleClick || reason == QSystemTrayIcon::Trigger) {
        if (mMainWindow->isVisible()) {
            mMainWindow->hide();
        } else {
            mMainWindow->showNormal();
            mMainWindow->raise();
            mMainWindow->activateWindow();
        }
    }
}

void TrayIcon::onShowAction() {
    if (mMainWindow) {
        mMainWindow->showNormal();
        mMainWindow->raise();
        mMainWindow->activateWindow();
    }
}

void TrayIcon::onHideAction() {
    if (mMainWindow) {
        mMainWindow->hide();
    }
}

void TrayIcon::onSettingsAction() {
    if (mMainWindow) {
        mMainWindow->showNormal();
        mMainWindow->raise();
        mMainWindow->activateWindow();
        mMainWindow->showSettingsDialog();
    }
}

void TrayIcon::onQuitAction() {
    QApplication::quit();
}
