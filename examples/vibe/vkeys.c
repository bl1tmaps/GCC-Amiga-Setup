/* vkeys TICKS TEXT : type TEXT as real key presses, Shift included, TICKS between events. \n Return, \e Esc, \b Backspace, \d cursor down, \r cursor right,
   \sHH raw key HH with Shift, \cX Ctrl+X, \CX Ctrl+Shift+X, \hN Ctrl held alone for N*10 ticks */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <devices/inputevent.h>
#include <devices/input.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/keymap.h>
struct Library *KeymapBase; static struct IOStdReq *q; static int gap;
static void key(int code, int up) {
    static struct InputEvent e; memset(&e, 0, sizeof e); e.ie_Class = IECLASS_RAWKEY; e.ie_Code = code | (up ? IECODE_UP_PREFIX : 0);
    q->io_Command = IND_WRITEEVENT; q->io_Flags = 0; q->io_Length = sizeof e; q->io_Data = &e; DoIO((struct IORequest *)q); Delay(gap);
}
int main(int c, char **v) {
    UBYTE k[8]; char *s; struct MsgPort *p; int code, sh;
    if (c < 3 || !(KeymapBase = OpenLibrary((STRPTR)"keymap.library", 37))) return 20;
    gap = atoi(v[1]); p = CreateMsgPort(); q = (struct IOStdReq *)CreateIORequest(p, sizeof *q);
    if (OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)q, 0)) return 20;
    for (s = v[2]; *s; s++) {
        sh = 0;
        if (*s == '\\' && s[1] == 's') { char h[3] = { s[2], s[3], 0 }; s += 3; code = strtol(h, 0, 16); key(0x60, 0); key(code, 0); key(code, 1); key(0x60, 1); continue; }
        if (*s == '\\' && (s[1] == 'c' || s[1] == 'C')) { sh = s[1] == 'C'; s += 2; MapANSI((STRPTR)s, 1, (STRPTR)k, 4, 0); key(0x63, 0); if (sh) key(0x60, 0); key(k[0], 0); key(k[0], 1); if (sh) key(0x60, 1); key(0x63, 1); continue; }
        if (*s == '\\' && s[1] == 'h') { s += 2; key(0x63, 0); Delay((*s - '0') * 10); key(0x63, 1); continue; }
        if (*s == '\\' && s[1]) { s++; code = *s == 'n' ? 0x44 : *s == 'e' ? 0x45 : *s == 'b' ? 0x41 : *s == 'd' ? 0x4d : 0x4e; }
        else { if (MapANSI((STRPTR)s, 1, (STRPTR)k, 4, 0) < 1) continue; code = k[0]; sh = k[1] & 3; }
        if (sh) key(0x60, 0);
        key(code, 0); key(code, 1);
        if (sh) key(0x60, 1);
    }
    CloseDevice((struct IORequest *)q); DeleteIORequest((struct IORequest *)q); DeleteMsgPort(p); CloseLibrary(KeymapBase); return 0;
}
