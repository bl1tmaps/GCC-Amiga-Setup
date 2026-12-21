/* typekeys DELAY TEXT : wait DELAY ticks, then type TEXT and Return into the active window */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <devices/inputevent.h>
#include <devices/input.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/keymap.h>
struct Library *KeymapBase;
int main(int c, char **v) {
    static char b[256]; static UBYTE k[8]; static struct InputEvent e; struct MsgPort *p; struct IOStdReq *q; int i, n, m;
    if (c < 3 || !(KeymapBase = OpenLibrary((STRPTR)"keymap.library", 37))) return 20;
    p = CreateMsgPort(); q = (struct IOStdReq *)CreateIORequest(p, sizeof *q);
    if (OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)q, 0)) return 20;
    Delay(atol(v[1])); strcpy(b, v[2]); strcat(b, "\r"); n = strlen(b);
    for (i = 0; i < n; i++) {
        m = MapANSI((STRPTR)b + i, 1, (STRPTR)k, 4, 0); if (m < 1) { printf("no key for %d\n", b[i]); continue; }
        for (m = 0; m < 2; m++) {
            memset(&e, 0, sizeof e); e.ie_Class = IECLASS_RAWKEY; e.ie_Code = k[0] | (m ? IECODE_UP_PREFIX : 0); e.ie_Qualifier = k[1];
            q->io_Command = IND_WRITEEVENT; q->io_Flags = 0; q->io_Length = sizeof e; q->io_Data = &e; DoIO((struct IORequest *)q); Delay(1);
        }
    }
    CloseDevice((struct IORequest *)q); DeleteIORequest((struct IORequest *)q); DeleteMsgPort(p); CloseLibrary(KeymapBase); return 0;
}
