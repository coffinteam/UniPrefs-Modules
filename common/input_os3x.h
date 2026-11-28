/* input_os3x.h - input.prefs as AmigaOS 3.1 Input 40.2 and AmigaOS 3.0 Input 39.2 edit it.
 *
 * Shared by modules/Input_OS31 and modules/Input_OS30: the disassembly of the two load files shows
 * the same behaviour everywhere the user can see it (docs/input-os31-os30-spec-2026-11-24.md). Offsets
 * below are in the 3.1 file (hunk 0 code, hunk 1 data); the 3.0 file has the same code a few bytes off.
 * Include it after kit.h; the module then gives its descriptor. */
#ifndef INPUT_OS3X_H
#define INPUT_OS3X_H

/* IN3X_OS 314: AmigaOS 3.1.4 Input 45.3 (modules/Input_OS314, docs/input-os314-spec-2026-11-24.md): the same
 * file, values, events and live effects, another window (group frames) and the keymap's list name always
 * taken (0x1e88). Defined before the include; 31 (3.1 and 3.0) otherwise. *
 * IN3X_OS 323: AmigaOS 3.2.3 Input 47.9 (modules/Input_OS323, docs/input-os323-spec-2026-11-24.md): what 3.1.4
 * does, in a font-scaled window whose right frame is wider (frames 390 and 212 at topaz 8, 3.1.4 400 and 172). */
#ifndef IN3X_OS
#define IN3X_OS 31
#endif

/* ---- input.prefs: FORM PREF, PRHD (6 zero bytes), INPT (44 bytes) --------
 * Read: ReadChunkBytes(44) into the buffer, a shorter INPT chunk is an error (0x15dc).
 * Write: PRHD of zeros, then PushChunk INPT 44 and the 44 bytes (0x1658, 0x2c0e). */

static const char *const in3x_speed_names[] = { "Slow", "Medium", "Fast", NULL };
static const s32 in3x_speed_values[] = { 4, 2, 1 };          /* slider levels 1, 2, 3 (0x1f96) */
static const char *const in3x_accel_names[] = { "No", "Yes", NULL };
static const s32 in3x_accel_values[] = { 0, 128 };           /* the gadget's GFLG_SELECTED bit (0x1fb0) */

static const PChunkSel in3x_ch[] = { { PF_ID('I','N','P','T'), 44, 0, 0, 0 } };
static const Key in3x_keys[] = {
    { .name = "Keymap", .label = "Keyboard Type", .type = KT_STR, .off = 0, .size = 16, .min = NOR,
      .help = "File name of the keymap in KEYMAPS:" },
    { .name = "MouseSpeed", .label = "Mouse Speed", .type = KT_ENUM, .off = 16, .size = 2,
      .names = in3x_speed_names, .values = in3x_speed_values, .min = NOR,
      .help = "Pointer ticks 4, 2 or 1 (slider 1, 2, 3)" },
    /* the slider ranges (0x1c32): 1..200 and 1..75 steps of 20 ms, rate level 1..125 = 248..0 ms */
    { .name = "DoubleClick", .label = "Double-Click Delay (ms)", .type = KT_MS, .off = 18, .min = 20, .max = 4000 },
    { .name = "RepeatDelay", .label = "Key Repeat Delay (ms)", .type = KT_MS, .off = 26, .min = 20, .max = 1500 },
    { .name = "RepeatRate", .label = "Key Repeat Rate (ms)", .type = KT_MS, .off = 34, .min = 0, .max = 248,
      .help = "Time between two repeats" },
    { .name = "MouseAccel", .label = "Acceleration", .type = KT_ENUM, .off = 42, .size = 2,
      .names = in3x_accel_names, .values = in3x_accel_values, .min = NOR,
      .help = "Written as 128 (0x0080) when on, as the editor writes it" },
};

/* the defaults (0x14fa): usa1, ticks 1, double-click 1 s + 500000 us, repeat delay 0 + 600000 us,
 * repeat rate 0 + 50000 us, acceleration 0 */
