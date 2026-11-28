/* printerps_os3x.h - the PostScript printer editor of AmigaOS 3.1 (Prefs/PrinterPS 40.3, 2.6.93) and of
 * AmigaOS 3.0 (Prefs/PrinterPS 39.25, 13.8.92), shared by PrinterPS_OS31 and PrinterPS_OS30, and by
 * PrinterPS_OS314 (AmigaOS 3.1.4 PrinterPS 45.1, 18.2.2018: the 40.3 source built again, same behaviour and
 * bugs, file name PrinterPS.prefs; docs/printerps-os314-spec-2026-11-24.md), and by PrinterPS_OS323 (AmigaOS
 * 3.2.3 PrinterPS 47.11, 22.3.2025: the same file, defaults, parser and bugs, a GadTools V47 grid window,
 * docs/printerps-os323-spec-2026-11-24.md; its differences are marked PS3_OS == 323). Define PS3_OS (31, 30, 314
 * or 323) first. Offsets "0x..." are in the code hunk of 40.3, "data 0x..." in its data hunk; 39.25 is the
 * same code with two more gadgets (Transparent, Scaling Math), other defaults and other pixel positions.
 * docs/printerps-os31-os30-spec-2026-11-24.md has the whole analysis. With PS3_PURE_ONLY defined only the
 * length conversions are compiled (tests/test_core.c).
 *
 * Original bugs not copied (spec section 8):
 *  1 the Font cycle has 8 labels for the format's 9 fonts (no New Century, 0x14a2): Palatino writes 6
 *    (FONT_NEWCENT), ZapfChancery 7 (FONT_PALATINO), 8 cannot be chosen; here the 9 fonts of the format;
 *  2 the Dithering cycle has 4 labels (0x1556: 20 bytes), Diagonal (4) cannot be chosen; here 5;
 *  3 reading a file sets the "last custom size" to the defaults' size (0x133e: offsets 582/586 instead of
 *    706/710), so Custom after another format gives US Letter; here the size read when the file is Custom;
 *  4 Font Point Size and Line Leading: "12.5" is stored as 12050 (int x 1000 + fraction digits x 10, 0x487c)
 *    and the hundredths are shown with one digit ("%ld.%01ld", 0x449e: 12500 shows "12.50", 2050 "2.5");
 *    here decimals are decimals (12.5 = 12500) and shown as such;
 *  5 a fraction typed without Tab/Return (keypad Enter, or Save/Use at once, 0x30d2) is taken as raw digits in
 *    inches and points ("1.5" = 1.05); here decimals are decimals;
 *  6 Font Point Size + Line Leading = 0 divides by zero in Lines Per Inch (0x21d8): the editor crashes;
 *    here both line counts are left empty;
 *  7 a length of 4294968 millipoints (151.5 cm) or more is shown wrong in centimetres (0x43c6: v x 1000 in 32
 *    bits); here 64-bit arithmetic;
 *  8 a minus sign only applies to the integer part ("-0.5" inches is 0.5, 0x437c) and gives an undefined
 *    value in centimetres (the digit-string product of 0x450c); here any negative value is 0 with a beep, as
 *    the editor does for the other negative values;
 *  9 Save and Use read the shown text of every field of the page shown (0x30d2), so an untouched value that
 *    is not on the 0.01 grid of the unit is changed; here only fields that were edited are read.
 */
#ifndef PRINTERPS_OS3X_H
#define PRINTERPS_OS3X_H

/* ---- lengths: millipoints <-> text, as the editor shows and reads them ------------------------------
 * unit 0 cm, 1 inch, 2 points (Settings > Measuring System). Shown with two decimals (0x439e):
 *   cm:     whole = v x 1000 / 28346456, frac = v x 1000 / 283464 - whole x 100 (frac 100: whole + 1)
 *   inches: whole = v / 72000, frac = (v / 72 - whole x 1000) / 10
 *   points: whole = v / 1000, frac = v / 10 - whole x 100
 * (64-bit here, bug 7). Read (after the edit hook 0x4190 cut the text to two decimals): cm to the nearest
 * millipoint (0x4760: x 28346.45669291), inches int x 72000 + hundredths x 720, points int x 1000 +
 * hundredths x 10. Font Point Size and Line Leading are always points (0x449e, 0x487c; bug 4). */
static inline void ps3_fmt_len(int unit, s32 v, char *t, int len)
{
    unsigned long long u = (u32)v, w, f;
    if (unit == 0) {
        w = u * 1000 / 28346456UL;
        f = u * 1000 / 283464UL - w * 100;
        if (f == 100) { w++; f = 0; }
    } else if (unit == 1) {
        w = u / 72000;
        f = (u / 72 - w * 1000) / 10;
    } else {
        w = u / 1000;
        f = u / 10 - w * 100;
    }
    snprintf(t, len, "%lu.%02lu", (unsigned long)w, (unsigned long)f);
}

/* points with one decimal when the hundredths are 0 ("10.0", "12.5"), else two ("12.05") */
static inline void ps3_fmt_pt(s32 v, char *t, int len)
{
    u32 u = (u32)v, w = u / 1000, f = u / 10 - w * 100;
    if (f % 10) snprintf(t, len, "%lu.%02lu", (unsigned long)w, (unsigned long)f);
    else snprintf(t, len, "%lu.%lu", (unsigned long)w, (unsigned long)(f / 10));
}

/* "[+-]int[.dd]" -> millipoints in the unit (pt: points); more than two decimals are cut, as the hook does.
 * Returns -1 for a negative number (the page makes it 0 with a beep) */
static inline s32 ps3_parse_len(int unit, const char *t)
{
    unsigned long long ip = 0, hu = 0, r;
    int d = 0, neg = 0;
    while (*t == ' ') t++;
    if (*t == '-') { neg = 1; t++; } else if (*t == '+') t++;
    while (*t >= '0' && *t <= '9') { if (ip < 100000000ULL) ip = ip * 10 + (*t - '0'); t++; }
    if (*t == '.')
        for (t++; *t >= '0' && *t <= '9'; t++) if (d < 2) { hu = hu * 10 + (*t - '0'); d++; }
    while (d++ < 2) hu *= 10;
    if (neg && (ip || hu)) return -1;
    if (unit == 0) r = ((ip * 100 + hu) * 72000 * 2 + 254) / (254 * 2);
    else if (unit == 1) r = ip * 72000 + hu * 720;
    else r = ip * 1000 + hu * 10;
    return r > 0x7FFFFFFFULL ? 0x7FFFFFFF : (s32)r;
}

/* the integer gadgets (Horizontal/Vertical DPI): a negative number is 0 with a beep (0x2b94) */
static inline s32 ps3_parse_int(const char *t)
{
    unsigned long long v = 0;
    int neg = 0;
    while (*t == ' ') t++;
    if (*t == '-') { neg = 1; t++; } else if (*t == '+') t++;
    while (*t >= '0' && *t <= '9') { if (v < 0x80000000ULL) v = v * 10 + (*t - '0'); t++; }
    if (neg && v) return -1;
    return v > 0x7FFFFFFFULL ? 0x7FFFFFFF : (s32)v;
}

