/* ScreenMode_OS39 - screenmode.prefs as AmigaOS 3.9 Prefs/Screenmode 45.4 (20.11.2000) edits it: the Workbench
 * display mode, size, depth and autoscroll. 45.4 is 3.5's 44.13 (ScreenMode_OS35) with a Test button, its test
 * screen and countdown, and the "not tested" warning on Save and Use: the same file handling, defaults, reader
 * fix-up, mode list, node names and window update, so the pure part comes from modules/common/screenmode_os35.h.
 * Spec: docs/screenmode-os39-spec-2026-11-24.md; offsets "0x..." are in 45.4's code hunk 0, "data 0x..." in its
 * data hunk 1, "B 0x..." in its BSS hunk 2. */
#include "kit.h"
#include "screenmode_os35.h"

static int sm39_hook_id(ModState *st, const Key *k, char *err, int errlen);
static int sm39_hook_dim(ModState *st, const Key *k, char *err, int errlen);
static int sm39_hook_depth(ModState *st, const Key *k, char *err, int errlen);

/* FORM PREF, PRHD 6 (zeros, B 0x550, 0xbfc), SCRM 28 (struct ScreenModePrefs as it is, B 0x556, 0x33ee) */
static const PChunkSel scrm_ch[] = { { PF_ID('S','C','R','M'), 28, 0, 0, 0 } };
static const Key scrm_keys[] = {
    { .name = "DisplayID", .label = "Display mode ID", .type = KT_HEX, .off = 16, .size = 4, .min = NOR,
      .hook = sm39_hook_id, .help = "A mode of the Display Mode list" },
    { .name = "Width", .label = "Width (-1 = default)", .type = KT_INT, .off = 20, .size = 2, .flags = KF_SIGNED,
      .min = -1, .max = 32767, .hook = sm39_hook_dim, .help = "-1, or 640 up to the mode's maximum width" },
    { .name = "Height", .label = "Height (-1 = default)", .type = KT_INT, .off = 22, .size = 2, .flags = KF_SIGNED,
      .min = -1, .max = 32767, .hook = sm39_hook_dim, .help = "-1, or 200 up to the mode's maximum height" },
    { .name = "Depth", .label = "Depth (bits)", .type = KT_INT, .off = 24, .size = 2, .min = 1, .max = SM35_MAXDEPTH,
      .hook = sm39_hook_depth, .help = "1 up to the mode's maximum depth (the maximum from 15 bits)" },
    { .name = "AutoScroll", .label = "Autoscroll", .type = KT_BOOL, .off = 26, .size = 2, .mask = 1, .min = NOR },
};

#ifndef AP_NO_GUI
#include <graphics/displayinfo.h>
#include <graphics/monitor.h>

static unsigned sm39_dispflags(void)
{
    return GfxBase ? (unsigned)*(UWORD *)((UBYTE *)GfxBase + 206) : SM3X_PAL;   /* GfxBase->DisplayFlags */
}

/* the mode's DimensionInfo; 0 = unknown */
static int sm39_dims(ULONG id, struct DimensionInfo *dim)
{
    DisplayInfoHandle h;
    return GfxBase && id != INVALID_ID && (h = FindDisplayInfo(id)) != NULL &&
           GetDisplayInfoData(h, (UBYTE *)dim, sizeof(*dim), DTAG_DIMS, 0);
}
#else
static unsigned sm39_dispflags(void) { return SM3X_PAL; }      /* the host is a PAL machine */
#endif

/* the defaults (data 0x2b8: 0x19000, -1, -1, 2, 1); at start (0x388e) the id becomes 0x19000 on NTSC, 0x29000 on
 * PAL, the table's 0x19000 with neither flag; Reset To Defaults copies the table (0x3784) */
static void scrm_init(PFile *pf)
{
    u8 *d = pf_need(pf, &scrm_ch[0], NULL);
    if (d) sm35_default(d, sm39_dispflags());
}

/* the reader's chunk handler (0x365c): after 28 bytes of SCRM a default-monitor id gets the machine's monitor
 * (0x36c4-0x36fa: NTSC 0x11000 first, else PAL 0x21000), for every read: start-up, CLI FROM (also with USE or
 * SAVE), Open, Last Saved, icon drops */
static void scrm_after_load(PFile *pf)
{
    u8 *d = pf_find(pf, &scrm_ch[0], NULL);
    unsigned long id;
    if (!d) return;
    id = sm3x_fix_id(((unsigned long)d[16] << 24) | ((unsigned long)d[17] << 16) | ((unsigned long)d[18] << 8) | d[19],
                     sm39_dispflags());
    d[16] = (u8)(id >> 24); d[17] = (u8)(id >> 16); d[18] = (u8)(id >> 8); d[19] = (u8)id;
}