static void in3x_init(PFile *pf)
{
    u8 *d = pf_need(pf, &in3x_ch[0], NULL);
    if (!d) return;
    memset(d, 0, 44);
    memcpy(d, "usa1", 5);
    d[17] = 1;                                              /* PointerTicks */
    d[21] = 1; d[23] = 0x07; d[24] = 0xa1; d[25] = 0x20;    /* DoubleClick 1 s, 500000 us */
    d[31] = 0x09; d[32] = 0x27; d[33] = 0xc0;               /* KeyRptDelay 600000 us */
    d[39] = 0x00; d[40] = 0xc3; d[41] = 0x50;               /* KeyRptSpeed 50000 us */
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
#include <devices/inputevent.h>
#include <devices/keymap.h>
#include <intuition/sghooks.h>
#include <intuition/preferences.h>
#include <dos/exall.h>
#include <intuition/gadgetclass.h>
#define __NOLIBBASE__
#include <proto/keymap.h>

/* ---- the page ------------------------------------------------------------
 * The values are applied at once (GetPrefs, the five fields, SetPrefs, 0x1a82) when the page shows,
 * after every menu that loads values and after each change of a slider or of Acceleration. Save and
 * Use leave them (IPrefs applies the file); Cancel puts back the system's values of before. */

static Page *in3x_pg;
static Bind *in3x_b[4], *in3x_accel_b, *in3x_map_b;   /* MouseSpeed, DoubleClick, RepeatDelay, RepeatRate */
static Object *in3x_sl[4], *in3x_lv[4], *in3x_acc, *in3x_test, *in3x_show, *in3x_dcf, *in3x_list;
static int in3x_applied, in3x_sys_ok;
static struct Preferences in3x_sys;                    /* the system's values before the page applied any */

/* slider level <-> value, as 0x1c32 (to the slider) and 0x1f96..0x218a (from it) */
static LONG in3x_level(int i, LONG v)
{
    LONG l;
    switch (i) {
    case 0: l = 4 - v; return l ? l : 1;                /* ticks 4 or 3 -> 1, 2 -> 2, 1 -> 3 */
    case 3: return 125 - v / 2;                         /* rate: 125 - us/2000 */
    default: return v / 20;                             /* us/20000 + s*50 */
    }
}
static LONG in3x_value(int i, LONG l)
{
    switch (i) {
    case 0: l = 4 - l; return l == 3 ? 4 : l;
    case 3: return (125 - l) * 2;
    default: return l * 20;
    }
}

static LONG in3x_ticks(const char *v)
{
    int k;
    for (k = 0; k < 3; k++)
        if (!Stricmp((STRPTR)v, (STRPTR)in3x_speed_names[k])) return in3x_speed_values[k];
    return atol(v);
}

/* the shown values into the system (0x1a82), or the system's own values back */
static void in3x_apply(int back)
{
    struct Preferences pr;
    LONG ms[3], k;
    const char *a;
    if (back) {
        if (in3x_applied && in3x_sys_ok) SetPrefs(&in3x_sys, sizeof(in3x_sys), FALSE);
        in3x_applied = 0;
        return;
    }
    if (!in3x_pg) return;
    GetPrefs(&pr, sizeof(pr));
    if (!in3x_applied) { in3x_sys = pr; in3x_sys_ok = 1; }
    for (k = 0; k < 3; k++) ms[k] = atol(value_get(in3x_b[k + 1]));
    pr.PointerTicks = (WORD)in3x_ticks(value_get(in3x_b[0]));
    pr.DoubleClick.tv_secs = ms[0] / 1000; pr.DoubleClick.tv_micro = (ms[0] % 1000) * 1000;
    pr.KeyRptDelay.tv_secs = ms[1] / 1000; pr.KeyRptDelay.tv_micro = (ms[1] % 1000) * 1000;
    pr.KeyRptSpeed.tv_secs = ms[2] / 1000; pr.KeyRptSpeed.tv_micro = (ms[2] % 1000) * 1000;
    a = value_get(in3x_accel_b);              /* any value but 0 is on (tst.w 42(a2)) */
    if (Stricmp((STRPTR)a, (STRPTR)"No") && strcmp(a, "0")) pr.EnableCLI |= MOUSE_ACCEL;
    else pr.EnableCLI &= ~MOUSE_ACCEL;
    SetPrefs(&pr, sizeof(pr), FALSE);
    in3x_applied = 1;
}

/* the "Could not load keymap file" requester (0x2914: "Program Error", the text, "OK") */
static void in3x_error(LONG id, const char *def)
{
    MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)TR(22, "OK"), (STRPTR)"%s",
                (ULONG)TR(id, def));
}

