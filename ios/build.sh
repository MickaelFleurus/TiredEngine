#!/bin/sh
set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
TEAM=${1:-${TIRED_IOS_TEAM:-}}
ASSETS_BUILD="$ROOT/build-ios-assets"
IOS_BUILD="$ROOT/build-ios"

cmake -S "$ROOT" -B "$ASSETS_BUILD" -DTIRED_ASSETS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$ASSETS_BUILD" --target GameAssets

cmake -S "$ROOT" -B "$IOS_BUILD" -G Xcode \
    -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0 \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DEDITOR_MODE=OFF \
    -DTIRED_HOST_ASSETS_DIR="$ASSETS_BUILD/assets" \
    -DTIRED_IOS_TEAM="$TEAM"

echo "Open $IOS_BUILD/Game_Angine.xcodeproj, pick the BreakoutExclamationMark scheme and your iPhone, then Run."
