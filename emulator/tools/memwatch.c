/* memwatch FILE STOPFILE : sample free memory every tick until STOPFILE exists; write the low-water marks */
#include <stdio.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/dos.h>
int main(int c, char **v) {
    ULONG f, ch, mf, mc, mt, sf, sl; long n = 0; BPTR l; FILE *r;
    if (c < 3) return 20;
    sf = mf = AvailMem(MEMF_FAST); mc = AvailMem(MEMF_CHIP); mt = mf + mc; sl = AvailMem(MEMF_FAST | MEMF_LARGEST);
    for (;;) {
        f = AvailMem(MEMF_FAST); ch = AvailMem(MEMF_CHIP);
        if (f < mf) mf = f; if (ch < mc) mc = ch; if (f + ch < mt) mt = f + ch;
        if (++n % 10 == 0 && (l = Lock((STRPTR)v[2], ACCESS_READ))) { UnLock(l); break; }
        Delay(1);
    }
    r = fopen(v[1], "w");
    fprintf(r, "samples %ld\nstart fast free %lu largest %lu\nmin fast free %lu\nmin chip free %lu\nmin total free %lu\npeak extra fast %lu\n",
            n, sf, sl, mf, mc, mt, sf - mf);
    fclose(r); return 0;
}