/* ---- the keymaps (0x10f4) -------------------------------------------------
 * "American" for usa1 first, then each file of each directory of KEYMAPS: but #?.info, inserted
 * before the first entry whose name is not smaller (Stricmp); the name shown is the table's for a
 * known file, else the file name; the file name is kept to 15 characters (ip_Keymap). */
typedef struct { char file[16]; char *shown; } In3xMap;
static In3xMap *in3x_maps;
static int in3x_nmaps, in3x_amaps;

/* the editor's names of the usual keymaps (its data, hunk 0 0x13f2): short labels */
static const char *const in3x_names[15][2] = {
    { "cdn", "Canadien Fran\xE7" "ais" }, { "ch1", "Suisse" }, { "ch2", "Schweiz" },
    { "d", "Deutsch" }, { "dk", "Dansk" }, { "e", "Espa\xF1ol" },
    { "f", "Fran\xE7" "ais" }, { "gb", "British" }, { "i", "Italiana" },
    { "n", "Norsk" }, { "po", "Portugu\xEAs" }, { "s", "Svenskt" },
    { "usa0", "American (A1000)" }, { "usa2", "Dvorak" }, { "usa3", "American (A600)" },
};

static void in3x_add_map(const char *file, const char *shown)
{
    int i, at;
    char *s;
    if (in3x_nmaps == in3x_amaps) {
        In3xMap *n = realloc(in3x_maps, (in3x_amaps + 32) * sizeof(*n));
        if (!n) return;
        in3x_maps = n;
        in3x_amaps += 32;
    }
    if (!shown)                               /* the whole name (the editor matches a prefix, bug 1) */
        for (shown = file, i = 0; i < 15; i++)
            if (!Stricmp((STRPTR)file, (STRPTR)in3x_names[i][0])) { shown = in3x_names[i][1]; break; }
    if (!(s = malloc(strlen(shown) + 1))) return;
    strcpy(s, shown);
    for (at = 0; at < in3x_nmaps; at++)
        if (Stricmp((STRPTR)in3x_maps[at].shown, (STRPTR)s) >= 0) break;
    memmove(&in3x_maps[at + 1], &in3x_maps[at], (in3x_nmaps - at) * sizeof(*in3x_maps));
    snprintf(in3x_maps[at].file, sizeof(in3x_maps[at].file), "%s", file);
    in3x_maps[at].shown = s;
    in3x_nmaps++;
}

static void in3x_free_maps(void)
{
    int i;
    for (i = 0; i < in3x_nmaps; i++) free(in3x_maps[i].shown);
    free(in3x_maps);
    in3x_maps = NULL;
    in3x_nmaps = in3x_amaps = 0;
}

