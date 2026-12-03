#!/bin/bash
set -euo pipefail
TARGET_APP='/Applications/Poise Plugin Load Analyzer.app'
if /usr/bin/pgrep -f '^/Applications/Poise Plugin Load Analyzer.app/Contents/MacOS/Poise Plugin Load Analyzer' >/dev/null; then
    printf 'Quit Plugin Load Analyzer before uninstalling.\n'
    exit 1
fi
# Only the application's shared installation is removed.
/usr/bin/sudo /bin/rm -rf -- "$TARGET_APP"
printf 'Removed Plugin Load Analyzer from /Applications for all users.\n'
