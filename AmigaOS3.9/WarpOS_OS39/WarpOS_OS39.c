/* WarpOS - the variables of the WarpOS PowerPC kernel (powerpc.library): ENV:powerpc/<name>, one plain-text file
 * per variable; page like SYS:Prefs/WarpOS 45.3 (29.1.2001). docs/warpos-spec-2026-11-24.md has the editor's
 * behaviour with its code offsets (T = code hunk, D = data hunk, B = bss).
 * warpos_parse/warpos_format are host-tested (defaults written as the editor writes them, files read back).
 *
 * Original bugs not copied (spec section 7): 1 Open... and Save As... ignore the requester (re-read / write
 * ENV:powerpc): here they read / write the variables of a chosen drawer; 2 write failures silent, the editor quits
 * anyway (reported here, the page stays); 3 a decimal value past 32 bits wraps before the range clamp (saturated
 * here); 4 the log-file gadgets give the CON: window specs to the file requester as a drawer, and cannot be typed
 * (here an editable string with a requester button).
 * Not carried over: the two pictures of the window (resource penmaps, D+0x6c4 and D+0x2dfc), the CLI
 * (EDIT/USE/SAVE/PUBSCREEN/USER) and the USER=ADVANCED|EXPERT tooltype that skips the warning; the warning page
 * itself is gone (user 24.11): the settings show at once.
 */
#include "kit.h"

#define CATALOG "Sys/prefs.catalog"          /* the editor takes its texts from it, numbers 24000-24028 */
#define EDITOR  "SYS:Prefs/WarpOS"

enum { WV_DEBUG, WV_SEGINFO, WV_CRASH, WV_ALERT, WV_MEMPROT, WV_NOPPC, WV_EARLYTERM, WV_GFXADDR, WV_FORCE,
       WV_TERMINATOR, WV_HIDEWARNING, WV_NOPATCH, WV_N };
enum { WT_DEC, WT_STR, WT_HEX };

typedef struct { const char *name; int type; u32 max; } WVar;

/* the writer's order (T+0x25de..0x267e) = the reader's (T+0x284a..0x292a); max = the reader's clamp */
static const WVar wv[WV_N] = {
    { "debug", WT_DEC, 3 }, { "seginfo", WT_DEC, 100 }, { "crashfile", WT_STR, 0 }, { "alertfile", WT_STR, 0 },
    { "memprot", WT_DEC, 1 }, { "noppc", WT_DEC, 1 }, { "earlyterm", WT_DEC, 1 }, { "gfxaddr", WT_HEX, 0 },
    { "force", WT_DEC, 1 }, { "terminator", WT_DEC, 2 }, { "hidewarning", WT_DEC, 1 }, { "nopatch", WT_DEC, 1 },
};

/* the settings (B+0x556, 0x228 bytes): numbers by variable, the two strings 255 chars + NUL */
typedef struct { u32 v[WV_N]; char s[2][256]; } WPrefs;

static int str_slot(int i) { return i == WV_CRASH ? 0 : 1; }

/* the defaults (D+0x268, copied at start T+0x29d6 and by Reset To Defaults T+0x2954) */
void warpos_defaults(WPrefs *w)
{
    memset(w, 0, sizeof *w);
    strcpy(w->s[0], "CON:0/20/680/500/WarpOS - PowerPC Exception/AUTO/CLOSE/WAIT/INACTIVE");
    strcpy(w->s[1], "CON:0/20/400/200/WarpOS - System Message/AUTO/CLOSE/WAIT/INACTIVE");
    w->v[WV_MEMPROT] = 1;                /* D+0x470 (memprot); D+0x474 noppc = 0 */
    w->v[WV_GFXADDR] = 0xe0000000UL;
    w->v[WV_TERMINATOR] = 2;
}

