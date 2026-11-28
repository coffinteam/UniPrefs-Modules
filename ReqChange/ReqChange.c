/* ReqChange - ENV:ReqChange/ReqChange.prefs ("RCMP", 424 bytes, not IFF); page like the main window of
 * ReqChange 3.13 (2.4.97, Magnus Holmgren), its catalog reqchangeprefs.catalog by its numbers.
 * docs/reqchange-spec-2026-11-24.md has the editor's and reqchange.library 6.5's behaviour with code offsets.
 *
 * The original edits the running reqchange.library's prefs live (every gadget calls the library), and the
 * library itself reads and writes the file (LVO -90 load, -102 save). This module keeps the 400 bytes the
 * library keeps (flags, count, 7 requester records) and writes the file as the library does (rc_build);
 * after Use/Save it makes a library already in memory read the new ENV: file again (LVO -90). Patches
 * menu of the original = the "Patches" group here; Install.../Remove... are page menu items.
 *
 * Original bugs not copied (spec section 8): 1 About always says "installed" (tests a function address);
 * 2 offsets typed are cut to 16 bits unsigned (-5 -> 65531): the typed LONG is kept; 3 Default/offset
 * gadgets not refreshed while ghosted (stale values shown): always the record's values; 4 a non-RCMP or
 * too old file "loads" silently (no change, no message): refused with the library's own message; 5 a short
 * or broken file is applied up to the broken record (half old, half new): all or nothing; 6 records shorter
 * than 8/56 bytes take stale buffer bytes: refused; 7 a record of max length writes 2 bytes past the
 * library's buffer: the file is read in place; 8 Save goes on to ENVARC: and quits after a failed ENV:
 * write when "Quit" is picked: the first failure is reported and nothing else written.
 * The Lists window (Deny/Rexx/Except.prefs) is not ported: it stays in the original editor (XF_KEEP_EDITOR, spec 9).
 */
#include "kit.h"

#define RC_NT     7          /* requester types: File, Font, Screen mode, Palette, Text, String, Integer */
#define RC_RLEN   56         /* one requester record */
#define RC_ILEN   400        /* the library's copy: base+566 = flags, +570 count, +574 7 records (0x272c) */
#define RC_FLEN   424        /* the file: 8 header + (2 + 8) + 7 x (2 + 56) */

typedef struct { u8 img[RC_ILEN]; } RCPrefs;

/* record fields (library 0x253e/0x2854: attr 33-35 = +0/+4/+8, attr 0-4 = bits of +12, attr 32 = +16) */
#define R_MODE   0           /* LONG centre mode -2..4 (cycle index - 2, editor 0x16e0) */
#define R_LEFT   4           /* LONG offsets */
#define R_TOP    8
#define R_FLAGS  12          /* bit 0 Default height, 1 Default (offset), 2 Pop screen, 3 Backfill, 4 ARexx */
#define R_TA     16          /* struct TextAttr: ta_Name (a pointer into the library), YSize, Style, Flags */
#define R_NAME   24          /* the font name, 32 bytes (at most 29 characters copied, 0xe4c) */

static u32 rb32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static u16 rb16(const u8 *b) { return (u16)(b[0] << 8 | b[1]); }
static void rp32(u8 *b, u32 v) { b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }
static void rp16(u8 *b, u16 v) { b[0] = (u8)(v >> 8); b[1] = (u8)v; }

static u8 *rc_rec(RCPrefs *r, int t) { return r->img + 8 + RC_RLEN * t; }

/* Defaults (LVO -108, library 0x27ca): flags 0xef00000f, count 7, each record mode -2 (Normal), offsets 0,
 * flags 0x1f, empty font name; the TextAttr and the rest of the name buffer are left as they were */
void rc_defaults(RCPrefs *r)
{
    int t;
    rp32(r->img, 0xef00000f);
    rp32(r->img + 4, 7);
    for (t = 0; t < RC_NT; t++) {
        u8 *c = rc_rec(r, t);
        rp32(c + R_MODE, 0xfffffffe);
        rp32(c + R_TOP, 0);
        rp32(c + R_LEFT, 0);
        rp32(c + R_FLAGS, 31);
        c[R_NAME] = 0;
    }
}

/* the library's start (0x3b0 clears its base, 0x27ca defaults): what it has without a file */
void rc_fresh(RCPrefs *r)
{
    memset(r, 0, sizeof *r);
    rc_defaults(r);
}

