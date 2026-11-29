/* NetPrinter - the 16 units of netprinter.device: ENV(ARC):netprinter.<unit>.config, one ReadArgs line each;
 * page like NetPrinterPrefs 1.15 (02.02.2012, Guido Mersmann). docs/netprinter-spec-2026-11-24.md has the editor's
 * behaviour with its code offsets (hunk 0 of SYS:Prefs/Printing/NetPrinter, 22912 bytes).
 * np_parse/np_build are host-tested (the user's file comes back byte for byte; defaults as the editor writes them).
 *
 * Original bugs not copied (spec section 7): 1 the start snapshot holds unit 0 only, so the "changed" state is wrong
 * for units 1-15 (all 16 compared here); 2 a file ReadArgs refuses counts as read: ENV blocks the ENVARC fallback,
 * Open/Last Saved/Last Used silently do nothing (here: refused = missing at start, a message otherwise);
 * 3 read and write errors never reported (here: a message, the window stays); 4 values written between quotes
 * without ReadArgs escapes, so '"' or '*' in a value gives a file read back differently (here: *" ** *N *E written,
 * identical bytes for every other value).
 * The editor's About window and its Quit item are not carried over; Last Used stays (Edit menu).
 */
#include "kit.h"

#define NP_UNITS 16
#define NP_DEFPORT 9100

/* one unit, 848 bytes in the editor (base+48+unit*848, 0x3da4): +0 changed, +4 RAW, +8 port, +12 disk spool,
 * +16 host[256], +272 spool drawer[256], +528 queue[256], +784 user[64] */
typedef struct { int raw; u32 port; int disk; char host[256], dir[256], queue[256], user[64]; } NPUnit;

/* the defaults (0x3da4): Direct, port 9100, spool in memory, "MyPrinter", "RAM:", "lpt1", no user */
void np_defaults(NPUnit *u)
{
    memset(u, 0, sizeof *u);
    u->raw = 1;
    u->port = NP_DEFPORT;
    strcpy(u->host, "MyPrinter");
    strcpy(u->dir, "RAM:");
    strcpy(u->queue, "lpt1");
}

