#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "$0")"

OUT=build/anime-dice-linux

rm -rf "$OUT" build/anime-dice-linux.zip
mkdir -p "$OUT/lib"

gcc -std=c11 -Wall -Wextra -O2 anime-dice.c -o "$OUT/anime-dice" \
    -Wl,--disable-new-dtags,-rpath,'$ORIGIN/lib' -lcurl -lcjson

# copy the libraries it needs, except the core ones every Linux has
ldd "$OUT/anime-dice" | awk '$2 == "=>" && $3 ~ /^\// {print $3}' |
    grep -Ev '/(libc|libm|libdl|libpthread|librt|libresolv)\.so' |
    xargs -I{} cp -L "{}" "$OUT/lib/"

(cd build && zip -qr anime-dice-linux.zip anime-dice-linux)
rm -rf "$OUT"

echo "Done: build/anime-dice-linux.zip"
