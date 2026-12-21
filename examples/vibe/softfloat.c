/* softfloat: which software floating-point call crashes? */
#include <stdio.h>
#include <string.h>
#include <exec/execbase.h>
#include <proto/exec.h>
#include <proto/dos.h>
volatile int i = 300, w = 1280; volatile float a, b, c;
static void p(const char *s) { Write(Output(), (APTR)s, strlen(s)); }
int main(void) {
    struct ExecBase *s = *(struct ExecBase **)4; struct Node *n; char t[80];
    Forbid(); n = FindName(&s->LibList, (STRPTR)"68040.library"); Permit();
    sprintf(t, "attn=%04x 68040.library=%s\n", s->AttnFlags, n ? "loaded" : "NOT loaded"); p(t);
    a = i; p("int to float ok\n"); b = a / w; p("divide ok\n"); c = b * w; p("multiply ok\n"); if (c < 0.0f) p("negative\n"); p("compare ok\n"); i = c; p("float to int ok\n");
    sprintf(t, "result %d\n", i); p(t); return 0;
}