static int lc(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static int ieq(const char *a, const char *b)
{
    while (*a && lc((unsigned char)*a) == lc((unsigned char)*b)) a++, b++;
    return !*a && !*b;
}

/* one ReadArgs item of the line: 0 end, 1 item (q = quoted), 2 a lone '=', -1 error */
static int item(const char **pp, const char *end, char *out, int max, int *q)
{
    const char *p = *pp;
    int n = 0;
    *q = 0;
    while (p < end && (*p == ' ' || *p == '\t')) p++;
    if (p >= end || *p == '\n' || !*p) { *pp = p; return 0; }
    if (*p == '=') { *pp = p + 1; return 2; }
    if (*p == '"') {                     /* quoted: *N newline, *E escape, *x = x */
        *q = 1;
        p++;
        for (;;) {
            int c;
            if (p >= end || *p == '\n' || !*p) return -1;
            c = (unsigned char)*p++;
            if (c == '"') break;
            if (c == '*') {
                if (p >= end || *p == '\n' || !*p) return -1;
                c = (unsigned char)*p++;
                if (c == 'N' || c == 'n') c = '\n';
                else if (c == 'E' || c == 'e') c = 0x1b;
            }
            if (n < max - 1) out[n++] = (char)c;
        }
    } else
        while (p < end && *p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '=') {
            if (n < max - 1) out[n++] = *p;
            p++;
        }
    out[n] = 0;
    *pp = p;
    return 1;
}

/* the template (0x5308): PRINTER=HOST/A,PORT/K/N,USER/K,SPOOLDRAWER=DIR/K,QUEUE/K,RAW/S,MEMORY=MEM/S */
enum { A_HOST, A_PORT, A_USER, A_DIR, A_QUEUE, A_RAW, A_MEM, A_N };
static const char *const np_keys[A_N][2] = {
    { "PRINTER", "HOST" }, { "PORT", NULL }, { "USER", NULL }, { "SPOOLDRAWER", "DIR" }, { "QUEUE", NULL },
    { "RAW", NULL }, { "MEMORY", "MEM" } };

/* a copy cut to the field, as the editor's copy loops (0x3fea: 256 bytes, the last one cleared) */
static void cut(char *d, int n, const char *s)
{
    int i;
    for (i = 0; i < n - 1 && s[i]; i++) d[i] = s[i];
    d[i] = 0;
}

/* a file (0x3e68): first 8190 bytes, the first line, ReadArgs; refused = -1 and the unit unchanged; else the
 * defaults (0x3faa) and the arguments on top: no RAW = LPR, no MEMORY = disk spool (0x4096-0x40c4) */
int np_parse(NPUnit *u, const u8 *b, u32 len)
{
    static char val[A_N][512], it[512];
    int set[A_N], r, q, k;
    long port = 0;
    const char *p = (const char *)b, *end;
    NPUnit n;
    if (len > 8190) len = 8190;
    end = p + len;
    memset(set, 0, sizeof set);
    while ((r = item(&p, end, it, sizeof it, &q)) != 0) {
        if (r < 0 || r == 2) return -1;
        for (k = 0; !q && k < A_N; k++)
            if (ieq(it, np_keys[k][0]) || (np_keys[k][1] && ieq(it, np_keys[k][1]))) break;
        if (q || k == A_N) {             /* a value without keyword: HOST, the only positional argument */
            if (set[A_HOST]) return -1;
            strcpy(val[A_HOST], it);
            set[A_HOST] = 1;
            continue;
        }
        set[k] = 1;
        if (k == A_RAW || k == A_MEM) continue;
        if ((r = item(&p, end, val[k], sizeof val[k], &q)) == 2) r = item(&p, end, val[k], sizeof val[k], &q);
        if (r != 1) return -1;
        if (k == A_PORT) {               /* /N: [+-]digits */
            const char *s = val[k];
            int neg = 0, d = 0;
            port = 0;
            if (*s == '+' || *s == '-') neg = *s++ == '-';
            while (*s >= '0' && *s <= '9') { port = port * 10 + (*s++ - '0'); d++; }
            if (!d || *s) return -1;
            if (neg) port = -port;
        }
    }
    if (!set[A_HOST]) return -1;
    np_defaults(&n);
    cut(n.host, sizeof n.host, val[A_HOST]);                   /* 255 chars (0x3fe2) */
    if (set[A_DIR]) cut(n.dir, sizeof n.dir, val[A_DIR]);
    if (set[A_QUEUE]) cut(n.queue, sizeof n.queue, val[A_QUEUE]);
    if (set[A_USER]) cut(n.user, sizeof n.user, val[A_USER]);  /* 63 chars (0x405e) */
    if (set[A_PORT]) n.port = (u32)port > 65535 ? NP_DEFPORT : (u32)port; /* unsigned (0x4088) */
    n.disk = !set[A_MEM];
    n.raw = set[A_RAW];
    *u = n;
    return 0;
}

/* a value between quotes; *, ", newline and escape as ReadArgs reads them back (bug 4) */
static int quoted(char *o, int max, const char *s)
{
    int n = 0;
    if (n < max) o[n++] = '"';
    for (; *s && n < max - 3; s++) {
        if (*s == '"' || *s == '*') { o[n++] = '*'; o[n++] = *s; }
        else if (*s == '\n') { o[n++] = '*'; o[n++] = 'N'; }
        else if (*s == 0x1b) { o[n++] = '*'; o[n++] = 'E'; }
        else o[n++] = *s;
    }
    if (n < max) o[n++] = '"';
    return n;
}

/* the writer (0x4178): one line, no line feed */
int np_build(const NPUnit *u, char *o, int max)
{
    int n = 0;
    if (max < 2048) return -1;
    n += snprintf(o + n, max - n, "HOST=");
    n += quoted(o + n, max - n, u->host);
    if (u->raw) n += snprintf(o + n, max - n, " RAW PORT=%ld", (long)u->port);   /* 0x424e: nothing else */
    else {
        if (!u->disk) n += snprintf(o + n, max - n, " MEMORY");
        else if (u->dir[0]) { n += snprintf(o + n, max - n, " SPOOLDRAWER="); n += quoted(o + n, max - n, u->dir); }
        if (u->queue[0]) { n += snprintf(o + n, max - n, " QUEUE="); n += quoted(o + n, max - n, u->queue); }
        if (u->user[0]) { n += snprintf(o + n, max - n, " USER="); n += quoted(o + n, max - n, u->user); }
    }
    o[n] = 0;
    return n;
}

#ifdef AP_NO_GUI
/* host tests: a file read and written again; the file of a new unit; a file refused (-1) */
int np_rebuild(const u8 *b, u32 len, char *out, int max)
{
    NPUnit u;
    np_defaults(&u);
    if (np_parse(&u, b, len)) return -1;
    return np_build(&u, out, max);
}

int np_default_file(char *out, int max)
{
    NPUnit u;
    np_defaults(&u);
    return np_build(&u, out, max);
}
#endif

#ifndef AP_NO_GUI
#define CATALOG "NetPrinterPrefs.catalog"   /* NetPrinterPrefs 1.15's, by its numbers */

static NPUnit cur[NP_UNITS], start[NP_UNITS], wrote[NP_UNITS];
static int dirty[NP_UNITS], unit, built, quiet;
static Object *o_unit, *o_host, *o_proto, *o_port, *o_spool, *o_dir, *o_dirstr, *o_queue, *o_user, *o_pages;

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)"NetPrinterPrefs", (STRPTR)"OK", (STRPTR)"%s", (ULONG)t);
}

