#!/bin/bash
# Packages the built plugin as a macOS installer in dist/.
# Usage: packaging/make-installer.sh [build folder]
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
build="${1:-$root/build}"
install_location="/Library/Audio/Plug-Ins/Components"

component="$(find "$build" -path '*_artefacts*' -name '*.component' -type d -prune | head -1)"
if [ -z "$component" ]; then
    echo "No built plugin in $build. Build it first (see README.md)." >&2
    exit 1
fi

read_info() { /usr/libexec/PlistBuddy -c "Print :$1" "$component/Contents/Info.plist"; }
name="$(basename "$component" .component)"
identifier="$(read_info CFBundleIdentifier)"
version="$(read_info CFBundleShortVersionString)"
executable="$component/Contents/MacOS/$(read_info CFBundleExecutable)"
minimum_macos="$(vtool -show-build "$executable" | awk '$1 == "minos" { print $2; exit }')"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir "$work/payload"
ditto "$component" "$work/payload/$name.component"

# Without this, Installer may update another copy it finds instead of installing to install_location.
pkgbuild --analyze --root "$work/payload" "$work/components.plist" > /dev/null
plutil -replace 0.BundleIsRelocatable -bool NO "$work/components.plist"

pkgbuild --root "$work/payload" --component-plist "$work/components.plist" \
    --identifier "$identifier.installer" --version "$version" \
    --install-location "$install_location" "$work/plugin.pkg" > /dev/null

# Makes Installer refuse Macs the plugin cannot run on.
plutil -create xml1 "$work/requirements.plist"
plutil -insert os -json "[\"$minimum_macos\"]" "$work/requirements.plist"
plutil -insert arch -json "[$(lipo -archs "$executable" | sed 's/[^ ]*/"&"/g; s/ /,/g')]" "$work/requirements.plist"

mkdir -p "$root/dist"
output="$root/dist/${name// /-}-$version.pkg"
productbuild --product "$work/requirements.plist" --package "$work/plugin.pkg" "$output" > /dev/null
echo "$output"
