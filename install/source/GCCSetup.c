/* GCCSetup: helper of Install-GCC, for Kickstart 2.0 and later, any 68000 or better.
   Built on AmigaOS with: gcc -O2 -mcrt=nix20 GCCSetup.c -o GCCSetup
   Returns 0 = yes/done, 5 = no/warning, 20 = failed (after printing why). */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dosextens.h>
#include <dos/var.h>
#include <proto/exec.h>
#include <proto/dos.h>

#define MB 1048576UL
#define MANIFEST "GCC-Install.files"
#define US "S:User-Startup"
#define BAK "S:User-Startup.before-gcc"
#define BEG ";BEGIN GCC 16.2 (added by Install-GCC)"
#define END ";END GCC 16.2"
#define P(s) ((STRPTR)(s))
extern struct ExecBase *SysBase;

static UBYTE fib_[sizeof(struct FileInfoBlock) + 4];
static struct FileInfoBlock *fib;
static char dest[256], path[512], path2[512];

static int fail(const char *w, const char *n) {
    LONG e = IoErr();
    printf("ERROR: %s%s%s\n", w, n ? " " : "", n ? n : ""); fflush(stdout);
    if (e) PrintFault(e, P("AmigaDOS says"));
    return 20;
}
static void join(char *o, const char *d, const char *n) {
    int l; strcpy(o, d); l = strlen(o);
    if (l && o[l-1] != ':' && o[l-1] != '/') strcat(o, "/");
    strcat(o, n);
}
static int kind(const char *p) { /* 0 missing, 1 file, 2 drawer */
    BPTR l = Lock(P(p), ACCESS_READ); int k = 0;
    if (l) { if (Examine(l, fib)) k = fib->fib_DirEntryType > 0 ? 2 : 1; UnLock(l); }
    return k;
}

