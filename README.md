# GCC 16.2 on AmigaOS 3.x

Installs GCC 16.2-rc28 on a 68k Amiga running AmigaOS 3.1, and compiles C++ there, without cross-compiling.
The target is Amiga Game Selector on THE A1200; so far it is tested in FS-UAE only.

**Needs:** 68040 or 68060 with FPU, 128 MB of fast RAM, 300 MB of disk space.

## Quick start
```sh
git clone --recurse-submodules https://github.com/bl1tmaps/GCC-Amiga-Setup.git
cd GCC-Amiga-Setup
scripts/fetch-gcc.sh
```
Copy the `install` folder to the Amiga. In a Shell, `CD` to it and type `Execute Install-GCC`.
Details: [install/README.md](install/README.md).

![GCC 16.2 compiling test.cpp on AmigaOS 3.1](install/screenshots/fs-uae-window.png)

## What is here
| Path | Contents |
|---|---|
| `install/` | The AmigaDOS install script, its helper with source, and the final check |
| `scripts/fetch-gcc.sh` | Downloads the GCC archive and checks its sha256 |
| `emulator/` | Builds a clean Workbench 3.1 disk image and runs the tests in FS-UAE |
| `examples/vibe/` | The vibe editor compiled and running on the Amiga, with screenshots |
| `docs/RESULTS.md` | What was measured and tested, and what was not |
| `compiler/` | Submodule: [AmigaPorts/m68k-amigaos-gcc](https://github.com/AmigaPorts/m68k-amigaos-gcc) at tag **v16.2-rc28** (commit `e25e3fa31a7d08693ca1e6b087f60ef77732b86a`) |
| `context.md`, `test.cpp` | The original goals and test program |

The submodule is the source of the toolchain's build system. The installer uses the ready-made release from the same tag.

## Not included
Kickstart ROMs, Workbench disks and disk images are copyrighted, so they are not here and `.gitignore` blocks them.
Use your own copies. The GCC archive is left out because it is over GitHub's 100 MB file limit.