/* a file into r (LVO -90, library 0x2636): 0 fine, -1 not RCMP, -2 version below 3, -3 short or broken
 * (the library's own codes, texts 1000-1003 of reqchangelib.catalog). Header 'RCMP', UWORD version (>= 3),
 * UWORD record room (the library reads records of up to max(room, 72) - 2 bytes); then 8 records, each
 * UWORD length + data: the first gives flags + count (8 bytes), the next 7 the requester records (56).
 * Bugs 4-7: nothing changes unless the whole file is good; records shorter than 8/56 refused. */
int rc_parse(RCPrefs *r, const u8 *b, u32 len)
{
    RCPrefs n = *r;
    u32 pos = 8, room;
    int k;
    if (len < 8) return -3;
    if (rb32(b) != PF_ID('R','C','M','P')) return -1;
    if (rb16(b + 4) < 3) return -2;
    room = rb16(b + 6);
    if (room < 72) room = 72;
    for (k = 0; k < 8; k++) {
        u32 rl, need = k ? RC_RLEN : 8;
        if (pos + 2 > len) return -3;
        rl = rb16(b + pos);
        if (rl > room - 2 || rl < need || pos + 2 + rl > len) return -3;
        memcpy(k ? rc_rec(&n, k - 1) : n.img, b + pos + 2, need);
        pos += 2 + rl;
    }
    *r = n;
    return 0;
}

/* the file as the library writes it (LVO -102, 0x272c: 0x16ae header 'RCMP' 3 72, 0x1658 length + data).
 * libbase: the address of a reqchange.library 6.5 in memory, whose ta_Name pointers (base + 598 + 56 * t,
 * set by 0x25cc and 0xe4c) the library would write; 0 keeps the bytes read */
void rc_build(const RCPrefs *r, u32 libbase, u8 *out)
{
    int t;
    memcpy(out, "RCMP", 4);
    rp16(out + 4, 3);
    rp16(out + 6, 72);
    rp16(out + 8, 8);
    memcpy(out + 10, r->img, 8);
    for (t = 0; t < RC_NT; t++) {
        u8 *o = out + 18 + (2 + RC_RLEN) * t;
        rp16(o, RC_RLEN);
        memcpy(o + 2, r->img + 8 + RC_RLEN * t, RC_RLEN);
        if (libbase) rp32(o + 2 + R_TA, libbase + 598 + RC_RLEN * (u32)t);
    }
}

/* the keyfile (editor 0x7726): KEYPATH (else L:) + ReqChange.key, read up to 768 bytes; registered when
 * at least 372 bytes, 'RCKF', UWORD +6 = length - 8, hash of bytes 12-367 (0x76b0) = LONG +8, sum of the
 * same bytes (0x76f2) = LONG +368, serial (+76) not 1010010. Only the ReqTools? patch item depends on it
 * (OffMenu 0x20aa) */
int rc_key_ok(const u8 *b, u32 n)
{
    u32 h = 0, s = 0, i;
    u16 w = 0;
    if (n < 372 || rb32(b) != PF_ID('R','C','K','F') || (s32)(short)rb16(b + 6) != (s32)n - 8) return 0;
    for (i = 12; i < 368; i++) {
        u32 t;
        h = (h << 4) + b[i];
        t = h & 0xf0000000u;
        if (t) { h ^= t >> 24; h ^= t; }
    }
    if (h != rb32(b + 8)) return 0;
    for (i = 12; i < 368; i++) {
        w = (u16)(w + b[i]);
        if (w > 255) w = (u16)(w - 255);
        s += w;
    }
    return s == rb32(b + 368) && rb32(b + 76) != 1010010;
}

#ifdef AP_NO_GUI
/* host tests: a file parsed and built again; the library's defaults built */
int rc_roundtrip(const u8 *b, u32 len, u32 libbase, u8 *out)
{
    RCPrefs r;
    int e;
    rc_fresh(&r);
    if ((e = rc_parse(&r, b, len)) != 0) return e;
    rc_build(&r, libbase, out);
    return 0;
}
void rc_build_defaults(u32 libbase, u8 *out)
{
    RCPrefs r;
    rc_fresh(&r);
    rc_build(&r, libbase, out);
}
#endif

#ifndef AP_NO_GUI
#define CATALOG "reqchangeprefs.catalog"
#define LIBCAT  "reqchangelib.catalog"
#define LIBNAME "reqchange.library"
#define ENVDIR  "Env:ReqChange"
#define ARCDIR  "EnvArc:ReqChange"
#define ENVFILE "Env:ReqChange/ReqChange.prefs"
#define ARCFILE "EnvArc:ReqChange/ReqChange.prefs"

static RCPrefs cur, start, snap;
static int built, quiet, type, registered;
static Object *c_g[9], *c_p[6], *cy_type, *cy_mode, *s_left, *s_top, *c_r[5], *t_font, *t_stat;
static char msg[400];

