#pragma once

#include <QPixmap>
#include <QString>
#include <memory>

/**
 * Abstract base class for platform-specific screen capture implementations.
 * Concrete implementations (Windows DXGI, macOS CoreGraphics) inherit from this.
 */
class ScreenCapture {
public:
    virtual ~ScreenCapture() = default;

    /**
     * Capture the current screen contents.
     * @return QPixmap containing the screenshot, or null QPixmap if capture failed.
     */
    virtual QPixmap captureScreen() = 0;

    /**
     * Get a human-readable name for the platform implementation.
     * @return Platform name (e.g., "DXGI", "CoreGraphics")
     */
    virtual QString getPlatformName() const = 0;

    /**
     * Factory method to create the appropriate platform-specific capture instance.
     * @return Unique pointer to a platform-specific ScreenCapture implementation.
     */
    static std::unique_ptr<ScreenCapture> create();
};
