#!/bin/bash
# Builds a signed .ipa of the Songbird app (with its AUv3) for iPhone and iPad.
#   TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh                  # development, for your own devices
#   TEAM_ID=ABCDE12345 METHOD=app-store ./installer/ios/build_ios.sh # for TestFlight / App Store
set -euo pipefail
cd "$(dirname "$0")/../.."
: "${TEAM_ID:?Set TEAM_ID to your Apple Developer team ID}"
METHOD="${METHOD:-development}"

cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM="$TEAM_ID"
xcodebuild -project build-ios/Songbird.xcodeproj -scheme Songbird_Standalone -configuration Release \
  -destination "generic/platform=iOS" -archivePath build-ios/Songbird.xcarchive \
  -allowProvisioningUpdates DEVELOPMENT_TEAM="$TEAM_ID" archive

sed -e "s/__METHOD__/$METHOD/" -e "s/__TEAM__/$TEAM_ID/" installer/ios/ExportOptions.plist > build-ios/ExportOptions.plist
xcodebuild -exportArchive -archivePath build-ios/Songbird.xcarchive -exportPath dist/ios \
  -exportOptionsPlist build-ios/ExportOptions.plist -allowProvisioningUpdates
echo "Built dist/ios/Songbird.ipa ($METHOD)"
