#!/usr/bin/env bash
# Tests the macOS .dmg of ci/package-macos.sh like an installation on a clean machine
# (docs/plan/phase-macos.md M4-04, M4-05):
#   - mounts the dmg, copies the app out of it (as a drag to /Applications would)
#   - signature, Universal binary, Info.plist, no reference to the build Qt kit
#   - opens a file and takes a screenshot natively, and under Rosetta (x86_64) when installed
# Settings go to a temporary -settingsDir; the user's settings are not touched.
#
# Usage: ci/test-package-macos.sh [--dist DIR]
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DIST="$ROOT/dist"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --dist) DIST="$2"; shift ;;
        -h|--help) sed -n '2,10p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "unknown option: $1"; exit 2 ;;
    esac
    shift
done

die() { echo "test-package-macos: $*" >&2; exit 1; }
VERSION="$(sed -nE 's/^[[:space:]]*VERSION[[:space:]]+([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
DMG="$DIST/notepadpp-qt-$VERSION-macos-universal.dmg"
[[ -f "$DMG" ]] || die "$DMG not found (run ci/package-macos.sh)"

WORK="$(mktemp -d)"
MNT="$WORK/mnt"
cleanup() { hdiutil detach "$MNT" -quiet 2>/dev/null || true; rm -rf "$WORK"; }
trap cleanup EXIT

hdiutil attach "$DMG" -nobrowse -readonly -mountpoint "$MNT" -quiet
APP="$WORK/Notepad++ Qt.app"
cp -R "$MNT/Notepad++ Qt.app" "$APP"
[[ -L "$MNT/Applications" ]] || die "dmg has no /Applications link"
EXE="$APP/Contents/MacOS/notepadpp-qt"

echo "== bundle"
codesign --verify --deep --strict "$APP" || die "signature"
lipo -info "$EXE" | grep -q "x86_64 arm64" || die "executable is not Universal"
plutil -lint "$APP/Contents/Info.plist" >/dev/null || die "Info.plist"
plutil -extract CFBundleShortVersionString raw "$APP/Contents/Info.plist" | grep -qx "$VERSION" || die "bundle version"
plutil -extract CFBundleDocumentTypes json -o - "$APP/Contents/Info.plist" | grep -q public.plain-text || die "document types"
[[ -f "$APP/Contents/Resources/notepadpp-qt.icns" ]] || die "icon"
[[ -f "$APP/Contents/Resources/data/langs.model.xml" ]] || die "data"
# every Qt library comes from the bundle, not from the kit it was built with
if otool -L "$EXE" "$APP"/Contents/Frameworks/*.framework/Versions/A/Qt* | grep -E "$HOME/Qt|/opt/homebrew"; then
    die "references outside the bundle"
fi
echo "  ok"

run_smoke() { # label, arch prefix...
    local label="$1"; shift
    local settings="$WORK/settings-$label" shot="$WORK/$label.png"
    mkdir -p "$settings"
    printf 'hello from the package\n' > "$WORK/sample.txt"
    echo "== smoke ($label)"
    QT_QPA_PLATFORM=offscreen timeout 60 "$@" "$EXE" -settingsDir="$settings" -multiInst --screenshot "$shot" "$WORK/sample.txt" \
        || die "smoke run failed ($label)"
    [[ -s "$shot" ]] || die "no screenshot ($label)"
    mkdir -p "$ROOT/build/ci/artifacts"
    cp "$shot" "$ROOT/build/ci/artifacts/package-macos-$label.png"
    echo "  ok"
}
run_smoke native
if arch -x86_64 /usr/bin/true 2>/dev/null; then
    run_smoke rosetta arch -x86_64
else
    echo "== smoke (rosetta): SKIP (Rosetta 2 not installed: softwareupdate --install-rosetta)"
fi
echo "package test passed: ${DMG#$ROOT/}"
