#!/bin/bash
# Signs the Mac plug-ins locally and packs them with an installer.
# Usage: mac/package.sh <folder with VST3 and AU> <output folder>
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
built="$1"
mkdir -p "$2"
out="$(cd "$2" && pwd)"
version="$(sed -nE 's/^project\(RMAPANWR88 VERSION ([0-9.]+).*/\1/p' "$here/../CMakeLists.txt")"
short="${version%.0}"
work="$(mktemp -d)"
name="RMA-PAN-WR88_${short}_macOS"
echo "Version $version"

mkdir -p "$work/vst3" "$work/au" "$work/packages" "$work/$name/Manual install"
ditto "$built/VST3/RMA PAN-WR88.vst3"    "$work/vst3/RMA PAN-WR88.vst3"
ditto "$built/AU/RMA PAN-WR88.component" "$work/au/RMA PAN-WR88.component"

# Local ("ad-hoc") signature. Macs with Apple processors refuse code without one.
# It does not identify the author, so macOS still warns about the download.
for bundle in "$work/vst3/RMA PAN-WR88.vst3" "$work/au/RMA PAN-WR88.component"; do
    codesign --force --sign - --timestamp=none "$bundle"
    codesign --verify --strict --verbose=2 "$bundle"
    archs="$(lipo -archs "$bundle/Contents/MacOS/RMA PAN-WR88")"
    echo "$bundle: $archs"
    [[ "$archs" == *x86_64* && "$archs" == *arm64* ]]
done

make_package() # format, folder where it is installed, extra arguments
{
    local format="$1" folder="$2"; shift 2
    pkgbuild --analyze --root "$work/$format" "$work/$format.plist"
    # Always install in the standard folder, even if a copy exists somewhere else.
    plutil -replace 0.BundleIsRelocatable     -bool NO "$work/$format.plist"
    plutil -replace 0.BundleIsVersionChecked  -bool NO "$work/$format.plist"
    pkgbuild --root "$work/$format" --component-plist "$work/$format.plist" \
             --identifier "com.rma.panwr88.$format" --version "$version" \
             --install-location "$folder" "$@" "$work/packages/$format.pkg"
}
make_package vst3 "/Library/Audio/Plug-Ins/VST3"
make_package au   "/Library/Audio/Plug-Ins/Components" --scripts "$here/scripts"

sed "s/@VERSION@/$version/g" "$here/distribution.xml" > "$work/distribution.xml"
productbuild --distribution "$work/distribution.xml" --package-path "$work/packages" "$work/$name/RMA PAN-WR88 Installer.pkg"

ditto "$work/vst3/RMA PAN-WR88.vst3"    "$work/$name/Manual install/RMA PAN-WR88.vst3"
ditto "$work/au/RMA PAN-WR88.component" "$work/$name/Manual install/RMA PAN-WR88.component"
cp "$here/README.txt" "$work/$name/"
cp -R "$here/../packaging/Licenses" "$work/$name/"

rm -f "$out/$name.zip"
ditto -c -k --norsrc --keepParent "$work/$name" "$out/$name.zip"
ls -l "$out"