/* ---- checks ---- */
static int cpu(void) {
    UWORD a = SysBase->AttnFlags;
    if ((a & AFF_68040) && (a & AFF_FPU40)) return 0;
    printf("This Amiga has a %s%s.\n", a & AFF_68040 ? "68040/68060" : a & AFF_68030 ? "68030" : a & AFF_68020 ? "68020" : "68000/68010",
           a & (AFF_68881 | AFF_68882 | AFF_FPU40) ? " with FPU" : " without FPU");
    return 5;
}
static int mem(ULONG need, ULONG good) {
    ULONG t = AvailMem(MEMF_FAST | MEMF_TOTAL), f = AvailMem(MEMF_FAST), l = AvailMem(MEMF_FAST | MEMF_LARGEST);
    printf("Fast RAM: %lu MB installed, %lu MB free, largest block %lu MB.\n", t / MB, f / MB, l / MB);
    if (t < need * MB || f < (need - 2) * MB || l < 30 * MB) return 20;
    return t < good * MB || f < (good - 2) * MB ? 5 : 0;
}
static int parentlock(const char *d, BPTR *l) { /* lock d, or the nearest existing parent */
    strcpy(path, d);
    while (!(*l = Lock(P(path), ACCESS_READ))) {
        char *e = (char *)PathPart(P(path));
        if (e == path) return 0;
        if (e[-1] == ':' && !*e) return 0;
        *e = 0;
    }
    return 1;
}
static int space(const char *d, ULONG need) {
    static UBYTE b[sizeof(struct InfoData) + 4]; struct InfoData *i = (struct InfoData *)(((ULONG)b + 3) & ~3UL);
    BPTR l; ULONG kb;
    if (!parentlock(d, &l)) return fail("cannot find", d);
    if (!Info(l, i)) { UnLock(l); return fail("cannot read the free space of", d); }
    UnLock(l);
    if (i->id_DiskState == ID_WRITE_PROTECTED) { SetIoErr(0); return fail("the disk is write protected:", d); }
    kb = (i->id_NumBlocks - i->id_NumBlocksUsed) * (i->id_BytesPerBlock >= 1024 ? i->id_BytesPerBlock / 1024 : 1) / (i->id_BytesPerBlock >= 1024 ? 1 : 2);
    printf("Disk space: %lu MB free, %lu MB needed.\n", kb / 1024, need);
    return kb / 1024 < need ? 5 : 0;
}
static int longnames(const char *d) { /* really create a 50-character name and read it back */
    static const char n[] = "gcc_test_of_a_file_name_which_has_fifty_characters"; BPTR f, l; int ok = 0;
    /* in the drawer itself, or in its nearest existing parent */
    if (!parentlock(d, &l)) return fail("cannot find", d);
    NameFromLock(l, P(path2), 250); UnLock(l); join(path, path2, n);
    if ((f = Open(P(path), MODE_NEWFILE))) {
        Close(f);
        if ((l = Lock(P(path), ACCESS_READ))) { if (Examine(l, fib)) ok = !strcmp((char *)fib->fib_FileName, n); UnLock(l); }
        DeleteFile(P(path));
    } else if (IoErr() != ERROR_INVALID_COMPONENT_NAME && IoErr() != ERROR_LINE_TOO_LONG && IoErr() != ERROR_OBJECT_TOO_LARGE)
        return fail("cannot write to", d);
    return ok ? 0 : 5;
}
static int setdest(const char *var, const char *p) {
    BPTR l; char *f; int n = strlen(p);
    if (!n || strpbrk(p, "\"*#?~`$;") || n > 100) { SetIoErr(0); return fail("this is not a usable drawer name:", p); }
    strcpy(path2, p); if (n > 1 && path2[n-1] == '/') path2[n-1] = 0;
    if ((l = Lock(P(path2), ACCESS_READ))) {
        if (!Examine(l, fib) || fib->fib_DirEntryType < 0) { UnLock(l); SetIoErr(0); return fail("not a drawer:", p); }
        if (!NameFromLock(l, P(dest), 200)) { UnLock(l); return fail("cannot resolve", p); }
        UnLock(l);
    } else {
        f = (char *)FilePart(P(path2)); if (!*f) return fail("cannot find", p);
        strcpy(path, path2); *PathPart(P(path)) = 0;
        if (!(l = Lock(P(path), ACCESS_READ))) return fail("cannot find the disk or parent drawer of", p);
        NameFromLock(l, P(path), 200); UnLock(l); join(dest, path, f);
    }
    if (!SetVar(P(var), P(dest), -1, GVF_LOCAL_ONLY)) return fail("cannot set variable", var);
    return 0;
}
static int ask(const char *var, const char *def) {
    static char b[256]; int n;
    printf("Install into which drawer? Press Return for %s\n> ", def); fflush(stdout);
    Flush(Input()); /* the Shell leaves this command's own arguments in the input buffer */
    if (!FGets(Input(), P(b), 250)) return fail("no answer", 0);
    n = strlen(b); while (n && (b[n-1] == '\n' || b[n-1] == '\r' || b[n-1] == ' ')) b[--n] = 0;
    return setdest(var, n ? b : def);
}
static int checkdest(const char *d) { /* 0 new or empty, 5 an earlier install of ours, 20 something else */
    BPTR l; int any;
    join(path, d, MANIFEST); if (kind(path)) return 5;
    if (!kind(d)) return 0;
    l = Lock(P(d), ACCESS_READ); Examine(l, fib); any = ExNext(l, fib); UnLock(l);
    if (!any) return 0;
    SetIoErr(0); return fail("this drawer already holds other files, so nothing will be put there:", d);
}
static int same(const char *a, const char *b) {
    static char x[512], y[512]; BPTR f = Open(P(a), MODE_OLDFILE), g = Open(P(b), MODE_OLDFILE); LONG n = -1, m = -2;
    if (f && g) { n = Read(f, x, 512); m = Read(g, y, 512); }
    if (f) Close(f);
    if (g) Close(g);
    return n > 0 && n == m && !memcmp(x, y, n) ? 0 : 5;
}