static void path_of(char *b, int n, int archive, int u)
{
    snprintf(b, n, archive ? "ENVARC:netprinter.%d.config" : "ENV:netprinter.%d.config", u);
}

/* 0 = read and taken; 1 = missing or unreadable; 2 = refused by ReadArgs (unit unchanged) */
static int load_file(NPUnit *u, const char *path)
{
    u8 *b = NULL;
    u32 l = 0;
    int r = 1;
    if (io_load(path, &b, &l)) r = np_parse(u, b, l) ? 2 : 0;
    free(b);
    return r;
}

/* start (0x48ac, 0x4138): every unit the defaults, then ENV, else ENVARC (bug 2: a refused file = missing) */
static void load_all(void)
{
    char path[64];
    int i;
    for (i = 0; i < NP_UNITS; i++) {
        np_defaults(&cur[i]);
        path_of(path, sizeof path, 0, i);
        if (load_file(&cur[i], path)) { path_of(path, sizeof path, 1, i); load_file(&cur[i], path); }
    }
}

/* the gadgets of the shown unit (method 0x4eb0) and the ghosting (method 0x5008) */
static void ghost(void)
{
    NPUnit *u = &cur[unit];
    nnset(o_pages, MUIA_Group_ActivePage, u->raw ? 0 : 1);
    if (!u->raw) set(o_dir, MUIA_Disabled, !u->disk);
}

static void show(void)
{
    NPUnit *u = &cur[unit];
    quiet = 1;
    nnset(o_proto, MUIA_Cycle_Active, u->raw);
    nnset(o_spool, MUIA_Cycle_Active, u->disk);
    nnset(o_port, MUIA_String_Integer, u->port);
    nnset(o_host, MUIA_String_Contents, (ULONG)u->host);
    nnset(o_dirstr, MUIA_String_Contents, (ULONG)u->dir);
    nnset(o_queue, MUIA_String_Contents, (ULONG)u->queue);
    nnset(o_user, MUIA_String_Contents, (ULONG)u->user);
    ghost();
    quiet = 0;
}

