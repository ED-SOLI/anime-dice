# 🎲 anime-dice

A tiny command-line tool written in C that picks a random anime for you. Each run fetches 100 fresh titles from the [AniList](https://anilist.co) API.

```
🎉 Alan, your favourite anime is Attack on Titan Part II: Wings of Freedom ✨ (#25)
```

## 📦 Download

| System                          | File                                                   |
| ------------------------------- | ------------------------------------------------------ |
| Windows (64-bit)                | [anime-dice-windows.zip](build/anime-dice-windows.zip) |
| Linux (x86-64)                  | [anime-dice-linux.zip](build/anime-dice-linux.zip)     |
| macOS (Apple Silicon and Intel) | [anime-dice-mac.zip](build/anime-dice-mac.zip)         |

Nothing else needs to be installed. You only need an internet connection.

### Windows

Extract the zip, open the `anime-dice-windows` folder, type `cmd` in the address bar and press Enter:

```
anime-dice.exe
```

Keep the DLL files in the same folder as the program.

### Linux

```bash
unzip anime-dice-linux.zip
cd anime-dice-linux
./anime-dice
```

Keep the `lib` folder next to the program. A recent distribution is required, such as Ubuntu 24.04 or RHEL 10 and newer.

### macOS

Extract the zip, then in Terminal from that folder:

```bash
chmod +x anime-dice-mac
xattr -d com.apple.quarantine anime-dice-mac
./anime-dice-mac
```

The `xattr` command removes the macOS block on this unsigned download. If it reports no such attribute, carry on.

## 🚀 Usage

```
anime-dice [NUMBER] [-n "NAME"]
```

| Argument          | Description                            |
| ----------------- | -------------------------------------- |
| `NUMBER`          | Pick from 1 to 100 (random if omitted) |
| `-n "NAME"`       | Include your name in the output        |
| `-h`, `--help`    | Show help                              |
| `-v`, `--version` | Show version                           |

Examples (use the program name for your system):

```bash
anime-dice
anime-dice 42
anime-dice 7 -n "Alan"
```

## 🛠️ Build from source

### Windows (MSYS2 UCRT64)

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-curl mingw-w64-ucrt-x86_64-cjson mingw-w64-ucrt-x86_64-ntldd zip
bash build-windows.sh
```

### Linux

Install the tools:

```bash
# RHEL / Fedora
sudo dnf install gcc libcurl-devel zip

# Ubuntu / Debian
sudo apt install build-essential curl libcurl4-openssl-dev zip
```

Then build:

```bash
bash build-linux.sh
```

### macOS

Run the **Build for macOS** workflow from the **Actions** tab and download the artifact.

The Windows and Linux scripts save their zips in `build/`.

## 🙏 Credits

- Anime data: [AniList](https://anilist.co)
- HTTP: [libcurl](https://curl.se/libcurl/)
- JSON parsing: [cJSON](https://github.com/DaveGamble/cJSON)

## 📄 License

MIT. See [LICENSE](LICENSE).