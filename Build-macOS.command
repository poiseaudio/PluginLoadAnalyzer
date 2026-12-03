#!/bin/bash
set -euo pipefail
PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$PROJECT_DIR/build-macos"
cd "$PROJECT_DIR"
printf '\nPoise Audio - Plugin Load Analyzer 1.2.4\n\n'
if command -v cmake >/dev/null 2>&1; then
    CMAKE_BIN="$(command -v cmake)"
elif [ -x /Applications/CMake.app/Contents/bin/cmake ]; then
    CMAKE_BIN=/Applications/CMake.app/Contents/bin/cmake
else
    printf 'Install CMake.app in /Applications, then run this file again.\n'
    read -r -p 'Press Return to close.' _
    exit 1
fi
if ! xcode-select -p >/dev/null 2>&1; then
    printf 'Install Apple Command Line Tools with: xcode-select --install\n'
    read -r -p 'Press Return to close.' _
    exit 1
fi
ARCHITECTURES="$(uname -m)"
if [ "${POISE_MAC_UNIVERSAL:-0}" = 1 ]; then
    ARCHITECTURES='arm64;x86_64'
fi
"$CMAKE_BIN" -S "$PROJECT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCMAKE_OSX_ARCHITECTURES="$ARCHITECTURES"
"$CMAKE_BIN" --build "$BUILD_DIR" --config Release --parallel "${POISE_JOBS:-4}"
CTEST_BIN="$(dirname "$CMAKE_BIN")/ctest"
"$CTEST_BIN" --test-dir "$BUILD_DIR" -C Release --output-on-failure
APP_PATH="$BUILD_DIR/PluginLoadAnalyzer_artefacts/Release/Poise Plugin Load Analyzer.app"
DEST_DIR="$PROJECT_DIR/dist/Poise-Plugin-Load-Analyzer-1.2.4-macOS"
mkdir -p "$DEST_DIR"
ditto "$APP_PATH" "$DEST_DIR/Poise Plugin Load Analyzer.app"
mkdir -p "$DEST_DIR/Poise Plugin Load Analyzer.app/Contents/Resources"
cp "$PROJECT_DIR/Uninstall-macOS.command" "$DEST_DIR/Poise Plugin Load Analyzer.app/Contents/Resources/Uninstall.command"
cp "$PROJECT_DIR/LICENSE" "$PROJECT_DIR/THIRD-PARTY-NOTICES.md" "$DEST_DIR/"
codesign --force --deep --sign - "$DEST_DIR/Poise Plugin Load Analyzer.app"
printf '\nBuild complete: %s\n' "$DEST_DIR"
if [ "${POISE_NO_LAUNCH:-0}" != 1 ]; then
    open "$DEST_DIR/Poise Plugin Load Analyzer.app"
fi
