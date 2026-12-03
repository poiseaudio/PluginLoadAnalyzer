#!/bin/bash
set -u
BUILDER_DIR="$(cd "$(dirname "$0")" && pwd)"
result=0
bash "$BUILDER_DIR/macOS/Build-Installer.sh" "$@" || result=$?
if [ -t 0 ]; then
    printf '\n'
    read -r -p 'Press Return to close.' _
fi
exit "$result"
