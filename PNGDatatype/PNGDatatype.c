/* PNGDatatype - ENV:Datatypes/akPNG.prefs (KEY=VALUE lines, kept whole); page like akPNGPrefs 45.95
 * (30.12.2008, Andreas Kleinert, StormWizard GUI). docs/akpng-spec-2026-11-24.md has the editor's behaviour
 * with its code offsets; the shared list engine and task files: modules/common/akcfg.h.
 *
 * Original bugs not copied: akcfg.h header (1, 2, 3, 6, 7), and here 4 ENV:Datatypes/PICDTALPHA compared on 9
 * bytes whatever was read (only a 9-byte read is compared); 5 the process chooser's screen lock overwrites
 * the main window's (n/a). Not carried over: the editor's Reset button deletes ENV: and ENVARC: akPNG.prefs
 * and writes the default file to ENV: at once; here Reset To Defaults sets the defaults, Save/Use write them.
 * Added as every UniPrefs page: Open, Save As, Last Saved (ENVARC), Restore (= the editor's Load Default).
 */
#include "kit.h"
#include "akcfg.h"

/* 0x12e..0x148 keys, 0x13a "OFF"; the default file written when ENV: has none (0x662..0x6b2) */
static const char *const png_keys[] = { "STRIPALPHA", "SWAPALPHA", "TRANSTOALPHA", NULL };
static const char *const png_defs[] = { "OFF", "OFF", "OFF", NULL };
static const char png_deftext[] = "STRIPALPHA=OFF\nSWAPALPHA=OFF\nTRANSTOALPHA=OFF\n";

#ifdef AP_NO_GUI
/* host test: a file (NULL = none) loaded as the editor loads it, gadget i set to on[i] when on[i] >= 0,
 * the text built as Save/Use write it */
u8 *png_rebuild(const u8 *b, u32 len, const int *on, u32 *olen, int *vals)
{
    static AkCfg c;
    u8 *o;
    int i;
    akc_load(&c, b, len, png_deftext, png_keys, png_defs);
    for (i = 0; i < 3; i++) if (on && on[i] >= 0) akc_set(&c, png_keys[i], on[i] ? "ON" : "OFF");
    for (i = 0; i < 3; i++) if (vals) vals[i] = akc_onoff(&c, png_keys[i]);
    o = akc_build(&c, olen);
    akc_free(&c);
    return o;
}
#endif

#ifndef AP_NO_GUI
#define ENVFILE "ENV:Datatypes/akPNG.prefs"
#define ARCFILE "ENVARC:Datatypes/akPNG.prefs"

static AkCfg cfg;
static u8 *snap;                     /* the text as last read or written: pending */
static u32 snaplen;
static int built, alpha_bad;
static Object *cy[3];

/* the two-state gadgets (wizard type 0x13, labels split at '\n' in the editor: STRS 8, 9, 10) */
static const char *const e_strip[] = { "Alpha Support (ARGB/RGBA)", "Strip Alpha Channel (RGB)", NULL };
static const char *const e_swap[] = { "Off (ARGB)", "On (RGBA)", NULL };
static const char *const e_trans[] = { "Unmodified 8 Bit", "Convert to 32 Bit (A)lpha", NULL };
static const char *const *const entries[3] = { e_strip, e_swap, e_trans };
static const char *const labels[3] = { "Strip Alpha?", "Swap Alpha (RGBA<->ARGB)?", "8 Bit Transparency?" };

static void take_snap(void)
{
    free(snap);
    snap = akc_build(&cfg, &snaplen);
}

/* 0xa76: values shown; Strip Alpha on ghosts Swap and 8 Bit (0xbc2); ALPHA=BAD ghosts all three (0xc5c) */
static void show(void)
{
    int i, strip = akc_onoff(&cfg, png_keys[0]);
    for (i = 0; i < 3; i++) nnset(cy[i], MUIA_Cycle_Active, akc_onoff(&cfg, png_keys[i]));
    for (i = 0; i < 3; i++) set(cy[i], MUIA_Disabled, alpha_bad || (i && strip));
}

/* 0xc06: ENV:Datatypes/PICDTALPHA starts with ALPHA=BAD (case ignored, 9 bytes): picture.datatype has no
 * alpha, the three gadgets ghosted (bug 4: a shorter file never matches) */
static int picdt_alpha_bad(void)
{
    char b[10];
    BPTR f = Open((STRPTR)"ENV:Datatypes/PICDTALPHA", MODE_OLDFILE);
    LONG n;
    if (!f) return 0;
    n = Read(f, b, 9);
    Close(f);
    if (n != 9) return 0;
    b[9] = 0;
    return !akc_icmp(b, "ALPHA=BAD");
}

static void load(const char *path)
{
    u8 *b = NULL;
    u32 l = 0;
    if (!io_load(path, &b, &l)) { free(b); b = NULL; }
    akc_load(&cfg, b, l, png_deftext, png_keys, png_defs);
    free(b);
}