/* ---- LHA level 2 headers, -lh0-, -lh5- and -lhd- ---- */
#define NC 510
#define NT 19
#define NP 14
static BPTR in, out; static ULONG inleft, bb, outleft; static int bn, bad;
static UBYTE ibuf[32768], win[32768], *ip; static LONG icnt; static ULONG wp;
static UWORD crc, crct[256], left_[2*NC], right_[2*NC], ct[4096], pt[256], bs; static UBYTE cl[NC], pl[NT];

static int byte_(void) {
    if (!icnt) { LONG n = inleft < sizeof ibuf ? inleft : sizeof ibuf; if (!n) return 0;
        icnt = Read(in, ibuf, n); if (icnt <= 0) { icnt = 0; inleft = 0; bad = 1; return 0; } inleft -= icnt; ip = ibuf; }
    icnt--; return *ip++;
}
static inline void drop(int n) { bb <<= n; bn -= n; while (bn <= 24) { bb |= (ULONG)byte_() << (24 - bn); bn += 8; } }
#define PEEK (bb >> 16)
static inline UWORD bits(int n) { UWORD v; if (!n) return 0; v = bb >> (32 - n); drop(n); return v; }
static void table(int nch, UBYTE *len, int tb, UWORD *t) {
    UWORD count[17], weight[17], start[18], *p; ULONG i, k, next; int ch, l, av, jut, mask;
    for (i = 0; i < 17; i++) count[i] = 0;
    for (ch = 0; ch < nch; ch++) { if (len[ch] > 16) { bad = 1; return; } count[len[ch]]++; }
    start[1] = 0; for (i = 1; i <= 16; i++) start[i+1] = start[i] + (count[i] << (16 - i));
    if (start[17]) { bad = 1; return; }
    jut = 16 - tb; for (i = 1; i <= (ULONG)tb; i++) { start[i] >>= jut; weight[i] = 1 << (tb - i); }
    for (; i <= 16; i++) weight[i] = 1 << (16 - i);
    i = start[tb+1] >> jut; if (i) for (k = 1UL << tb; i < k; i++) t[i] = 0;
    av = nch; mask = 1 << (15 - tb);
    for (ch = 0; ch < nch; ch++) {
        if (!(l = len[ch])) continue;
        next = (ULONG)start[l] + weight[l];
        if (l <= tb) { if (next > (1UL << tb)) { bad = 1; return; } for (i = start[l]; i < next; i++) t[i] = ch; }
        else { k = start[l]; p = &t[k >> jut];
            for (i = l - tb; i; i--) { if (!*p) { right_[av] = left_[av] = 0; *p = av++; } p = k & mask ? &right_[*p] : &left_[*p]; k <<= 1; }
            *p = ch; }
        start[l] = next;
    }
}
static void ptlen(int nn, int nb, int sp) {
    int i = 0, c, n = bits(nb); ULONG m;
    if (!n) { c = bits(nb); for (i = 0; i < nn; i++) pl[i] = 0; for (i = 0; i < 256; i++) pt[i] = c; return; }
    if (n > nn) { bad = 1; return; }
    while (i < n) { c = PEEK >> 13; if (c == 7) for (m = 1 << 12; m & PEEK; m >>= 1) c++;
        drop(c < 7 ? 3 : c - 3); if (c > 16) { bad = 1; return; } pl[i++] = c;
        if (i == sp) { c = bits(2); while (c-- > 0 && i < nn) pl[i++] = 0; } }
    while (i < nn) pl[i++] = 0;
    table(nn, pl, 8, pt);
}
static int sym(UWORD *t, int sh, int lim, ULONG m) {
    int j = t[PEEK >> sh];
    while (j >= lim) { if (!m) { bad = 1; return 0; } j = PEEK & m ? right_[j] : left_[j]; m >>= 1; }
    return j;
}
static void clen(void) {
    int i = 0, c, n = bits(9);
    if (!n) { c = bits(9); for (i = 0; i < NC; i++) cl[i] = 0; for (i = 0; i < 4096; i++) ct[i] = c; return; }
    if (n > NC) { bad = 1; return; }
    while (i < n && !bad) { c = sym(pt, 8, NT, 128); drop(pl[c]);
        if (c <= 2) { c = c == 0 ? 1 : c == 1 ? bits(4) + 3 : bits(9) + 20; while (c-- > 0 && i < NC) cl[i++] = 0; }
        else cl[i++] = c - 2; }
    while (i < NC) cl[i++] = 0;
    if (!bad) table(NC, cl, 12, ct);
}
static int flush_(void) {
    ULONG i; UWORD c = crc;
    for (i = 0; i < wp; i++) c = (c >> 8) ^ crct[(c ^ win[i]) & 255];
    crc = c;
    return !wp || Write(out, win, wp) == (LONG)wp;
}
static int put(int c) { win[wp++] = c; if (wp == sizeof win) { if (!flush_()) return 0; wp = 0; } return 1; }
static int melt(ULONG size, int packed) {
    int c, n; ULONG s;
    bb = 0; bn = 0; wp = 0; crc = 0; bs = 0; bad = 0; icnt = 0; outleft = size;
    memset(win, ' ', sizeof win); /* LHA files may refer back to spaces before their start */
    if (!packed) { while (outleft--) if (!put(byte_())) return 0; return flush_() && !bad; }
    if (size) drop(0);
    while (outleft && !bad) {
        if (!bs) { bs = bits(16); ptlen(NT, 5, 3); if (!bad) clen(); if (!bad) ptlen(NP, 4, -1); if (bad) break; }
        bs--; c = sym(ct, 4, NC, 8); drop(cl[c]);
        if (c < 256) { if (!put(c)) return 0; outleft--; continue; }
        n = c - 253; c = sym(pt, 8, NP, 128); drop(pl[c]); if (c) c = (1 << (c - 1)) + bits(c - 1);
        s = wp - c - 1; if ((ULONG)n > outleft) { bad = 1; break; }
        outleft -= n; while (n--) if (!put(win[s++ & (sizeof win - 1)])) return 0;
    }
    return flush_() && !bad;
}
struct ent { char name[300], link[100]; ULONG pack, size, next; UWORD crc; int dir, lh5; };
static ULONG le(UBYTE *p, int n) { ULONG v = 0; while (n--) v = v << 8 | p[n]; return v; }
static int next_(struct ent *e, ULONG at) { /* 1 entry, 0 end, -1 damaged */
    static UBYTE h[4096]; char *s, *b; ULONG hs, q, n, l;
    if (Seek(in, at, OFFSET_BEGINNING) < 0 || (n = Read(in, h, 2)) < 1) return -1;
    if (!h[0] && (n == 1 || !h[1])) return 0;
    hs = le(h, 2); if (hs < 26 || hs > sizeof h || Read(in, h + 2, hs - 2) != (LONG)hs - 2 || h[20] != 2) return -1;
    e->pack = le(h + 7, 4); e->size = le(h + 11, 4); e->crc = le(h + 21, 2); e->next = at + hs + e->pack;
    e->dir = !memcmp(h + 2, "-lhd-", 5); e->lh5 = !memcmp(h + 2, "-lh5-", 5);
    if (!e->dir && !e->lh5 && memcmp(h + 2, "-lh0-", 5)) return -1;
    e->name[0] = e->link[0] = 0; s = b = 0; l = 0; static char fn[200], dn[200]; fn[0] = dn[0] = 0;
    for (q = 24, n = le(h + q, 2); n; ) { 
        if (n < 3 || q + n + 2 > hs) return -1;
        UBYTE t = h[q+2]; l = n - 3; if ((t == 1 || t == 2) && l < 200) { char *o = t == 1 ? fn : dn; memcpy(o, h + q + 3, l); o[l] = 0; }
        q += n; n = le(h + q, 2);
    }
    for (s = dn; *s; s++) if (*(UBYTE *)s == 255) *s = '/';
    if ((b = strchr(fn, '|'))) { *b++ = 0; if (strlen(b) > 99) return -1; strcpy(e->link, b); }
    if (!(s = strchr(dn, '/'))) return -1; /* the top drawer is replaced by the destination */
    strcpy(e->name, s + 1); strcat(e->name, fn);
    if (strchr(e->name, ':') || strstr(e->name, "//") || e->name[0] == '/') return -1;
    l = strlen(e->name); if (l && e->name[l-1] == '/') e->name[l-1] = 0;
    return 1;
}
static int toolong(const char *n) { int l = 0; for (; *n; n++) if (*n == '/') l = 0; else if (++l > 30) return 1; return 0; }
static int copyfile(const char *a, const char *b) {
    BPTR f = Open(P(a), MODE_OLDFILE), g = f ? Open(P(b), MODE_NEWFILE) : 0; LONG n = -1;
    if (g) while ((n = Read(f, ibuf, sizeof ibuf)) > 0) if (Write(g, ibuf, n) != n) { n = -1; break; }
    if (f) Close(f);
    if (g && !Close(g)) n = -1;
    return n == 0;
}
static int mkdir_(const char *p) { BPTR l; if (kind(p) == 2) return 1; if (!(l = CreateDir(P(p)))) return 0; UnLock(l); return 1; }
static int unpack(const char *arc, const char *d, int skip) {
    static struct ent e; static char lk[16][2][256]; ULONG at, total = 0, done = 0, shown = 0; int r, i, nl = 0, files = 0, skipped = 0, made; BPTR m, l;
    for (i = 0; i < 256; i++) { UWORD c = i; for (r = 0; r < 8; r++) c = c & 1 ? c >> 1 ^ 0xA001 : c >> 1; crct[i] = c; }
    if (!(in = Open(P(arc), MODE_OLDFILE))) return fail("cannot open", arc);
    made = kind(d) == 0; join(path2, d, MANIFEST);
    if (kind(path2)) { char b[4]; m = Open(P(path2), MODE_OLDFILE); made = m && Read(m, b, 1) == 1 && b[0] == 'R'; if (m) Close(m); }
    /* first pass: check the whole archive and list what will be created */
    for (at = 0; (r = next_(&e, at)) == 1; at = e.next) if (!e.dir) total += e.size;
    if (r < 0) { Close(in); SetIoErr(0); return fail("the archive is damaged or incomplete:", arc); }
    if (!mkdir_(d)) { Close(in); return fail("cannot create", d); }
    if (!(m = Open(P(path2), MODE_NEWFILE))) { Close(in); return fail("cannot create", path2); }
    FPuts(m, P(made ? "R created\n" : "E existed\n"));
    for (at = 0; next_(&e, at) == 1; at = e.next) {
        if (!e.name[0] || (skip && toolong(e.name))) continue;
        if (e.link[0]) continue;
        FPuts(m, P(e.dir ? "D " : "F ")); FPuts(m, P(e.name)); FPuts(m, P("\n"));
    }
    Close(m);
    for (at = 0; next_(&e, at) == 1; at = e.next) {
        if (SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) { Close(in); SetIoErr(0); return fail("stopped by Ctrl-C", 0); }
        if (!e.name[0]) continue;
        if (e.link[0]) { if (nl < 16) { strcpy(lk[nl][0], e.name); strcpy(lk[nl++][1], e.link); continue; } Close(in); return fail("too many links", 0); }
        if (skip && toolong(e.name)) { if (!e.dir) skipped++; done += e.size; continue; }
        join(path, d, e.name);
        if (e.dir) { if (!mkdir_(path)) { Close(in); return fail("cannot create", path); } continue; }
        if (!(out = Open(P(path), MODE_NEWFILE))) { Close(in); return fail("cannot create", path); }
        inleft = e.pack; SetIoErr(0); r = melt(e.size, e.lh5); if (!Close(out)) r = 0;
        if (!r || crc != e.crc) { Close(in); return fail(bad || r ? "the archive is damaged at" : "cannot write", path); }
        files++; done += e.size;
        if (done / MB >= shown + 25) { shown = done / MB; printf("  %lu of %lu MB\n", shown, total / MB); fflush(stdout); }
    }
    Close(in);
    /* links become real copies */
    if (!(m = Open(P(path2), MODE_READWRITE))) return fail("cannot update", path2);
    Seek(m, 0, OFFSET_END);
    for (i = 0; i < nl; i++) {
        static char from[512], to[512], a[600], b[600];
        join(to, d, lk[i][0]); strcpy(from, to); *PathPart(P(from)) = 0;
        if (strcmp(lk[i][1], ".")) join(from, from[0] ? strcpy(a, from) : "", lk[i][1]);
        if (kind(from) == 2) {
            const char *only = strcmp(lk[i][1], ".") ? "" : (char *)FilePart(P(lk[i][0])); /* a link to its own drawer: only the files it is for */
            FPuts(m, P("D ")); FPuts(m, P(lk[i][0])); FPuts(m, P("\n"));
            if (!mkdir_(to)) { Close(m); return fail("cannot create", to); }
            l = Lock(P(from), ACCESS_READ);
            if (l && Examine(l, fib)) while (ExNext(l, fib)) if (fib->fib_DirEntryType < 0 && !strncmp((char *)fib->fib_FileName, only, strlen(only))) {
                join(a, from, (char *)fib->fib_FileName); join(b, to, (char *)fib->fib_FileName);
                FPuts(m, P("F ")); FPuts(m, P(lk[i][0])); FPuts(m, P("/")); FPuts(m, fib->fib_FileName); FPuts(m, P("\n"));
                if (!copyfile(a, b)) { UnLock(l); Close(m); return fail("cannot copy to", b); }
            }
            if (l) UnLock(l);
        } else {
            FPuts(m, P("F ")); FPuts(m, P(lk[i][0])); FPuts(m, P("\n"));
            if (!copyfile(from, to)) { Close(m); return fail("cannot copy to", to); }
        }
    }
    Close(m);
    printf("Unpacked %d files, turned %d links into real copies", files, nl);
    if (skipped) printf(", left out %d files with names over 30 characters", skipped);
    printf(".\n"); return 0;
}

