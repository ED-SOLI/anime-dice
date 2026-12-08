#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "$0")"
mkdir -p build

docker run --rm -i -v "$PWD":/src -w /src \
    -e OWNER="$(id -u):$(id -g)" alpine:3.23 sh -s <<'INSIDE'
set -e
apk add --no-cache build-base pkgconf wget zip curl-dev curl-static \
    openssl-libs-static nghttp2-static nghttp3-static zlib-static \
    brotli-static zstd-static libidn2-static libunistring-static \
    libpsl-static c-ares-static
mkdir -p /tmp/cjson
for f in cJSON.c cJSON.h; do
    wget -O /tmp/cjson/$f https://raw.githubusercontent.com/DaveGamble/cJSON/v1.7.19/$f
done
gcc -static -std=c11 -O2 -I/tmp anime-dice.c /tmp/cjson/cJSON.c \
    -o /tmp/anime-dice-linux $(pkg-config --static --libs libcurl)
/tmp/anime-dice-linux --version
rm -f build/anime-dice-linux.zip
zip -j build/anime-dice-linux.zip /tmp/anime-dice-linux
chown "$OWNER" build build/anime-dice-linux.zip
INSIDE

echo "Done: build/anime-dice-linux.zip"
