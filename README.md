# ScreenJournal

A cross-platform (Windows + macOS) screen capture application that records periodic screenshots throughout your workday, stores them locally, and provides a playback interface to review what you did.

## What It Does

- **Captures** periodic screenshots (configurable interval, default 30 seconds) and runs in the system tray
- **Stores** screenshots locally with metadata (timestamp, window title, etc.) organized by date
- **Plays back** your day with a timeline scrubber interface to review your work
- **Searches** by window title and time range to find specific moments

## Tech Stack

- **Language**: C++ (C++17+)
- **UI Framework**: Qt 6.x
- **Build System**: CMake
- **Database**: SQLite3
- **Platform-Specific Capture**:
  - Windows: DXGI (GPU-accelerated)
  - macOS: ScreenCaptureKit (or CGDisplayCreateImage fallback)

## Architecture

```
TimeSnanperClone/
├── src/
│   ├── main.cpp                          # Application entry point
│   ├── capture/
│   │   ├── ScreenCapture.h              # Abstract capture interface
│   │   ├── ScreenCaptureWindows.cpp     # Windows DXGI implementation
│   │   └── ScreenCaptureMac.cpp         # macOS implementation
│   ├── storage/
│   │   ├── StorageManager.h             # File system + DB management
│   │   ├── StorageManager.cpp
│   │   ├── MetadataDB.h                 # SQLite operations
│   │   └── MetadataDB.cpp
│   ├── ui/
│   │   ├── MainWindow.h                 # Viewer UI (main window)
│   │   ├── MainWindow.cpp
│   │   ├── TimelineWidget.h             # Timeline scrubber widget
│   │   ├── TimelineWidget.cpp
│   │   ├── TrayIcon.h                   # System tray integration
│   │   ├── TrayIcon.cpp
│   │   ├── SettingsDialog.h             # Settings configuration
│   │   └── SettingsDialog.cpp
│   ├── capture/
│   │   ├── CaptureWorker.h              # Background capture thread
│   │   └── CaptureWorker.cpp
│   └── config/
│       ├── Config.h                     # Configuration management
│       └── Config.cpp
├── CMakeLists.txt                       # Build configuration
├── README.md                            # This file
└── LICENSE                              # License file
```

## Implementation Phases

### Phase 1: Core Capture & Storage (Foundation)
**Goal:** Basic capture pipeline and local storage working

1. Set up Qt project structure with CMake
2. Implement screenshot capture abstractions:
   - Abstract `ScreenCapture` interface
   - Windows DXGI implementation
   - macOS implementation
3. Implement storage system:
   - File system organization by date
   - SQLite metadata database
   - Screenshot compression (PNG, ~50-100KB per image)
4. Create system tray icon with Start/Stop/Quit controls
5. Implement capture worker thread that runs in background

**Verification:**
- ✅ Captures screenshots every 30 seconds
- ✅ 8 hours of captures uses <500MB disk
- ✅ Screenshots are valid, readable images
- ✅ Metadata queries complete in <100ms

### Phase 2: Playback UI (Viewer)
**Goal:** Timeline scrubber interface to review captures

1. Build main viewer window with:
   - Large screenshot preview
   - Current timestamp and window title display
2. Implement timeline scrubber:
   - Shows captures for the day as a visual timeline
   - Scrub through captures smoothly
   - Speed controls (1x, 5x, 10x playback)
3. Add date picker to navigate between days
4. Implement search/filter by window title and time range

**Verification:**
- ✅ Smooth playback at multiple speeds
- ✅ Responsive scrubbing (<100ms seek)
- ✅ Fast navigation between days

### Phase 3: Polish & Configuration
**Goal:** Make it production-ready and user-friendly

1. Settings dialog:
   - Capture frequency (5–120 second intervals)
   - Storage location configuration
   - Retention policy (how many days to keep)
   - Auto-start on system boot
2. Tray menu: Show/Hide window, Settings, Quit
3. Minimize-to-tray behavior
4. Persistent configuration storage
5. Logging and debugging output

**Verification:**
- ✅ Settings persist across app restarts
- ✅ Auto-start works on both platforms
- ✅ No memory leaks during 24-hour runs

## MVP Scope

✅ **Included:**
- Screenshot capture at configurable intervals
- Local filesystem storage with metadata
- Playback with timeline scrubber
- Basic search by window title/time
- System tray integration
- Settings and configuration

❌ **Not in MVP (Phase 4+):**
- Cloud synchronization
- Screenshot encryption
- Productivity analytics and reports
- Window-specific capture filtering (capture specific apps only)
- Mouse cursor recording
- Multi-monitor optimization
- Keyboard activity logging
- Screenshot annotations

## Getting Started

### Prerequisites
- Qt 6.x (with Core, GUI, Widgets modules)
- CMake 3.16+
- SQLite3
- For Windows: Windows SDK
- For macOS: Xcode command-line tools

### Building

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### Running

```bash
./ScreenJournal  # or ScreenJournal.exe on Windows
```

The app will minimize to system tray on startup.

## Configuration

Default configuration stored at:
- **Windows**: `%APPDATA%/ScreenJournal/config.ini`
- **macOS**: `~/Library/Application Support/ScreenJournal/config.ini`

Screenshot storage at:
- **Windows**: `%APPDATA%/ScreenJournal/captures/`
- **macOS**: `~/Library/Application Support/ScreenJournal/captures/`

## Performance Targets

- **CPU Impact**: <2% during capture
- **Memory Usage**: <100MB resident
- **Disk Space**: ~50-100KB per screenshot (~1GB per 10,000 screenshots, or ~10 days at 30-sec intervals)
- **Screenshot Latency**: <500ms capture-to-disk
- **Playback Seek Time**: <100ms

## Platform Support

| Platform | Status | Notes |
|----------|--------|-------|
| Windows 10+ | ✅ MVP | DXGI capture |
| macOS 12+ | ✅ MVP | ScreenCaptureKit |
| Linux | ❌ Phase 4+ | Not in MVP scope |

## Future Enhancements

- Multi-monitor support
- Cloud backup and sync
- Encryption at rest
- Productivity analytics
- Integration with time tracking software
- Mobile app for viewing captures
- Advanced search (OCR, image similarity)

## License

[Specify license here - e.g., MIT, GPL, Proprietary]

## Contributing

[Contribution guidelines here, if open-source]