/* ---- reqchange.library 6.5 (LVOs from the editor's calls, library function table 0x5114) ---------------- */

static struct Library *lib_open(int load)      /* load 0: only one already in memory (nothing loaded) */
{
    struct Library *b;
    if (!load) {
        Forbid();
        b = (struct Library *)FindName(&SysBase->LibList, (STRPTR)LIBNAME);
        Permit();
        if (!b) return NULL;
    }
    return OpenLibrary((STRPTR)LIBNAME, 6);
}
static LONG lib_load(struct Library *b, const char *name)      /* -90 read a main prefs file (0x2636) */
{
    register LONG r __asm("d0");
    register const char *a0 __asm("a0") = name;
    register struct Library *a6 __asm("a6") = b;
    __asm volatile("jsr -90(a6)" : "=r"(r) : "r"(a0), "r"(a6) : "d1", "a1", "memory");
    return r;
}
static LONG lib_call0(struct Library *b, int which)            /* -36 install, -42 remove, -258 installed? */
{
    register LONG r __asm("d0");
    register struct Library *a6 __asm("a6") = b;
    if (which == 36) __asm volatile("jsr -36(a6)" : "=r"(r) : "r"(a6) : "d1", "a0", "a1", "memory");
    else if (which == 42) __asm volatile("jsr -42(a6)" : "=r"(r) : "r"(a6) : "d1", "a0", "a1", "memory");
    else { __asm volatile("jsr -258(a6)" : "=r"(r) : "r"(a6) : "d1", "a0", "a1", "memory"); r &= 0xff; }
    return r;
}
static LONG lib_stat(struct Library *b, LONG which)            /* -252: 0 = +162 + +166, 1 = +158 (0xe6a) */
{
    register LONG r __asm("d0") = which;
    register struct Library *a6 __asm("a6") = b;
    __asm volatile("jsr -252(a6)" : "+r"(r) : "r"(a6) : "d1", "a0", "a1", "memory");
    return r;
}
static void lib_setflag(struct Library *b, LONG bit, LONG on)  /* -114 one bit of the flags (0x281a) */
{
    register LONG d0 __asm("d0") = bit;
    register LONG d1 __asm("d1") = on;
    register struct Library *a6 __asm("a6") = b;
    __asm volatile("jsr -114(a6)" : "+r"(d0), "+r"(d1) : "r"(a6) : "a0", "a1", "memory");
}

/* the ta_Name pointers a 6.5 library in memory writes (rc_build); 0 = none, the bytes read kept */
static u32 lib_base(void)
{
    struct Library *b;
    u32 a = 0;
    Forbid();
    b = (struct Library *)FindName(&SysBase->LibList, (STRPTR)LIBNAME);
    if (b && b->lib_Version == 6 && b->lib_Revision == 5) a = (u32)b;
    Permit();
    return a;
}

/* ---- texts ------------------------------------------------------------------------------------------- */

/* a GadTools label without its '_' (MUI copies label texts; NULL empties the pool for a new page) */
static const char *nous(const char *s)
{
    static char pool[1600];
    static int used;
    char *d = pool + used, *o = d;
    int room = (int)sizeof pool - used;
    if (!s) { used = 0; return NULL; }
    if (room < 2) return s;
    for (; *s && room > 1; s++) if (*s != '_') { *o++ = *s; room--; }
    *o = 0;
    used += (int)(o - d) + 1;
    return d;
}

static const char *menu_text(LONG id, const char *def)          /* " \0Intuition?" catalog entries */
{
    char key[4];
    return cat_menu(CATALOG, id, def, key);
}

static LONG ask(const char *gads, const char *text)
{
    return MUI_Request(app, win, 0, (STRPTR)TR(210, "ReqChange request"), (STRPTR)gads, (STRPTR)"%s", (ULONG)text);
}
static void tell(const char *text) { ask(TR(7, " _Ok "), text); }

/* the library's error texts for its own codes, else dos.library's */
static void why(LONG code, char *buf, int len)
{
    static const char *const own[4] = { "invalid preferences file", "unknown version of preferences file",
                                        "wrong size of preferences file", "error in preferences file" };
    if (code <= -1 && code >= -4) snprintf(buf, len, "%s", cat_str(LIBCAT, 999 - code, own[-1 - code]));
    else if (!Fault(code, NULL, (STRPTR)buf, len)) snprintf(buf, len, TR(84, "DOS error %ld"), (long)code);
}

/* ---- files ------------------------------------------------------------------------------------------- */

