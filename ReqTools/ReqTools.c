/* ReqTools - Env:ReqTools.prefs and the live reqtools.library prefs; page like ReqTools 38.281
 * ("ReqTools Preferences 2.8"), its catalog reqtoolsprefs.catalog by its numbers.
 * docs/reqtools-spec-2026-11-23.md has the editor's behaviour with its code offsets.
 *
 * The file is 100 bytes with no header (not IFF): ULONG Flags, then 6 x {ULONG Size, ULONG ReqPos,
 * UWORD LeftOffset, TopOffset, MinEntries, MaxEntries} for File, Font, Palette, Screen Mode, Volume,
 * Other. The editor starts from the library's own copy (rtLockPrefs) and Use/Save copy the 100 bytes
 * back into it (prefs+50), so this is an MK_ACTION module with its own file code.
 *
 * Original bugs not copied (spec section 5): 1 wheel cycle never refreshed; 2 MMB checkbox shown
 * inverted after a refresh; 3 short or missing file overwrites values / quits / counts as success;
 * 4 loaded values not checked (clamped here to the gadget ranges); 5 negative offsets into UWORDs
 * (digits only here); 6 Save/Use quit after a failed write (reported here, nothing quits);
 * 7 copy into the library when its PrefsSize is not 100 (only the file then); 8 unbounded path copy;
 * 9/10 its own project icon (UniPrefs' Create Icons used). 11/12 (RC, About text) do not apply.
 */
#include "kit.h"

#ifndef AP_NO_GUI
#define CATALOG "reqtoolsprefs.catalog"

#define ENVFILE "Env:ReqTools.prefs"
#define ARCFILE "EnvArc:ReqTools.prefs"
#define PSIZE 100
#define NTYPES 6

/* Flags bits (spec 1) */
#define F_DIRSFIRST 0x001
#define F_MIX       0x002
#define F_IMMSORT   0x004
#define F_NOSCRFRONT 0x008
#define F_NOLED     0x010
#define F_DEFFONT   0x020
#define F_WHEEL     0x040
#define F_FKEYS     0x080
#define F_FANCY     0x100
#define F_MMB       0x200

typedef struct { u32 size, pos; u16 left, top, min, max; } RD;
typedef struct { u32 flags; RD rd[NTYPES]; } RTP;

static struct Library *RTBase;
static RTP cur, shown_start;
static int type, have_lib, lib_ok;
static Object *c_front, *c_deffont, *c_fkeys, *cy_wheel, *c_imm, *c_dirs, *c_mix, *c_led, *c_mmb;
static Object *t_size, *cy_type, *sl_size, *s_min, *s_max, *cy_pos, *s_left, *s_top;
static int quiet;

/* reqtools.library rtLockPrefs (-168) / rtUnlockPrefs (-174) */
static UBYTE *rt_lock(void)
{
    register UBYTE *r __asm("d0");
    register struct Library *b __asm("a6") = RTBase;
    __asm volatile("jsr -168(a6)" : "=r"(r) : "r"(b) : "d1", "a0", "a1", "memory");
    return r;
}
static void rt_unlock(void)
{
    register struct Library *b __asm("a6") = RTBase;
    __asm volatile("jsr -174(a6)" : : "r"(b) : "d0", "d1", "a0", "a1", "memory");
}

static u32 be32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static u16 be16(const u8 *b) { return (u16)(b[0] << 8 | b[1]); }
static void put32(u8 *b, u32 v) { b[0] = v >> 24; b[1] = v >> 16; b[2] = v >> 8; b[3] = v; }
static void put16(u8 *b, u16 v) { b[0] = v >> 8; b[1] = v; }