/* ---- S:User-Startup ---- */
static char *slurp(const char *p, LONG *n) {
    BPTR f = Open(P(p), MODE_OLDFILE); char *b; if (!f) return 0;
    Seek(f, 0, OFFSET_END); *n = Seek(f, 0, OFFSET_BEGINNING); b = AllocVec(*n + 1, MEMF_CLEAR);
    if (b && Read(f, b, *n) != *n) { FreeVec(b); b = 0; } Close(f); return b;
}
static int cut(char *b, LONG *n) { /* remove our block; returns blocks removed, -1 if its end is missing */
    char *s, *e; int k = 0;
    while ((s = strstr(b, BEG))) { if (!(e = strstr(s, END))) return -1; e += strlen(END); if (*e == '\n') e++; memmove(s, e, b + *n - e + 1); *n -= e - s; k++; }
    return k;
}
static int startup(const char *d) { /* d = drawer to add, or 0 to remove */
    LONG n = 0; char *b = slurp(US, &n); BPTR f; int k = 0, ok;
    if (!b && kind(US)) return fail("cannot read", US);
    if (b && (k = cut(b, &n)) < 0) { SetIoErr(0); return fail("the GCC block in S:User-Startup has no end line; please repair it by hand", 0); }
    if (!d && !k) { printf("S:User-Startup has no GCC block.\n"); return 0; }
    if (d && b && !k && !kind(BAK)) { if (!copyfile(US, BAK)) return fail("cannot write the backup", BAK); printf("Backup: %s\n", BAK); }
    if (!d && !n) { FreeVec(b); return DeleteFile(P(US)) ? 0 : fail("cannot delete", US); }
    /* write a new file first, so a full disk cannot damage the old one */
    if (!(f = Open(P(US ".new"), MODE_NEWFILE))) return fail("cannot write", US ".new");
    ok = !n || Write(f, b, n) == n;
    if (d) {
        if (n && b[n-1] != '\n') ok &= FPuts(f, P("\n")) != -1;
        ok &= FPrintf(f, P(BEG "\nIF EXISTS \"%s\"\n  Assign GCC: \"%s\"\n  Path GCC:bin ADD\nEndIF\n" END "\n"), (LONG)d, (LONG)d) > 0;
    }
    if (!Close(f)) ok = 0;
    if (b) FreeVec(b);
    if (!ok) { DeleteFile(P(US ".new")); return fail("cannot write", US ".new"); }
    if (kind(US) && !DeleteFile(P(US))) return fail("cannot replace", US);
    if (!Rename(P(US ".new"), P(US))) return fail("cannot rename S:User-Startup.new to", US);
    if (!d && kind(BAK)) DeleteFile(P(BAK));
    printf(d ? "Added the GCC block to S:User-Startup.\n" : "Removed the GCC block from S:User-Startup.\n"); return 0;
}

