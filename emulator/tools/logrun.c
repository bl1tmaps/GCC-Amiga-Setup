/* logrun NAME COMMAND : run COMMAND in a fresh Shell; output to Test:NAME.log, return code to Test:NAME.rc */
#include <stdio.h>
#include <string.h>
#include <dos/dostags.h>
#include <proto/dos.h>
int main(int c, char **v) {
    char f[100], cmd[400] = ""; BPTR o, n; LONG r; int i; FILE *h;
    for (i = 2; i < c; i++) { strcat(cmd, v[i]); strcat(cmd, " "); }
    sprintf(f, "Test:%s.log", v[1]); o = Open((STRPTR)f, MODE_NEWFILE); n = Open((STRPTR)"NIL:", MODE_OLDFILE);
    r = SystemTags((STRPTR)cmd, SYS_Input, n, SYS_Output, o, NP_StackSize, 4096, TAG_END);
    Close(o); Close(n); sprintf(f, "Test:%s.rc", v[1]); h = fopen(f, "w"); fprintf(h, "%ld\n", (long)r); fclose(h); return 0;
}