static void decode(RTP *t, const u8 *b)
{
    int i;
    t->flags = be32(b);
    for (i = 0; i < NTYPES; i++) {
        const u8 *r = b + 4 + 16 * i;
        t->rd[i].size = be32(r); t->rd[i].pos = be32(r + 4);
        t->rd[i].left = be16(r + 8); t->rd[i].top = be16(r + 10);
        t->rd[i].min = be16(r + 12); t->rd[i].max = be16(r + 14);
    }
}
static void encode(const RTP *t, u8 *b)
{
    int i;
    put32(b, t->flags);
    for (i = 0; i < NTYPES; i++) {
        u8 *r = b + 4 + 16 * i;
        put32(r, t->rd[i].size); put32(r + 4, t->rd[i].pos);
        put16(r + 8, t->rd[i].left); put16(r + 10, t->rd[i].top);
        put16(r + 12, t->rd[i].min); put16(r + 14, t->rd[i].max);
    }
}

static int has_size(int t) { return t != 2 && t != 5; }   /* Palette and Other have no Size/Min/Max */

/* bug 4: loaded values brought into the gadgets' ranges (Size 25-100, Min 3.., Max ..50, Min <= Max) */
static void sane(RTP *t)
{
    int i;
    for (i = 0; i < NTYPES; i++) {
        RD *r = &t->rd[i];
        if (r->pos > 4) r->pos = 0;
        if (!has_size(i)) continue;
        if (r->size < 25) r->size = 25;
        if (r->size > 100) r->size = 100;
        if (r->max > 50) r->max = 50;
        if (r->min < 3) r->min = 3;
        if (r->min > r->max) r->max = r->min;
        if (r->max > 50) r->max = r->min = 50;
    }
}

/* the editor's defaults (0x60a-0x68e), Flags 0 */
static void defaults(RTP *t)
{
    int i;
    memset(t, 0, sizeof *t);
    for (i = 0; i < NTYPES; i++) {
        t->rd[i].pos = i == 5 ? 0 : 4;
        t->rd[i].left = 25; t->rd[i].top = 18;
    }
    t->rd[0].size = 75; t->rd[0].min = 10; t->rd[0].max = 50;
    for (i = 1; i < 5; i++) if (i != 2) { t->rd[i].size = 65; t->rd[i].min = 6; t->rd[i].max = 10; }
}

/* the library's live prefs (start-up, Restore); 0 = no library */
static int from_lib(RTP *t)
{
    UBYTE *p;
    if (!lib_ok) return 0;
    p = rt_lock();
    decode(t, p + 50);
    rt_unlock();
    return 1;
}

static char err[200];

/* 100 bytes from a file; bug 3: a missing or short file is an error and changes nothing */
static int load(const char *path, RTP *t)
{
    u8 b[PSIZE];
    BPTR f = Open((STRPTR)path, MODE_OLDFILE);
    LONG n;
    if (!f) {
        char why[80];
        Fault(IoErr(), NULL, (STRPTR)why, sizeof why);
        snprintf(err, sizeof err, TR(610, "Error accessing file|%s,|%s"), path, why);
        return 0;
    }
    n = Read(f, b, PSIZE);
    Close(f);
    if (n != PSIZE) {
        snprintf(err, sizeof err, "%s", TR(611, "Read error!"));
        return 0;
    }
    decode(t, b);
    sane(t);
    return 1;
}

static int write_file(const char *path, const RTP *t)
{
    u8 b[PSIZE];
    BPTR f = Open((STRPTR)path, MODE_NEWFILE);
    LONG n;
    if (!f) {
        char why[80];
        Fault(IoErr(), NULL, (STRPTR)why, sizeof why);
        snprintf(err, sizeof err, TR(610, "Error accessing file|%s,|%s"), path, why);
        return 0;
    }
    encode(t, b);
    n = Write(f, b, PSIZE);
    Close(f);
    if (n != PSIZE) {
        snprintf(err, sizeof err, "%s", TR(612, "Error saving preferences!"));
        return 0;
    }
    return 1;
}

/* the catalog's '|' line breaks (rtEZRequest) as newlines, and the text shown */
static void tell(const char *s)
{
    char t[200], *c;
    snprintf(t, sizeof t, "%s", s);
    for (c = t; *c; c++) if (*c == '|') *c = '\n';
    MUI_Request(app, win, 0, (STRPTR)TR(12, "Information"), (STRPTR)TR(11, " Ok"), (STRPTR)"%s", (ULONG)t);
}

