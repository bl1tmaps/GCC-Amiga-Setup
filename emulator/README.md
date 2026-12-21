# Testing in FS-UAE

Needs FS-UAE, Python 3, an A1200 Kickstart 3.1 ROM (tested: 40.68, md5 `646773759326fbac3b2311fd8c8793ee`) and the
Workbench 3.1 disks as `*wbench31.adf`, `*extras31.adf`, `*fonts31.adf`, `*locale31.adf` and `*install31.adf`.
Run `scripts/fetch-gcc.sh` first.

```sh
python3 emulator/amiga.py build --rom KICK31.rom --adf FOLDER_WITH_ADFS    # makes local/base.hdf
python3 emulator/amiga.py run gcc base emulator/tests/install --timeout 200    # installs GCC: local/gcc.hdf
python3 emulator/amiga.py run compile gcc emulator/tests/typed --type emulator/tests/type-compile
python3 emulator/amiga.py config gcc > emulator/local/gcc.fs-uae && fs-uae emulator/local/gcc.fs-uae    # use it by hand
```
Results are in `local/runs/NAME`. Each run works on its own copy of the disk image. Nothing in `local/` is committed.

| Test in `tests/` | Start from | Options | Checks |
|---|---|---|---|
| `install`, `install-long` | base | `--timeout 200` | Install on FFS, and on a disk with long names |
| `typed` + `type-install` | base | `--timeout 200` | Install through the typed prompt |
| `typed` + `type-prompt` | base | | Typed drawer name |
| `typed` + `type-compile` | installed | `--timeout 150` | New Shell after a reboot: compile and run `test.cpp` |
| `logged` | installed | | The same with return codes in files |
| `rerun` | installed | `--timeout 200` | Installing again |
| `uninst`, then `uninst2` | installed | | Uninstall, reboot, finish |
| `refuse` | base | `--cpu 68020` or `--fast 32` | CPU and memory refusals |
| `refuse2`, `nodisk` | base | `--fast 64 --fast2 16` for `refuse2` | Other refusals |
| `ustart` | base | | Editing `S:User-Startup` |
| `memory-4m-stack`, `memory-1m-stack` | installed | `--fast`, `--fast2` | Memory used while compiling |

`tools/` has the sources of the small Amiga programs in `bin/`. They were compiled on the emulated Amiga with GCC 16.2,
for example `gcc -Os -mcrt=nix20 logrun.c -o logrun`.
A single memory board of 80 or 96 MB gives no fast RAM in FS-UAE; use 64 plus `--fast2 16` or `32`.
