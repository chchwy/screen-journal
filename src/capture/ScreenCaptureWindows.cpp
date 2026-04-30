#include "ScreenCapture.h"

#ifdef _WIN32

#include <QPixmap>
#include <QImage>
#include <QDebug>
#include <d3d11.h>
#include <dxgi.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class ScreenCaptureWindows : public ScreenCapture {
public:
    ScreenCaptureWindows();
    ~ScreenCaptureWindows();

    QPixmap captureScreen() override;
    QString getPlatformName() const override { return "DXGI"; }

private:
    bool initializeDXGI();
    ComPtr<ID3D11Device> mDevice;
    ComPtr<ID3D11DeviceContext> mContext;
    ComPtr<IDXGIOutputDuplication> mDesktopDuplication;
    ComPtr<ID3D11Texture2D> mStagingTexture;
};

ScreenCaptureWindows::ScreenCaptureWindows() {
    initializeDXGI();
}

ScreenCaptureWindows::~ScreenCaptureWindows() {
    if (mDesktopDuplication) {
        mDesktopDuplication->ReleaseFrame();
    }
}

bool ScreenCaptureWindows::initializeDXGI() {
    // Get DXGI factory
    ComPtr<IDXGIFactory1> factory;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), &factory))) {
        qWarning() << "Failed to create DXGI factory";
        return false;
    }

    // Get first adapter (GPU)
    ComPtr<IDXGIAdapter1> adapter;
    if (FAILED(factory->EnumAdapters1(0, &adapter))) {
        qWarning() << "Failed to enumerate DXGI adapters";
        return false;
    }

    // Create D3D11 device
    D3D_FEATURE_LEVEL featureLevels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };
    
    if (FAILED(D3D11CreateDevice(
        adapter.Get(),
        D3D_DRIVER_TYPE_UNKNOWN,
        nullptr,
        0,
        featureLevels,
        ARRAYSIZE(featureLevels),
        D3D11_SDK_VERSION,
        &mDevice,
        nullptr,
        &mContext))) {
        qWarning() << "Failed to create D3D11 device";
        return false;
    }

    // Get DXGI output for desktop duplication
    ComPtr<IDXGIOutput> output;
    if (FAILED(adapter->EnumOutputs(0, &output))) {
        qWarning() << "Failed to enumerate DXGI outputs";
        return false;
    }

    ComPtr<IDXGIOutput1> output1;
    if (FAILED(output->QueryInterface(__uuidof(IDXGIOutput1), &output1))) {
        qWarning() << "Failed to query IDXGIOutput1";
        return false;
    }

    // Create desktop duplication
    if (FAILED(output1->DuplicateOutput(mDevice.Get(), &mDesktopDuplication))) {
        qWarning() << "Failed to create desktop duplication";
        return false;
    }

    // Get output description to prepare staging texture
    DXGI_OUTPUT_DESC outputDesc;
    output1->GetDesc(&outputDesc);

    D3D11_TEXTURE2D_DESC textureDesc = {};
    textureDesc.Width = outputDesc.DesktopCoordinates.right - outputDesc.DesktopCoordinates.left;
    textureDesc.Height = outputDesc.DesktopCoordinates.bottom - outputDesc.DesktopCoordinates.top;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.Usage = D3D11_USAGE_STAGING;
    textureDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

    if (FAILED(mDevice->CreateTexture2D(&textureDesc, nullptr, &mStagingTexture))) {
        qWarning() << "Failed to create staging texture";
        return false;
    }

    return true;
}

QPixmap ScreenCaptureWindows::captureScreen() {
    if (!mDevice || !mDesktopDuplication) {
        return QPixmap();
    }

    ComPtr<IDXGIResource> desktopResource;
    DXGI_OUTDUPL_FRAME_INFO frameInfo;

    // Get frame
    HRESULT hr = mDesktopDuplication->AcquireNextFrame(500, &frameInfo, &desktopResource);
    if (FAILED(hr)) {
        if (hr != DXGI_ERROR_WAIT_TIMEOUT) {
            qWarning() << "Failed to acquire next frame: " << hr;
        }
        return QPixmap();
    }

    // Query for texture
    ComPtr<ID3D11Texture2D> acquiredTexture;
    if (FAILED(desktopResource->QueryInterface(__uuidof(ID3D11Texture2D), &acquiredTexture))) {
        qWarning() << "Failed to query texture interface";
        mDesktopDuplication->ReleaseFrame();
        return QPixmap();
    }

    // Copy to staging texture
    mContext->CopyResource(mStagingTexture.Get(), acquiredTexture.Get());

    // Map staging texture for reading
    D3D11_MAPPED_SUBRESOURCE mappedResource;
    if (FAILED(mContext->Map(mStagingTexture.Get(), 0, D3D11_MAP_READ, 0, &mappedResource))) {
        qWarning() << "Failed to map staging texture";
        mDesktopDuplication->ReleaseFrame();
        return QPixmap();
    }

    // Get texture dimensions
    D3D11_TEXTURE2D_DESC desc;
    mStagingTexture->GetDesc(&desc);

    // Create QImage from mapped data (BGRA format)
    QImage image(
        static_cast<uchar*>(mappedResource.pData),
        desc.Width,
        desc.Height,
        mappedResource.RowPitch,
        QImage::Format_ARGB32
    );

    // Convert to RGB for storage (drop alpha channel)
    QImage rgbImage = image.convertToFormat(QImage::Format_RGB32);

    // Create pixmap
    QPixmap pixmap = QPixmap::fromImage(rgbImage);

    // Unmap and release
    mContext->Unmap(mStagingTexture.Get(), 0);
    mDesktopDuplication->ReleaseFrame();

    return pixmap;
}

std::unique_ptr<ScreenCapture> ScreenCapture::create() {
    return std::make_unique<ScreenCaptureWindows>();
}

#endif // _WIN32
