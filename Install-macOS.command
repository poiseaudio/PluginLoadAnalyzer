#!/bin/bash
set -euo pipefail
PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
POISE_NO_LAUNCH=1 bash "$PROJECT_DIR/Build-macOS.command"
SOURCE_APP="$PROJECT_DIR/dist/Poise-Plugin-Load-Analyzer-1.2.4-macOS/Poise Plugin Load Analyzer.app"
TARGET_APP='/Applications/Poise Plugin Load Analyzer.app'
if /usr/bin/pgrep -f '^/Applications/Poise Plugin Load Analyzer.app/Contents/MacOS/Poise Plugin Load Analyzer' >/dev/null; then
    printf 'Quit Plugin Load Analyzer before installing this update.\n'
    exit 1
fi
printf '\nInstalling for all users in /Applications. macOS will request an administrator password.\n'
/usr/bin/sudo /usr/bin/ditto "$SOURCE_APP" "$TARGET_APP"
/usr/bin/sudo /usr/sbin/chown -R root:wheel "$TARGET_APP"
/usr/bin/sudo /bin/chmod -R a+rX "$TARGET_APP"
printf '\nInstalled for all users: %s\n' "$TARGET_APP"
/usr/bin/open "$TARGET_APP"
