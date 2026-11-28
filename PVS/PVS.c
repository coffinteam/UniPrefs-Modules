/* PVS - the Picasso96 environment variables ENV[ARC]:Picasso96/<name>, as PVS 3.8 (21.07.20), SYS:Prefs/PVS
 * ("Picasso96 Variable Setter", Amiga E, one hunk) edits them on its Environment page. One text variable each,
 * written by SetVar(path, text, length, GVF_GLOBAL_ONLY): no line end.
 * docs/pvs-spec-2026-11-24.md has the editor's behaviour with its code offsets (hunk 0).
 * pv_parse/pv_format are host-tested (the user's 13 files read and written back byte for byte, the defaults).
 *
 * Scope: only the Environment page. PVS's Tooltypes page edits the tooltypes of the Picasso96 monitor drivers in
 * DEVS:Monitors (BoardType, MemoryClock, OverClock, SettingsFile, ...), read by the board driver at boot: that
 * part stays in the original editor (a button opens it).
 *
 * Original bugs not copied (spec section 7): 1 SetVar failures ignored, Save/Use quit anyway (reported here, the
 * page stays); 2 values read through a 30-byte buffer, a custom Show Modes text cut at 29 characters (read whole
 * here, 255 at most as the string gadget); 3 the custom Show Modes text is upper-cased when read, so Save writes
 * it back in capitals (kept as written here); 4 a missing variable does not get the editor's default (AmigaVideo
 * reads 31kHz, ShowModes Custom with an empty text; here the defaults of the Defaults menu); 5 a second custom
 * Show Modes read in a session can overwrite the wrong cycle entry (the text is a field of its own here).
 */
#include "kit.h"

#define EDITOR "SYS:Prefs/PVS"

/* the variable table (0x69c8): reader, writer and gadget sync all walk it in this order */
enum { PV_AMIGAVIDEO, PV_ALERT, PV_AREAEND, PV_BLACKSW, PV_DEBUG, PV_DIRECTCM, PV_DISABLEBLIT, PV_NOMMU,
       PV_BOOTVGA, PV_EXPERIMENTAL, PV_PLANARDB, PV_PLANES2FAST, PV_SHOWMODES, PV_N };

static const char *const pv_names[PV_N] = {
    "AmigaVideo", "AlertSupport", "AreaEndSupport", "BlackSwitching", "Debug", "DirectColorMask",
    "DisableAmigaBlitter", "DoNotSetMMU", "EnableBootVGA", "Experimental", "PlanarOnlyDIPFDBUF", "PlanesToFast",
    "ShowModes",
};

/* v[i]: the index in the variable's value list (0x6b0a): AmigaVideo 0 15kHz 1 31kHz; ShowModes 0 All
 * 1 Essential 2 custom (the text in custom); the others 0 No 1 Yes */
typedef struct { u8 v[PV_N]; char custom[256]; } PVPrefs;

/* the values (0x6be2..0x6e48, strings 0xa385..0xa3a0, 0xa5f9 "No", 0xa600 "Yes") */
static const char *pv_text(const PVPrefs *p, int i)
{
    if (i == PV_AMIGAVIDEO) return p->v[i] ? "31kHz" : "15kHz";
    if (i == PV_SHOWMODES) return p->v[i] == 0 ? "All" : p->v[i] == 1 ? "Essential" : p->custom;
    return p->v[i] ? "Yes" : "No";
}

/* Defaults (menu id 3: 0x6ad6 with 0 = the lists built, nothing read): AmigaVideo 15kHz (0x6c38), AlertSupport
 * and AreaEndSupport Yes (0x6d76, 0x6e00), ShowModes All (index 0: New() clears), the others No (0x6e52) */
void pv_defaults(PVPrefs *p)
{
    memset(p, 0, sizeof *p);
    p->v[PV_ALERT] = p->v[PV_AREAEND] = 1;
}

/* upper case as the editor's UpperStr (0xc18a): a-z only */
static void pv_upper(char *d, const char *s)
{
    while ((*d = *s++) != 0) { if (*d >= 'a' && *d <= 'z') *d = (char)(*d - 32); d++; }
}

