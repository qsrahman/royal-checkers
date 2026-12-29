#!/bin/sh
# Builds a disk image holding the application, a shortcut to /Applications, and install notes.
#
# Usage: tools/make_dmg.sh <path/to/RoyalCheckers.app> [output.dmg]   (default: RoyalCheckers.dmg)
#
# The app should come from `cmake --install build --prefix dist` so it is self-contained. The
# image is not signed or notarized by this script; see "Signing and notarization" in README.md.
set -eu

app=${1:?usage: make_dmg.sh <path/to/RoyalCheckers.app> [output.dmg]}
out=${2:-RoyalCheckers.dmg}

[ -d "$app" ] || { echo "not an application bundle: $app" >&2; exit 1; }
# A bundle that still points at Homebrew would not run on another Mac.
if otool -L "$app/Contents/MacOS/RoyalCheckers" | grep -q '/opt/homebrew\|/usr/local'; then
    echo "$app is not self-contained (see 'cmake --install' in README.md)" >&2
    exit 1
fi

stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT

# ditto keeps the bundle's symlinks and signature intact; cp -R can break both.
ditto "$app" "$stage/RoyalCheckers.app"
ln -s /Applications "$stage/Applications"
cat > "$stage/How to install.txt" <<'NOTES'
Royal Checkers

Install
  1. Drag RoyalCheckers.app onto the Applications shortcut in this window.
  2. Eject this disk image.
  3. Open Royal Checkers from Applications.

First launch
  This copy is not notarized by Apple, so macOS may say it cannot verify the app.
  Control-click (or right-click) Royal Checkers, choose Open, then choose Open again.
  You only need to do this once. If your Mac still refuses, open System Settings >
  Privacy & Security and choose "Open Anyway" next to the Royal Checkers message.

Your data
  Saved games, settings, and statistics are kept in
  ~/Library/Application Support/Royal Checkers. Deleting the app does not remove them.

Royal Checkers is free software under the MIT License.
NOTES

rm -f "$out"
hdiutil create -volname "Royal Checkers" -srcfolder "$stage" -fs HFS+ -format UDZO -ov "$out" >/dev/null
hdiutil verify "$out" >/dev/null
echo "wrote $out"
