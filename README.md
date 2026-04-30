# ScreenJournal

A cross-platform (Windows + macOS) screen capture application that records periodic screenshots throughout your workday, stores them locally, and provides a playback interface to review what you did.

## What It Does

- **Captures** periodic screenshots (configurable interval, default 30 seconds) using GPU-accelerated DXGI on Windows
- **Records the active window title** with each capture for search and filtering
- **Stores** screenshots locally as PNG files organized by date, with SQLite metadata
- **Plays back** your day with a timeline scrubber, speed controls, and keyboard navigation
- **Searches** by window title to find specific moments
- **Enforces retention** — old screenshots and database records are automatically deleted past the configured threshold
- **Runs in the system tray** — minimizing or closing hides to tray; UI is fully torn down to free memory while capture continues in the background
- **Logs** all activity to a rotating log file

## Tech Stack

- **Language**: C++17
- **UI Framework**: Qt 6.5.3 (Core, Gui, Widgets) — layout defined in Qt Designer `.ui` files
- **Build System**: CMake 3.16+
- **Database**: SQLite3 (fetched automatically by CMake if not found)
- **Platform-Specific Capture**:
  - Windows: DXGI (`IDXGIOutputDuplication`) — GPU-accelerated, primary monitor
  - macOS: stub (`CGDisplayCreateImage`) — to be completed on macOS

## Architecture

```
screen-journal/
├── src/
│   ├── main.cpp                          # Entry point, logger init, app lifecycle
│   ├── capture/
│   │   ├── ScreenCapture.h              # Abstract capture interface + factory
│   │   ├── CaptureWorker.h/.cpp         # Timer-based background capture (QObject)
│   │   ├── ScreenCaptureWindows.cpp     # Windows DXGI implementation
│   │   └── ScreenCaptureMac.cpp         # macOS stub
│   ├── storage/
│   │   ├── StorageManager.h/.cpp        # File system + DB orchestration, retention
│   │   ├── MetadataDB.h/.cpp            # SQLite3 C API wrapper
│   ├── config/
│   │   └── Config.h/.cpp               # QSettings-backed INI config
│   ├── logging/
│   │   └── AppLogger.h/.cpp            # Qt message handler → rotating log file
│   ├── platform/
│   │   └── AutoStart.h/.cpp            # Windows Run registry key management
│   └── ui/
│       ├── MainWindow.h/.cpp            # Main viewer window (lifecycle: create/destroy on show/hide)
│       ├── MainWindow.ui                # Qt Designer layout
│       ├── TimelineWidget.h/.cpp        # Custom painted timeline scrubber widget
│       ├── TrayIcon.h/.cpp              # System tray icon and context menu
├── CMakeLists.txt
├── README.md
└── LICENSE
```

## Implementation Status

### Phase 1 — Core Capture & Storage ✅
- Abstract `ScreenCapture` interface with Windows DXGI implementation
- Screenshots saved as PNG files under `captures/YYYY/MM/DD/MM_SS.png`
- SQLite metadata DB (timestamp, file path, window title, monitor id)
- System tray icon with context menu
- Timer-based `CaptureWorker` running on the main event loop

### Phase 2 — Playback UI ✅
- Main viewer window with full-size screenshot preview
- Custom `TimelineWidget`: visual timeline, scrub by mouse drag, step with arrow keys
- Play/pause with 1×/5×/10× speed control
- Date picker with ◀▶ navigation buttons
- Filter by window title (live search)
- Keyboard shortcuts: Space = play/pause, ←/→ = step frame

### Phase 3 — Polish & Configuration ✅
- Settings dialog: capture interval, retention days, storage path, auto-start, capture enable/disable
- **Active window title capture** on Windows via `GetForegroundWindow` / `GetWindowTextW`
- **Auto-start on Windows login** via `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`
- **File logging** to `%APPDATA%/ScreenJournal/logs/screenjournal.log` with 2 MB rotation
- **Retention enforcement**: old PNG files and DB rows are both pruned on startup, after each capture, and after settings save
- Minimize-to-tray and close-to-tray
- **Memory-efficient tray behavior** (feature branch `feature/option2-recreate-mainwindow`): UI object tree is destroyed on hide and recreated on show; background capture continues uninterrupted

### Phase 4 — Not yet started
- Multi-monitor capture
- Productivity analytics
- App-specific capture filtering
- macOS window title capture

## Getting Started

### Prerequisites

- Qt 6.5+ (Core, Gui, Widgets modules)
- CMake 3.16+
- Visual Studio 2019/2022 with MSVC (Windows) or Xcode CLI tools (macOS)
- SQLite3 — fetched automatically by CMake if not present

### Building

```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

On Windows, deploy Qt runtime DLLs after the first build:

```bash
windeployqt build\Release\ScreenJournal.exe
```

### Running

```bash
build\Release\ScreenJournal.exe   # Windows
./build/ScreenJournal             # macOS
```

The app starts capturing immediately and lives in the system tray. Click the tray icon or select **Show** from the context menu to open the viewer.

## Configuration & Paths

| Item | Windows path |
|------|-------------|
| Settings (INI) | `%APPDATA%\ScreenJournal\ScreenJournal.ini` |
| Screenshots | `%APPDATA%\ScreenJournal\captures\YYYY\MM\DD\` |
| SQLite DB | `%APPDATA%\ScreenJournal\metadata.db` |
| Log file | `%APPDATA%\ScreenJournal\logs\screenjournal.log` |

## Performance Targets

| Metric | Target |
|--------|--------|
| CPU impact during capture | < 2% |
| Memory while hidden to tray | Minimal — UI destroyed |
| Disk per screenshot (PNG) | ~50–100 KB |
| Screenshot latency (capture → disk) | < 500 ms |
| Timeline seek | < 100 ms |

## Platform Support

| Platform | Status | Notes |
|----------|--------|-------|
| Windows 10+ | ✅ Complete | DXGI capture, window title, auto-start, logging |
| macOS 12+ | 🔧 Partial | Capture stub exists; window title and auto-start not yet implemented |

