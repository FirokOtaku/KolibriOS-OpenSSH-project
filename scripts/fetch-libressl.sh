#!/bin/bash
# Fetch and extract LibreSSL 3.9.1 into third_party/libressl (gitignored).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
VERSION=3.9.1
TAR_NAME="libressl-${VERSION}.tar.gz"
EXPECTED_SHA256=6da0b954695f7ee62b03f64200a8a4f02af93717b60cce04ab6c8df262c07a51
TMP="$REPO/tmp/261216_libressl-fetch"
DEST="$REPO/third_party/libressl"
TAR_PATH="$TMP/$TAR_NAME"

mkdir -p "$TMP"
if [[ ! -f "$TAR_PATH" ]]; then
  ok=0
  for u in \
    "https://ftp.openbsd.org/pub/OpenBSD/LibreSSL/$TAR_NAME" \
    "https://cdn.openbsd.org/pub/OpenBSD/LibreSSL/$TAR_NAME"; do
    echo "GET $u"
    if curl -L --fail -o "$TAR_PATH" "$u"; then ok=1; break; fi
  done
  [[ $ok -eq 1 ]] || { echo "download failed"; exit 1; }
fi
ACTUAL=$(sha256sum "$TAR_PATH" | awk '{print $1}')
[[ "$ACTUAL" == "$EXPECTED_SHA256" ]] || { echo "SHA256 mismatch: $ACTUAL"; exit 1; }

STAGE="$TMP/extract-stage"
rm -rf "$STAGE"
mkdir -p "$STAGE"
tar -xzf "$TAR_PATH" -C "$STAGE"
find "$DEST" -mindepth 1 -maxdepth 1 ! -name 'README.kos.md' ! -name '.gitkeep' -exec rm -rf {} +
mv "$STAGE/libressl-$VERSION"/* "$DEST"/
test -f "$DEST/configure"
echo "OK: LibreSSL $VERSION -> $DEST"
