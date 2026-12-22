#!/usr/bin/env bash
# Builds and tests the macOS dmg on this Mac and adds it to the draft release of the GitHub
# Actions Release workflow, which has only the Windows and Linux packages (docs/build/release.md 3.1).
#
#   1. clean working tree at the commit of the draft release v<version> (project VERSION in CMakeLists.txt)
#   2. local CI (ci/local-ci.sh --macos), package (ci/package-macos.sh), package test
#      (ci/test-package-macos.sh)
#   3. the draft is checked again, then: dmg uploaded, SHA256SUMS.txt and the notes updated
#   4. the uploaded dmg is downloaded and checked against the uploaded SHA256SUMS.txt
#
# Nothing is uploaded when a step before 3 fails. The draft is not published.
# Needs gh, logged in with write access to the repository contents.
#
# Usage: ci/add-macos-dmg.sh [--no-upload] [--replace]
#   --no-upload   stop after the package test (no draft release needed)
#   --replace     replace the dmg if the draft has one already
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
UPLOAD=1; REPLACE=0
while [[ $# -gt 0 ]]; do
    case "$1" in
        --no-upload) UPLOAD=0 ;;
        --replace)   REPLACE=1 ;;
        -h|--help) sed -n '2,16p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "unknown option: $1"; exit 2 ;;
    esac
    shift
done
[[ "$(uname -s)" == Darwin ]] || { echo "add-macos-dmg.sh runs on macOS"; exit 2; }

step() { echo; echo "######## $*"; }
die() { echo "add-macos-dmg: $*" >&2; exit 1; }

VERSION="$(sed -nE 's/^[[:space:]]*VERSION[[:space:]]+([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' CMakeLists.txt | head -1)"
[[ -n "$VERSION" ]] || die "project VERSION not found"
TAG="v$VERSION"
DIST="$ROOT/dist"
DMG="notepadpp-qt-$VERSION-macos-universal.dmg"
COMMIT="$(git rev-parse HEAD)"
REPO="$(git remote get-url origin | sed -E 's#^(https://github.com/|git@github.com:)##; s#\.git$##')"

check_tree() {
    local changes modules
    changes="$(git status --porcelain)"
    [[ -z "$changes" ]] || { echo "$changes"; die "working tree not clean"; }
    modules="$(git submodule status --recursive)"
    if grep -q '^[-+U]' <<<"$modules"; then
        echo "$modules"; die "submodules not up to date (git submodule update --init --recursive)"
    fi
    [[ "$(git rev-parse HEAD)" == "$COMMIT" ]] || die "HEAD changed during the build"
}

check_draft() {
    local info draft target assets
    info="$(gh release view "$TAG" --repo "$REPO" --json isDraft,targetCommitish,assets \
        --jq '(.isDraft | tostring), .targetCommitish, (.assets[] | .name)')" \
        || die "no release $TAG in $REPO (run the Release workflow first)"
    draft="$(sed -n 1p <<<"$info")"; target="$(sed -n 2p <<<"$info")"; assets="$(sed 1,2d <<<"$info")"
    [[ "$draft" == true ]] || die "$TAG is published already"
    [[ "$target" == "$COMMIT" ]] || die "draft $TAG is for commit $target, this tree is at $COMMIT"
    grep -qx SHA256SUMS.txt <<<"$assets" || die "draft $TAG has no SHA256SUMS.txt"
    if grep -qxF "$DMG" <<<"$assets" && [[ $REPLACE -eq 0 ]]; then
        die "draft $TAG has $DMG already (--replace to replace it)"
    fi
}

# --- 1. tree and draft ---------------------------------------------------------------------------
step "Notepad++ Qt $VERSION ($TAG), commit $COMMIT"
check_tree
if [[ $UPLOAD -eq 1 ]]; then
    command -v gh >/dev/null || die "gh not found (brew install gh, gh auth login)"
    check_draft
fi

# --- 2. build and test ---------------------------------------------------------------------------
step "local CI"
bash ci/local-ci.sh --macos || die "local CI failed"
step "package"
bash ci/package-macos.sh --dist "$DIST" || die "package failed"
step "package test"
bash ci/test-package-macos.sh --dist "$DIST" || die "package test failed"

if [[ $UPLOAD -eq 0 ]]; then
    step "done (not uploaded): dist/$DMG"
    exit 0
fi

# --- 3. upload -----------------------------------------------------------------------------------
step "upload to draft $TAG"
check_tree
check_draft
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
mkdir "$WORK/check"
gh release download "$TAG" --repo "$REPO" --pattern SHA256SUMS.txt --dir "$WORK"
(
    awk -v f="$DMG" '$2 != f' "$WORK/SHA256SUMS.txt"
    cd "$DIST" && shasum -a 256 "$DMG"
) | LC_ALL=C sort -k2 > "$WORK/new"
mv "$WORK/new" "$WORK/SHA256SUMS.txt"

gh release view "$TAG" --repo "$REPO" --json body --jq .body > "$WORK/notes.md"
NOTE="The macOS dmg was built on a Mac from the same commit with \`ci/add-macos-dmg.sh\`; local CI and package tests passed."
grep -qF "$NOTE" "$WORK/notes.md" || printf '\n%s\n' "$NOTE" >> "$WORK/notes.md"

RETRY="upload failed: the draft may be incomplete, run again with --replace before publishing it"
gh release upload "$TAG" --repo "$REPO" --clobber "$DIST/$DMG" || die "$RETRY"
if ! gh release upload "$TAG" --repo "$REPO" --clobber "$WORK/SHA256SUMS.txt"; then
    # --clobber deletes the old file first: keep the new one for a manual upload
    cp "$WORK/SHA256SUMS.txt" "$DIST/SHA256SUMS.txt"
    die "SHA256SUMS.txt upload failed, upload dist/SHA256SUMS.txt before publishing: gh release upload $TAG --repo $REPO --clobber dist/SHA256SUMS.txt"
fi
gh release edit "$TAG" --repo "$REPO" --notes-file "$WORK/notes.md" >/dev/null || die "$RETRY"

# --- 4. check the uploaded files -------------------------------------------------------------------
step "check the uploaded files"
gh release download "$TAG" --repo "$REPO" --pattern "$DMG" --pattern SHA256SUMS.txt --dir "$WORK/check"
( cd "$WORK/check" && awk -v f="$DMG" '$2 == f' SHA256SUMS.txt > dmg.txt && [[ -s dmg.txt ]] && shasum -a 256 -c dmg.txt ) \
    || die "the uploaded dmg does not match SHA256SUMS.txt"
cat "$WORK/check/SHA256SUMS.txt"
step "done: check the draft, then publish it"
gh release view "$TAG" --repo "$REPO" --json url,assets --jq '.url, (.assets[] | .name)'