static void in3x_fill_maps(void)
{
    struct DevProc *dp = NULL;
    char pat[32];
    int i;
    in3x_free_maps();
    in3x_add_map("usa1", "English (US)");           /* "American" in the editors (user 28.11.2026) */
    if (ParsePatternNoCase((STRPTR)"~(#?.info)", (STRPTR)pat, sizeof(pat)) >= 0)
        while ((dp = GetDeviceProc((STRPTR)"KEYMAPS:", dp)) != NULL) {
            BPTR lock = dp->dvp_Lock ? DupLock(dp->dvp_Lock) : Lock((STRPTR)"KEYMAPS:", ACCESS_READ);
            struct ExAllControl *eac;
            UBYTE *buf;
            if (!lock) continue;
            eac = AllocDosObject(DOS_EXALLCONTROL, NULL);
            buf = AllocVec(512, MEMF_ANY);
            if (eac && buf) {
                int more;
                eac->eac_LastKey = 0;
                eac->eac_MatchString = (UBYTE *)pat;
                do {
                    struct ExAllData *ed;
                    more = ExAll(lock, (struct ExAllData *)buf, 512, ED_TYPE, eac);
                    if (!more && IoErr() != ERROR_NO_MORE_ENTRIES) break;
                    for (ed = eac->eac_Entries ? (struct ExAllData *)buf : NULL; ed; ed = ed->ed_Next)
                        if (ed->ed_Type < 0) in3x_add_map((char *)ed->ed_Name, NULL);
                } while (more);
            }
            if (buf) FreeVec(buf);
            if (eac) FreeDosObject(DOS_EXALLCONTROL, eac);
            UnLock(lock);
            if (!(dp->dvp_Flags & DVPF_ASSIGN)) break;
        }
    if (dp) FreeDeviceProc(dp);
    DoMethod(in3x_list, MUIM_List_Clear);
    for (i = 0; i < in3x_nmaps; i++)
        DoMethod(in3x_list, MUIM_List_InsertSingle, (ULONG)in3x_maps[i].shown, MUIV_List_Insert_Bottom);
}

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

/* the keyboard test field types with the chosen keymap (0x1b38): keymap.resource by name, else
 * KEYMAPS:<name> loaded (the editor: its node's name the same, Stricmp; here any well-formed node), else none */
static BPTR in3x_seg;
static struct KeyMap *in3x_keymap(const char *name)
{
    struct KeyMapResource *kr;
    struct KeyMapNode *kn = NULL;
    char path[108];
    if (in3x_seg) { UnLoadSeg(in3x_seg); in3x_seg = 0; }
    if (!*name || !(kr = (struct KeyMapResource *)OpenResource((STRPTR)"keymap.resource"))) return NULL;
    Forbid();
    for (kn = (struct KeyMapNode *)kr->kr_List.lh_Head; kn->kn_Node.ln_Succ;
         kn = (struct KeyMapNode *)kn->kn_Node.ln_Succ)
        if (!Stricmp((STRPTR)name, (STRPTR)kn->kn_Node.ln_Name)) break;
    Permit();
    if (kn->kn_Node.ln_Succ) return &kn->kn_KeyMap;
    strcpy(path, "KEYMAPS:");
    AddPart((STRPTR)path, (STRPTR)name, 100);
    if ((in3x_seg = LoadSeg((STRPTR)path)) != 0) {
        kn = (struct KeyMapNode *)((UBYTE *)BADDR(in3x_seg) + 4);
        if (keymap_node_ok(kn))
            return &kn->kn_KeyMap;
        UnLoadSeg(in3x_seg);
        in3x_seg = 0;
    }
    return NULL;
}

static void in3x_test_clear(void)            /* cleared and activated (0x22be) */
{
    struct Gadget *g = NULL;
    set(in3x_test, STRINGA_TextVal, (ULONG)"");
    get(in3x_test, MUIA_Boopsi_Object, &g);
    set(win, MUIA_Window_ActiveObject, (ULONG)in3x_test);
    if (g && _window(win)) ActivateGadget(g, _window(win), NULL);
}

/* the chosen keymap for the test field; its requester when it cannot be loaded */
static void in3x_use_map(int i)
{
    struct KeyMap *km = in3x_keymap(in3x_maps[i].file);
    set(in3x_test, STRINGA_AltKeyMap, (ULONG)km);
    if (!km) in3x_error(3001, "Could not load keymap file");
}