/* ---- gadgets <-> values ------------------------------------------------------------- */

static LONG getv(Object *o, ULONG attr) { LONG v = 0; get(o, attr, &v); return v; }
static void setq(Object *o, ULONG attr, LONG v) { nnset(o, attr, v); }

static void show_type(void)               /* refresh(1): the per-type gadgets (0x229c) */
{
    RD *r = &cur.rd[type];
    int sz = has_size(type);
    char t[8];
    quiet = 1;
    set(sl_size, MUIA_Disabled, !sz);
    set(s_min, MUIA_Disabled, !sz);
    set(s_max, MUIA_Disabled, !sz);
    set(t_size, MUIA_Disabled, !sz);
    if (sz) {
        setq(sl_size, MUIA_Numeric_Value, r->size);
        snprintf(t, sizeof t, "%3lu%%", (unsigned long)r->size); set(t_size, MUIA_Text_Contents, (ULONG)t);
        snprintf(t, sizeof t, "%u", r->min); nnset(s_min, MUIA_String_Contents, (ULONG)t);
        snprintf(t, sizeof t, "%u", r->max); nnset(s_max, MUIA_String_Contents, (ULONG)t);
    } else {
        set(t_size, MUIA_Text_Contents, (ULONG)"");
        nnset(s_min, MUIA_String_Contents, (ULONG)"");
        nnset(s_max, MUIA_String_Contents, (ULONG)"");
    }
    setq(cy_pos, MUIA_Cycle_Active, r->pos);
    snprintf(t, sizeof t, "%u", r->left); nnset(s_left, MUIA_String_Contents, (ULONG)t);
    snprintf(t, sizeof t, "%u", r->top); nnset(s_top, MUIA_String_Contents, (ULONG)t);
    set(s_left, MUIA_Disabled, r->pos <= 2);
    set(s_top, MUIA_Disabled, r->pos <= 2);
    quiet = 0;
}

static void show_all(void)                /* refresh(0): checkboxes and wheel too (bugs 1, 2 fixed) */
{
    u32 f = cur.flags;
    quiet = 1;
    setq(c_front, MUIA_Selected, !(f & F_NOSCRFRONT));
    setq(c_deffont, MUIA_Selected, !!(f & F_DEFFONT));
    setq(c_fkeys, MUIA_Selected, !!(f & F_FKEYS));
    setq(cy_wheel, MUIA_Cycle_Active, !(f & F_WHEEL) ? 0 : (f & F_FANCY) ? 2 : 1);
    setq(c_imm, MUIA_Selected, !!(f & F_IMMSORT));
    setq(c_dirs, MUIA_Selected, !!(f & F_DIRSFIRST));
    setq(c_mix, MUIA_Selected, !!(f & F_MIX));
    setq(c_led, MUIA_Selected, !(f & F_NOLED));
    setq(c_mmb, MUIA_Selected, !!(f & F_MMB));
    quiet = 0;
    show_type();
}

enum { G_FRONT, G_DEFFONT, G_FKEYS, G_WHEEL, G_IMM, G_DIRS, G_MIX, G_LED, G_MMB, G_TYPE, G_SIZE, G_MIN, G_MAX,
       G_POS, G_LEFT, G_TOP };

static void flag(u32 bit, int on) { if (on) cur.flags |= bit; else cur.flags &= ~bit; }

