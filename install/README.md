# GCC 16.2 for AmigaOS 3.1: installer

GCC 16.2-rc28 from AmigaPorts, running on the Amiga itself (not cross-compiling).

## What the Amiga must have
- Kickstart and Workbench 3.1.
- **68040 or 68060 with FPU.** The compiler is built for the 68040. The programs it makes run on any Amiga by default.
- **128 MB of fast RAM.** `test.cpp` needs about 76-81 MB. Below 72 MB the installer refuses; below 96 MB it warns.
- 300 MB of free disk space.

## Install
First run `scripts/fetch-gcc.sh` on a Mac or Linux machine: it downloads the GCC archive into this folder.
Then copy this whole drawer to the Amiga, open a Shell and type:

    CD <this drawer>
    Execute Install-GCC

It asks for a drawer (Return = `SYS:GCC`). To skip the question: `Execute Install-GCC Work:GCC`.
It unpacks GCC, sets it up in `S:User-Startup`, then compiles and runs `test.cpp` as a check.
Reboot afterwards. Then, in any new Shell:

    g++ test.cpp -o hi
    hi

Running it again replaces the files and keeps a single startup block.

## Remove
    Execute Install-GCC UNINSTALL

This deletes only the files it installed and its own block in `S:User-Startup`. If it says some drawers are
in use, reboot and type the command it shows (the drawer's name, then `UNINSTALL`).

## Good to know
- On FFS disks, 39 optional C++ headers are left out (`ext/pb_ds`), because their names are over 30 characters.
  Everything else is there. Disks that allow long names get all files. The installer tests the disk to find out.
- The archive's 11 symbolic links become real copies.
- The first change to `S:User-Startup` is backed up as `S:User-Startup.before-gcc`.
- Return codes: 0 done, 5 reboot and finish the uninstall, 20 stopped (the message says why).

## Trying it in FS-UAE
See `emulator/README.md` in this repository.

- C++ programs that use Amiga headers need `-isystem GCC:m68k-amigaos/ndk-include`. Without it, `#include <utility/tagitem.h>`
  stops with "Operation not permitted", because the C++ library has a file with the same name as the `utility` drawer.

## THE A1200 (Amiga Game Selector): not tested yet
Set the emulated machine to a 68040 with FPU, 2 MB chip and 128 MB fast RAM. Then run the installer:
it checks all of this before it changes anything.

## Files
- `Install-GCC`: the AmigaDOS script. `GCCSetup`: its helper, source in `source/`, compiled with this GCC on the Amiga.
- `m68k-amigaos-gcc-16.2-rc28-m68k-amigaos.lha`: the unmodified download (not in git),
  sha256 `dd5394c6a32bd4da931571a5530e237cb843c60b1749bf090b5e524fa126d719`.
- `test.cpp`, `test.expected`: the final check.