HOOK(in3x_map_func)                          /* a keymap clicked (0x2196): the name taken, not applied */
{
    LONG a = MUIV_List_Active_Off;
    (void)h; (void)o; (void)args;
    get(in3x_list, MUIA_List_Active, &a);
    if (a < 0 || a >= in3x_nmaps) return 0;
    in3x_use_map(a);
    value_set(in3x_map_b, in3x_maps[a].file);
    in3x_test_clear();
    return 0;
}
HOOKDEF(in3x_map_hook, in3x_map_func);

static int in3x_down = -1;                   /* the slider the mouse button holds */

static void in3x_level_text(int i)
{
    static char t[4][8];
    LONG l = 0;
    get(in3x_sl[i], MUIA_Numeric_Value, &l);
    snprintf(t[i], sizeof(t[i]), "%lu", (unsigned long)l);   /* GTSL_LevelFormat "%4lu" */
    set(in3x_lv[i], MUIA_Text_Contents, (ULONG)t[i]);
}

static void in3x_slider_done(int i)          /* GADGETDOWN/GADGETUP of a slider: applied (0x22aa) */
{
    in3x_apply(0);
    if (i >= 2) in3x_test_clear();           /* the key repeat sliders (d4 = 1) */
}

HOOK(in3x_slide_func)
{
    int i = (int)args[0];
    char v[16];
    LONG l = 0;
    (void)h; (void)o;
    get(in3x_sl[i], MUIA_Numeric_Value, &l);
    if (i == 0) snprintf(v, sizeof(v), "%s", in3x_speed_names[l == 1 ? 0 : l == 2 ? 1 : 2]);
    else snprintf(v, sizeof(v), "%ld", (long)in3x_value(i, l));
    value_set(in3x_b[i], v);
    in3x_level_text(i);
    if (in3x_down < 0) in3x_slider_done(i);  /* moved by the keyboard: no mouse release to wait for */
    return 0;
}
HOOKDEF(in3x_slide_hook, in3x_slide_func);

HOOK(in3x_release_func) { (void)h; (void)o; in3x_slider_done((int)args[0]); return 0; }
HOOKDEF(in3x_release_hook, in3x_release_func);

HOOK(in3x_accel_func)                        /* 0x1fb0: GFLG_SELECTED (128) or 0, applied */
{
    LONG s = 0;
    (void)h; (void)o; (void)args;
    get(in3x_acc, MUIA_Selected, &s);
    value_set(in3x_accel_b, s ? "Yes" : "No");
    in3x_apply(0);
    return 0;
}
HOOKDEF(in3x_accel_hook, in3x_accel_func);

/* Show Double-Click (0x1fee): the box lit until DoubleClick() says the time is over, checked at each
 * intuitick; pressed again while lit: nothing. Test Double-Click (0x205e): "Click again" for 30
 * intuiticks (3 s), the verdict for 10 (1 s), counted in time here (no ticks while inactive). */
static int in3x_show_on, in3x_first = 1, in3x_count;
static ULONG in3x_show_s, in3x_show_m, in3x_t_s, in3x_t_m, in3x_c_s, in3x_c_m;

static void in3x_tick(void)
{
    ULONG s, m;
    CurrentTime(&s, &m);
    if (in3x_count && (LONG)((s - in3x_c_s) * 10 + ((LONG)m - (LONG)in3x_c_m) / 100000) >= in3x_count) {
        in3x_count = 0;                       /* 0x2212 */
        set(in3x_dcf, MUIA_Text_Contents, (ULONG)"");
        in3x_first = 1;
    }
    if (in3x_show_on && !DoubleClick(in3x_show_s, in3x_show_m, s, m)) {
        set(in3x_show, MUIA_Background, MUII_TextBack);
        in3x_show_on = 0;
    }
}

HOOK(in3x_show_func)
{
    (void)h; (void)o; (void)args;
    if (in3x_show_on) return 0;
    CurrentTime(&in3x_show_s, &in3x_show_m);
    set(in3x_show, MUIA_Background, MUII_SHINE);   /* the editor fills with HIGHLIGHTTEXTPEN */
    in3x_show_on = 1;
    return 0;
}
HOOKDEF(in3x_show_hook, in3x_show_func);