HOOK(gad_func)                       /* 0x87a / 0x8c2 / 0x90c: the key set to ON or OFF, then 0xa76 */
{
    int i = (int)args[0];
    LONG v = 0;
    (void)h;
    get(o, MUIA_Cycle_Active, &v);
    akc_set(&cfg, png_keys[i], v ? "ON" : "OFF");
    show();
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: load(path); show(); return 0;
    case 1: if (!akc_write(path, &cfg)) { akc_say("Cannot write %s.", path); return 1; } return 0;
    case 2: akc_load(&cfg, NULL, 0, png_deftext, png_keys, png_defs); show(); return 0;
    case 3: load(ARCFILE); show(); return 0;
    case 4: load(ENVFILE); show(); return 0;      /* Restore = the editor's Load Default (menu 0, 0x7dc) */
    }
    return 1;
}
static struct Hook fileop_hook[5];

HOOK(loadtask_func)                  /* Project/Load Task (menu 1, 0x7ea) */
{
    char path[300];
    (void)h; (void)o; (void)args;
    if (akc_pick_task(path, sizeof path)) { load(path); show(); }
    return 0;
}
HOOKDEF(loadtask_hook, loadtask_func);

static int pending(Page *p)
{
    u8 *b;
    u32 l;
    int d;
    (void)p;
    if (!built || !(b = akc_build(&cfg, &l))) return 0;
    d = l != snaplen || memcmp(b, snap, l);
    free(b);
    return d;
}

/* Save (SAVEGAD 197, 0x9b4): ENV then ENVARC; Use (USEGAD 198, 0x95c): ENV. The editor writes even unchanged. */
static const char *write_png(Page *p, int archive)
{
    static char m[120];
    if (!built || (!p->shown && !pending(p))) return NULL;
    if (!akc_write(ENVFILE, &cfg)) { snprintf(m, sizeof m, "Cannot write %s.", ENVFILE); return m; }
    if (archive && !akc_write(ARCFILE, &cfg)) { snprintf(m, sizeof m, "Cannot write %s.", ARCFILE); return m; }
    take_snap();
    return NULL;
}

/* the window (WINS, main window): "General" frame, label | two-state gadget, then "Task" Save / Use */
static Object *page(Page *p)
{
    Object *g, *ts, *tu;
    int i;
    p->wintitle = "akPNG Preferences";
    akc_base = "akPNG";
    akc_cur = &cfg;
    alpha_bad = picdt_alpha_bad();
    load(ENVFILE);                   /* start: ENV only (0x580) */
    take_snap();
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->menu[0].label = "Load Task..."; p->menu[0].key = "T"; p->menu[0].hook = &loadtask_hook;
    g = ColGroup(2), GroupFrameT("General"), End;
    if (!g) return NULL;
    for (i = 0; i < 3; i++) {
        cy[i] = CycleObject, MUIA_Cycle_Entries, entries[i], MUIA_CycleChain, 1, End;
        DoMethod(cy[i], MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&gad_hook, i);
        DoMethod(g, OM_ADDMEMBER, (ULONG)MUI_MakeObject(MUIO_Label, (ULONG)labels[i], 0));
        DoMethod(g, OM_ADDMEMBER, (ULONG)cy[i]);
    }
    g = VGroup,
        Child, g,
        Child, HGroup, GroupFrameT("Task"), MUIA_Group_SameSize, TRUE,
            Child, ts = MUI_MakeObject(MUIO_Button, (ULONG)"Sa_ve"),
            Child, tu = MUI_MakeObject(MUIO_Button, (ULONG)"Us_e"),
            End,
        Child, VSpace(0),
        End;
    if (!g) return NULL;
    DoMethod(ts, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Application, 2, MUIM_CallHook, (ULONG)&akc_tsave_hook);
    DoMethod(tu, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Application, 2, MUIM_CallHook, (ULONG)&akc_tuse_hook);
    built = 1;
    show();
    return g;
}

static void ex(void)
{
    built = 0;
    akc_pw = akc_plist = NULL;       /* disposed with the application */
    akc_free(&cfg);
    free(snap); snap = NULL;
}
#endif

static const Module mod = {
    .name = "PNGDatatype", .title = "akPNG", .version = "0.4", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Datatypes/akPNGPrefs",
    .categories = AP_CATEGORY_DATATYPES,
    .page = PAGE(page), .wintitle = "akPNG Preferences", .exit = EXIT(ex),
    .write = WRITE(write_png),
};

AP_INFO("Renaud Schweingruber",
        "akPNGPrefs 45.95 (Andreas Kleinert)",
        "Settings of the akPNG picture datatype (ENV:Datatypes/akPNG.prefs), with per-program settings.")
AP_MODULE(mod, PNGDatatype, "0.4 (25.11.2026)")
