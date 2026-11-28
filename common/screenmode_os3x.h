/* screenmode_os3x.h - the shared code of ScreenMode_OS31 and ScreenMode_OS30: screenmode.prefs as AmigaOS 3.1
 * Prefs/ScreenMode 40.1 and AmigaOS 3.0 Prefs/ScreenMode 39.5 edit it. Two load files, the same code except
 * the mode list's scroll position (40.1: GTLV_MakeVisible, 39.5: GTLV_Top at creation only, in 0x1a98) and the
 * scan rate format (39.5 "%luHz, %lu%s%lukHz", 40.1 "%luHz, %lu%s%02lukHz"). Neither difference is left in
 * the modules: MUI's list always shows the active mode, and 39.5's format is bug 2. So both include this file
 * as it is; SM3X_OS (31 or 30) only names the version.
 * Offsets "0x..." are in the code hunk (hunk 0) of 40.1, "data 0x..." in its data hunk; the 39.5 code is the
 * same up to 0x1a98. docs/screenmode-os31-os30-spec-2026-11-24.md has the whole analysis.
 *
 * Original bugs not copied (spec section 8): 1 the line rate is computed from the truncated frame rate
 * (0x1e94: Hz x rows, PAL shows 15.60 kHz for 15.73; here: 1e9 / (colour clocks x 280 ns)); 2 39.5's kHz
 * fraction has no leading zero ("15.4kHz" for 15.04; here: two digits, as 40.1); 3 a mode without a monitor
 * spec, or with 0 rows or colour clocks, divides by zero / reads through NULL (0x1e6c; here: no rate line);
 * 4 "Maximum Colors" of a 32-bit mode shows 0 (0x1d86: 1 << 32 on a 68000; here: 4294967296); 5 a monitor name
 * of 33 characters or more overruns the stack buffer (0x1228; here: cut at 32); 6 an empty mode list makes the
 * list header the "first mode" and reads its id from the header (0x1ad0; here: the value is kept);
 * 7 Use and the ENV half of Save close the window before writing (0x9f8, 0x9da; here: the page stays on an
 * error); 8 a load that fails part way keeps the bytes read (here: a refused file changes nothing).
 *
 * The pure part (defaults, monitor fix-up, ranges, the texts) is outside AP_NO_GUI for the host tests
 * (tests/test_core.c); with SM3X_PURE_ONLY defined only that part is compiled.
 *
 * SM3X_OS 314: ScreenMode_OS314, AmigaOS 3.1.4 Prefs/ScreenMode 45.7 (docs/screenmode-os314-spec-2026-11-24.md,
 * "314:0x..." = its code hunk). The same file handling, defaults, list, size and default gadgets as 40.1; it
 * differs in: the file name ScreenMode.prefs (314:0x6f2, 0x742), the reader's monitor fix-up kept for every read
 * (MF_AFTERLOAD), the depth taken up to 24 (314:0x1cfa), the texts " x " instead of a times sign, a "Pixel
 * aspect" line after the maximum size (314:0x1ef6), a monitor name buffer of 36 bytes (314:0x114e), and the
 * page (frames, "Colors:" 10020, a Test button and the "not tested" warning: ScreenMode_OS314.c).
 *
 * SM3X_OS 323: ScreenMode_OS323, AmigaOS 3.2.3 Prefs/ScreenMode 47.12 (docs/screenmode-os323-spec-2026-11-24.md,
 * "323:0x..." = its code hunk 0). Everything above as 45.7 ("SM3X_OS >= 314"), except the depth (323:0x24ae-
 * 0x25d0, 0x2874): a mode deeper than 8 bits gets its depth forced to its maximum and a disabled slider whose
 * minimum is that maximum; the colours are a text of their own, "16M" above 16 bits (sm323_*).
 */
#ifndef SM3X_OS
#define SM3X_OS 31
#endif
#ifndef SCREENMODE_OS3X_H
#define SCREENMODE_OS3X_H

#define SM3X_MINW 640                    /* 0x1b96, 0x2106: the width is at least 640 */
#define SM3X_MINH 200                    /* 0x1ba0, 0x2110: the height is at least 200 */
#define SM3X_MAXDEPTH 32                 /* the key's bound; the page's is the mode's MaxDepth (0x1bea) */
#define SM3X_NAMELEN 64                  /* a list node's name buffer (0x1176: node 82 bytes, name at 18) */
#define SM314_MAXDEPTH 24                /* 45.7 takes a mode's MaxDepth up to 24 (314:0x1cfa, slider 314:0x1626) */
#if SM3X_OS >= 314
#define SM3X_KEYDEPTH SM314_MAXDEPTH
#define SM3X_FILE "ScreenMode.prefs"     /* 314:0x6f2 ENV:Sys/ScreenMode.prefs, 314:0x742 ENVARC: */
#define SM3X_MONMAX 34                   /* 314:0x114e: a 36-byte buffer, ":" appended */
#else
#define SM3X_KEYDEPTH SM3X_MAXDEPTH
#define SM3X_FILE "screenmode.prefs"
#define SM3X_MONMAX 32
#endif

/* GfxBase->DisplayFlags (0x147c, 0x1568): NTSC 1 is tested before PAL 4 */
#define SM3X_NTSC 1
#define SM3X_PAL 4

/* struct ScreenModePrefs (28 bytes): sm_Reserved[4] 0, sm_DisplayID 16, sm_Width 20, sm_Height 22, sm_Depth 24,
 * sm_Control 26 (bit 0 SMF_AUTOSCROLL). The defaults (0x141e) into the 28 bytes: the state is MEMF_CLEAR (0x8e),
 * DisplayID 0x19000 (NTSC Hires) on an NTSC machine, 0x29000 (PAL Hires) on a PAL one, else 0; width and height
 * -1 (default), depth 2, control 1 (autoscroll) */