HOOK(in3x_dctest_func)
{
    ULONG s, m;
    (void)h; (void)o; (void)args;
    CurrentTime(&s, &m);
    if (in3x_first) {                         /* also while a verdict shows (bug 3: the editor ignores it) */
        set(in3x_dcf, MUIA_Text_Contents, (ULONG)TR(3015, " Click again"));
        in3x_t_s = s; in3x_t_m = m;
        in3x_count = 30;
        in3x_first = 0;
    } else {
        set(in3x_dcf, MUIA_Text_Contents, (ULONG)(DoubleClick(in3x_t_s, in3x_t_m, s, m)
                                                  ? TR(3016, " Double-clicked") : TR(3017, " Too slow")));
        in3x_count = 10;
        in3x_first = 1;
    }
    in3x_c_s = s; in3x_c_m = m;
    return 0;
}
HOOKDEF(in3x_dctest_hook, in3x_dctest_func);

/* a small object of the page that gets the window's intuiticks and mouse buttons */
static struct MUI_CustomClass *in3x_mcc;
struct In3xTick { struct MUI_EventHandlerNode ehn; int added; };

static ULONG in3x_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                           register Msg msg __asm("a1"))
{
    struct In3xTick *d = INST_DATA(cl, obj);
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
        int i;
        if (!im) return 0;
        if (im->Class == IDCMP_INTUITICKS && (in3x_show_on || in3x_count)) in3x_tick();
        if (im->Class == IDCMP_MOUSEBUTTONS && im->Code == SELECTDOWN) {
            in3x_down = -1;
            for (i = 0; i < 4; i++) {
                LONG dis = 0;
                if (!in3x_sl[i] || !_win(in3x_sl[i])) continue;
                get(in3x_sl[i], MUIA_Disabled, &dis);
                if (!dis && im->MouseX >= _left(in3x_sl[i]) && im->MouseX <= _right(in3x_sl[i]) &&
                    im->MouseY >= _top(in3x_sl[i]) && im->MouseY <= _bottom(in3x_sl[i])) in3x_down = i;
            }
        } else if (im->Class == IDCMP_MOUSEBUTTONS && im->Code == SELECTUP && in3x_down >= 0) {
            /* after the slider has let the mouse go (this handler runs first) */
            DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 3, MUIM_CallHook, (ULONG)&in3x_release_hook,
                     (ULONG)in3x_down);
            in3x_down = -1;
        }
        return 0;                            /* never eaten */
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* the gadgets from the values (0x1c32: when the page shows and after each menu), then applied; the
 * keymap not in the list: the first entry, its name taken (0x1e72, 0x1f26) */
static void in3x_after(Page *p)
{
    int i;
    in3x_pg = p;
    for (i = 0; i < 4; i++) {
        LONG v = i ? atol(value_get(in3x_b[i])) : in3x_ticks(value_get(in3x_b[0]));
        nnset(in3x_sl[i], MUIA_Numeric_Value, in3x_level(i, v));
        in3x_level_text(i);
    }
    {
        const char *a = value_get(in3x_accel_b);
        nnset(in3x_acc, MUIA_Selected, Stricmp((STRPTR)a, (STRPTR)"No") && strcmp(a, "0"));
    }
    if (in3x_nmaps > 0) {
        const char *k = value_get(in3x_map_b);
        for (i = 0; i < in3x_nmaps; i++)
            if (!Stricmp((STRPTR)k, (STRPTR)in3x_maps[i].file)) break;
        if (i == in3x_nmaps) {
            i = 0;
            value_set(in3x_map_b, in3x_maps[0].file);
        }
#if IN3X_OS >= 314
        else value_set(in3x_map_b, in3x_maps[i].file);   /* 3.1.4: the entry's name always copied (0x1e88) */
#endif
        nnset(in3x_list, MUIA_List_Active, i);     /* GTLV_Selected + GTLV_MakeVisible */
        in3x_apply(0);
        in3x_use_map(i);
    } else
        in3x_apply(0);
}