static void copy_str(char *d, int n, Object *o)
{
    ULONG v = 0;
    get(o, MUIA_String_Contents, &v);
    snprintf(d, n, "%s", v ? (char *)v : "");
}

/* a gadget changed (method 0x4bcc, its number = the editor's): the unit takes the value and is marked changed */
HOOK(gad_func)
{
    NPUnit *u = &cur[unit];
    LONG v = 0;
    (void)h; (void)o;
    if (quiet) return 0;
    switch ((int)args[0]) {
    case 0: get(o_unit, MUIA_Numeric_Value, &v); unit = (int)v; show(); return 0;   /* 0x4eb0 only */
    case 1: copy_str(u->host, sizeof u->host, o_host); break;
    case 2: get(o_proto, MUIA_Cycle_Active, &v); u->raw = v != 0; break;
    case 4:                              /* 0x4cdc: over 65535 = 9100, shown again */
        get(o_port, MUIA_String_Integer, &v);
        u->port = (u32)v;
        if (u->port > 65535) { u->port = NP_DEFPORT; nnset(o_port, MUIA_String_Integer, u->port); }
        break;
    case 5: get(o_spool, MUIA_Cycle_Active, &v); u->disk = v != 0; break;
    case 6: copy_str(u->dir, sizeof u->dir, o_dirstr); break;
    case 7: copy_str(u->queue, sizeof u->queue, o_queue); break;
    case 8: copy_str(u->user, sizeof u->user, o_user); break;
    }
    dirty[unit] = 1;                     /* 0x4e5a */
    ghost();
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static void watch(Object *o, ULONG attr, int i)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, i);
}

/* one unit's file: Save = ENVARC then ENV, Use = ENV (0x43d0); Save As = the chosen file */
static const char *write_unit(int u, const char *path)
{
    static char m[160], b[2048];
    int l = np_build(&cur[u], b, sizeof b);
    BPTR f = Open((STRPTR)path, MODE_NEWFILE);
    LONG w = -1;
    if (f) { w = Write(f, b, l); Close(f); }
    if (w != l) { snprintf(m, sizeof m, "%s could not be written.", path); return m; }   /* bug 3 */
    return NULL;
}

/* the Edit menu's Last Saved / Last Used and Open... (0x5130, 0x5144, 0x5160): the shown unit only */
static int load_unit(const char *path)
{
    static char m[300];
    int r = load_file(&cur[unit], path);
    if (r) {                             /* bugs 2, 3: the editor says nothing */
        snprintf(m, sizeof m, r == 2 ? "%s is not a NetPrinter configuration." : "%s could not be read.", path);
        say(m);
        return 1;
    }
    dirty[unit] = 1;                     /* 0x51be */
    show();
    return 0;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    char ap[64];
    const char *e;
    int i;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: return load_unit(path);
    case 1:                              /* Save As (0x5174): the shown unit */
        if ((e = write_unit(unit, path)) != NULL) { say(e); return 1; }
        dirty[unit] = 1;                 /* 0x51be */
        return 0;
    case 2: np_defaults(&cur[unit]); dirty[unit] = 1; show(); return 0;    /* 0x5124: the shown unit */
    case 3: path_of(ap, sizeof ap, 1, unit); return load_unit(ap);
    case 4:                              /* Restore (UniPrefs'): every unit as at start */
        for (i = 0; i < NP_UNITS; i++) {
            cur[i] = start[i];
            dirty[i] = memcmp(&cur[i], &wrote[i], sizeof cur[i]) != 0;
        }
        show();
        return 0;
    }
    return 1;
}
static struct Hook fileop_hook[5];

HOOK(lastused_func)
{
    char ap[64];
    (void)h; (void)o; (void)args;
    path_of(ap, sizeof ap, 0, unit);
    return load_unit(ap);
}
HOOKDEF(lastused_hook, lastused_func);