#ifndef PS3_PURE_ONLY                   /* (the host tests: the conversions alone) */
#define PS3_EDITOR "SYS:Prefs/PrinterPS"
#define PS3_SIZE 124                    /* struct PrinterPSPrefs, ReadChunkBytes(124) at 0x1334 */

static const PChunkSel ps3_ch[] = { { PF_ID('P','S','P','D'), PS3_SIZE, 0, 0, 0 } };

/* the standard sizes (data 0x1dc): US Letter, US Legal, A4, in millipoints */
static const s32 ps3_paper[3][2] = { { 612000, 792000 }, { 612000, 1008000 }, { 595276, 841890 } };

/* ---- the keys ------------------------------------------------------------------------------------- */
static const s32 ps3_cm[] = { 254, 7200000, 2 };     /* millipoints -> cm, 2 decimals */
static const s32 ps3_pt[] = { 1, 1000, 2 };          /* millipoints -> points, 2 decimals (the editor's grid) */

static const char *const ps3_mode_names[] = { "PostScript", "PassThrough", NULL };
static const char *const ps3_format_names[] = { "USLetter", "USLegal", "A4", "Custom", NULL };
static const char *const ps3_font_names[] = { "Courier", "Times", "Helvetica", "HelvNarrow", "AvantGarde",
                                              "Bookman", "NewCentury", "Palatino", "ZapfChancery", NULL };
static const char *const ps3_pitch_names[] = { "Normal", "Compressed", "Expanded", NULL };
static const char *const ps3_orient_names[] = { "Portrait", "Landscape", NULL };
static const char *const ps3_tab_names[] = { "4Chars", "8Chars", "QuarterInch", "HalfInch", "Inch", NULL };
static const char *const ps3_image_names[] = { "Positive", "Negative", NULL };
static const char *const ps3_shade_names[] = { "BlackWhite", "GreyScale", "Color", NULL };
static const char *const ps3_dither_names[] = { "Default", "Dotty", "Vertical", "Horizontal", "Diagonal", NULL };
static const char *const ps3_aspect_names[] = { "Normal", "Sideways", NULL };
static const char *const ps3_scaling_names[] = { "None", "AspectWidth", "AspectHeight", "AspectBoth",
                                                 "FitsWide", "FitsTall", "FitsBoth", NULL };
static const char *const ps3_center_names[] = { "None", "Horizontal", "Vertical", "Both", NULL };
#if PS3_OS == 30
static const char *const ps3_transp_names[] = { "None", "White", "Color0", NULL };     /* 16092-16094 */
static const char *const ps3_math_names[] = { "Integer", "Fractional", NULL };         /* 16076, 16077 */
#endif

/* lengths: the editor only refuses negative values (0x2aba...), the upper bounds of margins and graphics
 * depend on the paper size and are kept by the page (0x2c68...) */
#define PS3_LEN(n, l, o) { .name = n, .label = l, .type = KT_DEC, .off = o, .size = 4, .values = ps3_cm, \
                           .min = 0, .max = 0x7FFFFFFF }
#define PS3_PT(n, l, o) { .name = n, .label = l, .type = KT_DEC, .off = o, .size = 4, .values = ps3_pt, \
                          .min = 0, .max = 0x7FFFFFFF }
#define PS3_SEL(n, l, o, nm) { .name = n, .label = l, .type = KT_ENUM, .off = o, .size = 1, .names = nm, .min = NOR }
static const Key ps3_keys[] = {
    PS3_SEL("DriverMode", "Driver mode", 16, ps3_mode_names),
    PS3_SEL("PaperFormat", "Paper format", 17, ps3_format_names),
    /* the slider: GTSL_Min 1, GTSL_Max 99 (0x23a6) */
    { .name = "Copies", .label = "Copies", .type = KT_INT, .off = 20, .size = 4, .min = 1, .max = 99 },
    PS3_LEN("PaperWidth", "Paper width (cm)", 24),
    PS3_LEN("PaperHeight", "Paper height (cm)", 28),
    /* integer gadgets: negative -> 0 (0x2b94), no upper bound */
    { .name = "HorizontalDPI", .label = "Horizontal DPI", .type = KT_INT, .off = 32, .size = 4, .min = 0,
      .max = 0x7FFFFFFF },
    { .name = "VerticalDPI", .label = "Vertical DPI", .type = KT_INT, .off = 36, .size = 4, .min = 0,
      .max = 0x7FFFFFFF },
    PS3_SEL("Font", "Font", 40, ps3_font_names),
    PS3_SEL("Pitch", "Pitch", 41, ps3_pitch_names),
    PS3_SEL("Orientation", "Orientation", 42, ps3_orient_names),
    PS3_SEL("Tab", "Tab", 43, ps3_tab_names),
    PS3_LEN("LeftMargin", "Left margin (cm)", 52),
    PS3_LEN("RightMargin", "Right margin (cm)", 56),
    PS3_LEN("TopMargin", "Top margin (cm)", 60),
    PS3_LEN("BottomMargin", "Bottom margin (cm)", 64),
#if PS3_OS == 323
    /* 47.11 refuses 0 and less in Font Point Size (0x32e4: the old value kept, a beep); the smallest value it can
     * take is "0.01" = 10 */
    { .name = "FontPointSize", .label = "Font point size", .type = KT_DEC, .off = 68, .size = 4, .values = ps3_pt,
      .min = 10, .max = 0x7FFFFFFF },
#else
    PS3_PT("FontPointSize", "Font point size", 68),
#endif
    PS3_PT("Leading", "Line leading (points)", 72),
    PS3_LEN("LeftEdge", "Graphics left edge (cm)", 84),
    PS3_LEN("TopEdge", "Graphics top edge (cm)", 88),
    PS3_LEN("Width", "Graphics width (cm)", 92),
    PS3_LEN("Height", "Graphics height (cm)", 96),
    PS3_SEL("Image", "Image", 100, ps3_image_names),
    PS3_SEL("Shading", "Shading", 101, ps3_shade_names),
    PS3_SEL("Dithering", "Dithering", 102, ps3_dither_names),
#if PS3_OS == 30
    PS3_SEL("Transparency", "Transparent", 103, ps3_transp_names),       /* ps_Reserved4[0] */
#endif
    PS3_SEL("Aspect", "Aspect", 112, ps3_aspect_names),
    PS3_SEL("ScalingType", "Scaling type", 113, ps3_scaling_names),
#if PS3_OS == 30
    PS3_SEL("ScalingMath", "Scaling math", 114, ps3_math_names),         /* ps_Reserved5 */
#endif
    PS3_SEL("Centering", "Centering", 115, ps3_center_names),
};