static int hexdigit(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* hex digits anywhere in the text, others skipped ('$' too), 32 bits kept (T+0x2344; the Hex: gadget T+0x1c80) */
static u32 parse_hex(const u8 *b, u32 len)
{
    u32 x = 0, i;
    for (i = 0; i < len; i++) { int d = hexdigit(b[i]); if (d >= 0) x = x << 4 | (u32)d; }
    return x;
}

/* one variable from its file; exists 0 = no file: 0 or "" (not the default, T+0x22e0/0x2344/0x23c8) */
void warpos_parse(WPrefs *w, int i, const u8 *b, u32 len, int exists)
{
    u32 k;
    if (!exists) len = 0;
    switch (wv[i].type) {
    case WT_DEC: {                       /* T+0x22e0: every decimal digit to EOF, others skipped, then min(x, max) */
        unsigned long long x = 0;
        for (k = 0; k < len; k++)
            if (b[k] >= '0' && b[k] <= '9') { x = x * 10 + (b[k] - '0'); if (x > 0xffffffffULL) x = 0x100000000ULL; }  /* bug 3 */
        w->v[i] = x > wv[i].max ? wv[i].max : (u32)x;
        break;
    }
    case WT_HEX: w->v[i] = parse_hex(b, len); break;
    default: {                           /* T+0x23c8: to the first LF, at most 1023 read, 255 kept (T+0x2886) */
        char *s = w->s[str_slot(i)];
        u32 n = 0;
        while (n < len && n < 1023 && b[n] != '\n') n++;
        if (n > 255) n = 255;
        memset(s, 0, 256);
        for (k = 0; k < n && b[k]; k++) s[k] = (char)b[k];    /* strncpy: a NUL in the file ends it */
        break;
    }
    }
}

/* the bytes of one file (T+0x2430 "%lu", T+0x2470 "$%lx", T+0x24aa FPuts): no line end. dos VFPrintf formats with
 * exec RawDoFmt, whose %lx gives UPPER-case digits (V4: "$E0000000"), so "%lX" here */
int warpos_format(const WPrefs *w, int i, char *out, int outlen)
{
    switch (wv[i].type) {
    case WT_DEC: return snprintf(out, outlen, "%lu", (unsigned long)w->v[i]);
    case WT_HEX: return snprintf(out, outlen, "$%lX", (unsigned long)w->v[i]);
    default: return snprintf(out, outlen, "%s", w->s[str_slot(i)]);
    }
}

const char *warpos_name(int i) { return i >= 0 && i < WV_N ? wv[i].name : NULL; }

#ifndef AP_NO_GUI
#define ENVDIR "ENV:powerpc"
#define ARCDIR "ENVARC:powerpc"

static WPrefs cur, snap;
static int built, quiet;
static Object *pages, *o_chk[WV_N], *o_debug, *o_term, *o_video, *o_hex, *o_str[2];

static void var_path(char *out, int len, const char *dir, int i)
{
    snprintf(out, len, "%s", dir);
    AddPart((STRPTR)out, (STRPTR)wv[i].name, len);
}

/* the reader (T+0x27fa): no drawer = nothing changes; else every variable, a missing file reads 0 or "" */
static int load_dir(WPrefs *w, const char *dir)
{
    BPTR l = Lock((STRPTR)dir, SHARED_LOCK);
    int i;
    if (!l) return 0;
    UnLock(l);
    for (i = 0; i < WV_N; i++) {
        char path[300];
        u8 *b = NULL;
        u32 len = 0;
        var_path(path, sizeof path, dir, i);
        if (io_load(path, &b, &len)) warpos_parse(w, i, b, len, 1);
        else warpos_parse(w, i, NULL, 0, 0);
        free(b);
    }
    return 1;
}

/* the writer (T+0x255c): the drawer made when missing, all twelve files (bug 2: a failure is reported) */
static const char *write_dir(const WPrefs *w, const char *dir)
{
    static char m[340];
    BPTR l = Lock((STRPTR)dir, SHARED_LOCK);
    int i;
    if (!l) l = CreateDir((STRPTR)dir);
    if (!l) { snprintf(m, sizeof m, "Cannot create %s.", dir); return m; }
    UnLock(l);
    for (i = 0; i < WV_N; i++) {
        char path[300], t[300];
        int n = warpos_format(w, i, t, sizeof t);
        BPTR f;
        LONG wr = -1;
        var_path(path, sizeof path, dir, i);
        if ((f = Open((STRPTR)path, MODE_NEWFILE)) != 0) { wr = Write(f, t, n); if (!Close(f)) wr = -1; }
        if (wr != n) { snprintf(m, sizeof m, "Cannot write %s.", path); return m; }
    }
    return NULL;
}

/* the gadgets from the settings (T+0x1ce4) */
static void show(void)
{
    static const int chk[] = { WV_MEMPROT, WV_NOPPC, WV_EARLYTERM, WV_HIDEWARNING, WV_NOPATCH, WV_SEGINFO };
    int k;
    quiet = 1;
    for (k = 0; k < (int)SIZEOF(chk); k++) nnset(o_chk[chk[k]], MUIA_Selected, cur.v[chk[k]] != 0);
    nnset(o_debug, MUIA_Cycle_Active, cur.v[WV_DEBUG]);
    nnset(o_term, MUIA_Cycle_Active, cur.v[WV_TERMINATOR]);
    nnset(o_video, MUIA_Cycle_Active, cur.v[WV_FORCE] ? 2 : cur.v[WV_GFXADDR] ? 1 : 0);
    if (!cur.v[WV_FORCE] && !cur.v[WV_GFXADDR]) nnset(o_hex, MUIA_Disabled, TRUE);     /* the text stays */
    else {
        char t[12];
        snprintf(t, sizeof t, "%08lX", (unsigned long)cur.v[WV_GFXADDR]);
        nnset(o_hex, MUIA_String_Contents, (ULONG)t);
        nnset(o_hex, MUIA_Disabled, FALSE);
    }
    nnset(o_str[0], MUIA_String_Contents, (ULONG)cur.s[0]);
    nnset(o_str[1], MUIA_String_Contents, (ULONG)cur.s[1]);
    quiet = 0;
}

static u32 hex_text(void)
{
    char *t = NULL;
    get(o_hex, MUIA_String_Contents, &t);
    return t ? parse_hex((const u8 *)t, (u32)strlen(t)) : 0;
}

enum { G_VIDEO = 100, G_HEX, G_HEXACK, G_DEBUG, G_TERM, G_STR0, G_STR1 };

/* the gadget handler (T+0x1f3c) */
HOOK(gad_func)
{
    int i = (int)args[0];
    LONG v = 0;
    (void)h;
    if (quiet) return 0;
    if (i < WV_N) {                      /* checkboxes: 1/0, Segment info 100/0 (T+0x2204) */
        get(o, MUIA_Selected, &v);
        cur.v[i] = v ? (i == WV_SEGINFO ? 100 : 1) : 0;
        return 0;
    }
    switch (i) {
    case G_DEBUG: get(o, MUIA_Cycle_Active, &v); cur.v[WV_DEBUG] = (u32)v; break;
    case G_TERM: get(o, MUIA_Cycle_Active, &v); cur.v[WV_TERMINATOR] = (u32)v; break;
    case G_VIDEO:                        /* T+0x2046 */
        get(o, MUIA_Cycle_Active, &v);
        if (v == 0) {
            cur.v[WV_FORCE] = cur.v[WV_GFXADDR] = 0;
            quiet = 1; set(o_hex, MUIA_Disabled, TRUE); quiet = 0;
        } else {
            cur.v[WV_FORCE] = v == 2;
            if (!cur.v[WV_GFXADDR]) {
                quiet = 1; set(o_hex, MUIA_Disabled, FALSE); quiet = 0;
                cur.v[WV_GFXADDR] = hex_text();
            }
        }
        break;
    case G_HEX: cur.v[WV_GFXADDR] = hex_text(); break;           /* T+0x2116 */
    case G_HEXACK: {                     /* the edit hook (T+0x2ae8): Return shows the value as %08lx */
        char t[12];
        cur.v[WV_GFXADDR] = hex_text();
        snprintf(t, sizeof t, "%08lX", (unsigned long)cur.v[WV_GFXADDR]);
        quiet = 1; nnset(o_hex, MUIA_String_Contents, (ULONG)t); quiet = 0;
        break;
    }
    case G_STR0: case G_STR1: {          /* T+0x2218/0x2274: 255 chars kept */
        char *t = NULL, *s = cur.s[i - G_STR0];
        get(o, MUIA_String_Contents, &t);
        memset(s, 0, 256);
        if (t) strncpy(s, t, 255);
        break;
    }
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static void watch(Object *o, ULONG attr, int i)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, i);
}

static Object *check(int i, const char *label)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    o_chk[i] = c;
    set(c, MUIA_CycleChain, 1);
    watch(c, MUIA_Selected, i);
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(0), End;
}

