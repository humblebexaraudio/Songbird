#!/bin/bash
# Builds dist/Songbird-<version>-macOS.pkg from a Release build (AU + VST3 + user guide).
# Optional signing / notarization (paid Apple Developer account):
#   APP_CERT="Developer ID Application: Your Name (TEAMID)"
#   INST_CERT="Developer ID Installer: Your Name (TEAMID)"
#   NOTARY_PROFILE="songbird-notary"   # from: xcrun notarytool store-credentials songbird-notary
set -euo pipefail
cd "$(dirname "$0")/../.."

VERSION="1.0.0"
NAME="Songbird"
ID="com.humblebexaraudio.songbird"
ART="${BUILD_DIR:-build}/${NAME}_artefacts/Release"
AU="$ART/AU/$NAME.component"
VST3="$ART/VST3/$NAME.vst3"
GUIDE="docs/$NAME User Guide.pdf"
WORK="$(mktemp -d)"
mkdir -p dist

for f in "$AU" "$VST3" "$GUIDE"; do
  [ -e "$f" ] || { echo "Missing $f - run a Release build first (cmake --build build --config Release)"; exit 1; }
done

mkdir -p "$WORK/au" "$WORK/vst3" "$WORK/guide"
cp -R "$AU" "$WORK/au/"
cp -R "$VST3" "$WORK/vst3/"
cp "$GUIDE" "$WORK/guide/"

if [ -n "${APP_CERT:-}" ]; then
  codesign --force --deep --timestamp --options runtime --sign "$APP_CERT" "$WORK/au/$NAME.component"
  codesign --force --deep --timestamp --options runtime --sign "$APP_CERT" "$WORK/vst3/$NAME.vst3"
else
  codesign --force --deep --sign - "$WORK/au/$NAME.component" || true
  codesign --force --deep --sign - "$WORK/vst3/$NAME.vst3" || true
fi

pkgbuild --root "$WORK/au"    --identifier "$ID.au"    --version "$VERSION" --install-location "/Library/Audio/Plug-Ins/Components" "$WORK/au.pkg"
pkgbuild --root "$WORK/vst3"  --identifier "$ID.vst3"  --version "$VERSION" --install-location "/Library/Audio/Plug-Ins/VST3"       "$WORK/vst3.pkg"
pkgbuild --root "$WORK/guide" --identifier "$ID.guide" --version "$VERSION" --install-location "/Applications/Humble Bexar Audio"   "$WORK/guide.pkg"

OUT="dist/$NAME-$VERSION-macOS.pkg"
# No arrays here: macOS's built-in bash 3.2 treats an empty array as unbound under "set -u".
if [ -n "${INST_CERT:-}" ]; then
  productbuild --distribution installer/macos/distribution.xml --resources installer/macos/resources \
               --package-path "$WORK" --sign "$INST_CERT" "$OUT"
else
  productbuild --distribution installer/macos/distribution.xml --resources installer/macos/resources \
               --package-path "$WORK" "$OUT"
fi

if [ -n "${NOTARY_PROFILE:-}" ] && [ -n "${INST_CERT:-}" ]; then
  xcrun notarytool submit "$OUT" --keychain-profile "$NOTARY_PROFILE" --wait
  xcrun stapler staple "$OUT"
fi

rm -rf "$WORK"
echo "Built $OUT"