/* Open..., Last Saved: the file into cur; 0 = done, else the message shown (0x24c4, text 112) */
static int load(const char *path, RCPrefs *r)
{
    u8 *b = NULL;
    u32 len = 0;
    LONG e;
    char w[100];
    if (!io_load(path, &b, &len)) e = IoErr() ? IoErr() : ERROR_OBJECT_NOT_FOUND;
    else e = rc_parse(r, b, len);
    free(b);
    if (!e) return 0;
    why(e, w, sizeof w);
    snprintf(msg, sizeof msg, TR(112, "Couldn't read prefs file\n\"%s\":\n%s!"), path, w);
    tell(msg);
    return 1;
}

/* the file written as the library writes it (0x272c): MODE_NEWFILE, deleted again when the write fails,
 * protection bits 2 (not executable) when done; NULL or the message (text 111) */
static const char *write_to(const char *path)
{
    u8 b[RC_FLEN];
    BPTR f;
    LONG n, e = 0;
    char w[100];
    rc_build(&cur, lib_base(), b);
    if (!(f = Open((STRPTR)path, MODE_NEWFILE))) e = IoErr();
    else {
        n = Write(f, b, RC_FLEN);
        if (n != RC_FLEN) e = IoErr() ? IoErr() : ERROR_DISK_FULL;
        if (!Close(f) && !e) e = IoErr();
        if (e) DeleteFile((STRPTR)path);
    }
    if (!e) { SetProtection((STRPTR)path, FIBF_EXECUTE); return NULL; }
    why(e, w, sizeof w);
    snprintf(msg, sizeof msg, TR(111, "Couldn't save prefs file\n\"%s\":\n%s!"), path, w);
    return msg;
}

/* the drawer, made when it is missing (0x2524: Lock, CreateDir on ERROR_OBJECT_NOT_FOUND only; text 113) */
static const char *need_dir(const char *dir)
{
    BPTR l = Lock((STRPTR)dir, SHARED_LOCK);
    char w[100];
    if (!l && IoErr() == ERROR_OBJECT_NOT_FOUND) l = CreateDir((STRPTR)dir);
    if (l) { UnLock(l); return NULL; }
    why(IoErr(), w, sizeof w);
    snprintf(msg, sizeof msg, TR(113, "Couldn't create drawer\n\"%s\":\n%s!"), dir, w);
    return msg;
}

/* ---- the page ---------------------------------------------------------------------------------------- */

/* the main window's flag gadgets: bits of the flags (editor 0x15ea-0x16c8, refresh 0x213e) */
static const int g_bit[9] = { 26, 25, 27, 28, 29, 23, 30, 31, -1 };
/* the Patches menu: Active? 24, Intuition? 0, ASL? 3, ARP? 2, REQ? 1, ReqTools? 4 (0x1dd0-0x1e5c) */
static const int p_bit[6] = { 24, 0, 3, 2, 1, 4 };

static int flag(int bit) { return (int)(rb32(cur.img) >> bit & 1); }
static void set_flag(int bit, int on)
{
    u32 f = rb32(cur.img);
    if (on) f |= 1u << bit; else f &= ~(1u << bit);
    rp32(cur.img, f);
}

/* the status of the patches: "installed" (211/212) and the two counters, with the last two lines of the
 * About text (215); the editor prints Stats(1) on the first and Stats(0) on the second (0x1c0a, 0x1f0e) */
static void show_status(void)
{
    static char st[240];
    struct Library *b = lib_open(0);
    LONG inst = 0, s0 = 0, s1 = 0;
    const char *a = TR(215, "\nActive patches: %ld\nAllocated requesters: %ld"), *q1, *q2;
    char f1[64], f2[64];
    int n;
    if (b) { inst = lib_call0(b, 258); s0 = lib_stat(b, 0); s1 = lib_stat(b, 1); CloseLibrary(b); }
    q2 = strrchr(a, '\n');
    for (q1 = q2; q1 && q1 > a && q1[-1] != '\n'; q1--) ;
    if (!q2 || q1 == q2) { a = "\nActive patches: %ld\nAllocated requesters: %ld"; q2 = strrchr(a, '\n'); q1 = a + 1; }
    snprintf(f1, sizeof f1, "%.*s", (int)(q2 - q1), q1);
    snprintf(f2, sizeof f2, "%s", q2 + 1);
    n = snprintf(st, sizeof st, "%s\n", inst ? TR(212, "The patches are installed") : TR(211, "The patches are not installed"));
    n += snprintf(st + n, sizeof st - n, f1, (long)s1);
    n += snprintf(st + n, sizeof st - n, "\n");
    snprintf(st + n, sizeof st - n, f2, (long)s0);
    if (t_stat) set(t_stat, MUIA_Text_Contents, (ULONG)st);
}

