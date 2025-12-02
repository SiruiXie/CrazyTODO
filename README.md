# CrzyTODO - MacOS Todo Reminder Application

A lightweight todo/reminder application for macOS consisting of a daemon process and a GUI application.

## Architecture

- **todo_daemon**: Background service that checks tasks and sends system notifications
- **todo_gui**: ImGui-based GUI application for managing tasks
- **core**: Shared library with task model, storage, and reminder logic

## Prerequisites

- macOS 10.13+
- Xcode Command Line Tools (includes clang, cmake)
- CMake 3.16+
- Git

Install Xcode tools:
```bash
xcode-select --install
```

Install CMake (if not already installed):
```bash
brew install cmake
```

## Building

```bash
cd /path/to/CrzyTODO
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --target todo_daemon
cmake --build . --target todo_gui
```

## Running

### Run the GUI application:

```bash
./todo_gui
```

Or from the .app bundle on macOS:
```bash
open todo_gui.app
```

### Run the daemon manually:

```bash
./todo_daemon --config ~/.local_todo_daemon/tasks.json
```

## Automatic Daemon with LaunchAgent

To run the daemon automatically at login:

1. **Edit the plist template:**
   ```bash
   cp resources/com.username.todo_daemon.plist ~/Library/LaunchAgents/
   cd ~/Library/LaunchAgents/
   ```

2. **Update paths in the plist file** (replace USERNAME with your actual username):
   - `ProgramArguments`: Set the full path to the built `todo_daemon` executable
   - `WorkingDirectory`: Set to your home directory path

3. **Load the LaunchAgent:**
   ```bash
   launchctl load ~/Library/LaunchAgents/com.username.todo_daemon.plist
   ```

4. **Verify it's running:**
   ```bash
   launchctl list | grep todo_daemon
   ```

5. **View logs:**
   ```bash
   tail -f ~/Library/Logs/todo_daemon.log
   ```

### Disable the daemon:
```bash
launchctl unload ~/Library/LaunchAgents/com.username.todo_daemon.plist
```

## Task Data Format

Tasks are stored in JSON format at `~/.local_todo_daemon/tasks.json`:

```json
{
  "config": {
    "defaultReminderIntervalMinutes": 5,
    "checkIntervalSeconds": 60
  },
  "tasks": [
    {
      "id": "1701619200_42531",
      "title": "Call Alice",
      "description": "Discuss project status",
      "dueTime": 1701619200,
      "repeatIntervalMinutes": 5,
      "completed": false,
      "snoozedUntil": 0,
      "lastNotifiedAt": 0,
      "createdAt": 1701619100,
      "updatedAt": 1701619100
    }
  ]
}
```

### Field Descriptions:

- **id**: Unique identifier (auto-generated)
- **title**: Task name (required)
- **description**: Optional notes
- **dueTime**: Unix timestamp when reminders should start (0 = immediate)
- **repeatIntervalMinutes**: Minutes between reminders (-1 = use global default)
- **completed**: Task completion status
- **snoozedUntil**: Suppresses reminders until this timestamp (0 = no snooze)
- **lastNotifiedAt**: Internal field (last notification time)
- **createdAt**: Task creation timestamp
- **updatedAt**: Last modification timestamp

## GUI Features

- **Tasks Tab**:
  - View all tasks in a table
  - Create new tasks with "Add New Task"
  - Edit selected tasks with "Edit"
  - Delete selected tasks with "Delete"
  - Toggle completion status with checkbox

- **Settings Tab**:
  - Configure default reminder interval (minutes)
  - Configure daemon check interval (seconds)
  - Test notification system

## Project Structure

```
CrzyTODO/
├── CMakeLists.txt
├── src/
│   ├── core/
│   │   ├── include/core/
│   │   │   ├── Task.h
│   │   │   └── TaskRepository.h
│   │   └── src/
│   │       ├── Task.cpp
│   │       └── TaskRepository.cpp
│   ├── daemon/
│   │   ├── include/daemon/
│   │   │   ├── NotificationSender.h
│   │   │   └── ReminderService.h
│   │   └── src/
│   │       ├── main.cpp
│   │       ├── NotificationSender.cpp
│   │       └── ReminderService.cpp
│   └── gui/
│       ├── include/gui/
│       │   └── Views.h
│       └── src/
│           ├── main.cpp
│           └── Views.cpp
├── resources/
│   └── com.username.todo_daemon.plist
└── README.md
```

## Technical Details

### Technology Stack

- **Language**: C++17
- **JSON**: nlohmann/json (header-only)
- **GUI**: Dear ImGui with GLFW + OpenGL3
- **Build**: CMake with FetchContent for dependency management

### Key Design Patterns

1. **Separation of Concerns**:
   - Core library handles data and business logic
   - Daemon focuses on monitoring and notifications
   - GUI provides user interaction

2. **Thread-Safe Storage**: TaskRepository uses mutex for concurrent access

3. **Platform Abstraction**: NotificationSender base class allows OS-specific implementations

4. **Atomic File I/O**: JSON file updates use temp file + atomic rename

## Troubleshooting

### Daemon not notifying:

1. Check if daemon is running:
   ```bash
   ps aux | grep todo_daemon
   ```

2. Check logs:
   ```bash
   tail -f ~/Library/Logs/todo_daemon.log
   ```

3. Verify tasks.json exists:
   ```bash
   cat ~/.local_todo_daemon/tasks.json
   ```

### GUI doesn't start:

1. Check for missing OpenGL support
2. Verify GLFW library is linked correctly
3. Try running from command line to see error messages

## Future Enhancements

- [ ] Cross-platform support (Windows, Linux)
- [ ] Task categories/tags
- [ ] Custom notification sounds
- [ ] Recurring task templates
- [ ] Search and filter tasks
- [ ] Dark mode toggle
- [ ] Database backend (SQLite)
- [ ] Sync across devices

## License

MIT License

## Author

Your Name / Organization
