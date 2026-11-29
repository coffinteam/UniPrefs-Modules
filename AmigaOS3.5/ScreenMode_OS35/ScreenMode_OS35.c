/* ScreenMode_OS35 - screenmode.prefs as AmigaOS 3.5 Prefs/Screenmode 44.13 (30.9.99) edits it: the Workbench
 * display mode, size, depth and autoscroll. 44.13 is a ReAction editor (resource.library window, data 0x2f8):
 * the window of AmigaOS 3.9's 45.4 without its Test button, countdown and "not tested" warning. The pure part
 * (defaults, depth rule, rate line, monitor name) is in modules/common/screenmode_os35.h.
 * Spec: docs/screenmode-os35-spec-2026-11-24.md; offsets "0x..." are in 44.13's code hunk 1. */
#include "kit.h"
#include "screenmode_os35.h"

static int sm35_hook_id(ModState *st, const Key *k, char *err, int errlen);
static int sm35_hook_dim(ModState *st, const Key *k, char *err, int errlen);
static int sm35_hook_depth(ModState *st, const Key *k, char *err, int errlen);

/* FORM PREF, PRHD 6 (zeros, B 0x540, 0xc96), SCRM 28 (struct ScreenModePrefs as it is, 0x2cfe) */
static const PChunkSel sm35_ch[] = { { PF_ID('S','C','R','M'), 28, 0, 0, 0 } };
static const Key sm35_keys[] = {
    { .name = "DisplayID", .label = "Display mode ID", .type = KT_HEX, .off = 16, .size = 4, .min = NOR,
      .hook = sm35_hook_id, .help = "A mode of the Display Mode list" },
    { .name = "Width", .label = "Width (-1 = default)", .type = KT_INT, .off = 20, .size = 2, .flags = KF_SIGNED,
      .min = -1, .max = 32767, .hook = sm35_hook_dim, .help = "-1, or 640 up to the mode's maximum width" },
    { .name = "Height", .label = "Height (-1 = default)", .type = KT_INT, .off = 22, .size = 2, .flags = KF_SIGNED,
      .min = -1, .max = 32767, .hook = sm35_hook_dim, .help = "-1, or 200 up to the mode's maximum height" },
    { .name = "Depth", .label = "Depth (bits)", .type = KT_INT, .off = 24, .size = 2, .min = 1, .max = SM35_MAXDEPTH,
      .hook = sm35_hook_depth, .help = "1 up to the mode's maximum depth (the maximum from 15 bits)" },
    { .name = "AutoScroll", .label = "AutoScroll", .type = KT_BOOL, .off = 26, .size = 2, .mask = 1, .min = NOR },
};

#ifndef AP_NO_GUI
#include <graphics/displayinfo.h>
#include <graphics/monitor.h>

static unsigned sm35_dispflags(void)
{
    return GfxBase ? (unsigned)*(UWORD *)((UBYTE *)GfxBase + 206) : SM3X_PAL;   /* GfxBase->DisplayFlags */
}

/* the mode's DimensionInfo; 0 = unknown */
static int sm35_dims(ULONG id, struct DimensionInfo *dim)
{
    DisplayInfoHandle h;
    return GfxBase && id != INVALID_ID && (h = FindDisplayInfo(id)) != NULL &&
           GetDisplayInfoData(h, (UBYTE *)dim, sizeof(*dim), DTAG_DIMS, 0);
}
#else
static unsigned sm35_dispflags(void) { return SM3X_PAL; }      /* the host is a PAL machine */
#endif

static void sm35_init(PFile *pf)
{
    u8 *d = pf_need(pf, &sm35_ch[0], NULL);
    if (d) sm35_default(d, sm35_dispflags());
}

/* the reader's chunk handler (0x2e08): after 28 bytes of SCRM a default-monitor id gets the machine's monitor
 * (0x2e52-0x2ea8: NTSC 0x11000 first, else PAL 0x21000), for every file read: start-up, FROM, Open, Last Saved */