static int in3x_before(Page *p)              /* Save, Use: the values stay (0x9a4, 0x9d2) */
{
    (void)p;
    in3x_applied = 0;
    return 1;
}

static void in3x_exit(void)
{
    in3x_apply(1);                            /* Cancel: the system's values back (bug 4) */
    if (in3x_seg) { UnLoadSeg(in3x_seg); in3x_seg = 0; }
    if (in3x_mcc) { MUI_DeleteCustomClass(in3x_mcc); in3x_mcc = NULL; }
    in3x_free_maps();
    in3x_pg = NULL;
    in3x_show_on = in3x_count = 0;
    in3x_first = 1;
    in3x_sys_ok = 0;
}

#if IN3X_OS < 314
/* a heading as the editor draws it (0x18c8): centred, HIGHLIGHTTEXTPEN */
static Object *in3x_heading(LONG id, const char *def)
{
    static char t[2][64];
    int n = id == 3004 ? 0 : 1;
    snprintf(t[n], sizeof(t[n]), "\33c\33" "8%s", TR(id, def));
    return TextObject, MUIA_Text_Contents, (ULONG)t[n], End;
}
#endif

/* the window of 0x16c4, 556 x 179: the mouse and keyboard rows left, Keyboard Type right */
static Object *in3x_page(Page *p)
{
    static const char *const keys[4] = { "MouseSpeed", "DoubleClick", "RepeatDelay", "RepeatRate" };
    static const LONG lab_id[4] = { 3005, 3007, 3011, 3012 };
    static const char *const lab_def[4] = { "Mouse Speed:    ", "Double-Click Delay:    ",
                                            "Key Repeat Delay:    ", "Key Repeat Rate:    " };
    static const LONG hi[4] = { 3, 200, 75, 125 };
    Object *mcols, *kcols, *bshow, *bdc, *ticker;
    int i;
    p->wintitle = TR(3000, "Input Preferences");
    if (!in3x_mcc) in3x_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Rectangle, NULL, sizeof(struct In3xTick),
                                                    (APTR)in3x_dispatch);
    mcols = ColGroup(3), End;
    kcols = ColGroup(3), End;
    for (i = 0; i < 4; i++) {
        Object *g = i < 2 ? mcols : kcols;
        in3x_b[i] = bind(p, keys[i], NULL, AD_VALUE, NULL);
        in3x_lv[i] = text_fixed("0000");
        in3x_sl[i] = slider(1, hi[i], 1);
        DoMethod(in3x_sl[i], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&in3x_slide_hook, i);
        DoMethod(g, OM_ADDMEMBER, (ULONG)Label2(TR(lab_id[i], lab_def[i])));
        DoMethod(g, OM_ADDMEMBER, (ULONG)in3x_lv[i]);
        DoMethod(g, OM_ADDMEMBER, (ULONG)in3x_sl[i]);
        if (i == 0) {                         /* Acceleration: a checkbox in the slider column */
            in3x_accel_b = bind(p, "MouseAccel", NULL, AD_VALUE, NULL);
            in3x_acc = CheckMark(FALSE);
            DoMethod(in3x_acc, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Application, 2,
                     MUIM_CallHook, (ULONG)&in3x_accel_hook);
            DoMethod(g, OM_ADDMEMBER, (ULONG)Label1(TR(3006, "Acceleration:    ")));
            DoMethod(g, OM_ADDMEMBER, (ULONG)HSpace(0));
            DoMethod(g, OM_ADDMEMBER, (ULONG)HGroup, Child, in3x_acc, Child, HSpace(0), End);
        }
    }
    /* a strgclass gadget, as the editor's GadTools string: it types with the chosen keymap */
    in3x_test = BoopsiObject, StringFrame, MUIA_Boopsi_ClassID, "strgclass",
        MUIA_Boopsi_MinWidth, 40, MUIA_Boopsi_MinHeight, 12, MUIA_Boopsi_MaxHeight, 12,
        MUIA_Boopsi_Remember, STRINGA_AltKeyMap,
        GA_Left, 0, GA_Top, 0, GA_Width, 0, GA_Height, 0, STRINGA_MaxChars, 100, End;
    in3x_list = ListObject, InputListFrame, MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String, End;
    in3x_map_b = bind(p, "Keymap", NULL, AD_VALUE, NULL);
    if (in3x_list) {
        in3x_fill_maps();
        DoMethod(in3x_list, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                 (ULONG)&in3x_map_hook);
    }
    ticker = in3x_mcc ? NewObject(in3x_mcc->mcc_Class, NULL, MUIA_FixHeight, 0, MUIA_VertWeight, 0, TAG_DONE) : NULL;
