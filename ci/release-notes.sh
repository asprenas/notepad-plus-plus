#!/usr/bin/env bash
# Prints the release notes of a version: its docs/CHANGELOG.md section, how it was built and
# the signing notice. Used by ci/release.sh and .github/workflows/release.yml.
# Relative links of the changelog do not work on the release page: they become links to docs/ at
# the release tag (404 until the release is published).
#
# Usage: ci/release-notes.sh <version> <build description>
set -euo pipefail

VERSION="$1"
BUILD_LINE="$2"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DOCS_URL="https://github.com/${GITHUB_REPOSITORY:-asprenas/notepad-plus-plus}/blob/v$VERSION/docs"

awk -v v="$VERSION" '$0 ~ "^## \\[" v "\\]" {on=1; next} on && /^## \[/ {exit} on {print}' "$ROOT/docs/CHANGELOG.md" \
    | sed -E "s@\]\(([^):/#][^):]*)\)@](${DOCS_URL}/\1)@g"
echo
echo "$BUILD_LINE"
echo "Packages are not code-signed yet: Windows SmartScreen may warn. The macOS app is ad-hoc signed and not notarized, so Gatekeeper blocks a downloaded copy: after copying it to \`/Applications\`, run \`xattr -dr com.apple.quarantine \"/Applications/Notepad++ Qt.app\"\` once (change the path if it is installed in \`~/Applications\`). Check the files against SHA256SUMS.txt."