static void sm35_after_load(PFile *pf)
{
    u8 *d = pf_find(pf, &sm35_ch[0], NULL);
    unsigned long id;
    if (!d) return;
    id = sm3x_fix_id(((unsigned long)d[16] << 24) | ((unsigned long)d[17] << 16) | ((unsigned long)d[18] << 8) | d[19],
                     sm35_dispflags());
    d[16] = (u8)(id >> 24); d[17] = (u8)(id >> 16); d[18] = (u8)(id >> 8); d[19] = (u8)id;
}

/* only the modes the list offers (0x2142: monitor part, DISP and DIMS readable, DIPF_IS_WB, available) */
static int sm35_hook_id(ModState *st, const Key *k, char *err, int errlen)
{
    s32 id;
    int ok;
    if (key_raw_get(st, k, &id)) return 20;
#ifndef AP_NO_GUI
    {
        DisplayInfoHandle h = GfxBase ? FindDisplayInfo((ULONG)id) : NULL;
        struct DisplayInfo di;
        struct DimensionInfo dim;
        ok = h && GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, 0) &&
             GetDisplayInfoData(h, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0) &&
             sm3x_listed((u32)id, di.PropertyFlags, di.NotAvailable);
    }
#else
    ok = io_mode_ok((u32)id) && ((u32)id & 0xFFFF1000UL) != 0;
#endif
    if (!ok) {
        snprintf(err, errlen, "DisplayID: mode 0x%08lX is not in the list", (unsigned long)(u32)id);
        return 10;
    }
    return 0;
}

/* the stored mode's limits (0x23de-0x2412 and the integer gadgets' INTEGER_Minimum/Maximum); 0 = unknown */
static int sm35_limits(ModState *st, long *minw, long *maxw, long *minh, long *maxh, unsigned *maxd)
{
#ifndef AP_NO_GUI
    s32 id;
    struct DimensionInfo dim;
    if (key_raw_get(st, &sm35_keys[0], &id) || !sm35_dims((ULONG)id, &dim)) return 0;
    *minw = sm3x_minw(dim.MinRasterWidth);
    *maxw = dim.MaxRasterWidth;
    *minh = sm3x_minh(dim.MinRasterHeight);
    *maxh = dim.MaxRasterHeight;
    *maxd = dim.MaxDepth;
    return 1;
#else
    (void)st; (void)minw; (void)maxw; (void)minh; (void)maxh; (void)maxd;
    return 0;
#endif
}

static int sm35_hook_dim(ModState *st, const Key *k, char *err, int errlen)
{
    s32 v;
    long minw = SM3X_MINW, maxw = 32767, minh = SM3X_MINH, maxh = 32767;
    unsigned maxd = SM35_MAXDEPTH;
    int h = !strcmp(k->name, "Height");
    if (key_raw_get(st, k, &v)) return 20;
    sm35_limits(st, &minw, &maxw, &minh, &maxh, &maxd);
    if (!sm3x_dim_ok(v, h ? minh : minw, h ? maxh : maxw)) {
        snprintf(err, errlen, "%s: -1 (default) or %ld to %ld", k->name, h ? minh : minw,
                 h ? (maxh > minh ? maxh : minh) : (maxw > minw ? maxw : minw));
        return 10;
    }
    return 0;
}

