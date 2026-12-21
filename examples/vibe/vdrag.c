/* vdrag X1 Y1 X2 Y2 : drag with the left mouse button on the front screen */
#include <stdlib.h>
#include <string.h>
#include <intuition/intuitionbase.h>
#include <devices/inputevent.h>
#include <devices/input.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
static struct IOStdReq *q; static struct InputEvent e;
static void send(void) { q->io_Command = IND_WRITEEVENT; q->io_Flags = 0; q->io_Length = sizeof e; q->io_Data = &e; DoIO((struct IORequest *)q); Delay(20); }
static void move(int x, int y) { static struct IEPointerPixel p; p.iepp_Screen = IntuitionBase->FirstScreen; p.iepp_Position.X = x; p.iepp_Position.Y = y;
    memset(&e, 0, sizeof e); e.ie_Class = IECLASS_NEWPOINTERPOS; e.ie_SubClass = IESUBCLASS_PIXEL; e.ie_EventAddress = &p; send(); }
static void button(int code) { memset(&e, 0, sizeof e); e.ie_Class = IECLASS_RAWMOUSE; e.ie_Code = code; e.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE; send(); }
int main(int c, char **v) {
    struct MsgPort *p = CreateMsgPort(); q = (struct IOStdReq *)CreateIORequest(p, sizeof *q);
    if (c < 5 || OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)q, 0)) return 20;
    move(atoi(v[1]), atoi(v[2])); button(IECODE_LBUTTON); move(atoi(v[3]), atoi(v[4])); button(IECODE_LBUTTON | IECODE_UP_PREFIX);
    CloseDevice((struct IORequest *)q); DeleteIORequest((struct IORequest *)q); DeleteMsgPort(p); return 0;
}