static void show_type(void)               /* 0x2238 and 0x23aa, bug 3: values shown also while ghosted */
{
    u8 *c = rc_rec(&cur, type);
    LONG mode = (LONG)rb32(c + R_MODE);
    u32 rf = rb32(c + R_FLAGS);
    int topleft = mode == 3 || mode == 4, off_gh = !topleft || (rf & 2);
    char t[16];
    static char ft[48];
    quiet = 1;
    nnset(cy_type, MUIA_Cycle_Active, type);
    nnset(cy_mode, MUIA_Cycle_Active, mode < -2 ? 0 : mode > 4 ? 6 : mode + 2);
    snprintf(t, sizeof t, "%ld", (long)(LONG)rb32(c + R_LEFT)); nnset(s_left, MUIA_String_Contents, (ULONG)t);
    snprintf(t, sizeof t, "%ld", (long)(LONG)rb32(c + R_TOP)); nnset(s_top, MUIA_String_Contents, (ULONG)t);
    set(s_left, MUIA_Disabled, off_gh);
    set(s_top, MUIA_Disabled, off_gh);
    nnset(c_r[0], MUIA_Selected, (rf >> 1) & 1);           /* Default: only for the Top left modes */
    set(c_r[0], MUIA_Disabled, !topleft);
    nnset(c_r[1], MUIA_Selected, type <= 2 && (rf & 1));   /* Default height: File, Font, Screen mode */
    set(c_r[1], MUIA_Disabled, type > 2);
    nnset(c_r[2], MUIA_Selected, (rf >> 2) & 1);
    nnset(c_r[3], MUIA_Selected, (type == 5 || type == 6) && (rf & 8));   /* Backfill: String, Integer */
    set(c_r[3], MUIA_Disabled, type != 5 && type != 6);
    nnset(c_r[4], MUIA_Selected, (rf >> 4) & 1);
    ft[0] = 0;                             /* "%s %d" name, size (0x246e, LVO -264) */
    if (c[R_NAME]) snprintf(ft, sizeof ft, "%.31s %d", (char *)c + R_NAME, (int)(short)rb16(c + R_TA + 4));
    set(t_font, MUIA_Text_Contents, (ULONG)ft);
    quiet = 0;
}

static void show_all(void)                /* 0x213e + 0x1f94 */
{
    int i;
    quiet = 1;
    for (i = 0; i < 8; i++) nnset(c_g[i], MUIA_Selected, flag(g_bit[i]));
    for (i = 0; i < 6; i++) nnset(c_p[i], MUIA_Selected, flag(p_bit[i]));
    set(c_p[5], MUIA_Disabled, !registered);
    /* Remove shortcuts: only with the ReqTools patch, shown unchecked without (0x20dc) */
    set(c_g[5], MUIA_Disabled, !flag(4));
    if (!flag(4)) nnset(c_g[5], MUIA_Selected, FALSE);
    quiet = 0;
    show_type();
}

enum { G_FLAG = 0, G_PATCH = 10, G_TYPE = 20, G_MODE, G_LEFT, G_TOP, G_REC = 30, G_FONT = 40 };

static LONG num(Object *o)
{
    LONG v = 0, neg = 0;
    const char *s = NULL;
    get(o, MUIA_String_Contents, &s);
    if (!s) return 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return neg ? -v : v;
}

static void font_req(void)                /* Font... (0x17f2): the requester on the current font, attr 32 */
{
    u8 *c = rc_rec(&cur, type);
    struct FontRequester *fr;
    char init[32];
    snprintf(init, sizeof init, "%.31s", (char *)c + R_NAME);
    fr = MUI_AllocAslRequestTags(ASL_FontRequest, ASLFO_TitleText, (ULONG)TR(214, "Select a font"),
                                 ASLFO_DoStyle, TRUE, init[0] ? ASLFO_InitialName : TAG_IGNORE, (ULONG)init,
                                 init[0] ? ASLFO_InitialSize : TAG_IGNORE, (ULONG)rb16(c + R_TA + 4),
                                 init[0] ? ASLFO_InitialStyle : TAG_IGNORE, (ULONG)c[R_TA + 6], TAG_DONE);
    if (!fr) return;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFO_Window, (ULONG)_window(win), TAG_DONE) && fr->fo_Attr.ta_Name) {
        const char *n = (const char *)fr->fo_Attr.ta_Name;
        int i;
        rp16(c + R_TA + 4, fr->fo_Attr.ta_YSize);       /* 0xe4c: YSize, Style, Flags, then the name */
        c[R_TA + 6] = fr->fo_Attr.ta_Style;
        c[R_TA + 7] = fr->fo_Attr.ta_Flags;
        for (i = 0; i < 29 && n[i]; i++) c[R_NAME + i] = (u8)n[i];
        c[R_NAME + i] = 0;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    show_type();
}

