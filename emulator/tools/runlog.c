/* runlog PREFIX STACK PROGRAM ARGS... : run PROGRAM (full path) in this process with
   stdout, stderr (pr_CES) and return code in PREFIX.out/.err/.rc */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>
int main(int c, char **v) {
    static char a[4096], f[256], old[256]; int i; LONG rc = -999, io; BPTR o, e, oo, oe, seg, dir, od; FILE *r;
    struct Process *p = (struct Process *)FindTask(0);
    if (c < 4) return 20;
    for (i = 4; i < c; i++) { strcat(a, v[i]); strcat(a, i + 1 < c ? " " : ""); }
    strcat(a, "\n");
    sprintf(f, "%s.out", v[1]); o = Open((STRPTR)f, MODE_NEWFILE);
    sprintf(f, "%s.err", v[1]); e = Open((STRPTR)f, MODE_NEWFILE);
    seg = LoadSeg((STRPTR)v[3]); io = IoErr();
    if (seg) {
        strcpy(f, v[3]); *PathPart((STRPTR)f) = 0;
        dir = Lock((STRPTR)f, ACCESS_READ); od = SetProgramDir(dir);
        GetProgramName((STRPTR)old, sizeof old); SetProgramName((STRPTR)v[3]);
        oo = SelectOutput(o); oe = p->pr_CES; p->pr_CES = e;
        SetIoErr(0);
        rc = RunCommand(seg, atol(v[2]), (STRPTR)a, strlen(a)); io = IoErr();
        Flush(o); p->pr_CES = oe; SelectOutput(oo);
        SetProgramName((STRPTR)old); UnLock(SetProgramDir(od)); UnLoadSeg(seg);
    }
    Close(o); Close(e);
    sprintf(f, "%s.rc", v[1]); r = fopen(f, "w");
    fprintf(r, "%s rc=%ld ioerr=%ld stack=%s cmd=%s %s", seg ? "ran" : "LOADSEG FAILED", (long)rc, (long)io, v[2], v[3], a);
    fclose(r);
    return 0;
}
