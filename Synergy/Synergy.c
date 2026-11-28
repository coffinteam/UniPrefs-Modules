/* Synergy - ENV:synergy.conf / ENVARC:synergy.conf (key=value text); page like the settings group of
 * asynergyc 1.3 (Renaud Schweingruber), installed as SYS:Prefs/Network/Synergy (1.1 until 24.11: its Save wrote
 * debug/autoconnect/hidepointer as 0 through amiga.lib's sprintf, fixed in 1.3; the file format of 1.3 adds
 * usekeymap, pointerpos and maclayout, set by hand or CLI only, kept as read, and priority 20 by default).
 * docs/synergy-spec-2026-11-28.md has the program's behaviour, from the 1.3 sources (asynergyc-1.3-src.zip; the
 * installed binary is byte-identical to the one of the 1.3 package; 1.3's Config.cpp compiled on the PC gives the
 * same files as this reader and writer on 2000 random inputs).
 *
 * The reader and the writer below are asynergyc's own (Config.cpp: applyLine, loadFrom, saveTo, configSetOS,
 * configCheckPort), reused by the author's leave, rewritten in C.
 *
 * The editor is also the client itself (connect, event log, commodity): only the settings are here. The client
 * reads the file once, when it starts (synergyc.cpp main: configLoad); nothing is sent to a running client.
 *
 * Original bugs not copied (spec section 6): 1 the task priority is not range-checked and SetTaskPri() takes it
 * as a BYTE (refused here outside -128..127); 2 short writes and a failed Close() not detected (checked here);
 * 3 a failed Save only logged in the client's event log (shown in a requester here).
 */
#include "kit.h"

#define SYN_ENV    "ENV:synergy.conf"
#define SYN_ARC    "ENVARC:synergy.conf"
#define SYN_PORT   24800L               /* compat.h SYNERGY_PORT */
#define SYN_MAX    4096                 /* Config.cpp CONFIG_MAX_SIZE: the client reads no more */
#define SYN_HOST   128                  /* Config.hpp CONFIG_HOST_LEN */
#define SYN_OS     16
#define SYN_SCREEN 64

typedef struct {
    char host[SYN_HOST], os[SYN_OS], screen[SYN_SCREEN];
    long port, priority, keymap, maclayout;
    int debug, hide, autoc, ptrpos;
} SynCfg;

/* configDefaults */
void syn_defaults(SynCfg *c)
{
    memset(c, 0, sizeof *c);
    strcpy(c->os, "windows");
    c->port = SYN_PORT;
    c->priority = 20;                   /* 1.3 */
    c->hide = 1;
    c->keymap = 2;                      /* 1.3: 0 off, 1 accents only, 2 all */
    c->maclayout = 1;                   /* 1.3: 0 none, 1 Spanish ISO */
    c->autoc = 1;
}

/* configMacLayout (1.3): "es"/"ES" 1, "none"/"NONE" 0, anything else keeps the value */
static long syn_maclayout(const char *v, long fallback)
{
    if (!strcmp(v, "es") || !strcmp(v, "ES")) return 1;
    if (!strcmp(v, "none") || !strcmp(v, "NONE")) return 0;
    return fallback;
}

/* configCheckPort: out of range = the default, not refused (the client's own choice) */
long syn_check_port(long port) { return port < 1 || port > 65535 ? SYN_PORT : port; }

/* configSetOS: exactly "linux" or "mac", anything else windows */
static void syn_set_os(SynCfg *c, const char *os)
{
    strcpy(c->os, !strcmp(os, "linux") ? "linux" : !strcmp(os, "mac") ? "mac" : "windows");
}


static void copy_field(char *d, long size, const char *s)
{
    long i = 0;
    while (s[i] && i < size - 1) { d[i] = s[i]; i++; }
    d[i] = 0;
}

/* parseNumber: blanks, '-', digits; the rest ignored, no range (32-bit wrap as on the 68k) */
static long parse_number(const char *t)
{
    unsigned int v = 0;                         /* 32 bits on the 68k and on the test host */
    int neg = 0;
    while (*t == ' ' || *t == '\t') t++;
    if (*t == '-') { neg = 1; t++; }
    while (*t >= '0' && *t <= '9') v = v * 10 + (unsigned int)(*t++ - '0');
    if (neg) v = 0u - v;
    return (long)(int)v;
}

