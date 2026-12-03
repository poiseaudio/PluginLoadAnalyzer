#!/bin/bash
set -euo pipefail
BUILDER_DIR="$(cd "$(dirname "$0")/.." && pwd)"
if [ "$(uname -s)" != Darwin ]; then
    printf 'Build the macOS installer on a Mac.\n' >&2
    exit 1
fi
PROJECT_DIR="${1:-${POISE_SOURCE_DIR:-$(dirname "$BUILDER_DIR")}}"
if [ ! -f "$PROJECT_DIR/CMakeLists.txt" ] || [ ! -f "$PROJECT_DIR/Build-macOS.command" ]; then
    printf 'Put this builder folder inside the extracted 1.2.4 source folder.\nAlternatively pass that source folder as the first argument.\n' >&2
    exit 1
fi
PROJECT_DIR="$(cd "$PROJECT_DIR" && pwd)"
VERSION="$(sed -nE 's/^[[:space:]]*project\(PluginLoadAnalyzer VERSION ([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' "$PROJECT_DIR/CMakeLists.txt")"
if ! [[ "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    printf 'Could not read the application version.\n' >&2; exit 1
fi
for tool in /usr/bin/pkgbuild /usr/bin/productbuild /usr/bin/codesign /usr/bin/ditto /usr/libexec/PlistBuddy; do
    if [ ! -x "$tool" ]; then printf 'Required Apple tool missing: %s\n' "$tool" >&2; exit 1; fi
done
APP_PATH="${POISE_APP_PATH:-$PROJECT_DIR/dist/Poise-Plugin-Load-Analyzer-$VERSION-macOS/Poise Plugin Load Analyzer.app}"
if [ "${POISE_REBUILD:-0}" = 1 ] || [ ! -d "$APP_PATH" ]; then
    if [ -n "${POISE_APP_PATH:-}" ]; then
        printf 'The specified POISE_APP_PATH does not exist; omit it to build from source.\n' >&2; exit 1
    fi
    POISE_NO_LAUNCH=1 bash "$PROJECT_DIR/Build-macOS.command"
fi
INFO="$APP_PATH/Contents/Info.plist"
BUNDLE_ID="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$INFO")"
APP_VERSION="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$INFO")"
if [ "$BUNDLE_ID" != audio.poise.pluginloadanalyzer ] || [ "$APP_VERSION" != "$VERSION" ]; then
    printf 'App identity/version does not match the source folder. Rebuild it first.\n' >&2; exit 1
fi
for binary in 'Poise Plugin Load Analyzer' PoiseScanWorker; do
    if [ ! -x "$APP_PATH/Contents/MacOS/$binary" ]; then
        printf 'Required executable missing: %s\n' "$binary" >&2; exit 1
    fi
done
/usr/bin/codesign --verify --deep --strict "$APP_PATH"
OUTPUT_DIR="${POISE_INSTALLER_OUTPUT:-$PROJECT_DIR/dist/Installers}"
mkdir -p "$OUTPUT_DIR"
OUTPUT_DIR="$(cd "$OUTPUT_DIR" && pwd)"
STAGE="$(mktemp -d "${TMPDIR:-/tmp}/poise-installer.XXXXXX")"
trap 'rm -rf -- "$STAGE"' EXIT
mkdir -p "$STAGE/root/Applications" "$STAGE/packages" "$STAGE/resources"
/usr/bin/ditto "$APP_PATH" "$STAGE/root/Applications/Poise Plugin Load Analyzer.app"
/bin/chmod -R a+rX "$STAGE/root/Applications/Poise Plugin Load Analyzer.app"
/usr/bin/codesign --verify --deep --strict "$STAGE/root/Applications/Poise Plugin Load Analyzer.app"
# Preserve the built app, including its plug icon, signature and scanner helper.
cp "$PROJECT_DIR/LICENSE" "$STAGE/resources/LICENSE.txt"
printf 'Poise Audio Plugin Load Analyzer %s\n\nInstalls for all users in /Applications.\nQuit the application before updating.\nThe app and its scanner helper are installed together.\n' "$VERSION" > "$STAGE/resources/Readme.txt"
sed "s/@VERSION@/$VERSION/g" "$BUILDER_DIR/macOS/Distribution.xml.in" > "$STAGE/Distribution.xml"
/usr/bin/pkgbuild --root "$STAGE/root" \
    --component-plist "$BUILDER_DIR/macOS/Components.plist" \
    --identifier audio.poise.pluginloadanalyzer.pkg --version "$VERSION" \
    --install-location / --ownership recommended "$STAGE/packages/payload.pkg"
OUTPUT="$OUTPUT_DIR/Poise-Plugin-Load-Analyzer-$VERSION-macOS-Installer.pkg"
if [ -n "${POISE_INSTALLER_SIGN_IDENTITY:-}" ]; then
    /usr/bin/productbuild --distribution "$STAGE/Distribution.xml" --resources "$STAGE/resources" \
        --package-path "$STAGE/packages" --sign "$POISE_INSTALLER_SIGN_IDENTITY" "$OUTPUT"
else
    /usr/bin/productbuild --distribution "$STAGE/Distribution.xml" --resources "$STAGE/resources" \
        --package-path "$STAGE/packages" "$OUTPUT"
fi
printf '\nCreated installer:\n%s\n' "$OUTPUT"
printf 'The installer has not been run.\n'
