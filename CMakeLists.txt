cmake_minimum_required(VERSION 3.20)
project(CrzyTODO VERSION 1.0.0 LANGUAGES CXX OBJC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Export compile commands for Clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
find_package(Qt6 COMPONENTS Core Gui Widgets Network REQUIRED)

# Platform-specific settings
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum OS X deployment version")
endif()

# Include cmake helpers
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# ============================================================================
# Fetch external dependencies
# ============================================================================

include(FetchContent)

# nlohmann/json (header-only)
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)

FetchContent_MakeAvailable(nlohmann_json)

# ============================================================================
# Core Library
# ============================================================================

add_library(core STATIC
    src/core/src/Task.cpp
    src/core/src/TaskRepository.cpp
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/include
    ${nlohmann_json_SOURCE_DIR}/include
)

# ============================================================================
# Daemon Executable
# ============================================================================

add_executable(todo_daemon
    src/daemon/src/main.cpp
    src/daemon/src/NotificationSender.cpp
    src/daemon/src/ReminderService.cpp
)

target_include_directories(todo_daemon PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/daemon/include
    ${nlohmann_json_SOURCE_DIR}/include
)

target_link_libraries(todo_daemon PRIVATE core)

# ============================================================================
# GUI Executable (Qt6)
# ============================================================================

add_executable(todo_gui
    src/gui/src/main.cpp
    src/gui/src/MainWindow.cpp
    src/gui/src/MainWindow.h
    src/gui/src/NotificationSender.cpp
    src/gui/src/ThemeManager.cpp
    src/gui/include/ThemeManager.h
    src/gui/src/ModernTableWidget.cpp
    src/gui/include/ModernTableWidget.h
    src/gui/include/MacOSAppearance.h
    src/gui/src/MacOSAppearance.mm
)

target_include_directories(todo_gui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gui/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gui/src
    ${nlohmann_json_SOURCE_DIR}/include
)

target_link_libraries(todo_gui PRIVATE
    core
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
)

# macOS specific settings
if(APPLE)
    # Link Foundation framework for macOS appearance detection
    target_link_libraries(todo_gui PRIVATE "-framework Foundation")

    set_target_properties(todo_gui PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.username.crazytodo"
        MACOSX_BUNDLE_BUNDLE_NAME "CrzyTODO"
        MACOSX_BUNDLE_INFO_STRING "CrzyTODO - Task Reminder Application"
    )
endif()

# ============================================================================
# Build Summary
# ============================================================================

message(STATUS "Build configuration:")
message(STATUS "  Core library: core (STATIC)")
message(STATUS "  Daemon executable: todo_daemon")
message(STATUS "  GUI executable: todo_gui (Qt6 + macOS bundle)")
message(STATUS "")
message(STATUS "Build with:")
message(STATUS "  cmake --build . --target todo_daemon")
message(STATUS "  cmake --build . --target todo_gui")
