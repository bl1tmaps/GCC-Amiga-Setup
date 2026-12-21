# Vibe editor, compiled and run on AmigaOS 3.1

[vibe](https://github.com/bl1tmaps/vibe) at commit `b365da0`, source unmodified, compiled on the emulated Amiga (68040 with FPU, 128 MB):

```
g++ -O3 -m68040 -fomit-frame-pointer -mcrt=clib2 -isystem GCC:m68k-amigaos/ndk-include vibe.cpp -o Vibe
```

![vibe running](vibe-fs-uae-window.png)

Tested: open `test.cpp`, type a line, `:save`, `:help`, `:quit`. The return code was 0 and the saved file had the new line.

**Two settings differ from a plain checkout**
- `-isystem GCC:m68k-amigaos/ndk-include` is needed, or `utility/tagitem.h` is not found.
- `theme.ini` used `font=compaq.bin`. With `epson.bin` vibe crashes, because that file has no width and height bytes at the start.

**The display is a stand-in.** Vibe needs CyberGraphX or Picasso96. `fakecgx.c` provides the one CyberGraphX function vibe uses,
on a 1288x740, 256-colour AGA screen. A PAL display shows the top 512 lines; `vibe-full-screen.png` is the whole screen, read from memory.
It has not been tested with real CyberGraphX or Picasso96.

`edit-test` and `type-build` are the test scripts, `vkeys.c` types the keys. Build both tools with `gcc -O2 -mcrt=nix20` (add `-m68040` for `fakecgx.c`).