static void ps3_put32(u8 *d, int off, u32 v)
{
    d[off] = v >> 24; d[off + 1] = v >> 16; d[off + 2] = v >> 8; d[off + 3] = v;
}

/* the defaults (0x11d2, 3.0: same place): the state is MEMF_CLEAR (0x98), then driver PostScript, US Letter,
 * 1 copy, 612000 x 792000, 300 x 300 DPI, Courier normal portrait, tab 1 inch, margins 72000 (1 inch), 10 pt
 * text with 2 pt leading, graphics at 72000/72000, 6.5 x 9 inches (3.0: 5.5 x 9), positive, grey scale,
 * default dithering, aspect normal, scaling Aspect; Both, centring both; 3.0 also transparent White (103)
 * and scaling math Fractional (114) */
static void ps3_init(PFile *pf)
{
    static const s32 longs[][2] = {
        { 20, 1 }, { 24, 612000 }, { 28, 792000 }, { 32, 300 }, { 36, 300 },
        { 52, 72000 }, { 56, 72000 }, { 60, 72000 }, { 64, 72000 }, { 68, 10000 }, { 72, 2000 },
        { 84, 72000 }, { 88, 72000 }, { 92, PS3_OS == 30 ? 396000 : 468000 }, { 96, 648000 },
    };
    u32 i;
    u8 *d = pf_need(pf, &ps3_ch[0], NULL);
    if (!d) return;
    memset(d, 0, PS3_SIZE);
    for (i = 0; i < SIZEOF(longs); i++) ps3_put32(d, longs[i][0], (u32)longs[i][1]);
    d[43] = 4;                                  /* TAB_INCH */
    d[101] = 1;                                 /* SHAD_GREYSCALE */
    d[113] = 3;                                 /* ST_ASPECT_BOTH */
    d[115] = 3;                                 /* CENT_BOTH */
#if PS3_OS == 30
    d[103] = 1;                                 /* move.b d3,661(a3) */
    d[114] = 1;                                 /* move.b d3,672(a3) */
#endif
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"             /* the editor's, by its own numbers (data 0x65c table) */
#include <graphics/gfxmacros.h>
#include <libraries/locale.h>
#define __NOLIBBASE__
#include <proto/locale.h>

/* ---- the catalog ----------------------------------------------------------------------------------
 * The editor's texts are 16000-16098 of the AmigaOS 3.0/3.1 prefs.catalog. The AmigaOS 3.5/3.9 catalog
 * numbers the PostScript editor's texts otherwise from 16005 on (16005 "Paper Format:", 16006 "Paper Width:",
 * ...); no 3.0/3.1 catalog has 16005. With such a catalog only 16000-16004 (title, load, save, Driver Mode,
 * Copies), which mean the same texts there, come from it; the others are the built-in English. */
static int ps3_catok = -1;

static const char *ps3_tr(LONG id, const char *def)
{
    if (id <= 0) return def;
    if (ps3_catok < 0) ps3_catok = cat_str(CATALOG, 16005, NULL) == NULL;
    if (!ps3_catok && id > 16004) return def;
    return cat_str(CATALOG, id, def);
}

static void ps3_trl(const char **t, const LONG *ids)
{
    int i;
    for (i = 0; t[i]; i++) t[i] = ps3_tr(ids[i], t[i]);
}

/* a menu text "K\0Text" (16095-16098: " \0Measuring System") */
static const char *ps3_trm(LONG id, const char *def)
{
    const char *s;
    if (ps3_catok < 0) ps3_tr(16000, NULL);
    if (!ps3_catok) return def;
    s = cat_str(CATALOG, id, NULL);
    if (s && s[0] && !s[1]) return s + 2;
#if PS3_OS == 323
    /* 47.11's menu builder (0x467e) always takes the text at s + 2: the czech "\0Delkove jednotky" shows from
     * its third character */
    if (s && !s[0] && s[1]) return s + 2;
#endif
    return def;
}

/* the cycles' labels (0x145e-0x155e: label arrays from these numbers); -1 = no number in the editor */
static const char *ps3_mode_lab[] = { "PostScript", "Pass Through", NULL };
static const LONG ps3_mode_id[] = { 16041, 16042 };
static const char *ps3_format_lab[] = { "U.S. Letter", "U.S. Legal", "DIN A4", "Custom", NULL };
static const LONG ps3_format_id[] = { 16045, 16046, 16047, 16048 };
static const char *ps3_page_lab[] = { "Text Options", "Text Dimensions", "Graphics Options", "Graphics Scaling", NULL };
static const LONG ps3_page_id[] = { 16037, 16038, 16039, 16040 };
static const char *ps3_font_lab[] = { "Courier", "Times-Roman", "Helvetica", "Helv-Narrow", "AvantGarde",
                                      "Bookman", "NewCentury", "Palatino", "ZapfChancery", NULL };
static const LONG ps3_font_id[] = { 16049, 16050, 16051, 16052, 16053, 16054, -1, 16055, 16056 };   /* bug 1 */
static const char *ps3_pitch_lab[] = { "Normal", "Compressed", "Expanded", NULL };
static const LONG ps3_pitch_id[] = { 16057, 16058, 16059 };
static const char *ps3_orient_lab[] = { "Portrait", "Landscape", NULL };
static const LONG ps3_orient_id[] = { 16060, 16061 };
static const char *ps3_tab_lab[] = { "4 Characters", "8 Characters", "1/4 Inch", "1/2 Inch", "1 Inch", NULL };
static const LONG ps3_tab_id[] = { 16062, 16063, 16064, 16065, 16066 };
static const char *ps3_aspect_lab[] = { "Normal", "Sideways", NULL };
static const LONG ps3_aspect_id[] = { 16067, 16068 };
static const char *ps3_scaling_lab[] = { "None", "Aspect; Width", "Aspect; Height", "Aspect; Both",
                                         "Fits; Wide", "Fits; Tall", "Fits; Both", NULL };
static const LONG ps3_scaling_id[] = { 16069, 16070, 16071, 16072, 16073, 16074, 16075 };
static const char *ps3_center_lab[] = { "None", "Horizontal", "Vertical", "Both Directions", NULL };
static const LONG ps3_center_id[] = { 16078, 16079, 16080, 16081 };
static const char *ps3_image_lab[] = { "Positive", "Negative", NULL };
static const LONG ps3_image_id[] = { 16082, 16083 };
static const char *ps3_shade_lab[] = { "Black & White", "Grey Scale", "Color", NULL };
static const LONG ps3_shade_id[] = { 16084, 16085, 16086 };
static const char *ps3_dither_lab[] = { "Default", "Dotty", "Vertical", "Horizontal", "Diagonal", NULL };
static const LONG ps3_dither_id[] = { 16087, 16088, 16089, 16090, 16091 };          /* bug 2 */
#if PS3_OS == 30
static const char *ps3_transp_lab[] = { "None", "White", "Color 0", NULL };
static const LONG ps3_transp_id[] = { 16092, 16093, 16094 };
static const char *ps3_math_lab[] = { "Integer", "Fractional", NULL };
static const LONG ps3_math_id[] = { 16076, 16077 };
#endif
static int ps3_tr_done;

/* ---- the fields ----------------------------------------------------------------------------------- */
enum { F_PW, F_PH, F_HD, F_VD, F_LM, F_RM, F_TM, F_BM, F_FS, F_LD, F_GL, F_GT, F_GW, F_GH, PS3_NF };
static const char *const ps3_fkey[PS3_NF] = { "PaperWidth", "PaperHeight", "HorizontalDPI", "VerticalDPI",
    "LeftMargin", "RightMargin", "TopMargin", "BottomMargin", "FontPointSize", "Leading",
    "LeftEdge", "TopEdge", "Width", "Height" };
/* Tab/Return goes on to (0x2aa8...: without Shift) */
static const signed char ps3_next[PS3_NF] = { F_PH, F_HD, F_VD, F_PW, F_RM, F_TM, F_BM, F_FS, F_LD, F_LM,
                                              F_GT, F_GW, F_GH, F_GL };
static Object *ps3_fs[PS3_NF], *ps3_lpi, *ps3_lpp, *ps3_copies, *ps3_ncopies, *ps3_fmt, *ps3_shade, *ps3_dither;
static Object *ps3_pages, *ps3_pagec, *ps3_asp, *ps3_scl, *ps3_cen;
#if PS3_OS == 30
static Object *ps3_transp, *ps3_math;
#endif
static char ps3_shown[PS3_NF][24];       /* the text each field was given: Save/Use read only edited ones */
static char ps3_lpi_buf[16], ps3_lpp_buf[16], ps3_copies_lab[24];
static Page *ps3_pg;
static int ps3_unit;                     /* 1454(a3): 0 cm, 1 inches, 2 points */
static s32 ps3_cust_w = 612000, ps3_cust_h = 792000;     /* 2024/2028(a3): the last custom size (0x11f6) */
static const char *ps3_unit_lab[3];

static s32 ps3_get(int f)
{
    const Key *k = key_find(ps3_pg->m, ps3_fkey[f]);
    s32 v = 0;
    if (k) key_raw_get(&ps3_pg->st, k, &v);
    return v;
}

static void ps3_put(int f, s32 v)
{
    const Key *k = key_find(ps3_pg->m, ps3_fkey[f]);
    s32 old = 0;
    if (k && (key_raw_get(&ps3_pg->st, k, &old) || old != v)) { key_raw_set(&ps3_pg->st, k, v); ps3_pg->st.changed = 1; }
}

static LONG ps3_cyc(Object *c) { LONG v = 0; if (c) get(c, MUIA_Cycle_Active, &v); return v; }

static void ps3_show(int f)
{
    char *t = ps3_shown[f];
    s32 v = ps3_get(f);
    if (f == F_HD || f == F_VD) snprintf(t, sizeof(ps3_shown[f]), "%ld", (long)v);
    else if (f == F_FS || f == F_LD) ps3_fmt_pt(v, t, sizeof(ps3_shown[f]));
    else ps3_fmt_len(ps3_unit, v, t, sizeof(ps3_shown[f]));
    nnset(ps3_fs[f], MUIA_String_Contents, (ULONG)t);
}

/* Lines Per Inch / Lines Per Page (0x21ac): 72000 / (size + leading), (height - top - bottom) / (size +
 * leading), signed, truncated; empty when the line is 0 (bug 6) */
static void ps3_lines(void)
{
    s32 line = ps3_get(F_FS) + ps3_get(F_LD);
    if (line) {
        snprintf(ps3_lpi_buf, sizeof(ps3_lpi_buf), "%ld", (long)(72000 / line));
        snprintf(ps3_lpp_buf, sizeof(ps3_lpp_buf), "%ld",
                 (long)((ps3_get(F_PH) - ps3_get(F_TM) - ps3_get(F_BM)) / line));
    } else
        ps3_lpi_buf[0] = ps3_lpp_buf[0] = 0;
    set(ps3_lpi, MUIA_Text_Contents, (ULONG)ps3_lpi_buf);
    set(ps3_lpp, MUIA_Text_Contents, (ULONG)ps3_lpp_buf);
}

/* a field entered (0x2a46): read, checked, stored; show = the gadget's own message (beep, field active again
 * on a refused value, else the next field), 0 = Save/Use (0x30d2: quietly) */
static void ps3_enter(int f, int show)
{
    char *t = NULL;
    s32 v, hi = 0x7FFFFFFF, W = ps3_get(F_PW), H = ps3_get(F_PH);
    int bad = 0;
    get(ps3_fs[f], MUIA_String_Contents, &t);
    if (!t) t = "";
    if (f == F_HD || f == F_VD) v = ps3_parse_int(t);
    else v = ps3_parse_len(f == F_FS || f == F_LD ? 2 : ps3_unit, t);
    switch (f) {
    case F_LM: hi = W - ps3_get(F_RM); break;           /* 0x2c68 */
    case F_RM: hi = W - ps3_get(F_LM); break;
    case F_TM: hi = H - ps3_get(F_BM); break;
    case F_BM: hi = H - ps3_get(F_TM); break;
    case F_GL: hi = W - ps3_get(F_GW); break;           /* 0x2ef0 */
    case F_GT: hi = H - ps3_get(F_GH); break;
    case F_GW: hi = W - ps3_get(F_GL); break;
    case F_GH: hi = H - ps3_get(F_GT); break;
    }
#if PS3_OS == 323
    if (f == F_FS && v <= 0) { v = ps3_get(F_FS); bad = 1; }    /* 0x32e4: 0 or less keeps the old value */
    else
#endif
    if (v < 0) { v = 0; bad = 1; }
    else if (v > hi) { v = hi; bad = 1; }
    ps3_put(f, v);
    if ((f == F_PW || f == F_PH) && ps3_cyc(ps3_fmt) == 3) {      /* 0x2ae6 */
        if (f == F_PW) ps3_cust_w = v; else ps3_cust_h = v;
    }
    if (!show) return;
    ps3_show(f);
    if (bad) {
        DisplayBeep(NULL);
        set(win, MUIA_Window_ActiveObject, (ULONG)ps3_fs[f]);
    } else {
        Object *n = ps3_fs[(int)ps3_next[f]];
        LONG dis = 0;
        get(n, MUIA_Disabled, &dis);
        if (!dis) set(win, MUIA_Window_ActiveObject, (ULONG)n);
    }
    ps3_lines();
}

#if PS3_OS == 323
/* the fields typed into but not entered are read, quietly (only those: bug 9): 47.11 reads them before every
 * gadget, menu, key and mouse event (0xb48 -> 0x3530), 3.1 only at Save and Use (ps3_before) */
static void ps3_commit(void)
{
    int f;
    char *t;
    for (f = 0; f < PS3_NF; f++) {
        t = NULL;
        if (ps3_fs[f]) get(ps3_fs[f], MUIA_String_Contents, &t);
        if (t && strcmp(t, ps3_shown[f])) ps3_enter(f, 0);
    }
}

#define PS3_COMMIT() ps3_commit()
HOOK(ps3_commit_func) { (void)h; (void)o; (void)args; ps3_commit(); return 0; }
HOOKDEF(ps3_commit_hook, ps3_commit_func);
#else
#define PS3_COMMIT() ((void)0)
#endif

HOOK(ps3_len_func) { (void)h; (void)o; PS3_COMMIT(); ps3_enter((int)args[0], 1); return 0; }
HOOKDEF(ps3_len_hook, ps3_len_func);

static void ps3_format_ghost(void)
{
    LONG c = ps3_cyc(ps3_fmt) != 3;
    set(ps3_fs[F_PW], MUIA_Disabled, c);
    set(ps3_fs[F_PH], MUIA_Disabled, c);
}

/* Paper Format (0x3316): a standard size, or the last custom size */
HOOK(ps3_format_func)
{
    LONG v = (LONG)args[0];
    (void)h; (void)o;
    PS3_COMMIT();
    if (v >= 0 && v < 3) { ps3_put(F_PW, ps3_paper[v][0]); ps3_put(F_PH, ps3_paper[v][1]); }
    else { ps3_put(F_PW, ps3_cust_w); ps3_put(F_PH, ps3_cust_h); }
    ps3_show(F_PW); ps3_show(F_PH);
    ps3_format_ghost();
    ps3_lines();
    return 0;
}
HOOKDEF(ps3_format_hook, ps3_format_func);

/* Dithering only for Grey Scale (0x344e); 3.0: Transparent not for Black & White, Scaling Math not for
 * scaling None (39.25 0x354e, 0x35c0) */
static void ps3_ghosts(void)
{
    set(ps3_dither, MUIA_Disabled, ps3_cyc(ps3_shade) != 1);
#if PS3_OS == 30
    set(ps3_transp, MUIA_Disabled, ps3_cyc(ps3_shade) == 0);
    set(ps3_math, MUIA_Disabled, ps3_cyc(ps3_scl) == 0);
#endif
}

/* Settings > Measuring System (0x32de): the lengths shown again in that unit */
HOOK(ps3_unit_func)
{
    int f;
    (void)h; (void)o;
    PS3_COMMIT();                        /* 3.2.3: in the old unit */
    if ((int)args[0] == ps3_unit) return 0;
    ps3_unit = (int)args[0];
    ps3_pg->setmenu.checked = ps3_unit;
    for (f = 0; f < PS3_NF; f++) ps3_show(f);
    return 0;
}
HOOKDEF(ps3_unit_hook, ps3_unit_func);

static Object *ps3_field(int f, const char *accept, int maxlen)
{
    /* GadTools string gadgets (64 characters) with the edit hook 0x4190: digits, one point, a leading sign;
     * the DPI fields integer gadgets (10 characters) */
    ps3_fs[f] = StringObject, StringFrame, MUIA_String_MaxLen, maxlen + 1, MUIA_CycleChain, 1,
        MUIA_String_Accept, accept, End;
    DoMethod(ps3_fs[f], MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&ps3_len_hook, f);
    return ps3_fs[f];
}

/* ---- the scaling preview (0x1d68, helper 0x1716) ---------------------------------------------------
 * Relative to the recessed bevel "Sample Scalings" (DrawBevelBoxA 243 x 50, 3.1 at 375,103, 3.0 at 375,111):
 * the picture (24 x 24) at -91+28,+13 (each box is drawn 4 to the right of its place, or 2 under it), an arrow at -26..-14, the labels 16027 (centred on -81..-13) and 16028
 * (centred on the bevel) with their baseline 5 above it, separators at +41, +92, +145, four samples of the
 * scaling table (data 0x5e6, 16 bytes a type, ps3_tab) at +5 (3.1 +18 down, 3.0 +15), +46, +97, +150 (+4 down). */
#define PS3_S1Y (PS3_OS == 30 ? 15 : 18)
/* the scaling table: 7 scaling types x 4 samples x (width, height) in pixels of an 8 x 8 font, a copy of the
 * editor's (40.3 and 45.1 data hunk 1 +0x5e6, 39.25 data hunk 1 +0x616; 112 bytes, CRC-32 $6419ad2a in all three) */
#if PS3_OS == 323
/* 47.11: the same table in grid units (factor << 4 | pixels, the factor in quarter cells; code hunk 0 +0x190a,
 * 112 bytes, CRC-32 $cd1cf4b2), converted to the pixels of an 8 x 8 font, which are 3.1's */
static const UWORD ps3_tab47[56] = {
    0x0c0, 0x0c0, 0x0c0, 0x0c0, 0x0c0, 0x0c0, 0x0c0, 0x0c0,
    0x070, 0x070, 0x150, 0x150, 0x0a0, 0x0a0, 0x150, 0x150,
    0x070, 0x070, 0x0a0, 0x0a0, 0x150, 0x150, 0x150, 0x150,
    0x070, 0x070, 0x0a0, 0x0a0, 0x0a0, 0x0a0, 0x150, 0x150,
    0x070, 0x070, 0x150, 0x0a0, 0x0a0, 0x0a0, 0x150, 0x150,
    0x070, 0x070, 0x0a0, 0x0a0, 0x0a0, 0x150, 0x150, 0x150,
    0x070, 0x070, 0x150, 0x0a0, 0x0a0, 0x150, 0x150, 0x150,
};
static UWORD ps3_tab[56];
#else
static const UWORD ps3_tab[56] = {
    24, 24, 24, 24, 24, 24, 24, 24,
    14, 14, 42, 42, 20, 20, 42, 42,
    14, 14, 20, 20, 42, 42, 42, 42,
    14, 14, 20, 20, 20, 20, 42, 42,
    14, 14, 42, 20, 20, 20, 42, 42,
    14, 14, 20, 20, 20, 42, 42, 42,
    14, 14, 42, 20, 20, 42, 42, 42,
};
#endif
static const UWORD *ps3_scale;

static void ps3_load_tab(void)
{
#if PS3_OS == 323
    int i;
    if (!ps3_scale)
        for (i = 0; i < 56; i++) ps3_tab[i] = (ps3_tab47[i] >> 4) * 2 + (ps3_tab47[i] & 15);
#endif
    ps3_scale = ps3_tab;
}

static UWORD ps3_pat[2] = { 0xAAAA, 0x5555 };    /* data 0x5e2 */
static struct MUI_CustomClass *ps3_mcc;
static Object *ps3_sc;

static void ps3_box(Object *obj, struct RastPort *rp, UWORD *pen, int deep1, LONG x, LONG y, LONG w, LONG h,
                    LONG pw, LONG ph, int ch, int cv, int side, int clear, int step)
{
    LONG px, py, dx = 1, dy = 1;
    APTR clip;
    if (clear) {
        SetAPen(rp, pen[FILLPEN]); SetBPen(rp, pen[BACKGROUNDPEN]); SetDrMd(rp, JAM2);
        SetAfPt(rp, ps3_pat, 1);
        RectFill(rp, x, y, x + w - 1, y + h - 1);
        SetAfPt(rp, NULL, 0);
    }
    if (step) y += h + 2; else x += w + 4;   /* the picture beside (under) the page, also without it (0x1784) */
    clip = MUI_AddClipping(muiRenderInfo(obj), x, y, w, h);
    px = x + (ch ? (w - pw) / 2 : 0);
    py = y + (cv ? (h - ph) / 2 : 0);
    if (!(px == x && py == y && pw == w && ph == h)) {
        SetAPen(rp, pen[FILLPEN]); SetBPen(rp, pen[BACKGROUNDPEN]); SetDrMd(rp, JAM2);
        SetAfPt(rp, ps3_pat, 1);
        RectFill(rp, x, y, x + w - 1, y + h - 1);
        SetAfPt(rp, NULL, 0);
    }
    SetDrMd(rp, JAM1);
    SetAPen(rp, deep1 ? pen[BACKGROUNDPEN] : pen[SHADOWPEN]);
    RectFill(rp, px, py, px + pw - 1, py + ph - 1);
    px += dx; py += dy; pw -= 2 * dx; ph -= 2 * dy;
    SetAPen(rp, pen[SHINEPEN]);
    RectFill(rp, px, py, px + pw - 1, py + ph - 1);
    px += dx; py += dy; pw -= 2 * dx; ph -= 2 * dy;
    SetAPen(rp, deep1 ? pen[BACKGROUNDPEN] : pen[SHADOWPEN]);
    if (side) {
        Move(rp, px, py + ph - 1); Draw(rp, px + pw - 1, py); Draw(rp, px + pw - 1, py + ph - 1); Draw(rp, px, py);
        AreaMove(rp, px, py); AreaDraw(rp, px + pw / 2 - 1, py + ph / 2 - 1); AreaDraw(rp, px, py + ph - 1);
    } else {
        Move(rp, px, py); Draw(rp, px + pw - 1, py + ph - 1); Draw(rp, px, py + ph - 1); Draw(rp, px + pw - 1, py);
        AreaMove(rp, px, py); AreaDraw(rp, px + pw / 2 - 1, py + ph / 2 - 1); AreaDraw(rp, px + pw - 1, py);
    }
    AreaEnd(rp);
    MUI_RemoveClipping(muiRenderInfo(obj), clip);
}

static void ps3_label(struct RastPort *rp, const char *s, LONG cx2, LONG base)     /* centred on cx2 / 2 */
{
    LONG n = strlen(s), tw = TextLength(rp, (STRPTR)s, n);
    Move(rp, (cx2 - tw) / 2, base);
    Text(rp, (STRPTR)s, n);
}

static void ps3_draw(Object *obj)
{
    struct RastPort rp = *_rp(obj);
    struct AreaInfo ai;
    struct TmpRas tr;
    WORD vec[5 * 5 / 2 + 1];
    PLANEPTR ras = AllocRaster(42, 42);           /* 0x11a4 */
    UWORD *pen = _dri(obj)->dri_Pens;
    int deep1 = _screen(obj)->BitMap.Depth == 1;
    LONG st = ps3_cyc(ps3_scl), cen = ps3_cyc(ps3_cen), BL, BT, i;
    const UWORD *t = ps3_scale ? ps3_scale + 8 * (st >= 0 && st < 7 ? st : 0) : NULL;
    int ch = cen == 1 || cen == 3, cv = cen == 2 || cen == 3, side = ps3_cyc(ps3_asp) == 1;
    static const BYTE arrow[6][3] = { { -26, 23, 26 }, { -13, 20, 29 }, { -12, 21, 28 }, { -11, 22, 27 },
                                      { -10, 23, 26 }, { -9, 24, 25 } };    /* x (first: -26..-14), y0, y1 */
    if (!ras) return;
    memset(vec, 0, sizeof(vec));
    InitArea(&ai, vec, 5);
    InitTmpRas(&tr, ras, RASSIZE(42, 42));
    rp.AreaInfo = &ai;
    rp.TmpRas = &tr;
    BL = _mleft(obj) + 91;
    BT = _mtop(obj) + 6 + rp.TxHeight;
    SetDrMd(&rp, JAM1);
    SetAPen(&rp, pen[SHADOWPEN]);                 /* recessed bevel */
    Move(&rp, BL, BT + 49); Draw(&rp, BL, BT); Draw(&rp, BL + 242, BT);
    SetAPen(&rp, pen[SHINEPEN]);
    Move(&rp, BL + 1, BT + 49); Draw(&rp, BL + 242, BT + 49); Draw(&rp, BL + 242, BT + 1);
    SetAPen(&rp, pen[TEXTPEN]);
    ps3_label(&rp, ps3_tr(16027, "Picture"), 2 * (BL - 81) + 68, BT - 5 - rp.TxHeight + rp.TxBaseline);
    ps3_label(&rp, ps3_tr(16028, "Sample Scalings"), 2 * BL + 243, BT - 5 - rp.TxHeight + rp.TxBaseline);
    for (i = 0; i < 6; i++)
        RectFill(&rp, BL + arrow[i][0], BT + arrow[i][1], BL + (i ? arrow[i][0] : -14), BT + arrow[i][2]);
    SetBPen(&rp, pen[BACKGROUNDPEN]);
    SetDrMd(&rp, JAM2);
    SetAfPt(&rp, ps3_pat, 1);
    RectFill(&rp, BL + 41, BT + 1, BL + 41, BT + 48);
    RectFill(&rp, BL + 92, BT + 1, BL + 92, BT + 48);
    RectFill(&rp, BL + 145, BT + 1, BL + 145, BT + 48);
    SetAfPt(&rp, NULL, 0);
    ps3_box(obj, &rp, pen, deep1, BL - 91, BT + 13, 24, 24, 24, 24, 1, 1, 0, 0, 0);
    if (t) {
        ps3_box(obj, &rp, pen, deep1, BL + 5, BT + PS3_S1Y, 14, 14, t[0], t[1], ch, cv, side, 1, 0);
        ps3_box(obj, &rp, pen, deep1, BL + 46, BT + 4, 42, 20, t[2], t[3], ch, cv, side, 1, 1);
        ps3_box(obj, &rp, pen, deep1, BL + 97, BT + 4, 20, 42, t[4], t[5], ch, cv, side, 1, 0);
        ps3_box(obj, &rp, pen, deep1, BL + 150, BT + 4, 42, 42, t[6], t[7], ch, cv, side, 1, 0);
    }
    WaitBlit();
    FreeRaster(ras, 42, 42);
}

static ULONG ps3_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                          register Msg msg __asm("a1"))
{
    switch (msg->MethodID) {
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        LONG w = 91 + 243, hh;
        DoSuperMethodA(cl, obj, msg);          /* first: MUI 3.8 sets MinMaxInfo during it */
        hh = 6 + _font(obj)->tf_YSize + 50;
        m->MinMaxInfo->MinWidth += w; m->MinMaxInfo->DefWidth += w; m->MinMaxInfo->MaxWidth += w;
        m->MinMaxInfo->MinHeight += hh; m->MinMaxInfo->DefHeight += hh; m->MinMaxInfo->MaxHeight += hh;
        return 0;
    }
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) ps3_draw(obj);
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

