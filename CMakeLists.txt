cmake_minimum_required(VERSION 3.16)
project(ScreenJournal)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS
    Core
    Gui
    Widgets
    REQUIRED
)

# Fetch and build SQLite3 if not found
include(FetchContent)

find_package(SQLite3 QUIET)
if(NOT SQLite3_FOUND)
    message(STATUS "SQLite3 not found, fetching from source...")
    FetchContent_Declare(
        sqlite3
        URL https://www.sqlite.org/2024/sqlite-amalgamation-3450300.zip
    )
    FetchContent_MakeAvailable(sqlite3)
    
    # Build SQLite3 as a library
    add_library(sqlite3 STATIC
        ${sqlite3_SOURCE_DIR}/sqlite3.c
    )
    
    target_include_directories(sqlite3 PUBLIC
        ${sqlite3_SOURCE_DIR}
    )
    
    # Create an interface library that matches the expected target name
    add_library(SQLite3::SQLite3 INTERFACE IMPORTED)
    set_target_properties(SQLite3::SQLite3 PROPERTIES
        INTERFACE_LINK_LIBRARIES "sqlite3"
        INTERFACE_INCLUDE_DIRECTORIES "${sqlite3_SOURCE_DIR}"
    )
else()
    message(STATUS "Found system SQLite3: ${SQLite3_LIBRARY}")
endif()

# Platform-specific sources
set(PLATFORM_SOURCES "")
set(PLATFORM_LIBS "")

if(WIN32)
    set(PLATFORM_SOURCES
        ${PLATFORM_SOURCES}
        src/capture/ScreenCaptureWindows.cpp
    )
    set(PLATFORM_LIBS
        ${PLATFORM_LIBS}
        d3d11
        dxgi
        d3dcompiler
    )
endif()

if(APPLE)
    set(PLATFORM_SOURCES
        ${PLATFORM_SOURCES}
        src/capture/ScreenCaptureMac.cpp
    )
    set(PLATFORM_LIBS
        ${PLATFORM_LIBS}
        "-framework CoreGraphics"
        "-framework AppKit"
    )
endif()

# Source files
set(SOURCES
    src/main.cpp
    src/capture/ScreenCapture.h
    src/capture/CaptureWorker.h
    src/capture/CaptureWorker.cpp
    src/storage/StorageManager.h
    src/storage/StorageManager.cpp
    src/storage/MetadataDB.h
    src/storage/MetadataDB.cpp
    src/config/Config.h
    src/config/Config.cpp
    src/logging/AppLogger.h
    src/logging/AppLogger.cpp
    src/platform/AutoStart.h
    src/platform/AutoStart.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/TrayIcon.h
    src/ui/TrayIcon.cpp
    src/ui/TimelineWidget.h
    src/ui/TimelineWidget.cpp
    ${PLATFORM_SOURCES}
)

if(WIN32)
    add_executable(ScreenJournal WIN32 ${SOURCES})
else()
    add_executable(ScreenJournal ${SOURCES})
endif()

target_link_libraries(ScreenJournal
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    SQLite3::SQLite3
    ${PLATFORM_LIBS}
)

# Include directories
target_include_directories(ScreenJournal PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