HOOK(gad_func)
{
    int g = (int)args[0];
    u8 *c = rc_rec(&cur, type);
    LONG v = 0;
    (void)h;
    if (quiet) return 0;
    if (g < G_PATCH) { get(o, MUIA_Selected, &v); set_flag(g_bit[g], v != 0); return 0; }
    if (g < G_TYPE) {
        get(o, MUIA_Selected, &v);
        set_flag(p_bit[g - G_PATCH], v != 0);
        if (g == G_PATCH + 5) show_all();                     /* Remove shortcuts follows (0x1e72) */
        return 0;
    }
    if (g >= G_REC && g < G_REC + 5) {
        static const int rbit[5] = { 1, 0, 2, 3, 4 };         /* Default, Default height, Pop, Backfill, ARexx */
        u32 rf = rb32(c + R_FLAGS);
        get(o, MUIA_Selected, &v);
        if (v) rf |= 1u << rbit[g - G_REC]; else rf &= ~(1u << rbit[g - G_REC]);
        rp32(c + R_FLAGS, rf);
        if (g == G_REC) show_type();                          /* 0x174e -> 0x23aa */
        return 0;
    }
    switch (g) {
    case G_TYPE: get(o, MUIA_Cycle_Active, &v); if (v != type) { type = (int)v; show_type(); } break;
    case G_MODE: get(o, MUIA_Cycle_Active, &v); rp32(c + R_MODE, (u32)(v - 2)); show_type(); break;
    case G_LEFT: rp32(c + R_LEFT, (u32)num(o)); break;        /* bug 2: the whole LONG */
    case G_TOP: rp32(c + R_TOP, (u32)num(o)); break;
    case G_FONT: font_req(); break;
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

/* Install... (0x1e90): the library loaded if needed, asked, LVO -36; "installed" when it is */
HOOK(inst_func)
{
    struct Library *b = lib_open(1);
    (void)h; (void)o; (void)args;
    if (!b) {
        snprintf(msg, sizeof msg, TR(1, "Couldn't open %s\nversion %ld or higher!"), LIBNAME, 6L);
        tell(msg);
        return 0;
    }
    if (!lib_call0(b, 258)) { if (ask(TR(8, "_Yes| _No "), TR(213, "Really install the patches?"))) lib_call0(b, 36); }
    else tell(TR(212, "The patches are installed"));
    CloseLibrary(b);
    show_status();
    return 0;
}
HOOKDEF(inst_hook, inst_func);

/* Remove... (0x1ed2): asked, LVO -42 until it works; when it fails, Yes clears Intuition, ASL, ARP and REQ
 * in the library (LVO -114, as the editor: ReqTools? is left, spec OPEN 3) and on the page, Try again
 * repeats, No stops */
HOOK(rem_func)
{
    struct Library *b = lib_open(0);
    LONG r = 2;
    (void)h; (void)o; (void)args;
    if (!b || !lib_call0(b, 258)) {
        if (b) CloseLibrary(b);
        tell(TR(211, "The patches are not installed"));
        return 0;
    }
    if (ask(TR(8, "_Yes| _No "), TR(4, "Do you really want\nto remove the patches?"))) {
        while (r == 2) {
            if (!lib_call0(b, 42)) break;
            snprintf(msg, sizeof msg, TR(3, "Couldn't remove patches!\n\nActive patches: %ld.\nAllocated requesters: %ld.\n\n"
                     "Should I inactivate all patches?"), (long)lib_stat(b, 1), (long)lib_stat(b, 0));
            r = ask(TR(5, "_Yes|_Try again| _No "), msg);
            if (r == 1) {
                static const int bits[4] = { 0, 3, 2, 1 };
                int i;
                for (i = 0; i < 4; i++) { lib_setflag(b, bits[i], 0); set_flag(bits[i], 0); }
                show_all();
            }
        }
    }
    CloseLibrary(b);
    show_status();
    return 0;
}
HOOKDEF(rem_hook, rem_func);

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    RCPrefs t = cur;
    const char *m;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: if (!load(path, &t)) { cur = t; show_all(); } return 0;            /* Open... (0x198c) */
    case 1: if ((m = write_to(path)) != NULL) { tell(m); return 1; } return 0;   /* Save As... (0x1a50) */
    case 2: rc_defaults(&cur); show_all(); return 0;                           /* Defaults (0x1d80) */
    case 3: if (!load(ARCFILE, &t)) { cur = t; show_all(); } return 0;         /* Last saved (0x1d9c) */
    case 4: cur = start; show_all(); return 0;                                 /* Restore (0x1db4, LVO -96) */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p) { (void)p; return built && memcmp(&cur, &snap, sizeof cur) != 0; }

/* Use (0x192a): Env:ReqChange then its file; Save (0x18ce): the same, then EnvArc:ReqChange and its file;
 * a reqchange.library in memory reads the new Env: file (LVO -90; the original changed it live) */
static const char *write_rc(Page *p, int archive)
{
    const char *m;
    struct Library *b;
    if (!built || (!p->shown && !pending(p))) return NULL;
    if ((m = need_dir(ENVDIR)) || (m = write_to(ENVFILE))) return m;
    if (archive && ((m = need_dir(ARCDIR)) || (m = write_to(ARCFILE)))) return m;
    snap = cur;
    if ((b = lib_open(0)) != NULL) {
        LONG e = lib_load(b, ENVFILE);
        CloseLibrary(b);
        if (e) {
            char w[100];
            why(e, w, sizeof w);
            snprintf(msg, sizeof msg, TR(112, "Couldn't read prefs file\n\"%s\":\n%s!"), ENVFILE, w);
            return msg;
        }
    }
    return NULL;
}

static void watch(Object *o, ULONG attr, int g)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
}

