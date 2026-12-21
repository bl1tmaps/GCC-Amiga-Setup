#!/bin/sh
# Downloads the AmigaOS-hosted GCC 16.2-rc28 into install/ and checks it. (Too big for GitHub: 108 MB.)
set -e
cd "$(dirname "$0")/../install"
F=m68k-amigaos-gcc-16.2-rc28-m68k-amigaos.lha
SHA=dd5394c6a32bd4da931571a5530e237cb843c60b1749bf090b5e524fa126d719
sum() { if command -v shasum >/dev/null; then shasum -a 256 "$1"; else sha256sum "$1"; fi | cut -d' ' -f1; }
if [ -f "$F" ] && [ "$(sum "$F")" = "$SHA" ]; then echo "$F is already here and correct."; exit 0; fi
curl -fL --retry 3 -o "$F.part" "https://github.com/AmigaPorts/m68k-amigaos-gcc/releases/download/v16.2-rc28/$F"
if [ "$(sum "$F.part")" != "$SHA" ]; then echo "ERROR: wrong checksum, download kept as $F.part" >&2; exit 1; fi
mv "$F.part" "$F"; echo "$F downloaded, checksum correct."