HOOK(gad_func)
{
    int g = (int)args[0];
    RD *r = &cur.rd[type];
    LONG v;
    (void)h;
    if (quiet) return 0;
    switch (g) {
    case G_FRONT: flag(F_NOSCRFRONT, !getv(o, MUIA_Selected)); break;
    case G_DEFFONT: flag(F_DEFFONT, getv(o, MUIA_Selected)); break;
    case G_FKEYS: flag(F_FKEYS, getv(o, MUIA_Selected)); break;
    case G_WHEEL:
        v = getv(o, MUIA_Cycle_Active);
        cur.flags = (cur.flags & ~(u32)(F_WHEEL | F_FANCY)) | (v == 0 ? 0 : v == 1 ? F_WHEEL : F_WHEEL | F_FANCY);
        break;
    case G_IMM: flag(F_IMMSORT, getv(o, MUIA_Selected)); break;
    case G_DIRS:                           /* drawers first and mix exclude each other (0xaaa) */
        flag(F_DIRSFIRST, getv(o, MUIA_Selected));
        if ((cur.flags & F_DIRSFIRST) && (cur.flags & F_MIX)) { cur.flags &= ~F_MIX; setq(c_mix, MUIA_Selected, 0); }
        break;
    case G_MIX:                            /* (0xace) */
        flag(F_MIX, getv(o, MUIA_Selected));
        if ((cur.flags & F_MIX) && (cur.flags & F_DIRSFIRST)) { cur.flags &= ~F_DIRSFIRST; setq(c_dirs, MUIA_Selected, 0); }
        break;
    case G_LED: flag(F_NOLED, !getv(o, MUIA_Selected)); break;
    case G_MMB: flag(F_MMB, getv(o, MUIA_Selected)); break;
    case G_TYPE:
        v = getv(o, MUIA_Cycle_Active);
        if (v != type) { type = (int)v; show_type(); }
        break;
    case G_SIZE: if (has_size(type)) r->size = (u32)getv(o, MUIA_Numeric_Value); break;
    case G_MIN: case G_MAX: {               /* Minimum >= 3 and <= Maximum; Maximum <= 50 and >= Minimum */
        char t[8];
        if (!has_size(type)) break;
        v = getv(o, MUIA_String_Integer);
        if (g == G_MIN) {
            if (v < 3) v = 3;
            if (v > r->max) v = r->max;
            r->min = (u16)v;
        } else {
            if (v > 50) v = 50;
            if (v < r->min) v = r->min;
            r->max = (u16)v;
        }
        snprintf(t, sizeof t, "%ld", (long)v);
        nnset(o, MUIA_String_Contents, (ULONG)t);
        break;
    }
    case G_POS:
        r->pos = (u32)getv(o, MUIA_Cycle_Active);
        set(s_left, MUIA_Disabled, r->pos <= 2);
        set(s_top, MUIA_Disabled, r->pos <= 2);
        break;
    case G_LEFT: r->left = (u16)getv(o, MUIA_String_Integer); break;
    case G_TOP: r->top = (u16)getv(o, MUIA_String_Integer); break;
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static void watch(Object *o, ULONG attr, int g)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
}

static Object *check(const char *label, int g, Object **out)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    *out = c;
    watch(c, MUIA_Selected, g);
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(0), End;
}

static Object *num(int maxc, int g)
{
    Object *s = StringObject, StringFrame, MUIA_String_MaxLen, maxc + 1, MUIA_String_Accept, "0123456789",
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
    watch(s, MUIA_String_Acknowledge, g);
    DoMethod(s, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&gad_hook, g == G_MIN || g == G_MAX ? -1 : g);   /* offsets follow typing; Min/Max on Return */
    return s;
}

static Object *title(const char *t)
{
    char b[80];
    static char keep[2][80];
    static int k;
    snprintf(b, sizeof b, "\33c\33b%s", t);
    snprintf(keep[k & 1], sizeof keep[0], "%s", b);
    return TextObject, MUIA_Text_Contents, (ULONG)keep[k++ & 1], End;
}