static Object *cyc(const char **e, int id, Object **o)
{
    *o = CycleObject, MUIA_Cycle_Entries, e, MUIA_CycleChain, 1, End;
    watch(*o, MUIA_Cycle_Active, id);
    return *o;
}

static Object *logfile(int k)
{
    Object *s = StringObject, StringFrame, MUIA_String_MaxLen, 256, MUIA_CycleChain, 1, End;
    o_str[k] = s;
    watch(s, MUIA_String_Contents, G_STR0 + k);
    return MUI_NewObject(MUIC_Popasl, MUIA_Popstring_String, (ULONG)s,
                         MUIA_Popstring_Button, (ULONG)MUI_MakeObject(MUIO_PopButton, MUII_PopFile), TAG_DONE);
}

/* powerpc.library in memory (T+0x26de: FindName on SysBase->LibList, under Forbid) */
static int ppc_running(void)
{
    struct Node *n;
    Forbid();
    n = FindName(&SysBase->LibList, (STRPTR)"powerpc.library");
    Permit();
    return n != NULL;
}

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(24000, "WarpOS Preferences"), (STRPTR)"OK", (STRPTR)"%s", (ULONG)t);
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    WPrefs w;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: {                            /* bug 1: the chosen drawer (or the drawer of the chosen file) */
        char dir[300];
        BPTR l;
        struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
        int isdir = 0;
        snprintf(dir, sizeof dir, "%s", path);
        if (fib && (l = Lock((STRPTR)dir, SHARED_LOCK)) != 0) {
            if (Examine(l, fib)) isdir = fib->fib_DirEntryType > 0;
            UnLock(l);
        }
        if (fib) FreeDosObject(DOS_FIB, fib);
        if (!isdir) *PathPart((STRPTR)dir) = 0;
        w = cur;
        if (!load_dir(&w, dir)) { say("No drawer of WarpOS variables there."); return 1; }
        cur = w;
        show();
        return 0;
    }
    case 1: {                            /* bug 1: the twelve files into the chosen drawer */
        const char *e = write_dir(&cur, path);
        if (e) { say(e); return 1; }
        return 0;
    }
    case 2: warpos_defaults(&cur); show(); return 0;
    case 3: load_dir(&cur, ARCDIR); show(); return 0;     /* T+0x297c: no ENVARC:powerpc = nothing changes */
    case 4: cur = snap; show(); return 0;                  /* T+0x298e: the values of start-up (or last write) */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p) { (void)p; return built && memcmp(&cur, &snap, sizeof cur); }

