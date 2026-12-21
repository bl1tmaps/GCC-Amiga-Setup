/* scrgrab FILE : dump the front screen's bitplanes and palette (header: w h depth bytesperrow) */
#include <stdio.h>
#include <intuition/intuitionbase.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
int main(int c, char **v) {
    struct Screen *s = IntuitionBase->FirstScreen; struct BitMap *b = s->RastPort.BitMap; ULONG h[4], p[768]; int d, y; BPTR f = Open((STRPTR)v[1], MODE_NEWFILE);
    h[0] = s->Width; h[1] = s->Height; h[2] = b->Depth; h[3] = s->Width / 8; WaitBlit(); GetRGB32(s->ViewPort.ColorMap, 0, 1 << b->Depth, p);
    Write(f, h, 16); Write(f, p, 12 << b->Depth);
    for (d = 0; d < b->Depth; d++) for (y = 0; y < s->Height; y++) Write(f, b->Planes[d] + y * b->BytesPerRow, s->Width / 8);
    Close(f); return 0;
}
