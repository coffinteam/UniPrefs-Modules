/* input_os3x9.h - input.prefs as the ReAction Input editors of AmigaOS 3.5 (44.16) and 3.9 (45.1) edit
 * it: mouse speed and acceleration, double-click delay, key repeat delay and rate, keymap. Both are the
 * same program (same GUI resource, file code, defaults, ranges and events, docs/input-os35-spec-2026-11-24.md);
 * INPUT_OS35 selects the one 3.5 difference, the time texts "%ld.%02ld s" (a fixed point, no catalog "s").
 * IN45 (docs/input-os39-spec-2026-11-24.md) adds what the 45.1 audit of 25.11 found; 44.16 has the same code
 * at the offsets given there, so it applies to Input_OS35 too.
 * Included by Input_OS39.c and Input_OS35.c, which hold only their descriptors. */
#define IN45 1                         /* both: 44.16 has the same code (25.11) */

/* ---- Input (ENV:Sys/input.prefs, INPT) ---------------------------------- */

static const char *const mspeed_names[] = { "Slow", "Medium", "Fast", NULL };
static const s32 mspeed_values[] = { 4, 2, 1 };

static const PChunkSel input_ch[] = { { PF_ID('I','N','P','T'), 44, 0, 0, 0 } };
static const Key input_keys[] = {
    { .name = "Keymap", .label = "Keymap", .type = KT_STR, .off = 0, .size = 16, .min = NOR,
      .help = "Name of the keymap in DEVS:Keymaps" },
    { .name = "MouseSpeed", .label = "Mouse Speed", .type = KT_ENUM, .off = 16, .size = 2,
      .names = mspeed_names, .values = mspeed_values, .min = NOR, .help = "Pointer ticks 4, 2 or 1" },
    { .name = "MouseAccel", .label = "Mouse acceleration", .type = KT_BOOL, .off = 42, .size = 2, .min = NOR },
    /* the ranges of Input 45.1's sliders: 1..200 and 1..75 steps of 20 ms, rate 248..0 ms in 2 ms */
    { .name = "DoubleClick", .label = "Double-click delay (ms)", .type = KT_MS, .off = 18, .min = 20, .max = 4000 },
    { .name = "RepeatDelay", .label = "Key repeat delay (ms)", .type = KT_MS, .off = 26, .min = 20, .max = 1500 },
    { .name = "RepeatRate", .label = "Key repeat rate (ms)", .type = KT_MS, .off = 34, .min = 0, .max = 248,
      .help = "Time between two repeats" },
};