HOOK(ps3_sc_func)
{
    (void)h; (void)o; (void)args;
    PS3_COMMIT();
    ps3_ghosts();
    if (ps3_sc && ps3_mcc) MUI_Redraw(ps3_sc, MADF_DRAWOBJECT);
    return 0;
}
HOOKDEF(ps3_sc_hook, ps3_sc_func);

static void ps3_notify(Object *c, struct Hook *hk)
{
    if (c) DoMethod(c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                    (ULONG)hk, MUIV_TriggerValue);
}

#if PS3_OS == 323
static Object *ps3_cycle(Page *p, const char *key, const char **lab)
{
    Object *c = cycle(p, key, lab);
    ps3_notify(c, &ps3_commit_hook);
    return c;
}
#define PS3_CYCLE ps3_cycle
#else
#define PS3_CYCLE cycle
#endif

static Object *ps3_page(Page *p)
{
    Object *g, *left, *pg[4];
    int f;
    char *s;
    ps3_pg = p;
    p->wintitle = ps3_tr(16000, "PostScript Printer Preferences");
    if (!ps3_tr_done) {
        ps3_trl(ps3_mode_lab, ps3_mode_id); ps3_trl(ps3_format_lab, ps3_format_id);
        ps3_trl(ps3_page_lab, ps3_page_id); ps3_trl(ps3_font_lab, ps3_font_id);
        ps3_trl(ps3_pitch_lab, ps3_pitch_id); ps3_trl(ps3_orient_lab, ps3_orient_id);
        ps3_trl(ps3_tab_lab, ps3_tab_id); ps3_trl(ps3_aspect_lab, ps3_aspect_id);
        ps3_trl(ps3_scaling_lab, ps3_scaling_id); ps3_trl(ps3_center_lab, ps3_center_id);
        ps3_trl(ps3_image_lab, ps3_image_id); ps3_trl(ps3_shade_lab, ps3_shade_id);
        ps3_trl(ps3_dither_lab, ps3_dither_id);
#if PS3_OS == 30
        ps3_trl(ps3_transp_lab, ps3_transp_id); ps3_trl(ps3_math_lab, ps3_math_id);
#endif
        ps3_tr_done = 1;
    }
    {   /* the measuring system: inches unless the locale's is metric (0x129c: loc_MeasuringSystem != MS_ISO) */
        struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
        struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
        ps3_unit = loc && loc->loc_MeasuringSystem != MS_ISO ? 1 : 0;
        if (loc) CloseLocale(loc);
        if (LocaleBase) CloseLibrary(LocaleBase);
    }
    ps3_unit_lab[0] = ps3_trm(16096, "Centimeters");
    ps3_unit_lab[1] = ps3_trm(16097, "Inches");
    ps3_unit_lab[2] = ps3_trm(16098, "Points");
    p->setmenu.title = ps3_trm(16095, "Measuring System");
    p->setmenu.item[0] = ps3_unit_lab[0]; p->setmenu.item[1] = ps3_unit_lab[1]; p->setmenu.item[2] = ps3_unit_lab[2];
    p->setmenu.checked = ps3_unit;
    p->setmenu.hook = &ps3_unit_hook;
    ps3_load_tab();
    if (!ps3_mcc) ps3_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, 4, (APTR)ps3_dispatch);
    ps3_sc = ps3_mcc ? NewObject(ps3_mcc->mcc_Class, NULL, TAG_DONE) : NULL;
    if (!ps3_sc) ps3_sc = HVSpace;
    /* "Copies:   ": the spaces made room for the slider's level (GTSL_LevelFormat "%ld", 2 characters) */
    snprintf(ps3_copies_lab, sizeof(ps3_copies_lab), "%s", ps3_tr(16004, "Copies:   "));
    for (s = ps3_copies_lab + strlen(ps3_copies_lab); s > ps3_copies_lab && s[-1] == ' '; ) *--s = 0;
    ps3_copies = slider(1, 99, 1);
    ps3_ncopies = text_fixed("00");
    /* 3.1.4: the level is GTSL_LevelFormat "%2lu" (45.1 0x211a), right-aligned in its two characters */
    /* GTSL_LevelFormat "%2lu": 45.1 at 0x211a, 40.3 at 31:0x23b8 (39.25 not checked) */
    /* 47.11: "%2lu" at 0x299c */
    set(ps3_ncopies, MUIA_Text_PreParse, (ULONG)(PS3_OS == 314 || PS3_OS == 31 || PS3_OS == 323 ? "\33r" : "\33l"));
    DoMethod(ps3_copies, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (ULONG)ps3_ncopies, 4, MUIM_SetAsString,
             MUIA_Text_Contents, (ULONG)"%ld", MUIV_TriggerValue);
    bind(p, "Copies", ps3_copies, AD_SLIDER, NULL);
    for (f = 0; f < PS3_NF; f++)
        if (f == F_HD || f == F_VD) ps3_field(f, "0123456789+-", 10);
        else ps3_field(f, "0123456789.+-", 64);
    ps3_lpi = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    ps3_lpp = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    ps3_fmt = cycle(p, "PaperFormat", ps3_format_lab);
    ps3_notify(ps3_fmt, &ps3_format_hook);
    ps3_shade = cycle(p, "Shading", ps3_shade_lab);
    ps3_dither = cycle(p, "Dithering", ps3_dither_lab);
    ps3_notify(ps3_shade, &ps3_sc_hook);
    ps3_pagec = CycleObject, MUIA_Cycle_Entries, (ULONG)ps3_page_lab, MUIA_CycleChain, 1, End;

    left = ColGroup(2),
        Child, Label1(ps3_tr(16003, "Driver Mode:")), Child, PS3_CYCLE(p, "DriverMode", ps3_mode_lab),
        Child, Label1(ps3_copies_lab), Child, HGroup, Child, ps3_ncopies, Child, ps3_copies, End,
        Child, Label1(ps3_tr(16006, "Paper Format:")), Child, ps3_fmt,
        Child, Label2(ps3_tr(16007, "Paper Width:")), Child, ps3_fs[F_PW],
        Child, Label2(ps3_tr(16008, "Paper Height:")), Child, ps3_fs[F_PH],
        Child, Label2(ps3_tr(16009, "Horizontal DPI:")), Child, ps3_fs[F_HD],
        Child, Label2(ps3_tr(16010, "Vertical DPI:")), Child, ps3_fs[F_VD],
        End;
    pg[0] = VGroup, Child, ColGroup(2),
        Child, Label1(ps3_tr(16011, "Font:")), Child, PS3_CYCLE(p, "Font", ps3_font_lab),
        Child, Label1(ps3_tr(16012, "Pitch:")), Child, PS3_CYCLE(p, "Pitch", ps3_pitch_lab),
        Child, Label1(ps3_tr(16022, "Orientation:")), Child, PS3_CYCLE(p, "Orientation", ps3_orient_lab),
        Child, Label1(ps3_tr(16013, "Tab:")), Child, PS3_CYCLE(p, "Tab", ps3_tab_lab),
        End, Child, VSpace(0), End;
    pg[1] = VGroup, Child, ColGroup(2),
        Child, Label2(ps3_tr(16014, "Left Margin:")), Child, ps3_fs[F_LM],
        Child, Label2(ps3_tr(16015, "Right Margin:")), Child, ps3_fs[F_RM],
        Child, Label2(ps3_tr(16016, "Top Margin:")), Child, ps3_fs[F_TM],
        Child, Label2(ps3_tr(16017, "Bottom Margin:")), Child, ps3_fs[F_BM],
        Child, Label2(ps3_tr(16018, "Font Point Size:")), Child, ps3_fs[F_FS],
        Child, Label2(ps3_tr(16019, "Line Leading:")), Child, ps3_fs[F_LD],
        Child, Label2(ps3_tr(16020, "Lines Per Inch:")), Child, ps3_lpi,
        Child, Label2(ps3_tr(16021, "Lines Per Page:")), Child, ps3_lpp,
        End, Child, VSpace(0), End;
    pg[2] = VGroup, Child, ColGroup(2),
        Child, Label2(ps3_tr(16029, "Left Edge:")), Child, ps3_fs[F_GL],
        Child, Label2(ps3_tr(16030, "Top Edge:")), Child, ps3_fs[F_GT],
        Child, Label2(ps3_tr(16031, "Width:")), Child, ps3_fs[F_GW],
        Child, Label2(ps3_tr(16032, "Height:")), Child, ps3_fs[F_GH],
        Child, Label1(ps3_tr(16033, "Image:")), Child, PS3_CYCLE(p, "Image", ps3_image_lab),
        Child, Label1(ps3_tr(16034, "Shading:")), Child, ps3_shade,
        Child, Label1(ps3_tr(16035, "Dithering:")), Child, ps3_dither,