/* only the modes the list offers (0x1f5e: monitor part, DISP and DIMS readable, DIPF_IS_WB, available) */
static int sm39_hook_id(ModState *st, const Key *k, char *err, int errlen)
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

/* the stored mode's limits (0x2bdc-0x2c06 and the integer gadgets' INTEGER_Minimum/Maximum); 0 = unknown */
static int sm39_limits(ModState *st, long *minw, long *maxw, long *minh, long *maxh, unsigned *maxd)
{
#ifndef AP_NO_GUI
    s32 id;
    struct DimensionInfo dim;
    if (key_raw_get(st, &scrm_keys[0], &id) || !sm39_dims((ULONG)id, &dim)) return 0;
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

static int sm39_hook_dim(ModState *st, const Key *k, char *err, int errlen)
{
    s32 v;
    long minw = SM3X_MINW, maxw = 32767, minh = SM3X_MINH, maxh = 32767;
    unsigned maxd = SM35_MAXDEPTH;
    int h = !strcmp(k->name, "Height");
    if (key_raw_get(st, k, &v)) return 20;
    sm39_limits(st, &minw, &maxw, &minh, &maxh, &maxd);
    if (!sm3x_dim_ok(v, h ? minh : minw, h ? maxh : maxw)) {
        snprintf(err, errlen, "%s: -1 (default) or %ld to %ld", k->name, h ? minh : minw,
                 h ? (maxh > minh ? maxh : minh) : (maxw > minw ? maxw : minw));
        return 10;
    }
    return 0;
}

/* what the window keeps (0x2c08-0x2c26): at most MaxDepth, exactly MaxDepth from 15 bits */
static int sm39_hook_depth(ModState *st, const Key *k, char *err, int errlen)
{
    s32 v;
    long a, b, c, d;
    unsigned maxd = SM35_MAXDEPTH;
    if (key_raw_get(st, k, &v)) return 20;
    if (sm39_limits(st, &a, &b, &c, &d, &maxd) && maxd && (unsigned)v != sm35_depth((unsigned)v, maxd)) {
        if (maxd >= SM35_DEEP) snprintf(err, errlen, "Depth: %u for this mode", maxd);
        else snprintf(err, errlen, "Depth: 1 to %u for this mode", maxd);
        return 10;
    }
    return 0;
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's catalog (0x11b8) and numbers (table 0x4088) */

#include <libraries/locale.h>
#define __NOLIBBASE__
#include <proto/locale.h>
#include <devices/timer.h>
#include <graphics/gfxmacros.h>

static Bind *mode_bind, *w_bind, *h_bind, *depth_bind;
static Object *sm39_str[2], *sm39_def[2], *pr_vis, *pr_min, *pr_max, *pr_col, *pr_flags;
static char pr_txt[4][48], pr_lines[5 * 64], sm39_shown[2][16];
static long sm39_lo[2], sm39_hi[2];            /* the mode's INTEGER_Minimum / INTEGER_Maximum (0x2c2c-0x2d5e) */
static int sm39_quiet;                         /* the page sets its gadgets: no hook work */
static Page *smp;
static int tested = 1;                   /* data 0x2d4: 1 at start, cleared by a click in the list (0x318c), set by
                                            Test (0x27b8); UniPrefs also clears it when a file or the defaults
                                            are read (B5) */
static int user_clicked;                 /* a click by the user in the list since the page last showed */

/* "%lU" with the locale's FormatString, as RawDoFmt (0x419c) formats it with locale.library running */
static ULONG fs_put(register struct Hook *h __asm("a0"), register APTR o __asm("a2"), register ULONG c __asm("a1"))
{
    char **p = (char **)h->h_Data;
    (void)o;
    *(*p)++ = (char)c;
    return 0;
}

static void fmt_loc(char *buf, int len, const char *fmt, ULONG *args)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    char tmp[200], *p = tmp;
    if (loc && strlen(fmt) < 100) {
        struct Hook h = { { NULL, NULL }, (APTR)fs_put, NULL, NULL };
        h.h_Data = &p;
        FormatString(loc, (STRPTR)fmt, (APTR)args, &h);
        *p = 0;
        snprintf(buf, len, "%s", tmp);
    } else
        snprintf(buf, len, "%lu x %lu", (unsigned long)args[0], (unsigned long)args[1]);
    if (loc) CloseLocale(loc);
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* 10021 "%lU × %lU" (0x2e38, 0x2e82, 0x2ecc) */
static void size_text(char *buf, int len, ULONG w, ULONG h)
{
    ULONG a[2];
    a[0] = w; a[1] = h;
    fmt_loc(buf, len, TR(10021, "%lU \xD7 %lU"), a);
}

/* the decimal point (0x2fe0: loc_DecimalPoint; "." without locale.library; bug 5: no NULL check of the locale) */
static void sm39_point(char *out, int len)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    snprintf(out, len, "%s", loc && loc->loc_DecimalPoint ? (char *)loc->loc_DecimalPoint : ".");
    if (loc) CloseLocale(loc);
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* the mode list (0x1f5e, nodes by 0x1d8e): name from DTAG_NAME (32 characters, 0x1dda), else "%s%lu x %lu%s%s"
 * (0x1d7e) of the monitor part, the nominal size and " " + 10014 for an interlaced mode; sorted with Stricmp, an
 * equal name first (0x1f0c-0x1f2c) */
static void fill_modes(Bind *b)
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
        GetDisplayInfoData(hnd, (UBYTE *)&ni, sizeof(ni), DTAG_NAME, 0);     /* result not checked (0x1fac) */
        if (!GetDisplayInfoData(hnd, (UBYTE *)&di, sizeof(di), DTAG_DISP, 0) ||
            !GetDisplayInfoData(hnd, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0)) continue;
        if (!sm3x_listed(id, di.PropertyFlags, di.NotAvailable)) continue;
        if (ni.Name[0])
            snprintf(name, sizeof(name), "%.32s", (char *)ni.Name);
        else {
            struct MonitorInfo mi;
            char mon[40] = "", *c;
            if (GetDisplayInfoData(hnd, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, 0) && mi.Mspc && mi.Mspc->ms_Node.xln_Name) {
                /* bug 2: strcpy into 34 bytes (0x1e3e, -130(a5)): cut at 32; ".monitor" off (0x1e52), ":" (0x1e7c) */
                sm3x_monitor(mon, sizeof(mon), (char *)mi.Mspc->ms_Node.xln_Name);
                for (c = mon; *c; c++) *c = ToUpper((UBYTE)*c);              /* bug 1: the loop of 0x1e8a */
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
            if (!n || !nn) break;                                            /* 0x2016: no node, the list ends */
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

static void sm39_setnum(Bind *b, long v)
{
    char t[16];
    snprintf(t, sizeof(t), "%ld", v);
    value_set(b, t);
}

/* a Width/Height gadget as 0x2c5e-0x2d62 sets it: the number shown, ghosted and Default checked for -1 */
static void dim_show(int height, long stored, long shown)
{
    snprintf(sm39_shown[height], 16, "%ld", shown);
    nnset(sm39_str[height], MUIA_String_Contents, (ULONG)sm39_shown[height]);
    nnset(sm39_def[height], MUIA_Selected, stored == -1);
    set(sm39_str[height], MUIA_Disabled, stored == -1);
}

/* the window's update (0x2acc), after a list choice, a file, Reset To Defaults, Restore and at start: the mode not
 * in the list = the first one (written, 0x2b3a; bug 6: an empty list reads the list header as a node); the depth
 * of sm35_depth() written (0x2c08-0x2c26); the sizes shown clamped to [max(MinRaster, 640/200), MaxRaster]
 * (0x2bdc-0x2c06; bug 7: the original keeps an out-of-range stored size and shows another; here the stored size
 * is the one shown); the slider (0x2d98); the property texts (0x2e2e-0x30dc) */
static void sm39_update(void)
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
    if (!mode_bind || !mode_bind->nids) return;
    get(mode_bind->o, MUIA_List_Active, &a);
    if (a < 0 || a >= mode_bind->nids) {
        sm39_quiet++;
        set(mode_bind->o, MUIA_List_Active, 0);
        sm39_quiet--;
        a = 0;
    }
    id = mode_bind->ids[a];
    if (!(hnd = FindDisplayInfo(id)) || !GetDisplayInfoData(hnd, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0)) return;
    txt[0] = dim.TxtOScan.MaxX - dim.TxtOScan.MinX + 1;
    txt[1] = dim.TxtOScan.MaxY - dim.TxtOScan.MinY + 1;
    sm39_lo[0] = sm3x_minw(dim.MinRasterWidth);
    sm39_lo[1] = sm3x_minh(dim.MinRasterHeight);
    sm39_hi[0] = dim.MaxRasterWidth;
    sm39_hi[1] = dim.MaxRasterHeight;
    maxd = dim.MaxDepth;
    for (i = 0; i < 2; i++) {
        Bind *b = i ? h_bind : w_bind;
        long s = atol(value_get(b));
        cur = sm3x_shown(s, txt[i], sm39_lo[i], sm39_hi[i]);
        if (s != -1 && s != cur) sm39_setnum(b, cur);
        dim_show(i, s == -1 ? -1 : cur, cur);
    }
    /* SLIDER_Min 1, SLIDER_Max MaxDepth, SLIDER_Level the depth, GA_Disabled above 14 bits (0x2d98-0x2df8) */
    if (depth_bind) {
        get(depth_bind->o, MUIA_Numeric_Value, &d);
        sm39_quiet++;
        set(depth_bind->o, MUIA_Numeric_Max, maxd ? maxd : 1);
        set(depth_bind->o, MUIA_Numeric_Value, (LONG)sm35_depth((unsigned)d, maxd ? maxd : 1));
        set(depth_bind->o, MUIA_Disabled, maxd >= SM35_DEEP);
        sm39_quiet--;
        bind_refresh(depth_bind);
    }
    /* the four values: Visible Size (TxtOScan), Minimum Size, Maximum Size, Maximum Colors (0x2f14) */
    size_text(pr_txt[0], 48, txt[0], txt[1]);
    size_text(pr_txt[1], 48, sm39_lo[0], sm39_lo[1]);
    size_text(pr_txt[2], 48, sm39_hi[0], sm39_hi[1]);
    args[0] = sm35_colors(maxd);
    fmt_loc(pr_txt[3], 48, "%lU", args);
    set(pr_vis, MUIA_Text_Contents, (ULONG)pr_txt[0]);
    set(pr_min, MUIA_Text_Contents, (ULONG)pr_txt[1]);
    set(pr_max, MUIA_Text_Contents, (ULONG)pr_txt[2]);
    set(pr_col, MUIA_Text_Contents, (ULONG)pr_txt[3]);
    /* up to five lines (0x2f62-0x30dc): interlaced, ECS, genlock, draggable, the rates */
    pr_lines[0] = 0;
    if (GetDisplayInfoData(hnd, (UBYTE *)&di, sizeof(di), DTAG_DISP, 0)) {
        if (di.PropertyFlags & DIPF_IS_LACE) strcat(strcat(pr_lines, TR(10014, "Interlaced")), "\n");
        if (di.PropertyFlags & DIPF_IS_ECS) strcat(strcat(pr_lines, TR(10015, "Requires ECS")), "\n");
        strcat(strcat(pr_lines, (di.PropertyFlags & DIPF_IS_GENLOCK) ? TR(10016, "Supports genlock")
                                                                     : TR(10017, "Does not support genlock")), "\n");
        strcat(pr_lines, (di.PropertyFlags & DIPF_IS_DRAGGABLE) ? TR(10018, "Draggable") : TR(10019, "Not draggable"));
    }
    if (GetDisplayInfoData(hnd, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, 0) && mi.Mspc) {
        char pt[8], r[64];
        sm39_point(pt, sizeof(pt));
        if (sm35_rate(r, sizeof(r), mi.Mspc->total_rows, mi.Mspc->total_colorclocks, pt)) {
            if (pr_lines[0]) strcat(pr_lines, "\n");
            strcat(pr_lines, r);
        }
    }
    set(pr_flags, MUIA_Text_Contents, (ULONG)pr_lines);
}

/* the list (gadget 10, 0x314c): DisplayID = the chosen node, not tested (0x318c), then the update */
HOOK(mode_func)
{
    (void)h; (void)o; (void)args;
    if (sm39_quiet) return 0;
    user_clicked = 1;
    sm39_update();
    return 0;
}
HOOKDEF(mode_hook, mode_func);

/* the typed number, kept in the mode's range as integer.gadget does with INTEGER_Minimum/Maximum */
static void sm39_take(int height)
{
    char *t = NULL;
    Bind *b = height ? h_bind : w_bind;
    long v;
    if (!b || atol(value_get(b)) == -1 || sm39_hi[height] <= 0) return;
    get(sm39_str[height], MUIA_String_Contents, &t);
    v = sm3x_clamp(t ? atol(t) : 0, sm39_lo[height], sm39_hi[height]);
    sm39_setnum(b, v);
    snprintf(sm39_shown[height], 16, "%ld", v);
    nnset(sm39_str[height], MUIA_String_Contents, (ULONG)sm39_shown[height]);
}

/* Width/Height (gadgets 16, 18; 0x319a, 0x3272): the size = INTEGER_Number */
HOOK(ack_func)
{
    (void)h; (void)o;
    if (!sm39_quiet) sm39_take((int)args[0]);
    return 0;
}
HOOKDEF(ack_hook, ack_func);

/* Default (gadgets 17, 19; 0x31c0, 0x3298): checked = -1 and the gadget ghosted (its number stays); unchecked =
 * the number shown, the gadget enabled and activated (0x3352) */
HOOK(def_func)
{
    int height = (int)args[0];
    Bind *b = height ? h_bind : w_bind;
    ULONG sel = 0;
    (void)h; (void)o;
    if (sm39_quiet) return 0;
    get(sm39_def[height], MUIA_Selected, &sel);
    if (sel) {
        value_set(b, "-1");
        set(sm39_str[height], MUIA_Disabled, TRUE);
    } else {
        char *t = NULL;
        get(sm39_str[height], MUIA_String_Contents, &t);
        sm39_setnum(b, t ? atol(t) : 0);
        set(sm39_str[height], MUIA_Disabled, FALSE);
        set(win, MUIA_Window_ActiveObject, (ULONG)sm39_str[height]);
    }
    return 0;
}
HOOKDEF(def_hook, def_func);

/* the card's striped box (0x2034): horizontal lines in its top half, vertical ones in the bottom half */
static void card_box(struct RastPort *rp, LONG x, LONG y, LONG w, LONG h)
{
    static UWORD hpat[2] = { 0xFFFF, 0x0000 }, vpat[2] = { 0xAAAA, 0xAAAA };
    SetAfPt(rp, hpat, 1);
    RectFill(rp, x, y, x + w - 1, y + h / 2 - 1);
    SetAfPt(rp, vpat, 1);
    RectFill(rp, x, y + h / 2, x + w - 1, y + h - 1);
    SetAfPt(rp, NULL, 0);
}

/* the test card in the screen's pens (0x225c-0x26b6) */
static void card_draw(struct Window *w, struct DrawInfo *dri)
{
    struct RastPort *rp = w->RPort;
    UWORD *pen = dri->dri_Pens;
    LONG W = w->Width, H = w->Height, cx = W / 2, cy = H / 2, bw = W / 4, bh = H / 4;
    LONG bx = ((W * 10923) >> 16) >> 1, by = ((H * 10923) >> 16) >> 1;       /* about 1/12 */
    LONG sx = ((W * 26215) >> 16) >> 2, sy = ((H * 26215) >> 16) >> 2;       /* about 1/10 */
    LONG xr = W - 1, yb = H - 1;
    struct AreaInfo ai;
    struct TmpRas tr;
    WORD vec[20 * 5 / 2 + 2];
    ULONG rsize = (((W + 15) >> 3) & 0xFFFE) * H;
    PLANEPTR ras;
    SetDrMd(rp, JAM1);
    SetAPen(rp, pen[TEXTPEN]);
    card_box(rp, bx, by, bw, bh);
    card_box(rp, bx, H - by - bh, bw, bh);
    card_box(rp, W - bx - bw, H - by - bh, bw, bh);
    card_box(rp, W - bx - bw, by, bw, bh);
    SetAPen(rp, pen[SHINEPEN]);              /* the corners */
    RectFill(rp, 0, 0, sx, 4);
    RectFill(rp, 0, 4, 5, sy);
    RectFill(rp, 0, H - 5, sx, yb);
    RectFill(rp, 0, yb - sy, 5, H - 5);
    RectFill(rp, xr - sx, 0, xr, 4);
    RectFill(rp, W - 6, 4, xr, sy);
    RectFill(rp, xr - sx, H - 5, xr, yb);
    RectFill(rp, W - 6, yb - sy, xr, H - 5);
    memset(vec, 0, sizeof(vec));
    InitArea(&ai, vec, 20);
    rp->AreaInfo = &ai;
    if ((ras = (PLANEPTR)AllocVec(rsize, MEMF_CHIP)) != NULL) {
        InitTmpRas(&tr, ras, rsize);
        rp->TmpRas = &tr;
        SetDrMd(rp, JAM1);
        SetAPen(rp, pen[SHINEPEN]);          /* the star's lit halves */
        AreaMove(rp, cx, 0); AreaDraw(rp, cx, cy); AreaDraw(rp, cx - sx, cy - sy);
        AreaMove(rp, 0, cy); AreaDraw(rp, cx, cy); AreaDraw(rp, cx - sx, cy + sy);
        AreaMove(rp, cx, yb); AreaDraw(rp, cx, cy); AreaDraw(rp, cx + sx, cy + sy);
        AreaMove(rp, xr, cy); AreaDraw(rp, cx, cy); AreaDraw(rp, cx + sx, cy - sy);
        AreaEnd(rp);
        SetAPen(rp, pen[SHADOWPEN]);         /* and its dark halves */
        AreaMove(rp, cx, 0); AreaDraw(rp, cx, cy); AreaDraw(rp, cx + sx, cy - sy);
        AreaMove(rp, 0, cy); AreaDraw(rp, cx, cy); AreaDraw(rp, cx - sx, cy - sy);
        AreaMove(rp, cx, yb); AreaDraw(rp, cx, cy); AreaDraw(rp, cx - sx, cy + sy);
        AreaMove(rp, xr, cy); AreaDraw(rp, cx, cy); AreaDraw(rp, cx + sx, cy + sy);
        AreaEnd(rp);
        WaitBlit();
        rp->TmpRas = NULL;
        FreeVec(ras);
    }
    rp->AreaInfo = NULL;
}

/* the countdown window on the test screen (0x26ea-0x2942): text 10030, a gauge "%ld seconds" (10031) of
 * ticks / 10 + 1 (0x27fe-0x2814) from 100 ticks of 0.1 s (timer.device UNIT_MICROHZ), OK (catalog 28); OK or
 * Return confirm, Esc ends, it closes after 10 s; tested once it runs (0x27b8). 1 = it ran */
static int countdown(struct Screen *scr)
{
    struct MsgPort *tp = CreateMsgPort();
    struct timerequest *tr = tp ? (struct timerequest *)CreateIORequest(tp, sizeof(*tr)) : NULL;
    Object *w, *gauge, *ok;
    static char info[40];
    LONG left = 100;
    ULONG sigs = 0;
    int ran = 0;
    if (!tr || OpenDevice((STRPTR)"timer.device", UNIT_MICROHZ, (struct IORequest *)tr, 0)) {
        if (tr) DeleteIORequest((struct IORequest *)tr);
        if (tp) DeleteMsgPort(tp);
        return 0;
    }
    snprintf(info, sizeof(info), TR(10031, "%ld seconds"), 10L);
    w = WindowObject, MUIA_Window_Title, (ULONG)TR(10000, "ScreenMode Preferences"), MUIA_Window_Screen, (ULONG)scr,
        MUIA_Window_CloseGadget, FALSE, MUIA_Window_DepthGadget, FALSE, MUIA_Window_SizeGadget, FALSE,
        MUIA_Window_Activate, TRUE,
        WindowContents, VGroup,
            Child, TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, (ULONG)TR(10030,
                "If you can see the screen now,\nclick on 'Ok'. Otherwise this screen\nwill be closed after 10 seconds."), End,
            Child, gauge = GaugeObject, GaugeFrame, MUIA_Gauge_Horiz, TRUE, MUIA_Gauge_Max, 100,
                MUIA_Gauge_Current, 100, MUIA_Gauge_InfoText, (ULONG)info, End,
            Child, HGroup, Child, HSpace(0), Child, ok = SimpleButton((ULONG)cat_str(CATALOG, 28, "OK")),
                Child, HSpace(0), End,
            End,
        End;
    if (w) {
        DoMethod(app, OM_ADDMEMBER, (ULONG)w);
        DoMethod(ok, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 2, MUIM_Application_ReturnID, 0x5E701);
        DoMethod(w, MUIM_Notify, MUIA_Window_InputEvent, (ULONG)"return", (ULONG)app, 2, MUIM_Application_ReturnID, 0x5E701);
        DoMethod(w, MUIM_Notify, MUIA_Window_InputEvent, (ULONG)"esc", (ULONG)app, 2, MUIM_Application_ReturnID, 0x5E702);
        set(w, MUIA_Window_Open, TRUE);
        tr->tr_node.io_Command = TR_ADDREQUEST;
        tr->tr_time.tv_secs = 0;
        tr->tr_time.tv_micro = 100000;
        SendIO((struct IORequest *)tr);
        ran = 1;
        tested = 1;
        user_clicked = 0;
        for (;;) {
            ULONG id = DoMethod(app, MUIM_Application_NewInput, (ULONG)&sigs);
            if (id == 0x5E701 || id == 0x5E702 || id == (ULONG)MUIV_Application_ReturnID_Quit) break;
            if (CheckIO((struct IORequest *)tr)) {
                WaitIO((struct IORequest *)tr);
                if (--left <= 0) break;
                snprintf(info, sizeof(info), TR(10031, "%ld seconds"), (long)(left / 10 + 1));
                SetAttrs(gauge, MUIA_Gauge_Current, left, MUIA_Gauge_InfoText, (ULONG)info, TAG_DONE);
                tr->tr_time.tv_secs = 0;
                tr->tr_time.tv_micro = 100000;
                SendIO((struct IORequest *)tr);
            }
            if (sigs) sigs = Wait(sigs | (1UL << tp->mp_SigBit) | SIGBREAKF_CTRL_C);
        }
        if (!CheckIO((struct IORequest *)tr)) AbortIO((struct IORequest *)tr);
        WaitIO((struct IORequest *)tr);
        set(w, MUIA_Window_Open, FALSE);
        DoMethod(app, OM_REMMEMBER, (ULONG)w);
        MUI_DisposeObject(w);
    }
    CloseDevice((struct IORequest *)tr);
    DeleteIORequest((struct IORequest *)tr);
    DeleteMsgPort(tp);
    return ran;
}

/* Test (gadget 40, 0x20e0): a screen of the settings (0x214a-0x21dc: SA_Width/SA_Height as the UWORDs stored, so
 * -1 = STDSCREENWIDTH/HEIGHT, the depth, the id, autoscroll, CUSTOMSCREEN, no title, Pens {~0}, SharePens,
 * LikeWorkbench, Behind), a borderless backdrop window with the card, then the countdown; requester 10029 with
 * catalog 28 when the countdown did not start (0x2998) */
HOOK(smtest_func)
{
    ULONG act = 0, depth = 1, as = 0;
    long sw, sh;
    struct Screen *scr;
    int ran = 0;
    static UWORD pens[] = { (UWORD)~0 };
    (void)h; (void)o; (void)args;
    if (!mode_bind) return 0;
    sm39_take(0);                            /* the integer gadgets' GADGETUP comes first */
    sm39_take(1);
    get(mode_bind->o, MUIA_List_Active, &act);
    if ((LONG)act < 0 || (LONG)act >= mode_bind->nids) return 0;
    if (depth_bind) get(depth_bind->o, MUIA_Numeric_Value, &depth);
    sw = atol(value_get(w_bind));
    sh = atol(value_get(h_bind));
    if (smp) {                               /* the AutoScroll box as shown */
        int i;
        for (i = 0; i < smp->nb; i++)
            if (smp->b[i].k && !strcmp(smp->b[i].k->name, "AutoScroll")) {
                char t[8];
                bind_text(&smp->b[i], t, sizeof(t));
                as = !strcmp(t, "Yes");
            }
    }
    set(app, MUIA_Application_Sleep, TRUE);
    scr = OpenScreenTags(NULL, SA_Width, (ULONG)(UWORD)sw, SA_Height, (ULONG)(UWORD)sh, SA_Depth, depth,
                         SA_DisplayID, mode_bind->ids[act], SA_AutoScroll, as != 0,
                         SA_Type, CUSTOMSCREEN, SA_ShowTitle, FALSE, SA_Pens, (ULONG)pens, SA_SharePens, TRUE,
                         SA_LikeWorkbench, TRUE, SA_Behind, TRUE, TAG_DONE);
    if (scr) {
        struct Window *bw = OpenWindowTags(NULL, WA_IDCMP, IDCMP_RAWKEY, WA_CustomScreen, (ULONG)scr,
                                           WA_Backdrop, TRUE, WA_NoCareRefresh, TRUE, WA_Borderless, TRUE,
                                           WA_RMBTrap, TRUE, WA_SmartRefresh, TRUE, TAG_DONE);
        struct DrawInfo *dri = bw ? GetScreenDrawInfo(scr) : NULL;
        if (bw && dri) {
            card_draw(bw, dri);
            ScreenToFront(scr);
            ran = countdown(scr);
        }
        if (dri) FreeScreenDrawInfo(scr, dri);
        if (bw) CloseWindow(bw);
        CloseScreen(scr);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    if (!ran)
        MUI_Request(app, win, 0, (STRPTR)TR(10000, "ScreenMode Preferences"), (STRPTR)cat_str(CATALOG, 28, "OK"),
                    (STRPTR)"%s", (ULONG)TR(10029, "The testscreen could not be opened. This can be\ndue to a lack of free video-memory. If you have\ndefined a large screensize, you should decrease\nit and try again. You should not use this\nscreenmode with the current settings."));
    return 0;
}
HOOKDEF(smtest_hook, smtest_func);

/* Save (0x34f2) / Use (0x35aa): a number typed without Return is taken (open point 3), then the editor's warning
 * for an untested mode (10026, gadgets 10027 / 10028; not for USER=ADVANCED or EXPERT, 0x11ea-0x1222: the USER/K
 * argument or tool type, here UniPrefs' own, start_arg) */
static int sm_before(Page *p)
{
    const char *user = start_arg("USER");
    sm39_take(0);
    sm39_take(1);
    if (page_collect(p)) return 0;
    if (user_clicked) tested = 0;
    user_clicked = 0;
    if (tested) return 1;
    if (user && (!Stricmp((STRPTR)user, (STRPTR)"ADVANCED") || !Stricmp((STRPTR)user, (STRPTR)"EXPERT"))) return 1;
    return MUI_Request(app, win, 0, (STRPTR)TR(10000, "ScreenMode Preferences"),
                       (STRPTR)(p->saving ? TR(10027, "Save|Cancel") : TR(10028, "Use|Cancel")),
                       (STRPTR)"%s", (ULONG)TR(10026, "You have not tested the selected screenmode.\nIf your monitor can not display this screenmode,\nyou won't be able to see anything.\nWe advise you to test a screenmode before you use it.")) == 1;
}

/* after every read and at start-up (0x3772 and 0x37ce / 0x3834 end with the update) */
static void sm_after(Page *p)
{
    smp = p;
    user_clicked = 0;                        /* the list was set by the page, not clicked */
    /* bug B5 not copied (user 23.11): a mode read by Open, Reset, Last Saved, Restore or an icon drop
     * (changed) is not tested; the original keeps the flag. Start-up and Cancel (unchanged) keep it. */
    if (p->st.changed) tested = 0;
    sm39_update();
}

static void dim_row(Object *cols, int height, const char *label)
{
    Object *s = StringObject, StringFrame, MUIA_String_Accept, "-0123456789", MUIA_String_MaxLen, 7,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    sm39_str[height] = s;
    sm39_def[height] = c;
    if (s) DoMethod(s, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3,
                    MUIM_CallHook, (ULONG)&ack_hook, height);
    if (c) DoMethod(c, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                    (ULONG)&def_hook, height);
    DoMethod(cols, OM_ADDMEMBER, (ULONG)Label2(label));
    DoMethod(cols, OM_ADDMEMBER, (ULONG)s);
    DoMethod(cols, OM_ADDMEMBER, (ULONG)HGroup, Child, c, Child, LLabel1(TR(10007, "Default")), End);
}

static Object *pr_value(void)
{
    return TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_PreParse, "\33r", End;
}

/* the window (resource data h1+0x1922): "Display Mode" (10003) with the list, Width / Height with Default,
 * "Colors:" with the colour count and the slider, AutoScroll and Test (10025); "Mode Properties" (10004) with
 * Visible Size, Minimum Size, Maximum Size, Maximum Colors and the lines; Save / Use / Cancel are UniPrefs' */
static Object *page_screenmode(Page *p)
{
    Object *modes = str_list(), *cols, *dslider, *dtext, *props, *btest = NULL, *g;
    p->wintitle = TR(10000, "ScreenMode Preferences");
    smp = p;
    mode_bind = bind(p, "DisplayID", modes, AD_MODEID, NULL);
    if (mode_bind) fill_modes(mode_bind);
    w_bind = bind(p, "Width", NULL, AD_VALUE, NULL);
    h_bind = bind(p, "Height", NULL, AD_VALUE, NULL);
    cols = ColGroup(3), End;
    dim_row(cols, 0, TR(10005, "Width:"));
    dim_row(cols, 1, TR(10006, "Height:"));
    dslider = slider(1, 8, 1);
    dtext = text_fixed("16 M ");
    depth_bind = bind(p, "Depth", dslider, AD_DEPTH, dtext);
    notify_refresh(depth_bind, MUIA_Numeric_Value);
    props = ColGroup(2),
        Child, Label1(TR(10010, "Visible Size:")), Child, pr_vis = pr_value(),
        Child, Label1(TR(10012, "Minimum Size:")), Child, pr_min = pr_value(),
        Child, Label1(TR(10011, "Maximum Size:")), Child, pr_max = pr_value(),
        Child, Label1(TR(10013, "Maximum Colors:")), Child, pr_col = pr_value(),
        End;
    pr_flags = TextObject, End;
    if (modes) DoMethod(modes, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                        (ULONG)&mode_hook);
    g = HGroup,
        Child, VGroup, GroupFrameT(TR(10003, "Display Mode")), MUIA_Weight, 120,
            Child, listview(modes),
            Child, cols,
            Child, HGroup, Child, Label1(TR(10008, "Colors:")), Child, dtext, Child, dslider, End,
            Child, HGroup, Child, check_row(p, "AutoScroll", TR(10009, "AutoScroll")), Child, btest = SimpleButton(TR(10025, "Test")), End,
            End,
        Child, VGroup, GroupFrameT(TR(10004, "Mode Properties")),
            Child, props,
            Child, pr_flags,
            Child, VSpace(0),
            End,
        End;
    if (g && btest) DoMethod(btest, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&smtest_hook);
    return g;
}

static void sm_exit(void)
{
    sm39_str[0] = sm39_str[1] = sm39_def[0] = sm39_def[1] = NULL;
    pr_vis = pr_min = pr_max = pr_col = pr_flags = NULL;
    mode_bind = w_bind = h_bind = depth_bind = NULL;
    sm39_hi[0] = sm39_hi[1] = 0;
    smp = NULL;
}
#endif /* AP_NO_GUI */

static const Module mod = {
    .name = "ScreenMode_OS39", .title = "Screenmode", .version = "0.6", .kind = MK_IFF, .file = SM35_FILE,
    .editor = "SYS:Prefs/ScreenMode",
    /* the 3.9 shell (as 3.5's): ENVARC then ENV (stops at an ENVARC error, 0x3586), e cleared on ENVARC and Save As
     * only (0xcf6), PRHD version 0 only (0xb68), a short SCRM is an IFF error (0x3684) */
    .mflags = MF_SIZE_ERROR | MF_AFTERLOAD | MF_EXT, .xflags = XF_F35_READER,
    .cat_load = 10001, .cat_save = 10002, .txt_load = "Load ScreenMode Preferences",
    .txt_save = "Save ScreenMode Preferences",
    .chunks = scrm_ch, .nchunks = SIZEOF(scrm_ch),
    .keys = scrm_keys, .nkeys = SIZEOF(scrm_keys),
    .init = scrm_init, .after_load = scrm_after_load,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page_screenmode), .after = AFTER(sm_after), .before_write = BEFORE(sm_before),
    .wintitle = "ScreenMode Preferences", .exit = EXIT(sm_exit),
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 ScreenMode 45.4",
        "The Workbench screen's display mode, size, depth and autoscroll (screenmode.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, ScreenMode_OS39, "0.6 (25.11.2026)")