#if IN3X_OS >= 314
#if IN3X_OS == 323
#define IN3X_WL 390                      /* 3.2.3: the frames' widths at topaz 8 (0x1cec, 0x1d5c) */
#define IN3X_WR 212
#else
#define IN3X_WL 400
#define IN3X_WR 172
#endif
    /* the window of 0x14fe/0x175e, 632 x 188: frames "Mouse" (92 high) and "Keyboard" left, "Keyboard Type"
     * right around the list; the Show Double-Click box is in line with its button (3.1.4 bug 8: 2 pixels lower).
     * 3.2.3 (0x1ca2, gadgets 0x175a): the same frames, 628 x 184 at topaz 8, its box in line with its button. */
    {
        Object *left = VGroup, MUIA_Weight, IN3X_WL,
            Child, VGroup, GroupFrameT(TR(3004, "Mouse")),
                Child, mcols,
                Child, ColGroup(2),
                    Child, bshow = SimpleButton(TR(3008, "Show Double-Click  >")),
                    Child, in3x_show = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
                    Child, bdc = SimpleButton(TR(3009, "Test Double-Click  >")),
                    Child, in3x_dcf = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
                    End,
                End,
            Child, VGroup, GroupFrameT(TR(3010, "Keyboard")),
                Child, kcols,
                Child, HGroup, Child, Label2(TR(3013, "Keyboard Test:")), Child, in3x_test, End,
                Child, VSpace(0),
                End,
            ticker ? Child : TAG_IGNORE, ticker,
            End;
        if (bdc) DoMethod(bdc, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
                          (ULONG)&in3x_dctest_hook);
        if (bshow) DoMethod(bshow, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
                            (ULONG)&in3x_show_hook);
        return HGroup,
            Child, left,
            Child, VGroup, MUIA_Weight, IN3X_WR, GroupFrameT(TR(3014, "Keyboard Type")),
                Child, ListviewObject, MUIA_Listview_List, in3x_list, End,
                End,
            End;
    }
#else
    {
        Object *left = VGroup, MUIA_Weight, 372,
            Child, in3x_heading(3004, "Mouse"),
            Child, mcols,
            Child, ColGroup(2),
                Child, bshow = SimpleButton(TR(3008, "Show Double-Click  >")),
                Child, in3x_show = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
                Child, bdc = SimpleButton(TR(3009, "Test Double-Click  >")),
                Child, in3x_dcf = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
                End,
            Child, VSpace(0),
            Child, in3x_heading(3010, "Keyboard"),
            Child, kcols,
            Child, HGroup, Child, Label2(TR(3013, "Keyboard Test:")), Child, in3x_test, End,
            ticker ? Child : TAG_IGNORE, ticker,
            End;
        if (bdc) DoMethod(bdc, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
                          (ULONG)&in3x_dctest_hook);
        if (bshow) DoMethod(bshow, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
                            (ULONG)&in3x_show_hook);
        return HGroup,
            Child, left,
            Child, VGroup, MUIA_Weight, 166,
                Child, TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents,
                    (ULONG)TR(3014, "Keyboard Type"), End,
                Child, ListviewObject, MUIA_Listview_List, in3x_list, End,
                End,
            End;
    }
#endif
}
#endif /* AP_NO_GUI */

#endif