static inline void sm3x_default(unsigned char *d, unsigned dispflags)
{
    unsigned long id = (dispflags & SM3X_NTSC) ? 0x19000UL : (dispflags & SM3X_PAL) ? 0x29000UL : 0;
    memset(d, 0, 28);
    d[16] = (unsigned char)(id >> 24); d[17] = (unsigned char)(id >> 16);
    d[18] = (unsigned char)(id >> 8); d[19] = (unsigned char)id;
    d[20] = d[21] = d[22] = d[23] = 0xff;
    d[25] = 2;
    d[27] = 1;
}

/* the reader (0x155a): an id without monitor bits ((id & 0xFFFF1000) == 0, a default-monitor mode) gets
 * NTSC_MONITOR_ID 0x11000 or PAL_MONITOR_ID 0x21000 or'ed in, by the machine's display flags; else as read */
static inline unsigned long sm3x_fix_id(unsigned long id, unsigned dispflags)
{
    if (id & 0xFFFF1000UL) return id;
    if (dispflags & SM3X_NTSC) return id | 0x11000UL;
    if (dispflags & SM3X_PAL) return id | 0x21000UL;
    return id;
}

/* the modes the list offers (0x136a-0x13dc): not a default-monitor id, DIPF_IS_WB (0x100), available */
static inline int sm3x_listed(unsigned long id, unsigned long propflags, unsigned notavailable)
{
    return (id & 0xFFFF1000UL) != 0 && (propflags & 0x100) && notavailable == 0;
}

/* the smallest width/height (0x1b96-0x1bac, 0x2106-0x2116): the mode's MinRaster, at least 640 x 200 */
static inline long sm3x_minw(long minraster) { return minraster < SM3X_MINW ? SM3X_MINW : minraster; }
static inline long sm3x_minh(long minraster) { return minraster < SM3X_MINH ? SM3X_MINH : minraster; }

/* the integer gadgets' check (0x2132-0x2164, and 0x1bb0-0x1be6 for the shown value): below the minimum = the
 * minimum, else above the maximum = the maximum (in that order) */
