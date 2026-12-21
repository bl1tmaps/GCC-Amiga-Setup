# Test results (21 December 2026)

FS-UAE 3.2.35, Kickstart 40.68, Workbench 3.1, emulated 68040 with FPU. The CPU and memory were read from inside AmigaOS.

## Memory needed for test.cpp (`#include <iostream>`), 2 MB chip unless noted
| Fast RAM | Plain `g++` | Each pass run separately |
|---|---|---|
| 256 MB | works | compiles; link not completed (test script error) |
| 128 MB | works | works |
| 96 and 80 MB | works | not tried |
| 72 MB | works (2 of 2), about 1 MB to spare | works |
| 68 MB | out of memory | works (1 run) |
| 64 MB | out of memory | out of memory |
| 32 MB, with 2 or 8 MB chip | out of memory | hangs on a system requester |

Peak use is 76-81 MB. `cc1plus` alone takes 28.8 MB when loaded, plus an 8 MB stack that is built in.

## Installer
| Test | Result |
|---|---|
| Install on an FFS partition, with its own compile-and-run check | passed |
| Reboot, new Shell, compile and run `test.cpp` | passed |
| Install on a disk with long names (host folder) | passed, all files kept |
| Install again | passed, one startup block |
| Uninstall, reboot, finish | passed, same file list as before the install |
| 68020 without FPU; 32 MB fast RAM | refused, disk unchanged |
| No space, missing archive, unknown disk, drawer in use | refused, disk unchanged |

The install-again and long-name tests ran on slightly earlier builds. Later changes: the drawer prompt and one error check.

## Not tested
THE A1200 and Amiga Game Selector, real hardware, PFS3 and SFS, a 68060.
