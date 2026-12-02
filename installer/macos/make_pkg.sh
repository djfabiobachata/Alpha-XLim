#!/usr/bin/env bash
# Builds dist/AlphaXLim-<version>-macOS.pkg (installer) and dist/AlphaXLim-<version>-macOS.zip (bundles).
# Files installed by a .pkg are not quarantined, so DAWs load them without "damaged" warnings.
set -euo pipefail
VERSION="${1:-1.0.0}"
OUT="build/AlphaXLim_artefacts/Release"
WORK="$(mktemp -d)"
mkdir -p dist "$WORK/pkgs"

stage() { # stage <root> <dest dir> <bundle>
  mkdir -p "$1$2"
  ditto "$3" "$1$2/$(basename "$3")"
}

stage "$WORK/au"   "/Library/Audio/Plug-Ins/Components" "$OUT/AU/Alpha XLim.component"
stage "$WORK/vst3" "/Library/Audio/Plug-Ins/VST3"       "$OUT/VST3/Alpha XLim.vst3"

build_component() { # name id root
  pkgbuild --analyze --root "$3" "$WORK/$1.plist"
  n=$(/usr/libexec/PlistBuddy -c "Print" "$WORK/$1.plist" | grep -c "RootRelativeBundlePath" || true)
  for ((i=0; i<n; i++)); do
    # never "relocate" to an old copy of the bundle somewhere else on the disk
    /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$WORK/$1.plist" || true
  done
  pkgbuild --root "$3" --component-plist "$WORK/$1.plist" --identifier "$2" --version "$VERSION" \
           --install-location / --scripts "$WORK/scripts" "$WORK/pkgs/$1.pkg"
}

# refresh the Audio Unit cache after installing
mkdir -p "$WORK/scripts"
cat > "$WORK/scripts/postinstall" <<'SH'
#!/bin/bash
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
exit 0
SH
chmod +x "$WORK/scripts/postinstall"

build_component au   com.alphaaudio.xlim.au   "$WORK/au"
build_component vst3 com.alphaaudio.xlim.vst3 "$WORK/vst3"

cat > "$WORK/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>Alpha XLim ${VERSION}</title>
  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_localSystem="true"/>
  <choices-outline>
    <line choice="au"/>
    <line choice="vst3"/>
  </choices-outline>
  <choice id="au" title="Alpha XLim - Audio Unit" description="For Logic Pro, GarageBand, Final Cut Pro, Ableton Live, Studio One, DaVinci Resolve...">
    <pkg-ref id="com.alphaaudio.xlim.au"/>
  </choice>
  <choice id="vst3" title="Alpha XLim - VST3" description="For FL Studio, Ableton Live, Cubase, Reaper, Studio One, Bitwig, Premiere Pro, DaVinci Resolve...">
    <pkg-ref id="com.alphaaudio.xlim.vst3"/>
  </choice>
  <pkg-ref id="com.alphaaudio.xlim.au">au.pkg</pkg-ref>
  <pkg-ref id="com.alphaaudio.xlim.vst3">vst3.pkg</pkg-ref>
</installer-gui-script>
XML

productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK/pkgs" "dist/AlphaXLim-${VERSION}-macOS.pkg"

# zip with the bundles for manual installation
ZIPROOT="$WORK/zip/Alpha XLim ${VERSION} macOS"
mkdir -p "$ZIPROOT"
ditto "$OUT/AU/Alpha XLim.component" "$ZIPROOT/Alpha XLim.component"
ditto "$OUT/VST3/Alpha XLim.vst3" "$ZIPROOT/Alpha XLim.vst3"
cp docs/INSTALL.md "$ZIPROOT/INSTALL.md"
(cd "$WORK/zip" && ditto -c -k --keepParent "Alpha XLim ${VERSION} macOS" "$OLDPWD/dist/AlphaXLim-${VERSION}-macOS.zip")
ls -la dist