static inline long sm3x_clamp(long v, long lo, long hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* the number a Width/Height gadget shows (0x1b7a-0x1be6): the stored size, or for -1 (default) the mode's
 * text overscan size; clamped to the mode */
static inline long sm3x_shown(long stored, long txt, long lo, long hi)
{
    return sm3x_clamp(stored == -1 ? txt : stored, lo, hi);
}

/* a size the key engine accepts: -1 (default), or the range the page can store for the mode (lo..hi; a mode
 * whose maximum is below the minimum stores the minimum, 0x2142) */
static inline int sm3x_dim_ok(long v, long lo, long hi)
{
    return v == -1 || (v >= lo && v <= (hi > lo ? hi : lo));
}

/* the depth (0x1bea): above the mode's MaxDepth (unsigned compare) it becomes MaxDepth */
static inline unsigned sm3x_depth(unsigned depth, unsigned maxdepth)
{
    return depth > maxdepth ? maxdepth : depth;
}

/* "Maximum Colors" and the slider's level (0x1d84, 0x162c: 1 << depth); bug 4: 32 shown in full */
static inline void sm3x_colors(char *out, int len, const char *fmt, unsigned depth)
{
    if (depth >= 32) {
        char n[16];
        snprintf(n, sizeof(n), "4294967296");
        snprintf(out, len, "%s", n);
        return;
    }
    snprintf(out, len, fmt, (unsigned long)1 << depth);
}

/* 45.7: the depth the list, slider and colours use, at most 24 (314:0x1cfa) */
static inline unsigned sm314_maxdepth(unsigned md) { return md > SM314_MAXDEPTH ? SM314_MAXDEPTH : md; }

/* 47.12 (AmigaOS 3.2.3): a mode deeper than 8 bits takes its maximum depth, the slider's minimum is then that
 * maximum and the slider is disabled (323:0x24ae-0x2564); else 1 and enabled. maxd = min(MaxDepth, 24) */
#define SM323_FIXDEPTH 8
static inline unsigned sm323_slmin(unsigned maxd) { return maxd > SM323_FIXDEPTH ? maxd : 1; }
static inline unsigned sm323_depth(unsigned depth, unsigned maxd)
{
    return maxd > SM323_FIXDEPTH ? maxd : (depth > maxd ? maxd : depth);
}

/* 47.12's "Colors" text (323:0x256c-0x25b0 and the slider 0x2874-0x28ba): "%ld" of 1 << depth (0x1b78: depth
 * taken up to 24), "16M" above 16 bits; VSNPrintf into 9 bytes */
static inline void sm323_colors(char *out, int len, unsigned depth)
{
    if (depth > 16) snprintf(out, len, "16M");
    else snprintf(out, len, "%ld", (long)1 << depth);
}

/* the monitor part of a mode without a name (0x121e-0x1298): the monitor's name (at most max characters, bug 5;
 * 32 for 40.1, 34 for 45.7), a ".monitor" ending removed (Stricmp of the last 8 characters, names longer than 8
 * only), then ":"; the caller upper-cases it (utility ToUpper, 0x1270) */
static inline void sm3x_monitor_n(char *out, int len, const char *mon, int max)
{
    char n[40];
    int l, i;
    if (max > (int)sizeof(n) - 1) max = (int)sizeof(n) - 1;
    snprintf(n, (size_t)max + 1, "%s", mon ? mon : "");
    l = (int)strlen(n);
    if (l > 8) {
        const char *e = n + l - 8, *x = ".monitor";
        for (i = 0; i < 8; i++) {
            char a = e[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (a != x[i]) break;
        }
        if (i == 8) n[l - 8] = 0;
    }
    snprintf(out, len, "%s:", n);
}

static inline void sm3x_monitor(char *out, int len, const char *mon) { sm3x_monitor_n(out, len, mon, 32); }

/* a list entry without a name (0x12ec): "%s%lu x %lu%s%s", the monitor part ("" when the monitor is unknown),
 * the nominal width and height, " " and text 10014 for an interlaced mode */
static inline void sm3x_mode_name(char *out, int len, const char *monpart, unsigned long w, unsigned long h,
                                  const char *lace)
{
    snprintf(out, len, "%s%lu x %lu%s%s", monpart ? monpart : "", w, h, lace ? " " : "", lace ? lace : "");
}

/* the rate line (0x1e6c-0x1ee2): the frame rate in Hz = 1e9 / (rows x colour clocks x 280 ns), the line rate
 * in kHz with two decimals; 0 = no line (bug 3). Bug 1: the line rate from the colour clocks, not Hz x rows */
static inline int sm3x_rate(char *out, int len, unsigned rows, unsigned clocks, const char *point)
{
    unsigned long line, hz;
    if (!rows || !clocks) return 0;
    line = 1000000000UL / ((unsigned long)clocks * 280UL);              /* lines per second */
    hz = 1000000000UL / ((unsigned long)rows * clocks * 280UL);
    snprintf(out, len, "%luHz, %lu%s%02lukHz", hz, line / 1000, point ? point : ".", (line % 1000) / 10);
    return 1;
}

/* a catalog text is used as a property line's format only when it holds exactly n conversions, each
 * %[-0][width]l followed by u, U, d or D (the formats of 10010-10013 in the 3.0/3.1 catalogs); anything else
 * (AmigaOS 3.9's catalog gives these numbers the labels "Visible Size:" ...) falls back to the built-in English */
static inline int sm3x_fmt_ok(const char *f, int n)
{
    int c = 0;
    for (; *f; f++) {
        if (*f != '%') continue;
        f++;
        if (*f == '%') continue;
        if (*f == '-' || *f == '0') f++;
        while (*f >= '0' && *f <= '9') f++;
        if (*f != 'l') return 0;
        f++;
        if (*f != 'u' && *f != 'U' && *f != 'd' && *f != 'D') return 0;
        c++;
    }
    return c == n;
}

#ifndef SM3X_PURE_ONLY

/* ---- screenmode.prefs: FORM PREF, PRHD 6 (zeros, data 0x1ec), SCRM 28 (0x15c0) ---- */

static int sm3x_hook_id(ModState *st, const Key *k, char *err, int errlen);
static int sm3x_hook_dim(ModState *st, const Key *k, char *err, int errlen);
static int sm3x_hook_depth(ModState *st, const Key *k, char *err, int errlen);

static const PChunkSel sm3x_ch[] = { { PF_ID('S','C','R','M'), 28, 0, 0, 0 } };
static const Key sm3x_keys[] = {
    { .name = "DisplayID", .label = "Display mode ID", .type = KT_HEX, .off = 16, .size = 4, .min = NOR,
      .hook = sm3x_hook_id, .help = "A mode of the Display Mode list" },
    { .name = "Width", .label = "Width (-1 = default)", .type = KT_INT, .off = 20, .size = 2, .flags = KF_SIGNED,
      .min = -1, .max = 32767, .hook = sm3x_hook_dim, .help = "-1, or 640 up to the mode's maximum width" },
    { .name = "Height", .label = "Height (-1 = default)", .type = KT_INT, .off = 22, .size = 2, .flags = KF_SIGNED,
      .min = -1, .max = 32767, .hook = sm3x_hook_dim, .help = "-1, or 200 up to the mode's maximum height" },
    { .name = "Depth", .label = "Depth (bits)", .type = KT_INT, .off = 24, .size = 2, .min = 1, .max = SM3X_KEYDEPTH,
      .hook = sm3x_hook_depth, .help = "1 up to the mode's maximum depth" },
    { .name = "AutoScroll", .label = "AutoScroll", .type = KT_BOOL, .off = 26, .size = 2, .mask = 1, .min = NOR },
};

#ifndef AP_NO_GUI
#include <graphics/displayinfo.h>
#include <graphics/monitor.h>

static unsigned sm3x_dispflags(void)
{
    return GfxBase ? (unsigned)*(UWORD *)((UBYTE *)GfxBase + 206) : SM3X_PAL;   /* GfxBase->DisplayFlags */
}

/* the mode's DisplayInfo and DimensionInfo; 0 = unknown */
static int sm3x_info(ULONG id, struct DisplayInfo *di, struct DimensionInfo *dim)
{
    DisplayInfoHandle h;
    if (!GfxBase || id == INVALID_ID || !(h = FindDisplayInfo(id))) return 0;
    if (di && !GetDisplayInfoData(h, (UBYTE *)di, sizeof(*di), DTAG_DISP, 0)) return 0;
    if (dim && !GetDisplayInfoData(h, (UBYTE *)dim, sizeof(*dim), DTAG_DIMS, 0)) return 0;
    return 1;
}
#else
static unsigned sm3x_dispflags(void) { return SM3X_PAL; }      /* the host is a PAL machine */
#endif

static void sm3x_init(PFile *pf)
{
    u8 *d = pf_need(pf, &sm3x_ch[0], NULL);
    if (d) sm3x_default(d, sm3x_dispflags());
}

#if SM3X_OS >= 314
/* 45.7's reader (314:0x153c) or's the machine's monitor into a default-monitor id after every SCRM it reads:
 * start-up, Open, Last Saved and the CLI's FROM (314:0x1578-0x15a8) */
static void sm3x_after_load(PFile *pf)
{
    u8 *d = pf_find(pf, &sm3x_ch[0], NULL);
    unsigned long id;
    if (!d) return;
    id = sm3x_fix_id(((unsigned long)d[16] << 24) | ((unsigned long)d[17] << 16) | ((unsigned long)d[18] << 8) | d[19],
                     sm3x_dispflags());
    d[16] = (u8)(id >> 24); d[17] = (u8)(id >> 16); d[18] = (u8)(id >> 8); d[19] = (u8)id;
}
#endif

/* only the modes the list offers (0x1352) */
static int sm3x_hook_id(ModState *st, const Key *k, char *err, int errlen)
{
    s32 id;
    int ok;
    if (key_raw_get(st, k, &id)) return 20;
#ifndef AP_NO_GUI
    {
        struct DisplayInfo di;
        struct DimensionInfo dim;
        ok = sm3x_info((ULONG)id, &di, &dim) && sm3x_listed((u32)id, di.PropertyFlags, di.NotAvailable);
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

/* the stored mode's limits: 0 = unknown (any size of the mode-independent range) */
static int sm3x_limits(ModState *st, long *minw, long *maxw, long *minh, long *maxh, unsigned *maxd)
{
#ifndef AP_NO_GUI
    const Key *k = &sm3x_keys[0];
    s32 id;
    struct DimensionInfo dim;
    if (key_raw_get(st, k, &id) || !sm3x_info((ULONG)id, NULL, &dim)) return 0;
    *minw = sm3x_minw(dim.MinRasterWidth);
    *maxw = dim.MaxRasterWidth;
    *minh = sm3x_minh(dim.MinRasterHeight);
    *maxh = dim.MaxRasterHeight;
#if SM3X_OS >= 314
    *maxd = sm314_maxdepth(dim.MaxDepth);
#else
    *maxd = dim.MaxDepth;
#endif
    return 1;
#else
    (void)st; (void)minw; (void)maxw; (void)minh; (void)maxh; (void)maxd;
    return 0;
#endif
}

static int sm3x_hook_dim(ModState *st, const Key *k, char *err, int errlen)
{
    s32 v;
    long minw = SM3X_MINW, maxw = 32767, minh = SM3X_MINH, maxh = 32767;
    unsigned maxd = SM3X_MAXDEPTH;
    int h = !strcmp(k->name, "Height");
    if (key_raw_get(st, k, &v)) return 20;
    sm3x_limits(st, &minw, &maxw, &minh, &maxh, &maxd);
    if (!sm3x_dim_ok(v, h ? minh : minw, h ? maxh : maxw)) {
        snprintf(err, errlen, "%s: -1 (default) or %ld to %ld", k->name, h ? minh : minw,
                 h ? (maxh > minh ? maxh : minh) : (maxw > minw ? maxw : minw));
        return 10;
    }
    return 0;
}

static int sm3x_hook_depth(ModState *st, const Key *k, char *err, int errlen)
{
    s32 v;
    long a, b, c, d;
    unsigned maxd = SM3X_MAXDEPTH;
    if (key_raw_get(st, k, &v)) return 20;
    if (sm3x_limits(st, &a, &b, &c, &d, &maxd) && (unsigned)v > (maxd ? maxd : 1)) {
        snprintf(err, errlen, "Depth: 1 to %u for this mode", maxd ? maxd : 1);
        return 10;
    }
#if SM3X_OS == 323
    if (sm3x_limits(st, &a, &b, &c, &d, &maxd) && (unsigned)v < sm323_slmin(maxd)) {    /* 323:0x254c */
        snprintf(err, errlen, "Depth: %u for this mode", maxd);
        return 10;
    }
#endif
    return 0;
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's catalog (0x700) and numbers (table data 0x374) */

#include <libraries/locale.h>
#define __NOLIBBASE__
#include <proto/locale.h>

static Bind *sm3x_mode_b, *sm3x_w_b, *sm3x_h_b, *sm3x_d_b;
static Object *sm3x_wstr, *sm3x_hstr, *sm3x_wdef, *sm3x_hdef, *sm3x_slider, *sm3x_level, *sm3x_props;
static ULONG sm3x_cur = INVALID_ID;            /* the mode the gadgets show (state+1218) */
static int sm3x_quiet;                         /* the page sets its gadgets: no hook work */
static char sm3x_proptxt[12][64], sm3x_propall[12 * 64], sm3x_leveltxt[16];
static char sm3x_shown_txt[2][16];             /* what the page last put in Width / Height: edited = differs */
#if SM3X_OS >= 314
static int sm314_tested = 1;                   /* 314:0x14e6 set at start, 0x24ce cleared by the list, 0x2c16 Test */
#endif

/* "%lU" (the French catalog) and "%5lu" as the locale's FormatString formats them, as RawDoFmt does with
 * locale.library running */
static ULONG sm3x_put(register struct Hook *h __asm("a0"), register APTR o __asm("a2"), register ULONG c __asm("a1"))
{
    char **p = (char **)h->h_Data;
    (void)o;
    *(*p)++ = (char)c;
    return 0;
}

static void sm3x_fmt(char *buf, int len, const char *fmt, ULONG *args)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    char tmp[200], *p = tmp;
    if (loc && strlen(fmt) < 100) {
        struct Hook h = { { NULL, NULL }, (APTR)sm3x_put, NULL, NULL };
        h.h_Data = &p;
        FormatString(loc, (STRPTR)fmt, (APTR)args, &h);
        *p = 0;
        snprintf(buf, len, "%s", tmp);
    } else
        snprintf(buf, len, fmt, (unsigned long)args[0], (unsigned long)args[1]);
    if (loc) CloseLocale(loc);
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* the decimal point of the locale (0x1e54: loc_DecimalPoint, "." without locale.library) */
static void sm3x_point(char *out, int len)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    snprintf(out, len, "%s", loc && loc->loc_DecimalPoint ? (char *)loc->loc_DecimalPoint : ".");
    if (loc) CloseLocale(loc);
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* one property line 10010-10013 (0x1cd4-0x1d90): the catalog's format if it is one, else the built-in */
static void sm3x_line(char *out, int len, LONG id, const char *def, int n, ULONG a, ULONG b)
{
    const char *f = TR(id, def);
    ULONG args[2];
    args[0] = a; args[1] = b;
    if (!sm3x_fmt_ok(f, n)) f = def;
    sm3x_fmt(out, len, f, args);
}

/* the mode list (0x1352, nodes by 0x1176), sorted with Stricmp, an equal name before the others */
static void sm3x_fill(Bind *b)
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
        GetDisplayInfoData(hnd, (UBYTE *)&ni, sizeof(ni), DTAG_NAME, 0);     /* result not checked (0x1398) */
        if (!GetDisplayInfoData(hnd, (UBYTE *)&di, sizeof(di), DTAG_DISP, 0) ||
            !GetDisplayInfoData(hnd, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0)) continue;
        if (!sm3x_listed(id, di.PropertyFlags, di.NotAvailable)) continue;
        if (ni.Name[0])
            snprintf(name, sizeof(name), "%.32s", (char *)ni.Name);
        else {
            struct MonitorInfo mi;
            char mon[40] = "", *c;
            if (GetDisplayInfoData(hnd, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, 0) && mi.Mspc && mi.Mspc->ms_Node.xln_Name) {
                sm3x_monitor_n(mon, sizeof(mon), (char *)mi.Mspc->ms_Node.xln_Name,
                               SM3X_MONMAX);
                for (c = mon; *c; c++) *c = ToUpper((UBYTE)*c);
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
            if (!n || !nn) break;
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

static void sm3x_setnum(Bind *b, long v)
{
    char t[16];
    snprintf(t, sizeof(t), "%ld", v);
    value_set(b, t);
}

static void sm3x_level_show(long depth)
{
#if SM3X_OS == 323
    sm323_colors(sm3x_leveltxt, sizeof(sm3x_leveltxt), (unsigned)(depth < 0 ? 0 : depth));
#elif SM3X_OS >= 314
    /* GTSL_LevelFormat "%8.lu " (314:0x1090), GTSL_DispFunc 1 << min(level, 24) (314:0x1620): right-aligned */
    snprintf(sm3x_leveltxt, sizeof(sm3x_leveltxt), "%lu", 1UL << sm314_maxdepth((unsigned)(depth < 0 ? 0 : depth)));
#else
    sm3x_colors(sm3x_leveltxt, sizeof(sm3x_leveltxt), "%3lu", (unsigned)(depth < 0 ? 0 : depth));
#endif
    if (sm3x_level) set(sm3x_level, MUIA_Text_Contents, (ULONG)sm3x_leveltxt);
}

/* a Width/Height gadget as 0x1f24-0x200c sets it: the shown number, ghosted with Default checked for -1 */
static void sm3x_dim_show(int height, long stored, long shown)
{
    Object *str = height ? sm3x_hstr : sm3x_wstr, *def = height ? sm3x_hdef : sm3x_wdef;
    char *t = sm3x_shown_txt[height];
    snprintf(t, 16, "%ld", shown);
    nnset(str, MUIA_String_Contents, (ULONG)t);
    nnset(def, MUIA_Selected, stored == -1);
    set(str, MUIA_Disabled, stored == -1);
}

/* the editor's 0x1a98 for the mode the list shows: the depth clamped to the mode (written to the settings),
 * the sizes shown clamped (the settings keep theirs until the next command takes the gadget, 0x2262), the
 * slider's range, the property lines */
static void sm3x_update(void)
{
    LONG a = MUIV_List_Active_Off;
    ULONG id;
    DisplayInfoHandle hnd;
    struct DimensionInfo dim;
    struct DisplayInfo di;
    struct MonitorInfo mi;
    long txtw, txth, minw, minh, depth;
    unsigned maxd;
    int n = 0, i;
    if (!sm3x_mode_b || !sm3x_mode_b->nids) return;            /* bug 6: no list, nothing to show */
    get(sm3x_mode_b->o, MUIA_List_Active, &a);
    if (a < 0 || a >= sm3x_mode_b->nids) return;
    id = sm3x_mode_b->ids[a];
    if (!(hnd = FindDisplayInfo(id)) || !GetDisplayInfoData(hnd, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0)) return;
    sm3x_cur = id;
    txtw = dim.TxtOScan.MaxX - dim.TxtOScan.MinX + 1;
    txth = dim.TxtOScan.MaxY - dim.TxtOScan.MinY + 1;
    minw = sm3x_minw(dim.MinRasterWidth);
    minh = sm3x_minh(dim.MinRasterHeight);
#if SM3X_OS >= 314
    maxd = sm314_maxdepth(dim.MaxDepth);                        /* 314:0x1cfa */
#else
    maxd = dim.MaxDepth;
#endif
    depth = atol(value_get(sm3x_d_b));
#if SM3X_OS == 323
    if ((unsigned)depth != sm323_depth((unsigned)depth, maxd)) {   /* 323:0x2074 the clamp, 0x254c the forcing */
        depth = sm323_depth((unsigned)depth, maxd);
        sm3x_setnum(sm3x_d_b, depth);
    }
#else
    if ((unsigned)depth != sm3x_depth((unsigned)depth, maxd)) {
        depth = maxd;
        sm3x_setnum(sm3x_d_b, depth);
    }
#endif
    {
        long w = atol(value_get(sm3x_w_b)), h = atol(value_get(sm3x_h_b));
        sm3x_dim_show(0, w, sm3x_shown(w, txtw, minw, dim.MaxRasterWidth));
        sm3x_dim_show(1, h, sm3x_shown(h, txth, minh, dim.MaxRasterHeight));
    }
    /* GTSL_Min 1, GTSL_Max MaxDepth, GTSL_Level the depth (0x2010) */
    sm3x_quiet++;
#if SM3X_OS == 323
    /* GTSL_Min 1 or the maximum, GTSL_Max min(MaxDepth, 24), GA_Disabled above 8 bits (323:0x24ae-0x2564) */
    SetAttrs(sm3x_slider, MUIA_Numeric_Min, sm323_slmin(maxd), MUIA_Numeric_Max, maxd > 1 ? maxd : 1, TAG_DONE);
    set(sm3x_slider, MUIA_Disabled, maxd > SM323_FIXDEPTH);
#else
    SetAttrs(sm3x_slider, MUIA_Numeric_Min, 1, MUIA_Numeric_Max, maxd > 1 ? maxd : 1, TAG_DONE);
#endif
    nnset(sm3x_slider, MUIA_Numeric_Value, depth);
    sm3x_quiet--;
    sm3x_level_show(depth);
#if SM3X_OS >= 314
    /* 45.7's lines (314:0x1e60-0x1fd0, list order 314:0x1f34): visible, minimum, maximum, pixel aspect, colours
     * (1 << the depth up to 24), an empty line, the flags, the rates; " x " in the built-in formats */
    sm3x_line(sm3x_proptxt[n++], 64, 10010, "Visible Size  : %5lu x %5lu", 2, txtw, txth);
    sm3x_line(sm3x_proptxt[n++], 64, 10012, "Minimum Size  : %5lu x %5lu", 2, minw, minh);
    sm3x_line(sm3x_proptxt[n++], 64, 10011, "Maximum Size  : %5lu x %5lu", 2, dim.MaxRasterWidth, dim.MaxRasterHeight);
    {
        struct DisplayInfo pa;                  /* the resolution as words (bug 9: 314:0x1cd0 keeps the low bytes) */
        ULONG rx = 0, ry = 0;
        if (GetDisplayInfoData(hnd, (UBYTE *)&pa, sizeof(pa), DTAG_DISP, 0)) {
            rx = (UWORD)pa.Resolution.x;
            ry = (UWORD)pa.Resolution.y;
        }
        sm3x_line(sm3x_proptxt[n++], 64, 10030, "Pixel aspect  : %5lu : %5lu", 2, rx, ry);
    }
    sm3x_line(sm3x_proptxt[n++], 64, 10013, "Maximum Colors: %lu", 1, 1UL << maxd, 0);
#else
    /* the lines in the editor's order (0x1dac-0x1efe): visible, minimum, maximum, colours, an empty line, the
     * flags, the rates */
    sm3x_line(sm3x_proptxt[n++], 64, 10010, "Visible Size  : %5lu \xD7 %5lu", 2, txtw, txth);
    sm3x_line(sm3x_proptxt[n++], 64, 10012, "Minimum Size  : %5lu \xD7 %5lu", 2, minw, minh);
    sm3x_line(sm3x_proptxt[n++], 64, 10011, "Maximum Size  : %5lu \xD7 %5lu", 2, dim.MaxRasterWidth,
              dim.MaxRasterHeight);
    {
        const char *f = TR(10013, "Maximum Colors: %lu");
        char num[16];
        ULONG args[2];
        if (!sm3x_fmt_ok(f, 1)) f = "Maximum Colors: %lu";
        if (dim.MaxDepth >= 32) {                   /* bug 4: the number as text */
            char g[80], *p;
            snprintf(g, sizeof(g), "%s", f);
            for (p = g; *p && *p != '%'; p++) ;
            *p = 0;
            sm3x_colors(num, sizeof(num), "%lu", dim.MaxDepth);
            snprintf(sm3x_proptxt[n++], 64, "%s%s", g, num);
        } else {
            args[0] = 1UL << dim.MaxDepth;
            args[1] = 0;
            sm3x_fmt(sm3x_proptxt[n++], 64, f, args);
        }
    }
#endif
    sm3x_proptxt[n++][0] = 0;
    if (GetDisplayInfoData(hnd, (UBYTE *)&di, sizeof(di), DTAG_DISP, 0)) {
        if (di.PropertyFlags & DIPF_IS_LACE) snprintf(sm3x_proptxt[n++], 64, "%s", TR(10014, "Interlaced"));
        if (di.PropertyFlags & DIPF_IS_ECS) snprintf(sm3x_proptxt[n++], 64, "%s", TR(10015, "Requires ECS"));
        snprintf(sm3x_proptxt[n++], 64, "%s", (di.PropertyFlags & DIPF_IS_GENLOCK) ?
                 TR(10016, "Supports genlock") : TR(10017, "Does not support genlock"));
        snprintf(sm3x_proptxt[n++], 64, "%s", (di.PropertyFlags & DIPF_IS_DRAGGABLE) ?
                 TR(10018, "Draggable") : TR(10019, "Not draggable"));
    }
    if (GetDisplayInfoData(hnd, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, 0) && mi.Mspc) {
        char pt[8];
        sm3x_point(pt, sizeof(pt));
        if (sm3x_rate(sm3x_proptxt[n], 64, mi.Mspc->total_rows, mi.Mspc->total_colorclocks, pt)) n++;
    }
    sm3x_propall[0] = 0;
    for (i = 0; i < n; i++) {
        if (i) strcat(sm3x_propall, "\n");
        strcat(sm3x_propall, sm3x_proptxt[i]);
    }
    set(sm3x_props, MUIA_Text_Contents, (ULONG)sm3x_propall);
}

/* the mode's limits for the gadgets' checks (0x20c8): 0 = none */
static int sm3x_cur_limits(long *lo, long *hi, int height)
{
    DisplayInfoHandle hnd;
    struct DimensionInfo dim;
    if (sm3x_cur == INVALID_ID || !(hnd = FindDisplayInfo(sm3x_cur)) ||
        !GetDisplayInfoData(hnd, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0)) return 0;
    *lo = height ? sm3x_minh(dim.MinRasterHeight) : sm3x_minw(dim.MinRasterWidth);
    *hi = height ? dim.MaxRasterHeight : dim.MaxRasterWidth;
    return 1;
}

/* the number in a Width/Height gadget */
static long sm3x_typed(int height)
{
    char *t = NULL;
    get(height ? sm3x_hstr : sm3x_wstr, MUIA_String_Contents, &t);
    return t ? atol(t) : 0;
}

/* 0x20ba with commit 0 (0x2262, before every command): a size not at its default takes the gadget's number,
 * clamped to the mode, silently. The page's own hooks take it only when the user edited it (the page also sets
 * the gadgets while it reads a file); Save/Use always (all = 1) */
static void sm3x_take(int height, int all)
{
    Bind *b = height ? sm3x_h_b : sm3x_w_b;
    char *t = NULL;
    long lo, hi;
    if (!b || atol(value_get(b)) == -1 || !sm3x_cur_limits(&lo, &hi, height)) return;
    get(height ? sm3x_hstr : sm3x_wstr, MUIA_String_Contents, &t);
    if (!all && t && !strcmp(t, sm3x_shown_txt[height])) return;
    sm3x_setnum(b, sm3x_clamp(t ? atol(t) : 0, lo, hi));
}

static void sm3x_take_both(int all)
{
    sm3x_take(0, all);
    sm3x_take(1, all);
}

/* the list (gadget 11, 0x22ba): the gadgets' numbers taken for the old mode, the new mode, 0x1a98 */
HOOK(sm3x_list_func)
{
    (void)h; (void)o; (void)args;
    if (sm3x_quiet) return 0;
#if SM3X_OS >= 314
    sm314_tested = 0;                                          /* 314:0x24ce: a click in the list */
#endif
    sm3x_take_both(0);
    sm3x_update();
    return 0;
}
HOOKDEF(sm3x_list_hook, sm3x_list_func);

/* Return in Width/Height (gadgets 13/14, 0x20ba with commit 1): clamped to the mode, stored; a clamped number
 * is shown, the gadget stays active and the screen beeps; else the other size gadget is activated when it is
 * not at its default */
HOOK(sm3x_ack_func)
{
    int height = (int)args[0];
    Bind *b = height ? sm3x_h_b : sm3x_w_b, *ob = height ? sm3x_w_b : sm3x_h_b;
    Object *s = height ? sm3x_hstr : sm3x_wstr, *os = height ? sm3x_wstr : sm3x_hstr;
    long v, c, lo, hi;
    (void)h; (void)o;
    if (sm3x_quiet || !sm3x_cur_limits(&lo, &hi, height)) return 0;
    v = sm3x_typed(height);
    c = sm3x_clamp(v, lo, hi);
    sm3x_setnum(b, c);
    snprintf(sm3x_shown_txt[height], 16, "%ld", c);
    if (c != v) {
        struct Screen *scr = NULL;
        nnset(s, MUIA_String_Contents, (ULONG)sm3x_shown_txt[height]);
        set(win, MUIA_Window_ActiveObject, (ULONG)s);
        get(win, MUIA_Window_Screen, &scr);
        DisplayBeep(scr);                        /* the window's screen (0x224a) */
    } else if (atol(value_get(ob)) != -1)
        set(win, MUIA_Window_ActiveObject, (ULONG)os);
    return 0;
}
HOOKDEF(sm3x_ack_hook, sm3x_ack_func);

/* Default (gadgets 15/16, 0x22f4, 0x234e): checked = -1 and 0x1a98; unchecked = the shown number, the gadget
 * enabled and activated */
HOOK(sm3x_def_func)
{
    int height = (int)args[0];
    Bind *b = height ? sm3x_h_b : sm3x_w_b;
    Object *s = height ? sm3x_hstr : sm3x_wstr, *d = height ? sm3x_hdef : sm3x_wdef;
    ULONG sel = 0;
    (void)h; (void)o;
    if (sm3x_quiet) return 0;
    sm3x_take_both(0);
    get(d, MUIA_Selected, &sel);
    if (sel) {
        value_set(b, "-1");
        sm3x_update();
    } else {
        sm3x_setnum(b, sm3x_typed(height));
        set(s, MUIA_Disabled, FALSE);
        set(win, MUIA_Window_ActiveObject, (ULONG)s);
    }
    return 0;
}
HOOKDEF(sm3x_def_hook, sm3x_def_func);

/* the Colors slider (gadget 12, 0x22de, on every move): the depth = the level */
HOOK(sm3x_slider_func)
{
    LONG v = 0;
    (void)h; (void)o; (void)args;
    if (sm3x_quiet) return 0;
    sm3x_take_both(0);
    get(sm3x_slider, MUIA_Numeric_Value, &v);
    sm3x_setnum(sm3x_d_b, v);
    sm3x_level_show(v);
    return 0;
}
HOOKDEF(sm3x_slider_hook, sm3x_slider_func);

/* Save/Use: the gadgets' numbers taken (0x92e), then the page's values again */
static int sm3x_before(Page *p)
{
    sm3x_take_both(1);
    return page_collect(p) == 0;
}

/* after every read and at start-up: the monitor fix-up of the reader (0x155a), a mode not in the list
 * replaced by the first one (0x1ac8), then 0x1a98 */
static void sm3x_after(Page *p)
{
    const Key *k = key_find(p->m, "DisplayID");
    s32 id;
    LONG a = MUIV_List_Active_Off;
    int i;
    if (!k || !sm3x_mode_b || key_raw_get(&p->st, k, &id)) return;
    id = (s32)sm3x_fix_id((u32)id, sm3x_dispflags());
    for (i = 0; i < sm3x_mode_b->nids; i++)
        if (sm3x_mode_b->ids[i] == (ULONG)id) break;
    if (i >= sm3x_mode_b->nids) i = 0;
    sm3x_quiet++;
    get(sm3x_mode_b->o, MUIA_List_Active, &a);
    if (a != i && sm3x_mode_b->nids) set(sm3x_mode_b->o, MUIA_List_Active, i);
    sm3x_quiet--;
    sm3x_update();
}

static Object *sm3x_dim_row(Object **str, Object **def, int height)
{
    *str = StringObject, StringFrame, MUIA_String_Accept, "-0123456789", MUIA_String_MaxLen, 7,  /* GTIN_MaxChars 6 */
        MUIA_CycleChain, 1, End;
    *def = MUI_MakeObject(MUIO_Checkmark, NULL);
    if (*str) DoMethod(*str, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3,
                       MUIM_CallHook, (ULONG)&sm3x_ack_hook, height);
    if (*def) DoMethod(*def, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                       (ULONG)&sm3x_def_hook, height);
    return HGroup, Child, *str, Child, *def, Child, LLabel1(TR(10007, "Default")), Child, HSpace(0), End;
}

#if SM3X_OS < 314
/* the window (0x1646, gadget table data 0x282-0x371): left the Display Mode list, Width / Height with Default,
 * Colors, AutoScroll; right "Mode Properties" over a recessed box with the lines; Save / Use / Cancel are
 * UniPrefs' */
static Object *sm3x_page(Page *p)
{
    Object *modes = str_list(), *auto_cb, *wrow, *hrow;
    static char colors[40];
    char *e;
    p->wintitle = TR(10000, "ScreenMode Preferences");
    sm3x_cur = INVALID_ID;
    sm3x_mode_b = bind(p, "DisplayID", modes, AD_MODEID, NULL);
    if (sm3x_mode_b) sm3x_fill(sm3x_mode_b);
    sm3x_w_b = bind(p, "Width", NULL, AD_VALUE, NULL);
    sm3x_h_b = bind(p, "Height", NULL, AD_VALUE, NULL);
    sm3x_d_b = bind(p, "Depth", NULL, AD_VALUE, NULL);
    auto_cb = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, "AutoScroll", auto_cb, AD_CHECK, NULL);
    wrow = sm3x_dim_row(&sm3x_wstr, &sm3x_wdef, 0);
    hrow = sm3x_dim_row(&sm3x_hstr, &sm3x_hdef, 1);
    sm3x_slider = slider(1, 8, 1);
    sm3x_level = TextObject, MUIA_Text_Contents, "", MUIA_Text_SetMin, FALSE, MUIA_FixWidthTxt, "2147483648",
        MUIA_Text_PreParse, "\33r", End;
    sm3x_props = TextObject, MUIA_Font, MUIV_Font_Fixed, MUIA_Text_Contents, "", End;
    /* "Colors:    ": the spaces held the slider's level (GTSL_LevelPlace left); the level is its own text here */
    snprintf(colors, sizeof(colors), "%s", TR(10008, "Colors:    "));
    for (e = colors + strlen(colors); e > colors && e[-1] == ' '; e--) e[-1] = 0;
    if (modes) DoMethod(modes, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                        (ULONG)&sm3x_list_hook);
    if (sm3x_slider) DoMethod(sm3x_slider, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2,
                              MUIM_CallHook, (ULONG)&sm3x_slider_hook);
    return HGroup,
        Child, VGroup, MUIA_Weight, 296,
            Child, TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, (ULONG)TR(10003, "Display Mode"), End,
            Child, listview(modes),
            Child, ColGroup(2),
                Child, Label2(TR(10005, "Width:")), Child, wrow,
                Child, Label2(TR(10006, "Height:")), Child, hrow,
                Child, Label1(colors), Child, HGroup, Child, sm3x_level, Child, sm3x_slider, End,
                Child, Label1(TR(10009, "AutoScroll:")), Child, HGroup, Child, auto_cb, Child, HSpace(0), End,
                End,
            End,
        Child, VGroup, MUIA_Weight, 270,
            Child, TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, (ULONG)TR(10004, "Mode Properties"), End,
            Child, VGroup, ReadListFrame, MUIA_Background, MUII_GroupBack,
                Child, sm3x_props,
                Child, VSpace(0),
                End,
            End,
        End;
}
#endif

static void sm3x_exit(void)
{
    sm3x_wstr = sm3x_hstr = sm3x_wdef = sm3x_hdef = sm3x_slider = sm3x_level = sm3x_props = NULL;
    sm3x_mode_b = sm3x_w_b = sm3x_h_b = sm3x_d_b = NULL;
}
#endif /* AP_NO_GUI */

#ifndef SM3X_PAGEFN
#define SM3X_PAGEFN sm3x_page
#define SM3X_AFTERFN sm3x_after
#define SM3X_BEFOREFN sm3x_before
#endif
#if SM3X_OS >= 314
#define SM3X_MFLAGS (MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_AFTERLOAD)
#else
#define SM3X_MFLAGS (MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY)
#endif
#define SCREENMODE3_COMMON \
    .kind = MK_IFF, .file = SM3X_FILE, .editor = "SYS:Prefs/ScreenMode", \
    .mflags = SM3X_MFLAGS | MF_EXT, .xflags = XF_OS3X_READER, \
    .cat_load = 10001, .cat_save = 10002, .txt_load = "Load ScreenMode Preferences", \
    .txt_save = "Save ScreenMode Preferences", \
    .chunks = sm3x_ch, .nchunks = SIZEOF(sm3x_ch), .keys = sm3x_keys, .nkeys = SIZEOF(sm3x_keys), \
    .init = sm3x_init, \
    .page = PAGE(SM3X_PAGEFN), .wintitle = "ScreenMode Preferences", .after = AFTER(SM3X_AFTERFN), \
    .before_write = BEFORE(SM3X_BEFOREFN), .exit = EXIT(sm3x_exit)

#endif /* SM3X_PURE_ONLY */
#endif /* SCREENMODE_OS3X_H */
