#!/usr/bin/env bash
set -eo pipefail

OUT=build/anime-dice-windows

# start clean
rm -rf "$OUT" build/anime-dice-windows.zip
mkdir -p "$OUT"

# compile
gcc -std=c11 -Wall -Wextra -O2 anime-dice.c -o "$OUT/anime-dice.exe" -lcurl -lcjson

# copy the DLLs it needs
ntldd -R "$OUT/anime-dice.exe" | grep -i ucrt64 | awk '{print $3}' |
    tr '\\' '/' | xargs -I{} cp "{}" "$OUT/"

# zip it
(cd build && zip -r anime-dice-windows.zip anime-dice-windows)

echo "Done: build/anime-dice-windows.zip"