/* parseBool: exactly "1", "yes", "true", "on" */
static int parse_bool(const char *t)
{
    return !strcmp(t, "1") || !strcmp(t, "yes") || !strcmp(t, "true") || !strcmp(t, "on");
}

/* applyLine */
static void syn_line(SynCfg *c, char *l)
{
    char *v;
    long e = (long)strlen(l);
    while (e > 0 && (l[e - 1] == ' ' || l[e - 1] == '\t' || l[e - 1] == '\r')) l[--e] = 0;
    while (*l == ' ' || *l == '\t') l++;
    if (!*l || *l == '#' || *l == ';' || !(v = strchr(l, '='))) return;
    *v++ = 0;
    while (*v == ' ' || *v == '\t') v++;
    e = (long)strlen(l);
    while (e > 0 && (l[e - 1] == ' ' || l[e - 1] == '\t')) l[--e] = 0;
    if (!strcmp(l, "host")) copy_field(c->host, SYN_HOST, v);
    else if (!strcmp(l, "os")) syn_set_os(c, v);
    else if (!strcmp(l, "screen")) copy_field(c->screen, SYN_SCREEN, v);
    else if (!strcmp(l, "port")) c->port = parse_number(v);
    else if (!strcmp(l, "priority")) c->priority = parse_number(v);
    else if (!strcmp(l, "debug")) c->debug = parse_bool(v);
    else if (!strcmp(l, "autoconnect")) c->autoc = parse_bool(v);
    else if (!strcmp(l, "hidepointer")) c->hide = parse_bool(v);
    else if (!strcmp(l, "usekeymap")) c->keymap = parse_number(v);
    else if (!strcmp(l, "pointerpos")) c->ptrpos = parse_bool(v);
    else if (!strcmp(l, "maclayout")) c->maclayout = syn_maclayout(v, c->maclayout);
}

/* loadFrom on bytes already read: the first 4096 only, lines end at '\n' or NUL; 0 = nothing read (an empty
 * file counts as missing, as Read() <= 0 there) */
int syn_parse(SynCfg *c, const u8 *b, u32 len)
{
    char *buf;
    u32 i, start = 0;
    if (!len) return 0;
    if (len > SYN_MAX) len = SYN_MAX;
    if (!(buf = malloc(len + 1))) return 0;
    memcpy(buf, b, len);
    buf[len] = 0;
    for (i = 0; i <= len; i++) {
        if (buf[i] != '\n' && buf[i] != 0) continue;
        buf[i] = 0;
        syn_line(c, buf + start);
        start = i + 1;
    }
    free(buf);
    return 1;
}

/* saveTo: the whole file, always in this order */
u8 *syn_build(const SynCfg *c, u32 *len)
{
    char *b = malloc(600);
    int n;
    if (!b) return NULL;
    n = snprintf(b, 600, "# asynergyc settings\nhost=%s\nos=%s\nscreen=%s\nport=%ld\npriority=%ld\ndebug=%d\n"
                 "autoconnect=%d\nhidepointer=%d\nusekeymap=%ld\npointerpos=%d\nmaclayout=%s\n", c->host, c->os,
                 c->screen, c->port, c->priority, c->debug ? 1 : 0, c->autoc ? 1 : 0, c->hide ? 1 : 0, c->keymap,
                 c->ptrpos ? 1 : 0, c->maclayout == 1 ? "es" : "none");
    *len = (u32)n;
    return (u8 *)b;
}

#ifdef AP_NO_GUI
/* host test: one file read on top of the defaults (0 = counted as missing), then written as the client's
 * Save writes it (the port passed through configCheckPort as Gui::readSettings does) */
u8 *syn_rebuild(const u8 *b, u32 len, u32 *olen, int *read)
{
    static SynCfg c;
    syn_defaults(&c);
    *read = syn_parse(&c, b, len);
    c.port = syn_check_port(c.port);
    return syn_build(&c, olen);
}
#endif

#ifndef AP_NO_GUI
#define SYN_PROG "SYS:Prefs/Network/Synergy"

static SynCfg cur, snap, start;

/* configOSIndex: the cycle entry */
static int syn_os_index(const SynCfg *c) { return !strcmp(c->os, "linux") ? 1 : !strcmp(c->os, "mac") ? 2 : 0; }
static int built;
static Object *s_host, *c_os, *s_port, *s_screen, *s_pri, *k_debug, *k_auto, *k_hide;
static const char *os_names[] = { "Windows", "Linux", "Mac", NULL };   /* Gui.cpp osEntries */

