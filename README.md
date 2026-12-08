# 🎲 anime-dice

A tiny CLI written in C that picks a random anime for you, powered by the AniList API.

## Usage

```bash
anime-dice                 # random pick
anime-dice 42              # pick number 42 (1-100)
anime-dice 7 -n "Alan"     # include your name
anime-dice --help          # or -h
anime-dice --version       # or -v
```

## Build

### Linux (Debian/Ubuntu)

```bash
sudo apt install build-essential libcurl4-openssl-dev libcjson-dev
gcc -std=c11 -O2 anime-dice.c -o anime-dice -lcurl -lcjson
```

### Windows (MSYS2 UCRT64)

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-curl mingw-w64-ucrt-x86_64-cjson
gcc -std=c11 -O2 anime-dice.c -o anime-dice.exe -lcurl -lcjson
```

## Credits

Anime data from [AniList](https://anilist.co).