/* Input 45.1's defaults (its data 0x2b8): usa1, Fast, double-click 1.5 s, delay 0.6 s, rate 0.05 s */
static void input_init(PFile *pf)
{
    u8 *d = pf_need(pf, &input_ch[0], NULL);
    if (!d) return;
    memcpy(d, "usa1", 5);
    d[17] = 1;                          /* PointerTicks: Fast */
    d[21] = 1; d[23] = 0x07; d[24] = 0xa1; d[25] = 0x20;   /* double-click 1 s + 500000 us */
    d[31] = 0x09; d[32] = 0x27; d[33] = 0xc0;              /* repeat delay 600000 us */
    d[39] = 0x00; d[40] = 0xc3; d[41] = 0x50;              /* repeat rate 50000 us */
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
#include <devices/inputevent.h>
#include <devices/keymap.h>
#include <intuition/sghooks.h>
#include <intuition/preferences.h>
#include <libraries/locale.h>
#include <dos/exall.h>
#include <intuition/gadgetclass.h>
#define __NOLIBBASE__
#include <proto/locale.h>
#include <proto/keymap.h>

/* ---- Input, as Input 45.1 does it ----------------------------------------
 * The settings are applied at once (GetPrefs, the five fields, SetPrefs),
 * after each change and after every menu that loads values; the values of
 * start-up are applied back before Save/Use/Cancel. */

static Page *ipg;
static Bind *tb[3], *speed_b, *accel_b, *map_b;     /* DoubleClick, RepeatDelay, RepeatRate */
static Object *tsl[3], *ttx[3], *test_str, *show_field, *dc_field, *maps;
static int applied;                       /* the system has values of this page, not of start-up */

/* slider level <-> milliseconds, as 0x26fc/0x2c42/0x27e2 */
static LONG lv_to_ms(int i, LONG lv) { return i == 2 ? (125 - lv) * 2 : lv * 20; }
static LONG ms_to_lv(int i, LONG ms) { return i == 2 ? 125 - ms / 2 : ms / 20; }

#ifdef INPUT_OS35
/* 44.16: "%ld.%02ld s" (C:0x27ac): seconds, a fixed point, hundredths, a fixed " s" */
static void time_text(int i)
{
    static char txt[3][32];
    LONG lv = 0, ms;
    get(tsl[i], MUIA_Numeric_Value, &lv);
    ms = lv_to_ms(i, lv);
    snprintf(txt[i], sizeof(txt[i]), "%ld.%02ld s", (long)(ms / 1000), (long)((ms % 1000) / 10));
    set(ttx[i], MUIA_Text_Contents, (ULONG)txt[i]);
}
#define IN39_TIME_WIDTH "0000 s"           /* 44.16's resource text (D:0x22d8) */
#else
#define IN39_TIME_WIDTH TR(3019, "0.00 s")   /* the resource's width text (45.1 table 0x23e6) */
static int raw_time(const ModState *st, int i, LONG *sec, ULONG *mic);
/* 0x2524: "%ld%s%02ld %s" of the INPT timeval (seconds, the locale's decimal point, micros / 10000, catalog
 * 3018), not of the slider: a value read keeps its digits until its slider moves */
static void time_text(int i)
{
    static char txt[3][32];
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    LONG sec;
    ULONG mic;
    if (!ipg || !raw_time(&ipg->st, i, &sec, &mic)) {
        LONG ms = atol(value_get(tb[i]));
        sec = ms / 1000;
        mic = (ULONG)(ms % 1000) * 1000;
    }
    snprintf(txt[i], sizeof(txt[i]), "%ld%s%02lu %s", (long)sec,
             loc && loc->loc_DecimalPoint ? (char *)loc->loc_DecimalPoint : ".", (unsigned long)(mic / 10000),
             TR(3018, "s"));
    if (loc) CloseLocale(loc);
    if (LocaleBase) CloseLibrary(LocaleBase);
    set(ttx[i], MUIA_Text_Contents, (ULONG)txt[i]);
}
#endif

#ifdef IN45
/* the timeval of field i (0 DoubleClick, 1 RepeatDelay, 2 RepeatRate) in st; 1 = the page still shows it (45.1
 * writes a timeval only when its slider moves, 0x2a7a/0x2c42/0x2cc8) */
static int raw_time(const ModState *st, int i, LONG *sec, ULONG *mic)
{
    u8 *d = pf_find((PFile *)&st->pf, &input_ch[0], NULL);
    if (!d) return 0;
    d += 18 + 8 * i;
    *sec = (LONG)((ULONG)d[0] << 24 | (ULONG)d[1] << 16 | (ULONG)d[2] << 8 | d[3]);
    *mic = (ULONG)d[4] << 24 | (ULONG)d[5] << 16 | (ULONG)d[6] << 8 | d[7];
    return st == &ipg->start || (ULONG)*sec * 1000 + *mic / 1000 == (ULONG)atol(value_get(tb[i]));
}

/* 0x22ae: GetPrefs, the INPT's PointerTicks, three timevals and MOUSE_ACCEL, SetPrefs(232, FALSE): the
 * page's INPT (a speed button, Accelerated, the sliders as they set it), or the one of start-up (0x3426) */
static void apply(int startup)
{
    struct Preferences pr;
    const ModState *st;
    LONG sec[3], k, ticks = 0, accel = 0;
    ULONG mic[3];
    const Key *key;
    if (!ipg || (startup && !ipg->start_ok)) return;
    st = startup ? &ipg->start : &ipg->st;
    for (k = 0; k < 3; k++)
        if (!raw_time(st, k, &sec[k], &mic[k])) {
            LONG ms = atol(value_get(tb[k]));
            sec[k] = ms / 1000;
            mic[k] = (ULONG)(ms % 1000) * 1000;
        }
    if ((key = key_find(ipg->m, "MouseSpeed"))) key_raw_get((ModState *)st, key, &ticks);
    if ((key = key_find(ipg->m, "MouseAccel"))) key_raw_get((ModState *)st, key, &accel);
    if (!startup) {
        static const LONG tv[3] = { 4, 2, 1 };       /* the buttons 42, 43, 44 (0x28e4, 0x2950, 0x29ba) */
        LONG sel = 0;
        for (k = 0; speed_b && k < speed_b->ntog && k < 3; k++) {
            get(speed_b->tog[k], MUIA_Selected, &sel);
            if (sel) { ticks = tv[k]; break; }
        }
        sel = 0;
        if (accel_b && accel_b->o) { get(accel_b->o, MUIA_Selected, &sel); accel = sel; }
    }
    GetPrefs(&pr, sizeof(pr));
    pr.PointerTicks = (WORD)ticks;
    pr.DoubleClick.tv_secs = sec[0]; pr.DoubleClick.tv_micro = mic[0];
    pr.KeyRptDelay.tv_secs = sec[1]; pr.KeyRptDelay.tv_micro = mic[1];
    pr.KeyRptSpeed.tv_secs = sec[2]; pr.KeyRptSpeed.tv_micro = mic[2];
    if ((WORD)accel) pr.EnableCLI |= MOUSE_ACCEL; else pr.EnableCLI &= ~MOUSE_ACCEL;
    SetPrefs(&pr, sizeof(pr), FALSE);
    applied = !startup;
}
#else
/* the values shown into the system (0x22ae), or the start-up values */
static void apply(int startup)
{
    struct Preferences pr;
    LONG ms[3], ticks = 1, accel = 0, k;
    char v[16];
    const Key *key;
    if (!ipg) return;
    if (startup) {
        if (!ipg->start_ok) return;
        for (k = 0; k < 3; k++) {
            static const char *const n[3] = { "DoubleClick", "RepeatDelay", "RepeatRate" };
            v[0] = 0;
            if ((key = key_find(ipg->m, n[k]))) key_get(&ipg->start, key, v, sizeof(v));
            ms[k] = atol(v);
        }
        if ((key = key_find(ipg->m, "MouseSpeed"))) key_raw_get(&ipg->start, key, &ticks);
        if ((key = key_find(ipg->m, "MouseAccel"))) key_raw_get(&ipg->start, key, &accel);
    } else {
        for (k = 0; k < 3; k++) { LONG lv = 0; get(tsl[k], MUIA_Numeric_Value, &lv); ms[k] = lv_to_ms(k, lv); }
        ticks = atol(value_get(speed_b)) ? atol(value_get(speed_b)) : 1;
        accel = !strcmp(value_get(accel_b), "Yes");
    }
    GetPrefs(&pr, sizeof(pr));
    pr.PointerTicks = (WORD)ticks;
    pr.DoubleClick.tv_secs = ms[0] / 1000; pr.DoubleClick.tv_micro = (ms[0] % 1000) * 1000;
    pr.KeyRptDelay.tv_secs = ms[1] / 1000; pr.KeyRptDelay.tv_micro = (ms[1] % 1000) * 1000;
    pr.KeyRptSpeed.tv_secs = ms[2] / 1000; pr.KeyRptSpeed.tv_micro = (ms[2] % 1000) * 1000;
    if (accel) pr.EnableCLI |= MOUSE_ACCEL; else pr.EnableCLI &= ~MOUSE_ACCEL;
    SetPrefs(&pr, sizeof(pr), FALSE);
    applied = !startup;
}
#endif

/* a loaded keymap file's node looks like a KeyMapNode: its name and the eight tables in memory. The editors also
 * want the node named as the file (Stricmp) and refuse it else ("Could not load keymap file"); keymaps whose node
 * has another name (a copy renamed: Catalan = "e", d = "UAE_German", si = "slo-d" on the user's system) are taken
 * here (user 28.11.2026) */
static int keymap_node_ok(struct KeyMapNode *kn)
{
    struct KeyMap *k = &kn->kn_KeyMap;
    APTR t[8];
    int i;
    t[0] = k->km_LoKeyMapTypes; t[1] = k->km_LoKeyMap; t[2] = k->km_LoCapsable; t[3] = k->km_LoRepeatable;
    t[4] = k->km_HiKeyMapTypes; t[5] = k->km_HiKeyMap; t[6] = k->km_HiCapsable; t[7] = k->km_HiRepeatable;
    if (!kn->kn_Node.ln_Name || !TypeOfMem(kn->kn_Node.ln_Name)) return 0;
    for (i = 0; i < 8; i++) if (!t[i] || !TypeOfMem(t[i])) return 0;
    return 1;
}

/* the keyboard test field: its keymap the chosen one (keymap.resource, or KEYMAPS:<name> loaded) */
static BPTR test_seg;
static struct KeyMap *test_map(const char *name)
{
    struct KeyMapResource *kr = (struct KeyMapResource *)OpenResource((STRPTR)"keymap.resource");
    struct KeyMapNode *kn = NULL;
    char path[80];
    if (test_seg) { UnLoadSeg(test_seg); test_seg = 0; }
    if (kr) {
        Forbid();
        kn = (struct KeyMapNode *)FindName(&kr->kr_List, (STRPTR)name);
        Permit();
        if (kn) return &kn->kn_KeyMap;
    }
    snprintf(path, sizeof(path), "KEYMAPS:%s", name);
    if ((test_seg = LoadSeg((STRPTR)path)) != 0) {
        struct KeyMapNode *ln = (struct KeyMapNode *)((UBYTE *)BADDR(test_seg) + 4);
        /* 44.16 (C:0x269a) and 45.1 want the node named as the file; here any well-formed node (keymap_node_ok) */
        if (!keymap_node_ok(ln)) {
            UnLoadSeg(test_seg);
            test_seg = 0;
            return NULL;
        }
        return &ln->kn_KeyMap;
    }
    return NULL;
}

static void test_clear(void)                 /* cleared and activated (0x2dba) */
{
    struct Gadget *g = NULL;
    set(test_str, STRINGA_TextVal, (ULONG)"");
    get(test_str, MUIA_Boopsi_Object, &g);
    set(win, MUIA_Window_ActiveObject, (ULONG)test_str);
    if (g && _window(win)) ActivateGadget(g, _window(win), NULL);
}

static void map_chosen(void)
{
    char *file = NULL;                       /* a flag list entry starts with its value: the file */
    struct KeyMap *km;
    DoMethod(maps, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&file);
    if (!file) return;
    km = test_map(file);                     /* 44.16 (C:0x26fe), 45.1 alike: cleared first, none when it fails */
    set(test_str, STRINGA_AltKeyMap, (ULONG)km);
    test_clear();
}

HOOK(map_func) { (void)h; (void)o; (void)args; map_chosen(); return 0; }
HOOKDEF(map_hook, map_func);

HOOK(slide_func)                         /* a slider moved: its text; released: applied */
{
    int i = (int)args[0];
    char v[16];
    LONG lv = 0;
    (void)h; (void)o;
    get(tsl[i], MUIA_Numeric_Value, &lv);
    snprintf(v, sizeof(v), "%ld", (long)lv_to_ms(i, lv));
    value_set(tb[i], v);
    time_text(i);
    return 0;
}
HOOKDEF(slide_hook, slide_func);

HOOK(release_func)
{
    int i = (int)args[0];
    (void)h; (void)o;
    apply(0);
    if (i > 0) test_clear();                 /* after the repeat sliders (0x2dba) */
    return 0;
}
static struct Hook release_hook = { { NULL, NULL }, (APTR)release_func, NULL, NULL };

HOOK(change_func) { (void)h; (void)o; (void)args; apply(0); return 0; }   /* speed, accelerated */
HOOKDEF(change_hook, change_func);

/* Show and Test Double-Click, by the system's DoubleClick() and time, as the
 * editor does on its intuiticks: the show field lit for one double-click
 * time; "Click again" cleared after 3 s, the verdict after 1 s */
static int show_on, test_state, test_ticks;
static ULONG show_s, show_m, test_s, test_m;

/* the intuiticks of the window, as the editor uses them: a small object of the page listens to them */
static struct MUI_CustomClass *tick_mcc;
struct TickData { struct MUI_EventHandlerNode ehn; int added; };
static void tick(void);
static int slider_down = -1;                /* the slider pressed: its release is the editor's GADGETUP */
static struct Hook release_hook;

static ULONG tick_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                           register Msg msg __asm("a1"))
{
    struct TickData *d = INST_DATA(cl, obj);
    switch (msg->MethodID) {
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        d->ehn.ehn_Object = obj;
        d->ehn.ehn_Class = cl;
        d->ehn.ehn_Events = IDCMP_INTUITICKS | IDCMP_MOUSEBUTTONS;
        d->ehn.ehn_Priority = 1;             /* before the sliders: a MUI slider tells no release */
        DoMethod(_win(obj), MUIM_Window_AddEventHandler, (ULONG)&d->ehn);
        d->added = 1;
        return TRUE;
    case MUIM_Cleanup:
        if (d->added) { DoMethod(_win(obj), MUIM_Window_RemEventHandler, (ULONG)&d->ehn); d->added = 0; }
        break;
    case MUIM_HandleEvent: {
        struct IntuiMessage *im = ((struct MUIP_HandleEvent *)msg)->imsg;
        if (im && im->Class == IDCMP_INTUITICKS && (show_on || test_state)) tick();
        if (im && im->Class == IDCMP_MOUSEBUTTONS) {
            int i;
            if (im->Code == SELECTDOWN) {
                slider_down = -1;
                for (i = 0; i < 3; i++) {
                    LONG dis = 0;
                    if (!tsl[i] || !_win(tsl[i])) continue;
                    get(tsl[i], MUIA_Disabled, &dis);
                    if (!dis && im->MouseX >= _left(tsl[i]) && im->MouseX <= _right(tsl[i]) && im->MouseY >= _top(tsl[i]) && im->MouseY <= _bottom(tsl[i])) slider_down = i;
                }
            } else if (im->Code == SELECTUP && slider_down >= 0) {
                /* after the slider has let the mouse go (this handler runs first): the field can then be
                 * activated */
                DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 3, MUIM_CallHook, (ULONG)&release_hook,
                         (ULONG)slider_down);
                slider_down = -1;
            }
        }
        return 0;                            /* never eaten */
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

static void tick(void)
{
    ULONG s, m;
    CurrentTime(&s, &m);
    if (show_on && !DoubleClick(show_s, show_m, s, m)) {
        set(show_field, MUIA_Background, MUII_TextBack);
        show_on = 0;
    }
#ifdef IN45
    /* "Click again" for 30 intuiticks, the verdict for 10, counted as 45.1 counts them (0x2e1e): the
     * window's intuiticks, which stop while it is inactive */
    if (test_state && --test_ticks <= 0) {
#else
    /* "Click again" for 30 intuiticks (3 s), the verdict for 10 (1 s), counted in time */
    if (test_state && (LONG)((s - test_s) * 10 + ((LONG)m - (LONG)test_m) / 100000) >= test_ticks) {
#endif
        set(dc_field, MUIA_Text_Contents, (ULONG)"");
        test_state = 0;
    }
    /* the handler stays until the page closes: removing it from its own call breaks MUI's loop */
}

HOOK(dcshow_func)
{
    (void)h; (void)o; (void)args;
#ifdef IN45
    if (show_on) return 0;                   /* 0x2b10: a press while the field is lit does nothing */
#endif
    CurrentTime(&show_s, &show_m);
    set(show_field, MUIA_Background, MUII_SHINE);
    show_on = 1;
    return 0;
}
HOOKDEF(dcshow_hook, dcshow_func);

HOOK(dctest_func)
{
    ULONG s, m;
    (void)h; (void)o; (void)args;
    CurrentTime(&s, &m);
    if (test_state != 1) {
        set(dc_field, MUIA_Text_Contents, (ULONG)TR(3015, " Click again"));
        test_s = s; test_m = m;
        test_state = 1;
        test_ticks = 30;
    } else {
        set(dc_field, MUIA_Text_Contents, (ULONG)(DoubleClick(test_s, test_m, s, m) ? TR(3016, " Double-clicked")
                                                                                    : TR(3017, " Too slow")));
        test_state = 2;
        test_s = s; test_m = m;
        test_ticks = 10;
    }
    return 0;
}
HOOKDEF(dctest_hook, dctest_func);

/* three mouse pictures, like the original's Mouse Speed buttons */
static Object *speed_buttons(Page *p)
{
    Object *g = HGroup, End;
    Bind *b;
    int i, j;
    if (!g) return NULL;
    b = speed_b = bind(p, "MouseSpeed", g, AD_TOGGLES, NULL);
    for (i = 0; i < 3; i++) {
        Object *t = art_new(ART_MOUSE, ARTA_Value, i, ButtonFrame, MUIA_Background, MUII_ButtonBack,
                            MUIA_InputMode, MUIV_InputMode_Immediate, TAG_DONE);
        if (!t) continue;
        DoMethod(g, OM_ADDMEMBER, (ULONG)t);
        if (b) b->tog[b->ntog++] = t;
    }
    if (b)
        for (i = 0; i < b->ntog; i++) {
            for (j = 0; j < b->ntog; j++)
                if (i != j)
                    DoMethod(b->tog[i], MUIM_Notify, MUIA_Selected, TRUE, (ULONG)b->tog[j], 3,
                             MUIM_NoNotifySet, MUIA_Selected, FALSE);
            DoMethod(b->tog[i], MUIM_Notify, MUIA_Selected, TRUE, MUIV_Notify_Application, 2, MUIM_CallHook,
                     (ULONG)&change_hook);
        }
    return g;
}

/* Keymap names: the file comment, else Input 45.1's table (data 0x2e8,
 * whole names; it matches by prefix, a bug), else the file name; the
 * built-in "American" (usa1) always there; flags LOCALE:Flags/Keymaps/<file> */
static const char *const keymap_names[15][2] = {
    { "cdn", "Canadien Fran\xE7" "ais" }, { "ch1", "Suisse" }, { "ch2", "Schweiz" },
    { "d", "Deutsch" }, { "dk", "Dansk" }, { "e", "Espa\xF1ol" },
    { "f", "Fran\xE7" "ais" }, { "gb", "British" }, { "i", "Italiana" },
    { "n", "Norsk" }, { "po", "Portugu\xEAs" }, { "s", "Svenskt" },
    { "usa0", "American (A1000)" }, { "usa2", "Dvorak" }, { "usa3", "American (A600)" },
};

static void add_map(Object *l, const char *file, const char *comment)
{
    char shown[120], line[300];
    unsigned i;
    while (*comment == ' ') comment++;
    if (*comment) snprintf(shown, sizeof(shown), "%s", comment);
    else {
        snprintf(shown, sizeof(shown), "%s", file);
        for (i = 0; i < 15; i++)
            if (!Stricmp((STRPTR)file, (STRPTR)keymap_names[i][0])) { snprintf(shown, sizeof(shown), "%s", keymap_names[i][1]); break; }
    }
    snprintf(line, sizeof(line), "%s\t%s\t%s", shown, file, file);
    DoMethod(l, MUIM_List_InsertSingle, (ULONG)line, MUIV_List_Insert_Sorted);   /* by shown name, Stricmp */
}

/* every directory of KEYMAPS: (a multi-directory assign), files but #?.info */
static void fill_keymaps(Object *l)
{
    struct DevProc *dp = NULL;
    char pat[32];
    /* the built-in keymap: "American" in the editors (45.1 0x1f3c fixed, 44.16 its catalog); named as the
     * FileNotes of the keymap files, "English (US)" (user 28.11.2026) */
    add_map(l, "usa1", "English (US)");
    if (ParsePatternNoCase((STRPTR)"~(#?.info)", (STRPTR)pat, sizeof(pat)) < 0) return;
    while ((dp = GetDeviceProc((STRPTR)"KEYMAPS:", dp)) != NULL) {
        BPTR lock = dp->dvp_Lock ? DupLock(dp->dvp_Lock) : Lock((STRPTR)"KEYMAPS:", ACCESS_READ);
        struct ExAllControl *eac;
        UBYTE *buf;
        if (!lock) continue;
        eac = AllocDosObject(DOS_EXALLCONTROL, NULL);
        buf = AllocVec(2048, MEMF_ANY);
        if (eac && buf) {
            int more;
            eac->eac_LastKey = 0;
            eac->eac_MatchString = (UBYTE *)pat;
            do {
                struct ExAllData *ed;
                more = ExAll(lock, (struct ExAllData *)buf, 2048, ED_COMMENT, eac);
                if (!more && IoErr() != ERROR_NO_MORE_ENTRIES) break;
                for (ed = eac->eac_Entries ? (struct ExAllData *)buf : NULL; ed; ed = ed->ed_Next)
                    if (ed->ed_Type < 0) add_map(l, (char *)ed->ed_Name, ed->ed_Comment ? (char *)ed->ed_Comment : "");
            } while (more);
        }
        if (buf) FreeVec(buf);
        if (eac) FreeDosObject(DOS_EXALLCONTROL, eac);
        UnLock(lock);
        if (!(dp->dvp_Flags & DVPF_ASSIGN)) break;
    }
    if (dp) FreeDeviceProc(dp);
}

/* the gadgets from the values (after page_show and every menu), applied */
static void input_after(Page *p)
{
    int i;
    LONG ticks = 0;
    const Key *k;
    ipg = p;
    for (i = 0; i < 3; i++) {
        LONG ms = atol(value_get(tb[i])), lv = ms_to_lv(i, ms);
        nnset(tsl[i], MUIA_Numeric_Value, lv);
        time_text(i);
    }
    /* Slow for ticks above 2, Medium for 2, Fast for 1, none for 0 (0x2602) */
    if ((k = key_find(p->m, "MouseSpeed")) && key_raw_get(&p->st, k, &ticks) == 0 && speed_b && speed_b->ntog == 3)
        for (i = 0; i < 3; i++)
            nnset(speed_b->tog[i], MUIA_Selected, (i == 0 && ticks > 2) || (i == 1 && ticks == 2) || (i == 2 && ticks == 1));
    apply(0);
}

/* Save, Use: the start-up values back first; IPrefs then applies the file */
static int input_before(Page *p)
{
    (void)p;
    if (applied) apply(1);
    return 1;
}

static void input_exit(void)
{
    if (applied) apply(1);                   /* Cancel: the start-up values */
    if (test_seg) { UnLoadSeg(test_seg); test_seg = 0; }
    if (tick_mcc) { MUI_DeleteCustomClass(tick_mcc); tick_mcc = NULL; }
    ipg = NULL;
}

static Object *page_input(Page *p)
{
    static const char *const keys[3] = { "DoubleClick", "RepeatDelay", "RepeatRate" };
    static const LONG lab_id[3] = { 3007, 3011, 3012 };
    static const char *const lab_def[3] = { "Double-Click Delay:", "Key Repeat Delay:", "Key Repeat Rate:" };
    static const LONG lo[3] = { 1, 1, 1 }, hi[3] = { 200, 75, 125 };
    Object *mouse, *mcols, *kcols, *bdc, *bshow;
    int i;
    p->wintitle = TR(3000, "Input Preferences");
    if (!tick_mcc) tick_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Rectangle, NULL, sizeof(struct TickData),
                                                (APTR)tick_dispatch);
    mcols = ColGroup(3), End;
    kcols = ColGroup(3), End;
    for (i = 0; i < 3; i++) {
        tb[i] = bind(p, keys[i], NULL, AD_VALUE, NULL);
        ttx[i] = text_fixed(IN39_TIME_WIDTH);
        tsl[i] = slider(lo[i], hi[i], 1);
        DoMethod(tsl[i], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&slide_hook, i);
        DoMethod(i ? kcols : mcols, OM_ADDMEMBER, (ULONG)Label2(TR(lab_id[i], lab_def[i])));
        DoMethod(i ? kcols : mcols, OM_ADDMEMBER, (ULONG)ttx[i]);
        DoMethod(i ? kcols : mcols, OM_ADDMEMBER, (ULONG)tsl[i]);
    }
    /* a strgclass gadget, as the editor's: it types with the chosen keymap (STRINGA_AltKeyMap) */
    test_str = BoopsiObject, StringFrame, MUIA_Boopsi_ClassID, "strgclass",
        MUIA_Boopsi_MinWidth, 40, MUIA_Boopsi_MinHeight, 12, MUIA_Boopsi_MaxHeight, 12,
        MUIA_Boopsi_Remember, STRINGA_AltKeyMap,
        GA_Left, 0, GA_Top, 0, GA_Width, 0, GA_Height, 0,
#ifdef IN45
        STRINGA_MaxChars, 100,                    /* the resource's (D:0x1daa) */
#else
        STRINGA_MaxChars, 80,
#endif
        End;
    DoMethod(kcols, OM_ADDMEMBER, (ULONG)Label2(TR(3013, "Keyboard Test:")));
    DoMethod(kcols, OM_ADDMEMBER, (ULONG)HSpace(0));
    DoMethod(kcols, OM_ADDMEMBER, (ULONG)test_str);
    maps = flaglist_new("Keymaps");
    fill_keymaps(maps);
    map_b = bind(p, "Keymap", maps, AD_LIST, NULL);
    DoMethod(maps, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&map_hook);
    {
        Object *acc = check_row(p, "MouseAccel", TR(3006, "Accelerated"));
        accel_b = &p->b[p->nb - 1];
        DoMethod(accel_b->o, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Application, 2, MUIM_CallHook,
                 (ULONG)&change_hook);
        mouse = VGroup, GroupFrameT(TR(3004, "Mouse")),
            Child, HGroup, Child, Label1(TR(3005, "Mouse Speed:")), Child, speed_buttons(p), End,
            Child, acc,
            Child, mcols,
            Child, HGroup,
                Child, show_field = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
                Child, bshow = SimpleButton(TR(3008, "< Show Double-Click")),
                End,
            Child, HGroup,
                Child, dc_field = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
                Child, bdc = SimpleButton(TR(3009, "< Test Double-Click")),
                End,
            tick_mcc ? Child : TAG_IGNORE, tick_mcc ? NewObject(tick_mcc->mcc_Class, NULL, MUIA_FixHeight, 0, MUIA_VertWeight, 0, TAG_DONE) : NULL,
            End;
    }
    if (bdc) DoMethod(bdc, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&dctest_hook);
    if (bshow) DoMethod(bshow, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&dcshow_hook);
    return HGroup,
        Child, VGroup, MUIA_Weight, 110,
            Child, mouse,
            Child, VGroup, GroupFrameT(TR(3010, "Keyboard")), Child, kcols, End,
            Child, VSpace(0),
            End,
        Child, VGroup, GroupFrameT(TR(3014, "Keyboard Type")), Child, listview(maps), End,
        End;
}

#endif