/* ---- the host's file operations (MK_ACTION) ------------------------------------------------ */

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    RTP t;
    switch ((int)(LONG)h->h_Data) {
    case 0:                                /* Open... */
        if (!load(path, &t)) { tell(err); return 0; }
        cur = t; show_all();
        return 0;
    case 1:                                /* Save As...: the file only (0xe62); UniPrefs makes the icon */
        if (!write_file(path, &cur)) { tell(err); return 1; }
        return 0;
    case 2:                                /* Reset To Defaults (0xd7c) */
        defaults(&cur); show_all();
        return 0;
    case 3:                                /* Last Saved: EnvArc: (0xcf8) */
        if (!load(ARCFILE, &t)) { tell(err); return 0; }
        cur = t; show_all();
        return 0;
    case 4:                                /* Restore: the library's current prefs (0xd98) */
        if (from_lib(&t)) { sane(&t); cur = t; } else cur = shown_start;
        show_all();
        return 0;
    }
    (void)p;
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p)
{
    RTP t;
    (void)p;
    if (!have_lib) return 0;
    if (!from_lib(&t)) t = shown_start;
    return memcmp(&t, &cur, sizeof t) != 0;
}

/* Save (EnvArc, Env) and Use (Env), then the 100 bytes into the library (0xc74-0xcaa) */
static const char *write_rt(Page *p, int archive)
{
    static char msg[200];
    u8 b[PSIZE];
    if (!have_lib || (!p->shown && !pending(p))) return NULL;
    if ((archive && !write_file(ARCFILE, &cur)) || !write_file(ENVFILE, &cur)) {
        char *c;
        snprintf(msg, sizeof msg, "%s", err);
        for (c = msg; *c; c++) if (*c == '|') *c = '\n';
        return msg;
    }
    if (lib_ok) {
        UBYTE *lp = rt_lock();
        encode(&cur, b);
        CopyMem(b, lp + 50, PSIZE);
        rt_unlock();
    }
    return NULL;
}

