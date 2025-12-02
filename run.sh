#!/bin/bash
# CrzyTODO Quick Start Script

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"

echo "🚀 CrzyTODO Quick Start"
echo "======================="
echo ""

# Check if build directory exists
if [ ! -d "$BUILD_DIR" ]; then
    echo "📁 Creating build directory..."
    mkdir -p "$BUILD_DIR"
fi

# Build if needed
if [ ! -f "$BUILD_DIR/todo_daemon" ] || [ ! -d "$BUILD_DIR/todo_gui.app" ]; then
    echo "🔨 Building CrzyTODO..."
    cd "$BUILD_DIR"
    cmake -DCMAKE_BUILD_TYPE=Release .. > /dev/null
    cmake --build . --target todo_daemon > /dev/null
    cmake --build . --target todo_gui > /dev/null
    cd "$SCRIPT_DIR"
    echo "✅ Build complete!"
else
    echo "✅ Already built!"
fi

echo ""
echo "🚀 Starting daemon..."
pkill -f "build/todo_daemon" || true
sleep 1
$BUILD_DIR/todo_daemon > /tmp/crazytodo_daemon.log 2>&1 &
DAEMON_PID=$!
echo "✅ Daemon started (PID: $DAEMON_PID)"

echo ""
echo "🎨 Launching GUI..."
open "$BUILD_DIR/todo_gui.app"

echo ""
echo "📝 Tips:"
echo "  - View daemon logs: tail -f /tmp/crazytodo_daemon.log"
echo "  - View GUI logs: tail -f /tmp/gui.log"
echo "  - Tasks stored in: ~/.local_todo_daemon/tasks.json"
echo ""
echo "✨ CrzyTODO is running!"
