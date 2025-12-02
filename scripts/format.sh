#!/bin/bash
# Format all C++ files in the project using clang-format

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "🔄 Formatting C++ code with clang-format..."

find "$REPO_ROOT" -type f \( -name "*.cpp" -o -name "*.h" -o -name "*.hpp" \) \
  ! -path "$REPO_ROOT/build/*" \
  ! -path "$REPO_ROOT/.git/*" \
  ! -path "$REPO_ROOT/.vscode/*" \
  -print0 | xargs -0 clang-format -i

echo "✅ Code formatting complete!"
echo ""
echo "Formatted files:"
find "$REPO_ROOT" -type f \( -name "*.cpp" -o -name "*.h" -o -name "*.hpp" \) \
  ! -path "$REPO_ROOT/build/*" \
  ! -path "$REPO_ROOT/.git/*" \
  ! -path "$REPO_ROOT/.vscode/*" | wc -l