static int pending(Page *p)
{
    int i;
    (void)p;
    if (!built) return 0;
    for (i = 0; i < NP_UNITS; i++) if (dirty[i] && memcmp(&cur[i], &wrote[i], sizeof cur[i])) return 1;
    return 0;
}

/* Save/Use (0x43d0): every changed unit, Save ENVARC then ENV, Use ENV; the change marks cleared (0x4330) */
static const char *write_np(Page *p, int archive)
{
    char path[64];
    const char *e;
    int i, a;
    (void)p;
    if (!built) return NULL;
    for (i = 0; i < NP_UNITS; i++) {
        if (!dirty[i]) continue;
        for (a = archive; a >= 0; a--) {
            path_of(path, sizeof path, a, i);
            if ((e = write_unit(i, path)) != NULL) return e;
        }
        dirty[i] = 0;
        wrote[i] = cur[i];
    }
    return NULL;
}

/* a help bubble: the catalog's text (the editor's id), else UniPrefs' own words with the editor's information */
static const char *help(LONG id, const char *def)
{
    return TR(id, def);
}

static Object *str(int maxlen, int id)
{
    Object *o = StringObject, StringFrame, MUIA_String_MaxLen, maxlen, MUIA_CycleChain, 1, End;
    watch(o, MUIA_String_Contents, id);
    return o;
}