/* a file on top of the defaults (configLoad reads ENV, else ENVARC) */
static int load(SynCfg *c, const char *path)
{
    u8 *b = NULL;
    u32 len = 0;
    int r = 0;
    if (io_load(path, &b, &len)) r = syn_parse(c, b, len);
    free(b);
    return r;
}

static void load_start(SynCfg *c)
{
    syn_defaults(c);
    if (!load(c, SYN_ENV)) load(c, SYN_ARC);
}

/* Gui::writeSettings */
static void show(void)
{
    nnset(s_host, MUIA_String_Contents, (ULONG)cur.host);
    nnset(s_screen, MUIA_String_Contents, (ULONG)cur.screen);
    nnset(c_os, MUIA_Cycle_Active, syn_os_index(&cur));
    nnset(s_port, MUIA_String_Integer, cur.port);
    nnset(s_pri, MUIA_String_Integer, cur.priority);
    nnset(k_debug, MUIA_Selected, cur.debug);
    nnset(k_auto, MUIA_Selected, cur.autoc);
    nnset(k_hide, MUIA_Selected, cur.hide);
}

/* Gui::readSettings, without configCheckPort (applied when written, as the client's Save does) */
static void collect(void)
{
    LONG v = 0;
    if (!built) return;
    get(s_host, MUIA_String_Contents, &v); copy_field(cur.host, SYN_HOST, v ? (char *)v : "");
    get(s_screen, MUIA_String_Contents, &v); copy_field(cur.screen, SYN_SCREEN, v ? (char *)v : "");
    get(c_os, MUIA_Cycle_Active, &v); strcpy(cur.os, v == 1 ? "linux" : v == 2 ? "mac" : "windows");
    get(s_port, MUIA_String_Integer, &v); cur.port = v;
    get(s_pri, MUIA_String_Integer, &v); cur.priority = v;
    get(k_debug, MUIA_Selected, &v); cur.debug = v != 0;
    get(k_auto, MUIA_Selected, &v); cur.autoc = v != 0;
    get(k_hide, MUIA_Selected, &v); cur.hide = v != 0;
}

static int same(const SynCfg *a, const SynCfg *b)
{
    return !strcmp(a->host, b->host) && !strcmp(a->os, b->os) && !strcmp(a->screen, b->screen) && a->port == b->port
        && a->priority == b->priority && a->debug == b->debug && a->autoc == b->autoc && a->hide == b->hide
        && a->keymap == b->keymap && a->ptrpos == b->ptrpos && a->maclayout == b->maclayout;
}

static int pending(Page *p) { (void)p; if (!built) return 0; collect(); return !same(&cur, &snap); }

static int put(const char *path, const u8 *b, u32 l)
{
    BPTR f = Open((STRPTR)path, MODE_NEWFILE);
    LONG w;
    if (!f) return 0;
    w = Write(f, (APTR)b, (LONG)l);
    return Close(f) && w == (LONG)l;           /* bug 2 */
}

/* the checks before a write; NULL = fine */
static const char *check(void)
{
    if (cur.priority < -128 || cur.priority > 127) {   /* bug 1 */
        set(win, MUIA_Window_ActiveObject, (ULONG)s_pri);
        return "The task priority must be between -128 and 127.";
    }
    return NULL;
}

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)"Synergy client", (STRPTR)"OK", (STRPTR)"%s", (ULONG)t);
}

/* Save: ENV: then ENVARC: (configSave); Use: ENV: only (the client reads ENV: first) */
static const char *write_syn(Page *p, int archive)
{
    static char m[120];
    const char *e;
    u8 *b;
    u32 l;
    int i;
    if (!built || (!p->shown && !pending(p))) return NULL;
    collect();
    if ((e = check()) != NULL) return e;
    cur.port = syn_check_port(cur.port);
    if (!(b = syn_build(&cur, &l))) return "Out of memory";
    for (i = 0; i < (archive ? 2 : 1); i++) {
        const char *path = i ? SYN_ARC : SYN_ENV;
        if (!put(path, b, l)) { free(b); snprintf(m, sizeof m, "Could not write %s.", path); return m; }   /* bug 3 */
    }
    free(b);
    snap = cur;
    show();                                    /* a port out of range now shows 24800 */
    return NULL;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0:                                    /* Open...: that file on top of the defaults */
        syn_defaults(&cur);
        if (!load(&cur, path)) say("The file could not be read.");
        show();
        return 0;
    case 1: {                                  /* Save As...: the file the client's Save writes */
        const char *e;
        u8 *b;
        u32 l;
        int ok;
        collect();
        if ((e = check()) != NULL) { say(e); return 1; }
        cur.port = syn_check_port(cur.port);
        show();
        if (!(b = syn_build(&cur, &l))) return 1;
        ok = put(path, b, l);
        free(b);
        if (!ok) { say("The file could not be written."); return 1; }
        return 0;
    }
    case 2: syn_defaults(&cur); show(); return 0;
    case 3:                                    /* Last Saved: ENVARC: */
        syn_defaults(&cur);
        if (!load(&cur, SYN_ARC)) say("There are no saved settings.");
        show();
        return 0;
    case 4: cur = start; show(); return 0;     /* Restore: as at start (ENV:, else ENVARC:) */
    }
    return 1;
}
static struct Hook fileop_hook[5];