#if PS3_OS == 30
        Child, Label1(ps3_tr(16036, "Transparent:")), Child, ps3_transp = cycle(p, "Transparency", ps3_transp_lab),
#endif
        End, Child, VSpace(0), End;
    pg[3] = VGroup, Child, ColGroup(2),
        Child, Label1(ps3_tr(16023, "Aspect:")), Child, ps3_asp = cycle(p, "Aspect", ps3_aspect_lab),
        Child, Label1(ps3_tr(16024, "Scaling Type:")), Child, ps3_scl = cycle(p, "ScalingType", ps3_scaling_lab),
#if PS3_OS == 30
        Child, Label1(ps3_tr(16025, "Scaling Math:")), Child, ps3_math = cycle(p, "ScalingMath", ps3_math_lab),
#endif
        Child, Label1(ps3_tr(16026, "Centering:")), Child, ps3_cen = cycle(p, "Centering", ps3_center_lab),
        End,
        Child, HGroup, Child, HSpace(0), Child, ps3_sc, Child, HSpace(0), End,
        Child, VSpace(0), End;
    ps3_pages = PageGroup, Child, pg[0], Child, pg[1], Child, pg[2], Child, pg[3], End;
    g = HGroup,
        Child, VGroup, Child, left, Child, VSpace(0), End,
        Child, VGroup, Child, ps3_pagec, Child, ps3_pages, End,
        End;
    if (g) {
        /* the page cycle (gadget 21, 0x31ec) shows one of the four groups; a new window starts on the first */
        DoMethod(ps3_pagec, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, (ULONG)ps3_pages, 3, MUIM_Set,
                 MUIA_Group_ActivePage, MUIV_TriggerValue);
        ps3_notify(ps3_asp, &ps3_sc_hook);           /* the preview follows these (0x3484-0x34b4) */
        ps3_notify(ps3_scl, &ps3_sc_hook);
        ps3_notify(ps3_cen, &ps3_sc_hook);
#if PS3_OS == 323
        /* every other gadget event reads the typed fields first (0xb48); not the Copies slider: the host sets it
         * with notification when it shows new values (Reset, Restore...), which would store old typed text */
        ps3_notify(ps3_pagec, &ps3_commit_hook);
        ps3_notify(ps3_dither, &ps3_commit_hook);
#endif
    }
    return g;
}

