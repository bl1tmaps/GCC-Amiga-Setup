/* winlist FILE : after 6 seconds, list every open window's title, size and owner task (finds hidden error requesters) */
#include <stdio.h>
#include <intuition/intuitionbase.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
int main(int c, char **v) {
    struct Screen *s; struct Window *w; ULONG l; FILE *f; static char b[2048]; int n = 0;
    Delay(300);
    l = LockIBase(0);
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (w = s->FirstWindow; w; w = w->NextWindow)
            if (n < 1700) n += sprintf(b + n, "window '%.80s' %dx%d owner '%.60s'\n", w->Title ? (char *)w->Title : "", w->Width, w->Height,
                w->UserPort && w->UserPort->mp_SigTask ? ((struct Task *)w->UserPort->mp_SigTask)->tc_Node.ln_Name : "?");
    UnlockIBase(l);
    f = fopen(v[1], "w"); fputs(b, f); fclose(f); return 0;
}