/* one variable from its file (reader 0x79ac): GetVar (0x7a4a, GVF_GLOBAL_ONLY) gives the text to the first LF;
 * upper-cased, it is compared exactly (StrCmp 0xbe66):
 *   AmigaVideo  "15KHZ" -> 15kHz, else 31kHz (0x7a8e)
 *   ShowModes   "ALL" -> All, "ESSENTIAL" -> Essential, else custom = the text (0x7afa..0x7ba4)
 *   AlertSupport, AreaEndSupport  "NO" -> No, else Yes (0x7bdc, 0x7c42)
 *   the others  "YES" -> Yes, else No (0x7c7a)
 * exists 0 (no variable): the default (bug 4). Bugs 2 and 3: the whole line (255 at most), the text as written. */
void pv_parse(PVPrefs *p, int i, const u8 *b, u32 len, int exists)
{
    char t[256], u[256];
    u32 n = 0;
    if (i < 0 || i >= PV_N) return;
    if (!exists) {
        PVPrefs d;
        pv_defaults(&d);
        p->v[i] = d.v[i];
        return;
    }
    while (n < len && n < 255 && b[n] != '\n' && b[n]) { t[n] = (char)b[n]; n++; }
    t[n] = 0;
    pv_upper(u, t);
    switch (i) {
    case PV_AMIGAVIDEO: p->v[i] = strcmp(u, "15KHZ") ? 1 : 0; break;
    case PV_SHOWMODES:
        if (!strcmp(u, "ALL")) p->v[i] = 0;
        else if (!strcmp(u, "ESSENTIAL")) p->v[i] = 1;
        else { p->v[i] = 2; strcpy(p->custom, t); }
        break;
    case PV_ALERT: case PV_AREAEND: p->v[i] = strcmp(u, "NO") ? 1 : 0; break;
    default: p->v[i] = strcmp(u, "YES") ? 0 : 1; break;
    }
}

/* the bytes of one variable (writer 0x7ccc): SetVar(path, value, StrLen(value), GVF_GLOBAL_ONLY), no line end */
int pv_format(const PVPrefs *p, int i, char *out, int outlen)
{
    if (i < 0 || i >= PV_N) return -1;
    return snprintf(out, (size_t)outlen, "%s", pv_text(p, i));
}

const char *pv_name(int i) { return i >= 0 && i < PV_N ? pv_names[i] : NULL; }

#ifndef AP_NO_GUI
#define ENV_FMT "ENV:Picasso96/%s"
#define ARC_FMT "ENVARC:Picasso96/%s"

/* the help bubbles and warnings: UniPrefs' own words, with the information of the editor's texts */
#define H_VIDEO   "31 kHz puts the Amiga chipset in a Multiscan-like\nmode while a Picasso96 screen is shown, so that\naudio can be played at more than 28 kHz."
#define H_DIRECTCM "When set, blits on Hi/TrueColor bitmaps obey the\nrastport and blit masks.\nWARNING: this makes shell scrolling very slow;\nset it only when a program needs it."
#define H_BLACKSW "Shows a black display while a screen switch\nlasts longer than normal."
#define H_NOMMU   "Something to try when the card does not work properly,\nwhich usually points to a badly designed board."
#define H_MODES   "How the screen modes are listed in\nscreen mode requesters."
#define H_PLANARDB "Clears DIPF_IS_DBUFFER on every Picasso96 mode that\nis not planar. Meant mainly for Personal Paint, so that\nit does not pick a chunky mode for double-buffered\nanimation."
#define H_NOBLIT  "Skips the OS drawing functions that could\nuse the Amiga blitter."
#define H_P2FAST  "Puts planar bitmaps in fast memory\nwhenever it can."
#define H_ALERT   "Lets Alerts appear on Picasso96 screens."
#define H_AREAEND "Uses Picasso96's own AreaEnd() function\nrather than the graphics.library one."
#define H_BOOTVGA "Turns the multisync display mode of the CS-PPC/CV-PPC\ncard pair back on. It does not work with a PicassoIV,\nso set it only if you are sure of what you do!"
#define H_DEBUG   "Turns on the debug output built into rtg.library,\nif the library has any (release builds normally\ndo not; it is meant for developers only)."
#define H_EXPER   "Turns on code that is still being developed and\nis not meant for normal users yet."
#define W_TITLE   "Warning!"
#define W_DEBUG   "Most users have no reason to turn this on.\nIt can slow the system down, and the debug\noutput may confuse devices that use the\nserial port."
#define W_EXPER   "This turns on code that is still being\ndeveloped and is not ready for normal use.\nThe system may become unstable.\nUse it at your own risk!"

