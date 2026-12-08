#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "$0")"

OUT=build/anime-dice-linux

rm -rf "$OUT" build/anime-dice-linux.zip
mkdir -p "$OUT/lib"

# get the cJSON source once and compile it into the program
mkdir -p cjson
for f in cJSON.c cJSON.h; do
    [ -s "cjson/$f" ] || curl -fsSL -o "cjson/$f" \
        "https://raw.githubusercontent.com/DaveGamble/cJSON/v1.7.19/$f"
done

gcc -std=c11 -Wall -Wextra -O2 -I. anime-dice.c cjson/cJSON.c -o "$OUT/anime-dice" \
    -Wl,--disable-new-dtags,-rpath,'$ORIGIN/lib' -lcurl

# copy the libraries it needs, except the core ones every Linux has
ldd "$OUT/anime-dice" | awk '$2 == "=>" && $3 ~ /^\// {print $3}' |
    grep -Ev '/(libc|libm|libdl|libpthread|librt|libresolv)\.so' |
    xargs -I{} cp -L "{}" "$OUT/lib/"

(cd build && zip -qr anime-dice-linux.zip anime-dice-linux)
rm -rf "$OUT"

echo "Done: build/anime-dice-linux.zip"