/* a label as Gui.cpp makeLabel: right-aligned, no colon */
static Object *lab(const char *t)
{
    return TextObject, MUIA_Text_Contents, (ULONG)t, MUIA_Text_PreParse, (ULONG)"\33r", MUIA_HorizWeight, 0, End;
}

static Object *stretch(Object *o) { return HGroup, Child, o, Child, HSpace(0), End; }

static Object *check_mark(void)
{
    Object *o = MUI_MakeObject(MUIO_Checkmark, NULL);
    if (o) set(o, MUIA_CycleChain, 1);
    return o;
}

static Object *page(Page *p)
{
    Object *g, *row;
    int i;
    p->wintitle = "Synergy client";
    load_start(&cur);
    start = snap = cur;
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->buttons = PB_SAVEONLY;   /* the client has Save only (writes ENV then ENVARC), no Use */

    /* Gui::open: the gadgets and their limits */
    s_host = StringObject, StringFrame, MUIA_String_MaxLen, SYN_HOST, MUIA_CycleChain, 1, End;
    c_os = CycleObject, MUIA_Cycle_Entries, os_names, MUIA_CycleChain, 1, End;
    s_port = StringObject, StringFrame, MUIA_String_Accept, "0123456789", MUIA_String_MaxLen, 6, MUIA_CycleChain, 1, End;
    s_screen = StringObject, StringFrame, MUIA_String_MaxLen, SYN_SCREEN, MUIA_CycleChain, 1, End;
    s_pri = StringObject, StringFrame, MUIA_String_Accept, "-0123456789", MUIA_String_MaxLen, 6, MUIA_CycleChain, 1, End;
    k_debug = check_mark();
    k_auto = check_mark();
    k_hide = check_mark();
    row = HGroup, Child, HSpace(0), End;
    if (io_exists(SYN_PROG)) {                 /* the client as a Shell starts it without arguments */
        DoMethod(row, OM_ADDMEMBER, (ULONG)run_button("Start the client", SYN_PROG));
        DoMethod(row, OM_ADDMEMBER, (ULONG)HSpace(0));
    }
    g = VGroup,
        Child, ColGroup(2), GroupFrameT("Settings"),
            Child, lab("Server host"), Child, s_host,
            Child, lab("Server OS"), Child, stretch(c_os),
            Child, lab("Server port"), Child, stretch(s_port),
            Child, lab("Screen name"), Child, s_screen,
            Child, lab("Task priority"), Child, stretch(s_pri),
            Child, lab("Trace packets"), Child, stretch(k_debug),
            Child, lab("Connect at startup"), Child, stretch(k_auto),
            Child, lab("Hide pointer when away"), Child, stretch(k_hide),
            End,
        Child, row,
        Child, VSpace(0),
        End;
    built = g != NULL;
    if (built) show();
    return g;
}

static void ex(void) { built = 0; }
#endif

static const Module mod = {
    .name = "Synergy", .title = "Synergy", .version = "0.3", .kind = MK_ACTION,
    .categories = AP_CATEGORY_NETWORK, .mflags = MF_NOICON,
    .page = PAGE(page), .wintitle = "Synergy client", .exit = EXIT(ex),
    .write = WRITE(write_syn),
};

AP_INFO("Renaud Schweingruber",
        "asynergyc 1.3 (Renaud Schweingruber)",
        "The Synergy client (ENV:synergy.conf): server address, screen name and options, to share a PC's mouse and keyboard.")
AP_MODULE(mod, Synergy, "0.3 (25.11.2026)")
