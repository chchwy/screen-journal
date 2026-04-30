#include "ScreenCapture.h"

#ifdef __APPLE__

#include <QPixmap>
#include <QImage>
#include <QDebug>
#include <CoreGraphics/CoreGraphics.h>

class ScreenCaptureMac : public ScreenCapture {
public:
    ScreenCaptureMac() = default;
    ~ScreenCaptureMac() = default;

    QPixmap captureScreen() override;
    QString getPlatformName() const override { return "CoreGraphics"; }
};

QPixmap ScreenCaptureMac::captureScreen() {
    // Get the main display (screen 0)
    CGDirectDisplayID mainDisplay = CGMainDisplayID();
    if (mainDisplay == kCGNullDirectDisplay) {
        qWarning() << "Failed to get main display";
        return QPixmap();
    }

    // Capture the display
    CGImageRef cgImage = CGDisplayCreateImage(mainDisplay);
    if (!cgImage) {
        qWarning() << "Failed to create display image";
        return QPixmap();
    }

    // Get image dimensions
    size_t width = CGImageGetWidth(cgImage);
    size_t height = CGImageGetHeight(cgImage);

    // Create a bitmap context to draw the image
    CGColorSpaceRef colorSpace = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    if (!colorSpace) {
        CFRelease(cgImage);
        qWarning() << "Failed to create color space";
        return QPixmap();
    }

    // Create context
    CGContextRef context = CGBitmapContextCreate(
        nullptr,
        width,
        height,
        8,
        width * 4,
        colorSpace,
        kCGImageAlphaNoneSkipFirst | kCGBitmapByteOrder32Host
    );
    CFRelease(colorSpace);

    if (!context) {
        CFRelease(cgImage);
        qWarning() << "Failed to create bitmap context";
        return QPixmap();
    }

    // Draw the image into the context
    CGContextDrawImage(context, CGRectMake(0, 0, width, height), cgImage);
    CFRelease(cgImage);

    // Get the raw data from the context
    unsigned char* data = static_cast<unsigned char*>(CGBitmapContextGetData(context));
    
    // Create QImage from the raw data
    // Note: CoreGraphics uses ARGB format with big-endian byte order on macOS
    QImage image(
        data,
        static_cast<int>(width),
        static_cast<int>(height),
        static_cast<int>(width * 4),
        QImage::Format_RGB32
    );

    // Copy the image to ensure the data remains valid after context is freed
    QImage imageCopy = image.copy();

    // Clean up
    CGContextRelease(context);

    // Convert to pixmap
    QPixmap pixmap = QPixmap::fromImage(imageCopy);

    return pixmap;
}

std::unique_ptr<ScreenCapture> ScreenCapture::create() {
    return std::make_unique<ScreenCaptureMac>();
}

#endif // __APPLE__
