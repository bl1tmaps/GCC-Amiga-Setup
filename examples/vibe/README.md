# Vibe editor, compiled and run on AmigaOS 3.1

[vibe](https://github.com/bl1tmaps/vibe) at commit `b365da0`, source unmodified, compiled on the emulated Amiga (68040 with FPU, 128 MB):

```
g++ -O3 -m68040 -mhard-float -fomit-frame-pointer -mcrt=clib2 -isystem GCC:m68k-amigaos/ndk-include vibe.cpp -o Vibe
```

![vibe running](vibe-fs-uae-window.png)

Tested: open `test.cpp`, type a line, `:save`, `:help`, `:quit`. The return code was 0 and the saved file had the new line.

**Three things differ from a plain checkout**
- `-mhard-float` is needed for the mouse, see below.
- `-isystem GCC:m68k-amigaos/ndk-include` is needed, or `utility/tagitem.h` is not found.
- `theme.ini` used `font=compaq.bin`. With `epson.bin` vibe crashes, because that file has no width and height bytes at the start.

**Mouse crash without `-mhard-float`**

`-m68040` alone makes this GCC do floating-point maths in software, through AmigaOS's `mathieeesingbas.library`.
Vibe divides mouse positions, and it crashed with error `8000000B` in every test that used the mouse.
`softfloat.c`, which has no vibe code, stops at the same operation: the divide. The four FS-UAE CPU and FPU settings tried made no difference.
Why the library fails is not known, and a real 68040 has not been tested.
With `-mhard-float` the FPU is used directly, and selecting, copying, cutting and pasting worked (`mouse-test`, run on vibe commit `1516c4b`,
because Ctrl shortcuts do not work in `b365da0`).

Build the small test with `gcc -O1 -m68040 -mcrt=clib2 -isystem GCC:m68k-amigaos/ndk-include softfloat.c -o softfloat -lm`.

The screenshots and the keyboard test were made before this was found, with the same command without `-mhard-float`.

**The display is a stand-in.** Vibe needs CyberGraphX or Picasso96. `fakecgx.c` provides the one CyberGraphX function vibe uses,
on a 1288x740, 256-colour AGA screen. A PAL display shows the top 512 lines; `vibe-full-screen.png` is the whole screen, read from memory.
It has not been tested with real CyberGraphX or Picasso96.

`edit-test` and `type-build` are the test scripts, `vkeys.c` types the keys and `vdrag.c` drags the mouse. Build the tools with `gcc -O2 -mcrt=nix20` (add `-m68040` for `fakecgx.c`).