/* every show, Reset To Defaults, Last Saved, Restore, Open: the fields from the values */
static void ps3_after(Page *p)
{
    LONG n = 0;
    char t[12];
    int f;
    ps3_pg = p;
    get(ps3_copies, MUIA_Numeric_Value, &n);
    snprintf(t, sizeof(t), "%ld", (long)n);
    set(ps3_ncopies, MUIA_Text_Contents, (ULONG)t);
    if (ps3_cyc(ps3_fmt) == 3) { ps3_cust_w = ps3_get(F_PW); ps3_cust_h = ps3_get(F_PH); }   /* bug 3 */
    for (f = 0; f < PS3_NF; f++) ps3_show(f);
    ps3_format_ghost();
    ps3_lines();
    ps3_sc_func(&ps3_sc_hook, NULL, NULL);
}

/* Save, Use (0x30d2): the fields typed into but not entered are read, quietly (bug 9: only those) */
static int ps3_before(Page *p)
{
#if PS3_OS == 323
    ps3_pg = p;
    ps3_commit();
#else
    int f;
    char *t;
    ps3_pg = p;
    for (f = 0; f < PS3_NF; f++) {
        t = NULL;
        get(ps3_fs[f], MUIA_String_Contents, &t);
        if (t && strcmp(t, ps3_shown[f])) ps3_enter(f, 0);
    }
#endif
    return 1;
}

static void ps3_exit(void)
{
    int f;
    for (f = 0; f < PS3_NF; f++) ps3_fs[f] = NULL;
    ps3_sc = ps3_asp = ps3_scl = ps3_cen = ps3_pages = ps3_pagec = NULL;
    ps3_lpi = ps3_lpp = ps3_copies = ps3_ncopies = ps3_fmt = ps3_shade = ps3_dither = NULL;
#if PS3_OS == 30
    ps3_transp = ps3_math = NULL;
#endif
    if (ps3_mcc) { MUI_DeleteCustomClass(ps3_mcc); ps3_mcc = NULL; }
    ps3_scale = NULL;
}

#endif /* AP_NO_GUI */
#endif /* PS3_PURE_ONLY */

#endif