static PVPrefs cur, snap;
static int built, quiet;
static Object *o_cyc[2], *o_chk[PV_N], *o_pop, *o_str;


static int pv_equal(const PVPrefs *a, const PVPrefs *b)
{
    if (memcmp(a->v, b->v, sizeof a->v)) return 0;
    return a->v[PV_SHOWMODES] != 2 || !strcmp(a->custom, b->custom);
}

/* read ENV (start-up 0x6a7a, Restore 0x348a) or ENVARC (Last Saved 0x3412): every variable */
static void load(int arc)
{
    int i;
    for (i = 0; i < PV_N; i++) {
        char path[64];
        u8 *b = NULL;
        u32 len = 0;
        snprintf(path, sizeof path, arc ? ARC_FMT : ENV_FMT, pv_names[i]);
        if (io_load(path, &b, &len)) pv_parse(&cur, i, b, len, 1);
        else pv_parse(&cur, i, NULL, 0, 0);
        free(b);
    }
}

/* the writer (0x7ccc): all 13 variables, in table order (bug 1: the first failure is reported, the rest still
 * written as the editor does) */
static const char *write_vars(const char *fmt)
{
    static char m[120];
    const char *e = NULL;
    int i;
    for (i = 0; i < PV_N; i++) {
        char path[64], t[260];
        int n = pv_format(&cur, i, t, sizeof t);
        snprintf(path, sizeof path, fmt, pv_names[i]);
        if (!SetVar((STRPTR)path, (STRPTR)t, n, GVF_GLOBAL_ONLY) && !e) {
            snprintf(m, sizeof m, "%s could not be written.", path);
            e = m;
        }
    }
    return e;
}

/* the gadgets from the values (0x6f66); the editor sets Debug and Experimental without notification (0x1e6),
 * so no warning; here every gadget so */
static void show(void)
{
    static const int chk[] = { PV_DIRECTCM, PV_BLACKSW, PV_NOMMU, PV_PLANARDB, PV_DISABLEBLIT, PV_PLANES2FAST,
                               PV_ALERT, PV_AREAEND, PV_BOOTVGA, PV_DEBUG, PV_EXPERIMENTAL };
    int k, sm = cur.v[PV_SHOWMODES];
    quiet = 1;
    nnset(o_cyc[0], MUIA_Cycle_Active, cur.v[PV_AMIGAVIDEO]);
    nnset(o_cyc[1], MUIA_Cycle_Active, sm);
    if (sm == 2) nnset(o_str, MUIA_String_Contents, (ULONG)cur.custom);   /* else the text stays (0x7036) */
    nnset(o_pop, MUIA_Disabled, sm != 2);
    for (k = 0; k < (int)SIZEOF(chk); k++) nnset(o_chk[chk[k]], MUIA_Selected, cur.v[chk[k]] != 0);
    quiet = 0;
}

enum { G_VIDEO = 100, G_MODES, G_CUSTOM };

/* the editor's warning (ids 9, 10: MUI_RequestA, "Warning!", "*_OK") when Debug or Experimental is checked */
static void warn(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)W_TITLE, (STRPTR)"*_OK", (STRPTR)"%s", (ULONG)t);
}