static Object *check(const char *label, int g, Object **out)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    *out = c;
    set(c, MUIA_CycleChain, 1);
    watch(c, MUIA_Selected, g);
    return HGroup, Child, c, Child, LLabel1(nous(label)), Child, HSpace(0), End;
}

static Object *title(const char *t)
{
    static char keep[6][64];
    static int k;
    char *b = keep[k++ % 6];
    snprintf(b, 64, "\33b%s", t);
    return TextObject, MUIA_Text_Contents, (ULONG)b, End;
}

static Object *offset(int g)
{
    Object *s = StringObject, StringFrame, MUIA_String_MaxLen, 11, MUIA_String_Accept, (ULONG)"-0123456789",
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
    watch(s, MUIA_String_Contents, g);
    return s;
}

/* keyfile: KEYPATH, else L: (0x7726) */
static int key_check(void)
{
    char path[256];
    u8 *b;
    BPTR f;
    LONG n;
    int ok = 0;
    if (GetVar((STRPTR)"KEYPATH", (STRPTR)path, sizeof path, 0) == -1) strcpy(path, "L:");
    if (!AddPart((STRPTR)path, (STRPTR)"ReqChange.key", sizeof path)) return 0;
    if (!(f = Open((STRPTR)path, MODE_OLDFILE))) return 0;
    if ((b = malloc(768)) != NULL) {
        n = Read(f, b, 768);
        ok = n > 0 && rc_key_ok(b, (u32)n);
        free(b);
    }
    Close(f);
    return ok;
}