static Object *page(Page *p)
{
    static const char *proto[3] = { "LPR", "Direct", NULL }, *spool[3] = { "Memory", "Disk", NULL };
    static const LONG proto_id[] = { 0xc7, 0xc8, 0 }, spool_id[] = { 0xc9, 0xca, 0 };
    Object *g;
    int i;
    p->wintitle = "NetPrinterPrefs 1.15 (02.02.2012) \xa9 Guido Mersmann - Amiga 68K";   /* the editor's title, V4 24.11 */
    TRL(proto, proto_id);
    TRL(spool, spool_id);
    load_all();
    for (i = 0; i < NP_UNITS; i++) { start[i] = wrote[i] = cur[i]; dirty[i] = 0; }
    unit = 0;
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->edit[0].label = TR(0xa6, "Last Used");
    p->edit[0].hook = &lastused_hook;
    p->edit_after = 1;

    o_unit = NumericbuttonObject, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, NP_UNITS - 1, MUIA_CycleChain, 1, End;
    watch(o_unit, MUIA_Numeric_Value, 0);
    o_host = str(256, 1);
    o_proto = CycleObject, MUIA_Cycle_Entries, proto, MUIA_CycleChain, 1, End;
    watch(o_proto, MUIA_Cycle_Active, 2);
    o_port = StringObject, StringFrame, MUIA_String_MaxLen, 6, MUIA_String_Accept, "0123456789", MUIA_CycleChain, 1, End;
    watch(o_port, MUIA_String_Contents, 4);
    o_spool = CycleObject, MUIA_Cycle_Entries, spool, MUIA_CycleChain, 1, End;
    watch(o_spool, MUIA_Cycle_Active, 5);
    o_dirstr = str(256, 6);
    o_dir = MUI_NewObject(MUIC_Popasl, MUIA_Popstring_String, (ULONG)o_dirstr,
                          MUIA_Popstring_Button, (ULONG)MUI_MakeObject(MUIO_PopButton, MUII_PopDrawer),
                          ASLFR_TitleText, (ULONG)TR(0x14, "Select a Spool Drawer..."), ASLFR_DrawersOnly, TRUE, TAG_DONE);
    o_queue = str(256, 7);
    o_user = str(64, 8);

    set(o_unit, MUIA_ShortHelp, (ULONG)help(0xaf, "netprinter.device can drive up to 16 printers,\neach unit set up on its own. With a single\nprinter, unit 0 is all you need."));
    set(o_host, MUIA_ShortHelp, (ULONG)help(0xb3, "The printer's host: a name or an IP address,\nfor example \"MyPrinter\" or \"192.168.0.47\"."));
    set(o_proto, MUIA_ShortHelp, (ULONG)help(0xb5, "The protocol used to reach the printer:\n\n'LPR' (Line Printer Remote): the printer or\nprint server must understand the LPD protocol.\n\n'Direct': the data goes straight to the\nprinter or server, with no protocol at all."));
    set(o_port, MUIA_ShortHelp, (ULONG)help(0xb8, "The port that receives the print data in\n'Direct' mode. It is usually 9100."));
    set(o_spool, MUIA_ShortHelp, (ULONG)help(0xba, "Where the print data is held before it is sent:\n\n\"Memory\" keeps it in a buffer in RAM. This is fast,\nbut a big print can take a lot of memory.\n\n\"Disk\" keeps it on a disk. This is slower,\nas the disk is used more."));
    set(o_dir, MUIA_ShortHelp, (ULONG)help(0xbc, "With the \"Disk\" spool type, the partition or\ndirectory where the print data is held."));
    set(o_queue, MUIA_ShortHelp, (ULONG)help(0xbe, "The queue name, needed in LPR mode. Most of the\ntime it is \"lpt1\"; for a printer on the USB port of a\nLinux print server, \"usb0\" is likely right."));
    set(o_user, MUIA_ShortHelp, (ULONG)help(0xc0, "The user name sent with a print. Normally the\nnetwork stack's user (usergroup.library) is used;\nenter another one here when that is not the\nright user."));

    /* the editor's group (0x4424-0x4880): the unit row, Printer, then a page group: Direct options | LPR options */
    o_pages = PageGroup,
        Child, ColGroup(2), GroupFrameT(TR(0xb6, "Options")),
            Child, Label2(TR(0xb7, "Po_rt:")), Child, o_port,
            End,
        Child, ColGroup(2), GroupFrameT(TR(0xb6, "Options")),
            Child, Label1(TR(0xb9, "Spool _Type:")), Child, o_spool,
            Child, Label2(TR(0xbb, "Spool _Directory:")), Child, o_dir,
            Child, Label2(TR(0xbd, "_Queue Name:")), Child, o_queue,
            Child, Label2(TR(0xbf, "Us_er:")), Child, o_user,
            End,
        End;
    g = VGroup,
        Child, HGroup,
            Child, HSpace(0),
            Child, Label1(TR(0xae, "U_nit")), Child, o_unit,
            Child, Label1(TR(0xb0, "of 'netprinter.device'")),
            Child, HSpace(0),
            End,
        Child, ColGroup(2), GroupFrameT(TR(0xb1, "Printer")),
            Child, Label2(TR(0xb2, "_Hostname or IP:")), Child, o_host,
            Child, Label1(TR(0xb4, "_Protocol:")), Child, o_proto,
            End,
        Child, o_pages,
        Child, VSpace(0),
        End;
    built = g != NULL;
    if (built) show();
    return g;
}

static void ex(void)
{
    built = 0;
    o_unit = o_host = o_proto = o_port = o_spool = o_dir = o_dirstr = o_queue = o_user = o_pages = NULL;
}
#endif

static const Module mod = {
    .name = "NetPrinter", .title = "Network printer", .version = "0.4", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Printing/NetPrinter", .categories = AP_CATEGORY_NETWORK, .mflags = MF_NOICON,
    .page = PAGE(page), .wintitle = "NetPrinterPrefs 1.15 (02.02.2012) \xa9 Guido Mersmann - Amiga 68K", .exit = EXIT(ex),
    .write = WRITE(write_np),
};

AP_INFO("Renaud Schweingruber",
        "NetPrinterPrefs 1.15 (Guido Mersmann)",
        "The 16 units of netprinter.device: printer host, port and protocol of each unit (ENV:netprinter.<unit>.config).")
AP_MODULE(mod, NetPrinter, "0.4 (28.11.2026)")