/* the values from the gadgets (0x7412) as they change */
HOOK(gad_func)
{
    int i = (int)args[0];
    LONG v = 0;
    (void)h;
    if (quiet) return 0;
    if (i < PV_N) {
        get(o, MUIA_Selected, &v);
        cur.v[i] = v != 0;
        if (v && i == PV_DEBUG) warn(W_DEBUG);
        if (v && i == PV_EXPERIMENTAL) warn(W_EXPER);
        return 0;
    }
    switch (i) {
    case G_VIDEO: get(o, MUIA_Cycle_Active, &v); cur.v[PV_AMIGAVIDEO] = v ? 1 : 0; break;
    case G_MODES: {                      /* 0x66be..0x6814: Custom opens the text, the others close it */
        char *t = NULL;
        get(o, MUIA_Cycle_Active, &v);
        cur.v[PV_SHOWMODES] = (u8)(v < 0 || v > 2 ? 0 : v);
        quiet = 1;
        set(o_pop, MUIA_Disabled, v != 2);
        if (v == 2) {
            get(o_str, MUIA_String_Contents, &t);
            snprintf(cur.custom, sizeof cur.custom, "%s", t ? t : "");
            DoMethod(o_pop, MUIM_Popstring_Open);
        } else DoMethod(o_pop, MUIM_Popstring_Close, TRUE);
        quiet = 0;
        break;
    }
    case G_CUSTOM: {                     /* 0x7510: the text of the string gadget, when Custom */
        char *t = NULL;
        get(o, MUIA_String_Contents, &t);
        snprintf(cur.custom, sizeof cur.custom, "%s", t ? t : "");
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

/* label (MUIO_Label with SingleFrame and the control char, 0x3974) */
static Object *label(const char *t, int cc) { return MUI_MakeObject(MUIO_Label, (ULONG)t, MUIO_Label_SingleFrame | cc); }

/* a checkmark row's gadget (0x3ae4: ImageButton frame, toggle, checkmark image, ControlChar), with its bubble */
static Object *check(int i, int cc, const char *help)
{
    Object *c = ImageObject, ImageButtonFrame, MUIA_InputMode, MUIV_InputMode_Toggle,
        MUIA_Image_Spec, MUII_CheckMark, MUIA_Image_FreeVert, TRUE, MUIA_Background, MUII_ButtonBack,
        MUIA_ShowSelState, FALSE, MUIA_ControlChar, cc, MUIA_CycleChain, 1, End;
    o_chk[i] = c;
    if (c) set(c, MUIA_ShortHelp, (ULONG)help);
    if (c) watch(c, MUIA_Selected, i);
    return HGroup, Child, c, Child, HSpace(0), End;
}

static Object *cyc(const char **e, int id, int k, int cc, const char *help)
{
    Object *c = CycleObject, MUIA_Font, MUIV_Font_Button, MUIA_Cycle_Entries, e, MUIA_ControlChar, cc,
        MUIA_CycleChain, 1, End;
    o_cyc[k] = c;
    if (c) set(c, MUIA_ShortHelp, (ULONG)help);
    if (c) watch(c, MUIA_Cycle_Active, id);
    return c;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p; (void)path;
    switch ((int)(LONG)h->h_Data) {
    case 2: pv_defaults(&cur); show(); return 0;   /* Defaults (id 3, 0x3394) */
    case 3: load(1); show(); return 0;             /* Last Saved (id 4, 0x3412): ENVARC */
    case 4: load(0); show(); return 0;             /* Restore (id 5, 0x348a): ENV again */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p) { (void)p; return built && !pv_equal(&cur, &snap); }

/* Save (id 1, 0x32c0): ENV then ENVARC (the editor then writes the monitor tooltypes: not here). Use (id 2,
 * 0x3292): ENV. Both write every variable, changed or not, as the editor; nothing is told to a running program */
static const char *write_pv(Page *p, int archive)
{
    const char *e, *e2 = NULL;
    if (!built || (!p->shown && !pending(p))) return NULL;
    e = write_vars(ENV_FMT);
    if (archive) e2 = write_vars(ARC_FMT);
    if (!e) e = e2;
    if (!e) snap = cur;
    return e;
}

static Object *page(Page *p)
{
    static const char *video[] = { "15 kHz", "31 kHz", NULL };            /* 0x36f2 */
    static const char *modes[] = { "All", "Essential", "Custom", NULL };  /* 0x372e */
    Object *g, *popgrp;
    int i;
    p->wintitle = "Picasso96 Variable Setter (PVS)";
    pv_defaults(&cur);
    load(0);                             /* start-up (0x6a7a): ENV */
    snap = cur;
    for (i = 2; i < 5; i++) {            /* the editor has no Open... and no Save As...: [0], [1] stay ghosted */
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;

    /* the custom text: a pop-up group with its string (0x3f30..0x4056), opened by Custom */
    o_str = StringObject, StringFrame, MUIA_ControlChar, 'r', MUIA_String_MaxLen, 256, MUIA_String_Contents, "",
        MUIA_CycleChain, 1, End;
    if (o_str) watch(o_str, MUIA_String_Contents, G_CUSTOM);
    popgrp = HGroup, GroupFrame, Child, label("RGB format flag array value :", 'r'), Child, o_str, End;
    o_pop = PopobjectObject, MUIA_Popstring_Button, MUI_MakeObject(MUIO_PopButton, MUII_PopUp),
        MUIA_Popobject_Object, popgrp, End;

    /* the Environment page (0x395e..0x4ab0): two columns, label | gadget, top to bottom */
    g = VGroup,
        Child, ColGroup(2), GroupFrameT("Environment Variables"), MUIA_Group_SameSize, TRUE,
            Child, label("Keep Amiga Video :", 'k'), Child, cyc(video, G_VIDEO, 0, 'k', H_VIDEO),
            Child, label("Direct Colormask :", 'd'), Child, check(PV_DIRECTCM, 'd', H_DIRECTCM),
            Child, label("Black Switching :", 'b'), Child, check(PV_BLACKSW, 'b', H_BLACKSW),
            Child, label("Do Not Set MMU :", 'o'), Child, check(PV_NOMMU, 'o', H_NOMMU),
            Child, label("Show Modes :", 'h'),
            Child, HGroup, Child, cyc(modes, G_MODES, 1, 'h', H_MODES), Child, o_pop, End,
            Child, label("Planar Only DIPFDBUF:", 'p'), Child, check(PV_PLANARDB, 'p', H_PLANARDB),
            Child, label("Disable Amiga Blitter :", 'i'), Child, check(PV_DISABLEBLIT, 'i', H_NOBLIT),
            Child, label("Planes To Fast :", 'l'), Child, check(PV_PLANES2FAST, 'l', H_P2FAST),
            Child, label("Alert Support :", 'a'), Child, check(PV_ALERT, 'a', H_ALERT),
            Child, label("AreaEnd() Support :", 'r'), Child, check(PV_AREAEND, 'r', H_AREAEND),
            Child, label("Enable Boot VGA :", 'n'), Child, check(PV_BOOTVGA, 'n', H_BOOTVGA),
            Child, label("Debug :", 'e'), Child, check(PV_DEBUG, 'e', H_DEBUG),
            Child, label("Experimental :", 'x'), Child, check(PV_EXPERIMENTAL, 'x', H_EXPER),
            End,
        Child, HGroup, GroupFrameT("Monitor File Tooltypes"),
            Child, TextObject, MUIA_Text_Contents, "Board driver tooltypes: set in PVS itself.", End,
            Child, HSpace(0),
            Child, run_button("Open PVS...", EDITOR),
            End,
        End;
    built = g != NULL && o_pop != NULL;
    if (built) show();
    return g;
}

static void ex(void)
{
    built = 0;
    o_pop = o_str = NULL;
}
#endif

static const Module mod = {
    .name = "PVS", .title = "PVS", .version = "0.5", .kind = MK_ACTION, .editor = EDITOR,
    .categories = AP_CATEGORY_DISPLAY, .mflags = MF_NOICON | MF_EXT,
    .xflags = XF_KEEP_EDITOR,     /* the monitor driver tooltypes */
    .page = PAGE(page), .wintitle = "Picasso96 Variable Setter (PVS)", .exit = EXIT(ex),
    .write = WRITE(write_pv),
};

AP_INFO("Renaud Schweingruber",
        "PVS 3.8 (Ralph Torchia)",
        "The Picasso96 environment variables (ENV:Picasso96/). The monitor driver tooltypes stay in the original editor.")
AP_MODULE(mod, PVS, "0.5 (28.11.2026)")
