/* memlog FILE STOPFILE : append free memory once a second; keeps going, so it shows whether AmigaOS is still alive */
#include <stdio.h>
#include <string.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/dos.h>
int main(int c, char **v) {
    BPTR l, f; int s = 0; static char b[128];
    if (c < 3) return 20;
    for (;; s++) {
        sprintf(b, "t=%d fast=%lu largest=%lu chip=%lu\n", s, AvailMem(MEMF_FAST), AvailMem(MEMF_FAST | MEMF_LARGEST), AvailMem(MEMF_CHIP));
        if ((f = Open((STRPTR)v[1], MODE_READWRITE))) { Seek(f, 0, OFFSET_END); Write(f, b, strlen(b)); Close(f); }
        if ((l = Lock((STRPTR)v[2], ACCESS_READ))) { UnLock(l); return 0; }
        Delay(50);
    }
}