/* ---- uninstall: only what the list names ---- */
static int remove_(const char *d) {
    LONG n; char *b, *p, *q; int root, left = 0, gone = 0;
    join(path2, d, MANIFEST); if (!(b = slurp(path2, &n))) return fail("no GCC installed by Install-GCC in", d);
    root = b[0] == 'R';
    for (p = b; *p; p = q) { q = strchr(p, '\n'); if (!q) break; *q++ = 0;
        if (*p == 'F') { join(path, d, p + 2); if (DeleteFile(P(path))) gone++; else if (IoErr() != ERROR_OBJECT_NOT_FOUND && IoErr() != ERROR_DIR_NOT_FOUND) { printf("Could not delete %s\n", path); left++; } } }
    for (p = b + n - 1; p > b; p--) if (p[-1] == 0 && *p == 'D') { join(path, d, p + 2); if (!DeleteFile(P(path)) && IoErr() != ERROR_OBJECT_NOT_FOUND) { printf("Kept drawer %s (in use, or holds other files)\n", path); left++; } }
    FreeVec(b); printf("Deleted %d files.\n", gone);
    if (left) return 5;
    DeleteFile(P(path2));
    if (root && !DeleteFile(P(d))) { printf("Kept drawer %s (in use, or holds other files)\n", d); }
    return 0;
}

