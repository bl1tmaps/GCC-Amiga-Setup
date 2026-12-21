/* fakecgx: a stand-in cybergraphics.library for Amigas without a graphics card.
   Opens a 1288x740 256-colour AGA screen as the default public screen and offers one real function,
   WritePixelArray (RGBA only). It is for testing on a plain A1200. Ends on Ctrl-C (Break). */
#include <stdio.h>
#include <string.h>
#include <exec/libraries.h>
#include <intuition/screens.h>
#include <graphics/displayinfo.h>
#include <graphics/gfxmacros.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#define W 1288
#define H 740
static ULONG pal[256], last[H][W]; static UBYTE pens[W * 2]; static int used = 4; static struct Screen *scr; static ULONG calls;
static int pen(ULONG c) {
    static ULONG lc; static int lp = -1; int i;
    if (lp >= 0 && c == lc) return lp;
    for (i = 4; i < used; i++) if (pal[i] == c) goto hit;
    if (used < 256) { pal[used] = c; SetRGB32(&scr->ViewPort, used, (c >> 24) * 0x01010101, (c >> 16 & 255) * 0x01010101, (c >> 8 & 255) * 0x01010101); i = used++; }
    else i = 4;
hit: lc = c; lp = i; return i;
}
static LONG nothing(void) { return 0; }
static struct Library *lopen(register struct Library *b __asm("a6")) { b->lib_OpenCnt++; return b; }
static LONG lclose(register struct Library *b __asm("a6")) { b->lib_OpenCnt--; return 0; }
static LONG wpa(register UBYTE *s __asm("a0"), register UWORD sx __asm("d0"), register UWORD sy __asm("d1"), register UWORD mod __asm("d2"),
    register struct RastPort *rp __asm("a1"), register UWORD dx __asm("d3"), register UWORD dy __asm("d4"), register UWORD w __asm("d5"),
    register UWORD h __asm("d6"), register UBYTE fmt __asm("d7")) {
    int x, y; calls++;
    if (fmt != 1 || w > W || h > H) return 0;
    for (y = 0; y < h; y++) {
        ULONG *r = (ULONG *)(s + (ULONG)(sy + y) * mod) + sx;
        if (calls > 1 && !memcmp(r, last[y], w * 4UL)) continue; /* row unchanged */
        CopyMem(r, last[y], w * 4UL);
        for (x = 0; x < w; x++) pens[x] = pen(r[x]);
        WriteChunkyPixels(rp, dx, dy + y, dx + w - 1, dy + y, pens, W * 2);
    }
    return (LONG)w * h;
}
int main(void) {
    static APTR f[46]; int i; struct Library *lib; UWORD dri[] = { 0xffff };
    for (i = 0; i < 45; i++) f[i] = (APTR)nothing;
    f[0] = (APTR)lopen; f[1] = (APTR)lclose; f[20] = (APTR)wpa; f[45] = (APTR)-1;
    scr = OpenScreenTags(0, SA_Width, W, SA_Height, H, SA_Depth, 8, SA_DisplayID, PAL_MONITOR_ID | SUPERLACE_KEY, SA_Overscan, OSCAN_STANDARD, SA_AutoScroll, TRUE,
        SA_Title, (ULONG)"No graphics card: stand-in screen", SA_PubName, (ULONG)"FAKECGX", SA_Pens, (ULONG)dri, TAG_DONE);
    if (!scr) { puts("no screen"); return 20; }
    PubScreenStatus(scr, 0); SetDefaultPubScreen((STRPTR)"FAKECGX"); SetPubScreenModes(SHANGHAI);
    lib = MakeLibrary(f, 0, 0, sizeof *lib, 0); if (!lib) { CloseScreen(scr); return 20; }
    lib->lib_Node.ln_Type = NT_LIBRARY; lib->lib_Node.ln_Name = "cybergraphics.library"; lib->lib_Version = 40; lib->lib_IdString = "stand-in";
    AddLibrary(lib); Wait(SIGBREAKF_CTRL_C);
    SetPubScreenModes(0); SetDefaultPubScreen(0); while (lib->lib_OpenCnt) Delay(10);
    Remove(&lib->lib_Node); FreeMem((UBYTE *)lib - lib->lib_NegSize, lib->lib_NegSize + lib->lib_PosSize);
    printf("frames drawn: %lu, colours: %d\n", calls, used - 4); while (!CloseScreen(scr)) Delay(10); return 0;
}
