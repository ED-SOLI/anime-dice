#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "$0")"

OUT=build/anime-dice-windows

rm -rf "$OUT" build/anime-dice-windows.zip
mkdir -p "$OUT"

gcc -std=c11 -Wall -Wextra -O2 anime-dice.c -o "$OUT/anime-dice.exe" -lcurl -lcjson

ntldd -R "$OUT/anime-dice.exe" | grep -i ucrt64 | awk '{print $3}' |
    tr '\\' '/' | xargs -I{} cp "{}" "$OUT/"

(cd build && zip -r anime-dice-windows.zip anime-dice-windows)
rm -rf "$OUT"

echo "Done: build/anime-dice-windows.zip"