/* Save (T+0x26a8): ENVARC:powerpc, then ENV:powerpc. Use (T+0x26de): ENV:powerpc, but when powerpc.library is
 * in memory the editor's requester first: Save, Use or Cancel */
static const char *write_wp(Page *p, int archive)
{
    const char *e;
    (void)p;
    if (!built) return NULL;
    if (!archive && ppc_running()) {
        /* the catalog's text 24027, else UniPrefs' own words with the editor's information */
        LONG r = MUI_Request(app, win, 0, (STRPTR)TR(24000, "WarpOS Preferences"),
                             (STRPTR)TR(24028, "Save|Use|Cancel"), (STRPTR)"%s",
                             (ULONG)TR(24027, "WarpOS is running already, so 'Use' changes nothing now.\n"
                                              "Choose 'Save': the new settings then apply\n"
                                              "from the next reboot on."));
        if (r == 0) return "";           /* Cancel: nothing written, the window stays */
        if (r == 1) archive = 1;
    }
    if (archive && (e = write_dir(&cur, ARCDIR)) != NULL) return e;
    if ((e = write_dir(&cur, ENVDIR)) != NULL) return e;
    snap = cur;
    return NULL;
}

static Object *page(Page *p)
{
    static const char *dbg[5], *term[4], *video[4];
    int i;
    p->wintitle = TR(24000, "WarpOS Preferences");
    dbg[0] = TR(24011, "No Debugging"); dbg[1] = TR(24012, "Debuglevel 1");
    dbg[2] = TR(24013, "Debuglevel 2"); dbg[3] = TR(24014, "Debuglevel 3");
    term[0] = TR(24007, "Terminator Off"); term[1] = TR(24008, "Terminator 1"); term[2] = TR(24009, "Terminator 2");
    video[0] = TR(24021, "Ignore videoaddress"); video[1] = TR(24022, "Fallback to videoaddress");
    video[2] = TR(24023, "Always use videoaddress");

    /* start-up (T+0x11d8, 0x140a): the defaults, then ENV:powerpc only */
    warpos_defaults(&cur);
    load_dir(&cur, ENVDIR);
    snap = cur;
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;

    o_hex = StringObject, StringFrame, MUIA_String_MaxLen, 10, MUIA_String_Accept, "0123456789abcdefABCDEF",
        MUIA_CycleChain, 1, End;
    watch(o_hex, MUIA_String_Contents, G_HEX);
    watch(o_hex, MUIA_String_Acknowledge, G_HEXACK);

    /* the resource (D+0x44f6): its page 1, the settings; its page 0, the warning, is left out (user 24.11) */
    pages = VGroup,
        Child, HGroup,
            Child, VGroup,
                Child, VGroup, GroupFrameT(TR(24001, "General")),
                    Child, check(WV_MEMPROT, TR(24002, "Memory Protection")),
                    Child, check(WV_NOPPC, TR(24003, "No PPC")),
                    Child, check(WV_EARLYTERM, TR(24004, "Early Term")),
                    End,
                Child, VGroup, GroupFrameT(TR(24016, "Videoaddress")),
                    Child, cyc(video, G_VIDEO, &o_video),
                    Child, HGroup, Child, Label2(TR(24024, "Hex:")), Child, o_hex, End,
                    End,
                End,
            Child, VGroup,
                Child, VGroup, GroupFrameT(TR(24005, "PowerUp")),
                    Child, cyc(term, G_TERM, &o_term),
                    Child, check(WV_HIDEWARNING, TR(24006, "Hide Warning")),
                    Child, check(WV_NOPATCH, TR(24020, "No patch")),
                    End,
                Child, VGroup, GroupFrameT(TR(24010, "Debugging")),
                    Child, cyc(dbg, G_DEBUG, &o_debug),
                    Child, check(WV_SEGINFO, TR(24015, "Segment info")),
                    End,
                End,
            End,
        Child, ColGroup(2), GroupFrameT(TR(24017, "Logfiles")),
            Child, Label2(TR(24018, "Crash:")), Child, logfile(0),
            Child, Label2(TR(24019, "Alert:")), Child, logfile(1),
            End,
        Child, VSpace(0),
        End;
    built = pages != NULL;
    if (built) show();
    return pages;
}

static void ex(void) { built = 0; pages = NULL; }
#endif

static const Module mod = {
    .name = "WarpOS_OS39", .title = "WarpOS", .version = "0.7", .kind = MK_ACTION, .editor = EDITOR,
    .categories = AP_CATEGORY_OS39, .mflags = MF_NOICON,
    .page = PAGE(page), .wintitle = "WarpOS Preferences", .exit = EXIT(ex),
    .write = WRITE(write_wp),
};

AP_INFO_OS("Renaud Schweingruber",
        "WarpOS 45.3",
        "The variables of the WarpOS PowerPC kernel (ENV:powerpc/): debug level, crash and alert windows, memory protection and other options.",
           "AmigaOS 3.9")
AP_MODULE(mod, WarpOS_OS39, "0.7 (28.11.2026)")