int main(int c, char **v) {
    struct Process *me = (struct Process *)FindTask(0); APTR ow = me->pr_WindowPtr; int r = 20;
    fib = (struct FileInfoBlock *)(((ULONG)fib_ + 3) & ~3UL);
    me->pr_WindowPtr = (APTR)-1; /* errors come back as text, not as requesters */
    if (c < 2) printf("Helper of Install-GCC\n");
    else if (!strcmp(v[1], "CPU")) r = cpu();
    else if (!strcmp(v[1], "MEM") && c == 4) r = mem(atol(v[2]), atol(v[3]));
    else if (!strcmp(v[1], "SPACE") && c == 4) r = space(v[2], atol(v[3]));
    else if (!strcmp(v[1], "LONGNAMES") && c == 3) r = longnames(v[2]);
    else if (!strcmp(v[1], "MAKEDIR") && c == 3) r = mkdir_(v[2]) ? 0 : fail("cannot create", v[2]);
    else if (!strcmp(v[1], "ASKDEST") && c == 4) r = ask(v[2], v[3]);
    else if (!strcmp(v[1], "SETDEST") && c == 4) r = setdest(v[2], v[3]);
    else if (!strcmp(v[1], "CHECKDEST") && c == 3) r = checkdest(v[2]);
    else if (!strcmp(v[1], "UNPACK") && c >= 4) r = unpack(v[2], v[3], c > 4 && !strcmp(v[4], "SKIPLONG"));
    else if (!strcmp(v[1], "ADDSTARTUP") && c == 3) r = startup(v[2]);
    else if (!strcmp(v[1], "DELSTARTUP")) r = startup(0);
    else if (!strcmp(v[1], "REMOVE") && c == 3) r = remove_(v[2]);
    else if (!strcmp(v[1], "SAME") && c == 4) r = same(v[2], v[3]);
    me->pr_WindowPtr = ow; return r;
}
