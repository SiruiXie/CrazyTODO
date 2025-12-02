#!/bin/bash
# Run clang-tidy on all C++ files in the project

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CLANG_TIDY="/opt/homebrew/opt/llvm/bin/clang-tidy"

if [ ! -f "$CLANG_TIDY" ]; then
    echo "❌ clang-tidy not found at $CLANG_TIDY"
    echo "   Install it with: brew install llvm"
    exit 1
fi

if [ ! -f "$REPO_ROOT/build/compile_commands.json" ]; then
    echo "❌ compile_commands.json not found"
    echo "   Build the project first:"
    echo "   cd $REPO_ROOT/build"
    echo "   cmake .."
    echo "   cmake --build ."
    exit 1
fi

echo "🔍 Running clang-tidy..."

# Use reasonable defaults
CHECKS="readability-*,modernize-*,performance-*,bugprone-*"

# If argument provided, use custom checks
if [ $# -gt 0 ]; then
    CHECKS="$1"
fi

echo "   Checks: $CHECKS"
echo ""

find "$REPO_ROOT/src" -type f \( -name "*.cpp" \) \
  -exec "$CLANG_TIDY" -p="$REPO_ROOT/build" --checks="$CHECKS" {} \;

echo ""
echo "✅ clang-tidy analysis complete!"