/* what the window keeps (0x2416): at most MaxDepth, exactly MaxDepth from 15 bits */
static int sm35_hook_depth(ModState *st, const Key *k, char *err, int errlen)
{
    s32 v;
    long a, b, c, d;
    unsigned maxd = SM35_MAXDEPTH;
    if (key_raw_get(st, k, &v)) return 20;
    if (sm35_limits(st, &a, &b, &c, &d, &maxd) && maxd && (unsigned)v != sm35_depth((unsigned)v, maxd)) {
        if (maxd >= SM35_DEEP) snprintf(err, errlen, "Depth: %u for this mode", maxd);
        else snprintf(err, errlen, "Depth: 1 to %u for this mode", maxd);
        return 10;
    }
    return 0;
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's catalog (0x1e0d) and numbers (table hunk 0 0x4a4) */

#include <libraries/locale.h>
#define __NOLIBBASE__
#include <proto/locale.h>

static Bind *sm35_mode_b, *sm35_w_b, *sm35_h_b, *sm35_d_b;
static Object *sm35_str[2], *sm35_def[2], *sm35_vis, *sm35_min, *sm35_max, *sm35_col, *sm35_flags;
static char sm35_txt[4][48], sm35_lines[5 * 64], sm35_shown[2][16];
static long sm35_lo[2], sm35_hi[2];            /* the mode's INTEGER_Minimum / INTEGER_Maximum (0x248a-0x2554) */
static int sm35_quiet;                         /* the page sets its gadgets: no hook work */

/* "%lU" with the locale's FormatString, as RawDoFmt (0x3330) formats it with locale.library running */
static ULONG sm35_put(register struct Hook *h __asm("a0"), register APTR o __asm("a2"), register ULONG c __asm("a1"))
{
    char **p = (char **)h->h_Data;
    (void)o;
    *(*p)++ = (char)c;
    return 0;
}

static void sm35_fmt(char *buf, int len, const char *fmt, ULONG *args)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    char tmp[200], *p = tmp;
    if (loc && strlen(fmt) < 100) {
        struct Hook h = { { NULL, NULL }, (APTR)sm35_put, NULL, NULL };
        h.h_Data = &p;
        FormatString(loc, (STRPTR)fmt, (APTR)args, &h);
        *p = 0;
        snprintf(buf, len, "%s", tmp);
    } else
        snprintf(buf, len, "%lu x %lu", (unsigned long)args[0], (unsigned long)args[1]);
    if (loc) CloseLocale(loc);
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* 10021 "%lU × %lU" (0x268c), "%lU" (0x279c) */
static void sm35_size(char *buf, int len, ULONG w, ULONG h)
{
    ULONG a[2];
    a[0] = w; a[1] = h;
    sm35_fmt(buf, len, TR(10021, "%lU \xD7 %lU"), a);
}

/* the decimal point (0x289e: loc_DecimalPoint; "." without locale.library; bug 5: no NULL check of the locale) */
static void sm35_point(char *out, int len)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    snprintf(out, len, "%s", loc && loc->loc_DecimalPoint ? (char *)loc->loc_DecimalPoint : ".");
    if (loc) CloseLocale(loc);
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* the mode list (0x2142, nodes by 0x1f08): name from DTAG_NAME (32 characters), else "%s%lu x %lu%s%s" of the
 * monitor part, the nominal size and " " + 10014 for an interlaced mode; sorted with Stricmp, an equal name first */
static void sm35_fill(Bind *b)
{
    ULONG id = INVALID_ID;
    int cap = 0, k;
    char (*names)[SM3X_NAMELEN] = NULL;
    while (GfxBase && (id = NextDisplayInfo(id)) != INVALID_ID) {
        DisplayInfoHandle hnd;
        struct DisplayInfo di;
        struct DimensionInfo dim;
        struct NameInfo ni;
        char name[SM3X_NAMELEN];
        int at;
        if ((id & 0xFFFF1000UL) == 0) continue;
        if (!(hnd = FindDisplayInfo(id))) continue;
        ni.Name[0] = 0;
        GetDisplayInfoData(hnd, (UBYTE *)&ni, sizeof(ni), DTAG_NAME, 0);     /* result not checked (0x218c) */
        if (!GetDisplayInfoData(hnd, (UBYTE *)&di, sizeof(di), DTAG_DISP, 0) ||
            !GetDisplayInfoData(hnd, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0)) continue;
        if (!sm3x_listed(id, di.PropertyFlags, di.NotAvailable)) continue;
        if (ni.Name[0])
            snprintf(name, sizeof(name), "%.32s", (char *)ni.Name);           /* 0x1f62: 32 bytes */
        else {
            struct MonitorInfo mi;
            char mon[SM35_MONMAX + 2] = "", *c;
            if (GetDisplayInfoData(hnd, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, 0) && mi.Mspc && mi.Mspc->ms_Node.xln_Name) {
                sm35_monitor(mon, sizeof(mon), (char *)mi.Mspc->ms_Node.xln_Name);
                for (c = mon; *c; c++) *c = ToUpper((UBYTE)*c);              /* bug 1: the loop of 0x2036 */
            }
            sm3x_mode_name(name, sizeof(name), mon, (unsigned long)(dim.Nominal.MaxX - dim.Nominal.MinX + 1),
                           (unsigned long)(dim.Nominal.MaxY - dim.Nominal.MinY + 1),
                           (di.PropertyFlags & DIPF_IS_LACE) ? TR(10014, "Interlaced") : NULL);
        }
        if (b->nids == cap) {
            ULONG *n = realloc(b->ids, (cap + 32) * sizeof(ULONG));
            char (*nn)[SM3X_NAMELEN] = realloc(names, (cap + 32) * sizeof(*names));
            if (n) b->ids = n;
            if (nn) names = nn;
            if (!n || !nn) break;                                            /* 0x21f6: no node, the list ends */
            cap += 32;
        }
        for (at = 0; at < b->nids; at++) if (Stricmp((STRPTR)names[at], (STRPTR)name) >= 0) break;
        memmove(&b->ids[at + 1], &b->ids[at], (b->nids - at) * sizeof(ULONG));
        memmove(&names[at + 1], &names[at], (b->nids - at) * sizeof(*names));
        b->ids[at] = id;
        snprintf(names[at], SM3X_NAMELEN, "%s", name);
        b->nids++;
    }
    for (k = 0; k < b->nids; k++) DoMethod(b->o, MUIM_List_InsertSingle, (ULONG)names[k], MUIV_List_Insert_Bottom);
    free(names);
}

static void sm35_setnum(Bind *b, long v)
{
    char t[16];
    snprintf(t, sizeof(t), "%ld", v);
    value_set(b, t);
}

/* a Width/Height gadget as 0x246e-0x258e sets it: the number shown, ghosted and Default checked for -1 */
static void sm35_dim_show(int height, long stored, long shown)
{
    snprintf(sm35_shown[height], 16, "%ld", shown);
    nnset(sm35_str[height], MUIA_String_Contents, (ULONG)sm35_shown[height]);
    nnset(sm35_def[height], MUIA_Selected, stored == -1);
    set(sm35_str[height], MUIA_Disabled, stored == -1);
}

/* the window's update (0x22be), after a list choice, a file, Reset To Defaults, Restore and at start: the mode not
 * in the list = the first one (written, 0x22f4; bug 6: an empty list reads the list header as a node); the depth
 * of sm35_depth() written; the sizes shown clamped to [max(MinRaster, 640/200), MaxRaster] (bug 7: the original
 * keeps an out-of-range stored size and shows another; here the stored size is the one shown); the slider; the
 * property texts */
static void sm35_update(void)
{
    LONG a = MUIV_List_Active_Off, d = 0;
    ULONG id, args[1];
    DisplayInfoHandle hnd;
    struct DimensionInfo dim;
    struct DisplayInfo di;
    struct MonitorInfo mi;
    long txt[2], cur;
    unsigned maxd;
    int i;
    if (!sm35_mode_b || !sm35_mode_b->nids) return;
    get(sm35_mode_b->o, MUIA_List_Active, &a);
    if (a < 0 || a >= sm35_mode_b->nids) {
        sm35_quiet++;
        set(sm35_mode_b->o, MUIA_List_Active, 0);
        sm35_quiet--;
        a = 0;
    }
    id = sm35_mode_b->ids[a];
    if (!(hnd = FindDisplayInfo(id)) || !GetDisplayInfoData(hnd, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0)) return;
    txt[0] = dim.TxtOScan.MaxX - dim.TxtOScan.MinX + 1;
    txt[1] = dim.TxtOScan.MaxY - dim.TxtOScan.MinY + 1;
    sm35_lo[0] = sm3x_minw(dim.MinRasterWidth);
    sm35_lo[1] = sm3x_minh(dim.MinRasterHeight);
    sm35_hi[0] = dim.MaxRasterWidth;
    sm35_hi[1] = dim.MaxRasterHeight;
    maxd = dim.MaxDepth;
    for (i = 0; i < 2; i++) {
        Bind *b = i ? sm35_h_b : sm35_w_b;
        long s = atol(value_get(b));
        cur = sm3x_shown(s, txt[i], sm35_lo[i], sm35_hi[i]);
        if (s != -1 && s != cur) sm35_setnum(b, cur);
        sm35_dim_show(i, s == -1 ? -1 : cur, cur);
    }
    /* SLIDER_Min 1, SLIDER_Max MaxDepth, SLIDER_Level the depth, GA_Disabled from 15 bits (0x25ca) */
    if (sm35_d_b) {
        get(sm35_d_b->o, MUIA_Numeric_Value, &d);
        sm35_quiet++;
        set(sm35_d_b->o, MUIA_Numeric_Max, maxd ? maxd : 1);
        set(sm35_d_b->o, MUIA_Numeric_Value, (LONG)sm35_depth((unsigned)d, maxd ? maxd : 1));
        set(sm35_d_b->o, MUIA_Disabled, maxd >= SM35_DEEP);
        sm35_quiet--;
        bind_refresh(sm35_d_b);
    }
    /* the four values (gadgets 15, 21, 26, 27) */
    sm35_size(sm35_txt[0], 48, txt[0], txt[1]);
    sm35_size(sm35_txt[1], 48, sm35_lo[0], sm35_lo[1]);
    sm35_size(sm35_txt[2], 48, sm35_hi[0], sm35_hi[1]);
    args[0] = sm35_colors(maxd);
    sm35_fmt(sm35_txt[3], 48, "%lU", args);
    set(sm35_vis, MUIA_Text_Contents, (ULONG)sm35_txt[0]);
    set(sm35_min, MUIA_Text_Contents, (ULONG)sm35_txt[1]);
    set(sm35_max, MUIA_Text_Contents, (ULONG)sm35_txt[2]);
    set(sm35_col, MUIA_Text_Contents, (ULONG)sm35_txt[3]);
    /* up to five lines (0x27de-0x29a6): interlaced, ECS, genlock, draggable, the rates */
    sm35_lines[0] = 0;
    if (GetDisplayInfoData(hnd, (UBYTE *)&di, sizeof(di), DTAG_DISP, 0)) {
        if (di.PropertyFlags & DIPF_IS_LACE) strcat(strcat(sm35_lines, TR(10014, "Interlaced")), "\n");
        if (di.PropertyFlags & DIPF_IS_ECS) strcat(strcat(sm35_lines, TR(10015, "Requires ECS")), "\n");
        strcat(strcat(sm35_lines, (di.PropertyFlags & DIPF_IS_GENLOCK) ? TR(10016, "Supports genlock")
                                                                       : TR(10017, "Does not support genlock")), "\n");
        strcat(sm35_lines, (di.PropertyFlags & DIPF_IS_DRAGGABLE) ? TR(10018, "Draggable") : TR(10019, "Not draggable"));
    }
    if (GetDisplayInfoData(hnd, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, 0) && mi.Mspc) {
        char pt[8], r[64];
        sm35_point(pt, sizeof(pt));
        if (sm35_rate(r, sizeof(r), mi.Mspc->total_rows, mi.Mspc->total_colorclocks, pt)) {
            if (sm35_lines[0]) strcat(sm35_lines, "\n");
            strcat(sm35_lines, r);
        }
    }
    set(sm35_flags, MUIA_Text_Contents, (ULONG)sm35_lines);
}

/* the list (gadget 10, 0x2a10): DisplayID = the chosen node, then the update */
HOOK(sm35_list_func)
{
    (void)h; (void)o; (void)args;
    if (!sm35_quiet) sm35_update();
    return 0;
}
HOOKDEF(sm35_list_hook, sm35_list_func);

/* the typed number, kept in the mode's range as integer.gadget does with INTEGER_Minimum/Maximum */
static void sm35_take(int height)
{
    char *t = NULL;
    Bind *b = height ? sm35_h_b : sm35_w_b;
    long v;
    if (!b || atol(value_get(b)) == -1 || sm35_hi[height] <= 0) return;
    get(sm35_str[height], MUIA_String_Contents, &t);
    v = sm3x_clamp(t ? atol(t) : 0, sm35_lo[height], sm35_hi[height]);
    sm35_setnum(b, v);
    snprintf(sm35_shown[height], 16, "%ld", v);
    nnset(sm35_str[height], MUIA_String_Contents, (ULONG)sm35_shown[height]);
}

/* Width/Height (gadgets 16, 18; 0x2a54, 0x2b4e): the size = INTEGER_Number */
HOOK(sm35_ack_func)
{
    (void)h; (void)o;
    if (!sm35_quiet) sm35_take((int)args[0]);
    return 0;
}
HOOKDEF(sm35_ack_hook, sm35_ack_func);

/* Default (gadgets 17, 19; 0x2a7e, 0x2b78): checked = -1 and the gadget ghosted (its number stays); unchecked =
 * the number shown, the gadget enabled and activated */
HOOK(sm35_def_func)
{
    int height = (int)args[0];
    Bind *b = height ? sm35_h_b : sm35_w_b;
    ULONG sel = 0;
    (void)h; (void)o;
    if (sm35_quiet) return 0;
    get(sm35_def[height], MUIA_Selected, &sel);
    if (sel) {
        value_set(b, "-1");
        set(sm35_str[height], MUIA_Disabled, TRUE);
    } else {
        char *t = NULL;
        get(sm35_str[height], MUIA_String_Contents, &t);
        sm35_setnum(b, t ? atol(t) : 0);
        set(sm35_str[height], MUIA_Disabled, FALSE);
        set(win, MUIA_Window_ActiveObject, (ULONG)sm35_str[height]);
    }
    return 0;
}
HOOKDEF(sm35_def_hook, sm35_def_func);

/* Save/Use: a number typed without Return is taken too (open point 3 of the spec) */
static int sm35_before(Page *p)
{
    sm35_take(0);
    sm35_take(1);
    return page_collect(p) == 0;
}

/* after every read and at start-up (0x2eb6 and 0x2f34 / 0x2f5e end with the update) */
static void sm35_after(Page *p)
{
    (void)p;
    sm35_update();
}

static Object *sm35_dim_row(Object *cols, int height, const char *label)
{
    Object *s = StringObject, StringFrame, MUIA_String_Accept, "-0123456789", MUIA_String_MaxLen, 7,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    sm35_str[height] = s;
    sm35_def[height] = c;
    if (s) DoMethod(s, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3,
                    MUIM_CallHook, (ULONG)&sm35_ack_hook, height);
    if (c) DoMethod(c, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                    (ULONG)&sm35_def_hook, height);
    DoMethod(cols, OM_ADDMEMBER, (ULONG)Label2(label));
    DoMethod(cols, OM_ADDMEMBER, (ULONG)s);
    DoMethod(cols, OM_ADDMEMBER, (ULONG)HGroup, Child, c, Child, LLabel1(TR(10007, "Default")), End);
    return s;
}

static Object *sm35_value(void)
{
    return TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_PreParse, "\33r", End;
}

/* the window (resource data 0x2f8): "Display Mode" (10003) with the list, Width / Height with Default, "Colors:"
 * with the colour count and the slider, AutoScroll; "Mode Properties" (10004) with Visible Size, Minimum Size,
 * Maximum Size, Maximum Colors and the lines; Save / Use / Cancel are UniPrefs' */
static Object *sm35_page(Page *p)
{
    Object *modes = str_list(), *cols, *dslider, *dtext, *props;
    p->wintitle = TR(10000, "ScreenMode Preferences");
    sm35_mode_b = bind(p, "DisplayID", modes, AD_MODEID, NULL);
    if (sm35_mode_b) sm35_fill(sm35_mode_b);
    sm35_w_b = bind(p, "Width", NULL, AD_VALUE, NULL);
    sm35_h_b = bind(p, "Height", NULL, AD_VALUE, NULL);
    cols = ColGroup(3), End;
    sm35_dim_row(cols, 0, TR(10005, "Width:"));
    sm35_dim_row(cols, 1, TR(10006, "Height:"));
    dslider = slider(1, 8, 1);
    dtext = text_fixed("16 M ");
    sm35_d_b = bind(p, "Depth", dslider, AD_DEPTH, dtext);
    notify_refresh(sm35_d_b, MUIA_Numeric_Value);
    props = ColGroup(2),
        Child, Label1(TR(10010, "Visible Size:")), Child, sm35_vis = sm35_value(),
        Child, Label1(TR(10012, "Minimum Size:")), Child, sm35_min = sm35_value(),
        Child, Label1(TR(10011, "Maximum Size:")), Child, sm35_max = sm35_value(),
        Child, Label1(TR(10013, "Maximum Colors:")), Child, sm35_col = sm35_value(),
        End;
    sm35_flags = TextObject, End;
    if (modes) DoMethod(modes, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                        (ULONG)&sm35_list_hook);
    return HGroup,
        Child, VGroup, GroupFrameT(TR(10003, "Display Mode")),
            Child, listview(modes),
            Child, cols,
            Child, HGroup, Child, Label1(TR(10008, "Colors:")), Child, dtext, Child, dslider, End,
            Child, check_row(p, "AutoScroll", TR(10009, "AutoScroll")),
            End,
        Child, VGroup, GroupFrameT(TR(10004, "Mode Properties")),
            Child, props,
            Child, sm35_flags,
            Child, VSpace(0),
            End,
        End;
}

static void sm35_exit(void)
{
    sm35_str[0] = sm35_str[1] = sm35_def[0] = sm35_def[1] = NULL;
    sm35_vis = sm35_min = sm35_max = sm35_col = sm35_flags = NULL;
    sm35_mode_b = sm35_w_b = sm35_h_b = sm35_d_b = NULL;
    sm35_hi[0] = sm35_hi[1] = 0;
}
#endif /* AP_NO_GUI */

static const Module mod = {
    .name = "ScreenMode_OS35", .title = "Screenmode", .version = "0.2", .kind = MK_IFF, .file = SM35_FILE,
    .editor = "SYS:Prefs/ScreenMode",
    /* the 3.5 shell: ENVARC then ENV (stops at an ENVARC error, 0x2dda), e cleared on ENVARC and Save As only
     * (0xda6), PRHD version 0 only (0xbfc), a short SCRM is an IFF error (0x2e36) */
    .mflags = MF_SIZE_ERROR | MF_AFTERLOAD | MF_EXT, .xflags = XF_F35_READER,
    .cat_load = 10001, .cat_save = 10002, .txt_load = "Load ScreenMode Preferences",
    .txt_save = "Save ScreenMode Preferences",
    .chunks = sm35_ch, .nchunks = SIZEOF(sm35_ch), .keys = sm35_keys, .nkeys = SIZEOF(sm35_keys),
    .init = sm35_init, .after_load = sm35_after_load,
    .categories = AP_CATEGORY_OS35,            /* an editor of AmigaOS 3.5: that category only */
    .page = PAGE(sm35_page), .wintitle = "ScreenMode Preferences", .after = AFTER(sm35_after),
    .before_write = BEFORE(sm35_before), .exit = EXIT(sm35_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Screenmode 44.13",
           "The Workbench screen's display mode, size, depth and autoscroll of AmigaOS 3.5 (screenmode.prefs).",
           "AmigaOS 3.5")
AP_MODULE(mod, ScreenMode_OS35, "0.2 (25.11.2026)")
