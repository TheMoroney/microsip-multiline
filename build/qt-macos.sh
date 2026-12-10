#!/usr/bin/env bash
set -euo pipefail

QT_ROOT="${1:?Qt root is required}"
REPOSITORY="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_ROOT="${RUNNER_TEMP:-/tmp}/microsip-qt-macos"
PJSIP_ROOT="$BUILD_ROOT/pjproject"
PJSIP_INSTALL="$BUILD_ROOT/pjsip-install"

rm -rf "$BUILD_ROOT"
mkdir -p "$BUILD_ROOT"
git init "$PJSIP_ROOT"
git -C "$PJSIP_ROOT" fetch --depth=1 https://github.com/pjsip/pjproject.git 90430876c76170353b501b1e28e22a2038ec9159
git -C "$PJSIP_ROOT" checkout --detach FETCH_HEAD

cat > "$PJSIP_ROOT/pjlib/include/pj/config_site.h" <<'EOF'
#pragma once
#define PJMEDIA_HAS_VIDEO 0
#define PJMEDIA_HAS_OPUS_CODEC 1
#define PJMEDIA_HAS_WEBRTC_AEC 1
#define PJ_HAS_SSL_SOCK 1
#define PJMEDIA_HAS_SRTP 1
#define PJMEDIA_SRTP_HAS_DTLS 1
#define PJMEDIA_AUDIO_DEV_HAS_WMME 0
#define PJMEDIA_AUDIO_DEV_HAS_COREAUDIO 1
EOF

cd "$PJSIP_ROOT"
CFLAGS="-arch arm64" CXXFLAGS="-arch arm64" LDFLAGS="-arch arm64" \
  ./configure --prefix="$PJSIP_INSTALL" --disable-video --enable-opus
make -j"$(getconf _NPROCESSORS_ONLN)"
make install

export PKG_CONFIG_PATH="$PJSIP_INSTALL/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
cmake -S "$REPOSITORY/qt" -B "$BUILD_ROOT/qt-build" \
  -DCMAKE_PREFIX_PATH="$QT_ROOT" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/qt-build" --parallel

APP="$BUILD_ROOT/qt-build/bin/MicroSIPUniversal.app"
"$QT_ROOT/bin/macdeployqt" "$APP" -always-overwrite
mkdir -p "$REPOSITORY/dist"
rm -f "$REPOSITORY/dist/MicroSIPUniversal.dmg"
hdiutil create -volname "MicroSIP Universal" \
  -srcfolder "$APP" \
  -ov -format UDZO \
  "$REPOSITORY/dist/MicroSIPUniversal.dmg"
shasum -a 256 "$REPOSITORY/dist/MicroSIPUniversal.dmg" |
  awk '{print $1 "  MicroSIPUniversal.dmg"}' \
  > "$REPOSITORY/dist/SHA256SUMS.txt"
