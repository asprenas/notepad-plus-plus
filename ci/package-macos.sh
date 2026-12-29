#!/usr/bin/env bash
# macOS package of the Qt port: Universal 2 (arm64 + x86_64) .app in a .dmg (docs/plan/phase-macos.md M4).
#
# Runs on a Mac with Xcode Command Line Tools, CMake, Ninja and a Universal Qt kit
# (NPP_QT_MAC_DIR, default: newest ~/Qt/6.12.*/macos; Homebrew Qt is arm64 only).
#   1. macos-release build (BUILD_TESTING=OFF)
#   2. macdeployqt: Qt frameworks and plugins into the bundle
#   3. ad-hoc signature (codesign -s -): Apple Silicon does not run unsigned arm64 code
#   4. .dmg with the app and an /Applications link (hdiutil)
#
# The ad-hoc signed app is not notarized: a downloaded copy is blocked by Gatekeeper until
# the quarantine attribute is removed (xattr -dr com.apple.quarantine "/Applications/Notepad++ Qt.app")
# or it is allowed in System Settings > Privacy & Security > Open Anyway (right click > Open
# works only on macOS 14).
#
# Usage: ci/package-macos.sh [--dist DIR]
# Output: dist/notepadpp-qt-<version>-macos-universal.dmg
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DIST="$ROOT/dist"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --dist) DIST="$2"; shift ;;
        -h|--help) sed -n '2,16p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "unknown option: $1"; exit 2 ;;
    esac
    shift
done
[[ "$(uname -s)" == Darwin ]] || { echo "package-macos.sh runs on macOS"; exit 2; }

die() { echo "package-macos: $*" >&2; exit 1; }

VERSION="$(sed -nE 's/^[[:space:]]*VERSION[[:space:]]+([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
[[ -n "$VERSION" ]] || die "project VERSION not found"
QT="${NPP_QT_MAC_DIR:-$(ls -d "$HOME"/Qt/6.12.*/macos 2>/dev/null | sort -V | tail -1)}"
[[ -n "$QT" && -x "$QT/bin/macdeployqt" ]] || die "Universal Qt kit not found (set NPP_QT_MAC_DIR)"
lipo -info "$QT/lib/QtCore.framework/QtCore" | grep -q "x86_64 arm64" || die "$QT is not a Universal kit"

BUILD="$ROOT/build/package-macos"
STAGE="$BUILD/dmg"
APP_NAME="Notepad++ Qt.app"
OUTPUT="notepadpp-qt-$VERSION-macos-universal.dmg"
mkdir -p "$DIST"
DIST="$(cd "$DIST" && pwd)"

echo "== build ($QT)"
cmake --preset macos-release -S "$ROOT" -B "$BUILD/release" -DCMAKE_PREFIX_PATH="$QT" -DBUILD_TESTING=OFF >/dev/null
cmake --build "$BUILD/release" -j
SRC_APP="$BUILD/release/bin/notepadpp-qt.app"
lipo -info "$SRC_APP/Contents/MacOS/notepadpp-qt" | grep -q "x86_64 arm64" || die "executable is not Universal"
plutil -lint "$SRC_APP/Contents/Info.plist" >/dev/null || die "Info.plist is invalid"

echo "== bundle"
rm -rf "$STAGE" && mkdir -p "$STAGE"
APP="$STAGE/$APP_NAME"
cp -R "$SRC_APP" "$APP"
cp "$ROOT/LICENSE" "$APP/Contents/Resources/LICENSE.txt"
"$QT/bin/macdeployqt" "$APP" -always-overwrite
# offscreen platform too (as in the Linux packages): headless smoke runs of the package test
cp "$QT/plugins/platforms/libqoffscreen.dylib" "$APP/Contents/PlugIns/platforms/"
install_name_tool -add_rpath @loader_path/../../Frameworks "$APP/Contents/PlugIns/platforms/libqoffscreen.dylib" 2>/dev/null || true
# macdeployqt signs nothing by default; sign every nested framework and plugin, then the app
codesign --force --deep --sign - "$APP"
codesign --verify --deep --strict "$APP" || die "codesign verification failed"
lipo -info "$APP/Contents/Frameworks/QtCore.framework/QtCore" | grep -q "x86_64 arm64" || die "deployed Qt is not Universal"

echo "== dmg"
ln -s /Applications "$STAGE/Applications"
rm -f "$DIST/$OUTPUT"
hdiutil create -volname "Notepad++ Qt $VERSION" -srcfolder "$STAGE" -fs HFS+ -format UDZO -ov "$DIST/$OUTPUT" >/dev/null
hdiutil verify "$DIST/$OUTPUT" >/dev/null || die "dmg verification failed"
echo "package: ${DIST#$ROOT/}/$OUTPUT ($(du -h "$DIST/$OUTPUT" | cut -f1))"