static Object *page(Page *p)
{
    static const char *types[8], *modes[8];
    static const LONG type_id[] = { 156, 157, 159, 158, 160, 161, 162, 0 },
                      mode_id[] = { 164, 165, 166, 167, 168, 169, 170, 0 };
    static const LONG g_id[8] = { 135, 136, 137, 138, 140, 249, 141, 143 };
    static const char *const g_def[8] = { "ASL _font requester", "ASL scr_een mode requester", "Assign_Wedge",
        "AR_Q mode", "_Keyboard shortcuts", "Remo_ve shortcuts", "Center _text", "_Buffer filelist" };
    static const LONG p_id[6] = { 248, 199, 200, 201, 202, 242 };
    static const char *const p_def[6] = { "Active?", "Intuition?", "ASL?", "ARP?", "REQ?", "ReqTools?" };
    static const LONG r_id[5] = { 147, 148, 149, 150, 151 };
    static const char *const r_def[5] = { "_Default", "Default _height", "_Pop screen", "Backfi_ll requester",
                                          "ARe_xx messages" };
    static char ikey[4], rkey[4];
    Object *gf[8], *gp[6], *gr[5], *b_font;
    u8 *b = NULL;
    u32 len = 0;
    int i;
    p->wintitle = TR(216, "ReqChange preferences");
    nous(NULL);
    types[0] = "File"; types[1] = "Font"; types[2] = "Screen mode"; types[3] = "Palette"; types[4] = "Text";
    types[5] = "String"; types[6] = "Integer"; types[7] = NULL;
    modes[0] = "Normal"; modes[1] = "Default"; modes[2] = "Pointer"; modes[3] = "Center in window";
    modes[4] = "Center on screen"; modes[5] = "Top left of window"; modes[6] = "Top left of screen"; modes[7] = NULL;
    TRL(types, type_id); TRL(modes, mode_id);

    /* start: what the library has = Env:ReqChange/ReqChange.prefs, else its defaults (library 0x348) */
    rc_fresh(&cur);
    if (io_load(ENVFILE, &b, &len) && rc_parse(&cur, b, len) != 0) rc_fresh(&cur);
    free(b);
    start = snap = cur;
    type = 0;
    registered = key_check();

    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->menu[0].label = cat_menu(CATALOG, 204, "Install...", ikey);
    p->menu[0].key = NULL;
    p->menu[0].hook = &inst_hook;
    p->menu[1].label = cat_menu(CATALOG, 205, "Remove...", rkey);
    p->menu[1].key = NULL;
    p->menu[1].hook = &rem_hook;

    for (i = 0; i < 8; i++) gf[i] = check(TR(g_id[i], g_def[i]), G_FLAG + i, &c_g[i]);
    for (i = 0; i < 6; i++) gp[i] = check(menu_text(p_id[i], p_def[i]), G_PATCH + i, &c_p[i]);
    for (i = 0; i < 5; i++) gr[i] = check(TR(r_id[i], r_def[i]), G_REC + i, &c_r[i]);
    cy_type = CycleObject, MUIA_Cycle_Entries, types, MUIA_CycleChain, 1, End;
    watch(cy_type, MUIA_Cycle_Active, G_TYPE);
    cy_mode = CycleObject, MUIA_Cycle_Entries, modes, MUIA_CycleChain, 1, End;
    watch(cy_mode, MUIA_Cycle_Active, G_MODE);
    s_left = offset(G_LEFT);
    s_top = offset(G_TOP);
    b_font = SimpleButton(nous(TR(152, "Fo_nt...")));
    DoMethod(b_font, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, G_FONT);
    t_font = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    t_stat = TextObject, End;

    {
        Object *g = HGroup,
            Child, VGroup,
                Child, title(TR(134, "Patch flags")),
                Child, gf[0], Child, gf[1], Child, gf[2], Child, gf[3],
                Child, title(TR(139, "Text requester flags")),
                Child, gf[4], Child, gf[5], Child, gf[6],
                Child, title(TR(142, "File requester flags")),
                Child, gf[7],
                Child, title(TR(198, "Patches")),
                Child, gp[0], Child, gp[1], Child, gp[2], Child, gp[3], Child, gp[4], Child, gp[5],
                Child, t_stat,
                Child, VSpace(0),
                End,
            Child, VGroup,
                Child, ColGroup(2),
                    Child, Label1(nous(TR(144, "_Requester type:"))), Child, cy_type,
                    End,
                Child, VGroup, TextFrame, MUIA_Background, MUII_GroupBack,
                    Child, ColGroup(2),
                        Child, Label1(nous(TR(145, "Center _mode:"))), Child, cy_mode,
                        Child, Label2(nous(TR(146, "_Offset:"))), Child, HGroup, Child, s_left, Child, s_top, End,
                        End,
                    Child, gr[0], Child, gr[1], Child, gr[2], Child, gr[3], Child, gr[4],
                    Child, HGroup, Child, b_font, Child, t_font, End,
                    End,
                Child, VSpace(0),
                End,
            End;
        built = g != NULL;
        if (built) { show_all(); show_status(); }
        return g;
    }
}

static void after(Page *p)
{
    (void)p;
    if (built) { show_all(); show_status(); }
}

static void ex(void)
{
    built = 0;
    t_stat = t_font = NULL;
}

#endif

static const Module mod = {
    .name = "ReqChange", .title = "ReqChange", .version = "0.5", .kind = MK_ACTION, .editor = "SYS:Prefs/ReqChange",
    .categories = AP_CATEGORY_LOOK, .mflags = MF_EXT, .xflags = XF_KEEP_EDITOR,   /* the Lists window */
    .page = PAGE(page), .wintitle = "ReqChange preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_rc),
};

AP_INFO("Renaud Schweingruber",
        "ReqChange 3.13 (Magnus Holmgren)",
        "Settings of reqchange.library (ENV:ReqChange/ReqChange.prefs): which system requesters it replaces and how. The Deny, Rexx and Except lists stay in the original editor.")
AP_MODULE(mod, ReqChange, "0.5 (28.11.2026)")