static Object *page(Page *p)
{
    static const char *wheel[4], *types[7], *pos[6];
    static const LONG wheel_id[] = { 208, 209, 210, 0 }, type_id[] = { 301, 302, 303, 304, 305, 306, 0 },
                      pos_id[] = { 401, 402, 403, 404, 405, 0 };
    int i;
    p->wintitle = TR(1, "ReqTools Preferences");
    wheel[0] = "No color wheel"; wheel[1] = "Simple color wheel"; wheel[2] = "Fancy color wheel"; wheel[3] = NULL;
    types[0] = "File Requester"; types[1] = "Font Requester"; types[2] = "Palette Requester";
    types[3] = "Screen Mode Requester"; types[4] = "Volume Requester"; types[5] = "Other Requesters"; types[6] = NULL;
    pos[0] = "Mouse pointer"; pos[1] = "Center in window"; pos[2] = "Center on screen";
    pos[3] = "Top left of window"; pos[4] = "Top left of screen"; pos[5] = NULL;
    TRL(wheel, wheel_id); TRL(types, type_id); TRL(pos, pos_id);

    if (!RTBase) RTBase = OpenLibrary((STRPTR)"reqtools.library", 38);
    have_lib = RTBase != NULL;
    if (!have_lib) {
        p->nosave = 1;
        return TextObject, MUIA_Text_Contents, (ULONG)TR(600, "You need reqtools.library V38+!"), End;
    }
    /* revisions without prefs (0x72c); a PrefsSize other than 100: the warning, the file only (bug 7) */
    {
        UWORD rev = RTBase->lib_Revision;
        if ((rev >= 693 && rev <= 811) || (rev >= 347 && rev <= 363)) {
            char t[160], *c;
            p->nosave = 1;
            snprintf(t, sizeof t, "%s", TR(601, "The version of reqtools.library you have|does not support preferences!"));
            for (c = t; *c; c++) if (*c == '|') *c = '\n';
            have_lib = 0;
            return TextObject, MUIA_Text_Contents, (ULONG)strdup(t), End;
        }
        lib_ok = 1;
        {
            UBYTE *lp = rt_lock();
            lib_ok = *(ULONG *)lp == PSIZE;
            decode(&cur, lp + 50);
            rt_unlock();
        }
        if (!lib_ok) tell(TR(602, "WARNING: This version of the preference editor|doesn't support all the "
                             "preferences of the|reqtools.library you've got installed!"));
    }
    sane(&cur);
    shown_start = cur;
    type = 0;

    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;

    cy_wheel = CycleObject, MUIA_Cycle_Entries, wheel, MUIA_CycleChain, 1, End;
    watch(cy_wheel, MUIA_Cycle_Active, G_WHEEL);
    cy_type = CycleObject, MUIA_Cycle_Entries, types, MUIA_CycleChain, 1, End;
    watch(cy_type, MUIA_Cycle_Active, G_TYPE);
    cy_pos = CycleObject, MUIA_Cycle_Entries, pos, MUIA_CycleChain, 1, End;
    watch(cy_pos, MUIA_Cycle_Active, G_POS);
    sl_size = slider(25, 100, 1);           /* its level "%3ld%%" left of it, "100%" wide (GTSL_LevelFormat) */
    t_size = text_fixed("100%");
    DoMethod(sl_size, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (ULONG)t_size, 4, MUIM_SetAsString,
             MUIA_Text_Contents, (ULONG)"%3ld%%", MUIV_TriggerValue);
    watch(sl_size, MUIA_Numeric_Value, G_SIZE);
    s_min = num(2, G_MIN);
    s_max = num(2, G_MAX);
    s_left = num(3, G_LEFT);
    s_top = num(3, G_TOP);

    return HGroup,
        Child, VGroup,
            Child, title(TR(2, "General")),
            Child, check(TR(200, "Pop screen to front"), G_FRONT, &c_front),
            Child, check(TR(205, "Use system default font"), G_DEFFONT, &c_deffont),
            Child, check(TR(206, "Use function keys"), G_FKEYS, &c_fkeys),
            Child, cy_wheel,
            Child, VSpace(4),
            Child, title(TR(3, "File Requester")),
            Child, check(TR(201, "Immediate sort"), G_IMM, &c_imm),
            Child, check(TR(202, "Display drawers first"), G_DIRS, &c_dirs),
            Child, check(TR(203, "Mix files and drawers"), G_MIX, &c_mix),
            Child, check(TR(204, "Disk activity LED"), G_LED, &c_led),
            Child, check(TR(211, "MMB gives parent"), G_MMB, &c_mmb),
            Child, VSpace(0),
            End,
        Child, VGroup,
            Child, HGroup, Child, Label1(TR(300, "Defaults for")), Child, cy_type, End,
            Child, VGroup, TextFrame, MUIA_Background, MUII_GroupBack,
                Child, LLabel1(TR(4, "Size (% of visible height):")),
                Child, HGroup, Child, t_size, Child, sl_size, End,
                Child, LLabel1(TR(500, "Number of visible entries:")),
                Child, HGroup,
                    Child, Label2(TR(501, "Minimum")), Child, s_min,
                    Child, Label2(TR(502, "Maximum")), Child, s_max,
                    End,
                Child, HGroup, Child, Label1(TR(400, "Position:")), Child, cy_pos, End,
                Child, HGroup, Child, Label2(TR(406, "Offset:")), Child, s_left, Child, s_top, End,
                Child, VSpace(0),
                End,
            End,
        End;
}

static void after(Page *p)
{
    (void)p;
    if (have_lib) show_all();
}

static void ex(void)
{
    if (RTBase) { CloseLibrary(RTBase); RTBase = NULL; }
    have_lib = lib_ok = 0;
}

#endif

static const Module mod = {
    .name = "ReqTools", .title = "ReqTools", .version = "0.4", .kind = MK_ACTION, .editor = "SYS:Prefs/ReqTools",
    .categories = AP_CATEGORY_LOOK,
    .page = PAGE(page), .wintitle = "ReqTools Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_rt),
};

AP_INFO("Renaud Schweingruber",
        "ReqTools 38.281 (Nico Francois, Magnus Holmgren)",
        "Settings of reqtools.library (Env:ReqTools.prefs): size, position and offsets of each requester type, and options.")
AP_MODULE(mod, ReqTools, "0.4 (25.11.2026)")
