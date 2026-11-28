/* PrinterPS_OS39 - printerps.prefs: the PostScript printer driver's settings; page like AmigaOS 3.9
 * Prefs/Printing/PrinterPS 44.14 (6.12.99), a ReAction editor. Its data hunk is 3.5's (44.11) but for three code
 * pointers, and its code is 44.11's but for the refresh of the window and of the preview (layers BeginUpdate/
 * EndUpdate instead of intuition BeginRefresh/EndRefresh) and a call of an always-0 "may quit" stub (0x417a) on
 * the close gadget: the same value code as 3.1's (40.3), the same number formatter and parsers, so most of 3.1's
 * bugs. docs/printerps-os39-spec-2026-11-24.md; offsets "0x..." are in code hunk 1 of 44.14, "data 0x..." in its
 * data hunk 2, "BSS 0x..." in hunk 3 (the edited data is BSS 0x54e).
 *
 * Original bugs not copied (spec section 7):
 *  1 the Font chooser has 8 labels for the format's 9 fonts (resource string table data 0x33ea: no New Century):
 *    Palatino writes 6, ZapfChancery 7, 8 cannot be chosen; here the 9 fonts;
 *  2 the Dithering chooser has 4 labels (data 0x3532..0x354a, 16086 Diagonal unused): 4 cannot be chosen; here 5;
 *  3 every file read sets the "last custom size" to the defaults' US Letter size (0x41b2, data 0x210/0x214), and
 *    with no file read it is 0 x 0 (BSS 0x64c/0x650, never set otherwise): Custom after another format gives
 *    US Letter or a 0 x 0 page; here the size of a Custom file, else US Letter;
 *  4 Font Point Size and Line Leading: "12.5" is stored as 12050 (int x 1000 + fraction digits x 10, 0x4a50) and
 *    shown "%ld.%01ld" of the hundredths (0x465c: 12500 "12.50", 2050 "2.5"); here decimals are decimals;
 *  5 a value ended without Tab or Return (keypad Enter) skips the edit hook's normalisation (0x2468) and its
 *    fraction digits are taken raw in inches and points ("1.5" = 1.05, 0x48ee); here decimals are decimals;
 *  6 Font Point Size + Line Leading = 0 divides by zero in Lines Per Inch / Lines Per Page (0x304e, 0x308a);
 *    here both are left empty;
 *  7 a length of 4294968 millipoints (151.5 cm) or more is shown wrong in centimetres (0x4584: v x 1000 in 32
 *    bits); here 64-bit arithmetic;
 *  8 a minus sign only applies to the integer part ("-0.5" inches is 0.5, 0x443a) and gives an undefined value
 *    in centimetres (the '-' goes into the digit string, 0x4948); here any negative length is 0 with a beep;
 *  9 a value clamped to its range (0x3806: beep, field activated again) is stored but the field keeps the typed
 *    text until the next full refresh; here the stored value is shown;
 * 10 Paper Width and Paper Height do not update Lines Per Page (0x3b9c, 0x3bc2); here they do;
 * 11 changing Shading does not ghost or unghost Dithering (0x3f96 stores only; the ghost is set by the full
 *    refresh 0x3720); here it follows at once;
 * 12 a margin or graphics bound below 0 (paper made smaller than the other margin) stores a negative length
 *    (0x386a); here the bound is at least 0;
 * 13 Horizontal/Vertical DPI take a minus sign (integer.gadget without INTEGER_Minimum, data 0xd28): "-5" is
 *    stored; here '-' is refused (0..99999);
 * 14 the preview indexes the scaling table with an unchecked Scaling Type (0x2b76); here types above 6 draw as 0;
 * 15 an empty PSPD chunk is accepted (ReadChunkBytes returns 0, 0x41a8) and changes nothing; here a PSPD shorter
 *    than 124 bytes is an error, as every other short chunk is.
 */
#include "kit.h"
#define PS3_PURE_ONLY                   /* the 40.3 number formatter: the same code in 44.14 (0x454a) */
#include "printerps_os3x.h"

#define PS39_SIZE 124                   /* ReadChunkBytes(124) 0x41a4, WriteChunkBytes(124) 0x40b0 */
static const PChunkSel ch[] = { { PF_ID('P','S','P','D'), PS39_SIZE, 0, 0, 0 } };

static const s32 cm[] = { 254, 7200000, 2 };      /* millipoints -> cm, 2 decimals */
static const s32 pt[] = { 1, 1000, 2 };           /* millipoints -> points, 2 decimals (lossless) */

static const char *const mode_names[] = { "PostScript", "PassThrough", NULL };
static const char *const format_names[] = { "USLetter", "USLegal", "A4", "Custom", NULL };
static const char *const font_names[] = { "Courier", "Times", "Helvetica", "HelvNarrow", "AvantGarde", "Bookman",
                                          "NewCentury", "Palatino", "ZapfChancery", NULL };
static const char *const pitch_names[] = { "Normal", "Compressed", "Expanded", NULL };
static const char *const orient_names[] = { "Portrait", "Landscape", NULL };
static const char *const tab_names[] = { "4Chars", "8Chars", "QuarterInch", "HalfInch", "Inch", NULL };
static const char *const image_names[] = { "Positive", "Negative", NULL };
static const char *const shade_names[] = { "BlackWhite", "GreyScale", "Color", NULL };
static const char *const dither_names[] = { "Default", "Dotty", "Vertical", "Horizontal", "Diagonal", NULL };
static const char *const aspect_names[] = { "Normal", "Sideways", NULL };
static const char *const scaling_names[] = { "None", "AspectWidth", "AspectHeight", "AspectBoth",
                                             "FitsWide", "FitsTall", "FitsBoth", NULL };
static const char *const center_names[] = { "None", "Horizontal", "Vertical", "Both", NULL };

/* lengths: 0 .. 0x7FFFFFFF (0x3b9c, 0x3bc2); the margins' and graphics' upper bounds follow the paper and are
 * kept by the page (0x3dc0..0x3f68) */
#define LEN(n, l, o) { .name = n, .label = l, .type = KT_DEC, .off = o, .size = 4, .values = cm, \
                       .min = 0, .max = 0x7FFFFFFF }
#define PTS(n, l, o) { .name = n, .label = l, .type = KT_DEC, .off = o, .size = 4, .values = pt, \
                       .min = 0, .max = 0x7FFFFFFF }
#define SEL(n, l, o, nm) { .name = n, .label = l, .type = KT_ENUM, .off = o, .size = 1, .names = nm, .min = NOR }
static const Key keys[] = {
    SEL("DriverMode", "Driver mode", 16, mode_names),
    SEL("PaperFormat", "Paper format", 17, format_names),
    /* slider.gadget SLIDER_Min 1, SLIDER_Max 99 (data 0x910) */
    { .name = "Copies", .label = "Copies", .type = KT_INT, .off = 20, .size = 4, .min = 1, .max = 99 },
    LEN("PaperWidth", "Paper width (cm)", 24),
    LEN("PaperHeight", "Paper height (cm)", 28),
    /* integer.gadget INTEGER_MaxChars 5, no minimum or maximum (data 0xd20, 0xe0c; bug 13) */
    { .name = "HorizontalDPI", .label = "Horizontal DPI", .type = KT_INT, .off = 32, .size = 4, .min = 0, .max = 99999 },
    { .name = "VerticalDPI", .label = "Vertical DPI", .type = KT_INT, .off = 36, .size = 4, .min = 0, .max = 99999 },
    SEL("Font", "Font", 40, font_names),
    SEL("Pitch", "Pitch", 41, pitch_names),
    SEL("Orientation", "Orientation", 42, orient_names),
    SEL("Tab", "Tab", 43, tab_names),
    LEN("LeftMargin", "Left margin (cm)", 52),
    LEN("RightMargin", "Right margin (cm)", 56),
    LEN("TopMargin", "Top margin (cm)", 60),
    LEN("BottomMargin", "Bottom margin (cm)", 64),
    PTS("FontPointSize", "Font point size", 68),
    PTS("Leading", "Line leading (points)", 72),
    LEN("LeftEdge", "Graphics left edge (cm)", 84),
    LEN("TopEdge", "Graphics top edge (cm)", 88),
    LEN("Width", "Graphics width (cm)", 92),
    LEN("Height", "Graphics height (cm)", 96),
    SEL("Image", "Image", 100, image_names),
    SEL("Shading", "Shading", 101, shade_names),
    SEL("Dithering", "Dithering", 102, dither_names),
    SEL("Aspect", "Aspect", 112, aspect_names),
    SEL("ScalingType", "Scaling type", 113, scaling_names),
    SEL("Centering", "Centering", 115, center_names),
};

/* the defaults: data 0x1f8, 124 bytes, copied by InitEdData (0x42f4) and Reset To Defaults (0x425c): PostScript,
 * US Letter 612000 x 792000, 1 copy, 300 x 300 DPI, Courier normal portrait, tab 1 inch, margins 72000, 10 pt text
 * with 2 pt leading, graphics at 72000/72000 of 468000 x 648000, positive, grey scale, default dithering, aspect
 * normal, Aspect; Both, centred both; every other byte 0 */
static void init(PFile *pf)
{
    static const s32 longs[][2] = {
        { 20, 1 }, { 24, 612000 }, { 28, 792000 }, { 32, 300 }, { 36, 300 },
        { 52, 72000 }, { 56, 72000 }, { 60, 72000 }, { 64, 72000 }, { 68, 10000 }, { 72, 2000 },
        { 84, 72000 }, { 88, 72000 }, { 92, 468000 }, { 96, 648000 },
    };
    u32 i;
    u8 *d = pf_need(pf, &ch[0], NULL);
    if (!d) return;
    memset(d, 0, PS39_SIZE);
    for (i = 0; i < SIZEOF(longs); i++) {
        u8 *q = d + longs[i][0];
        u32 v = (u32)longs[i][1];
        q[0] = v >> 24; q[1] = v >> 16; q[2] = v >> 8; q[3] = v;
    }
    d[43] = 4;                                        /* TAB_INCH */
    d[101] = 1;                                       /* SHAD_GREYSCALE */
    d[113] = 3;                                       /* ST_ASPECT_BOTH */
    d[115] = 3;                                       /* CENT_BOTH */
}

#ifndef AP_NO_GUI
#include <graphics/gfxmacros.h>
#define CATALOG "Sys/prefs.catalog"            /* the editor's, by its numbers (h0 0x840..0xb00, as in 44.11) */
static int tr_done;

/* the labels by the resource's string table (data 0x3342..0x35e2) */
static const char * tabs[] = { "Text", "Dimensions", "Graphics", "Scaling", NULL };
static const LONG tabs_id[] = { 16034, 16035, 16036, 16037, 0 };
static const char * mode_lab[] = { "PostScript", "Pass Through", NULL };
static const LONG mode_lab_id[] = { 16038, 16039, 0 };
static const char * format_lab[] = { "U.S. Letter", "U.S. Legal", "DIN A4", "Custom", NULL };
static const LONG format_lab_id[] = { 16040, 16041, 16042, 16043, 0 };
static const char * font_lab[] = { "Courier", "Times-Roman", "Helvetica", "Helv-Narrow", "AvantGarde",
                                   "Bookman", "NewCentury", "Palatino", "ZapfChancery", NULL };
static const LONG font_lab_id[] = { 16044, 16045, 16046, 16047, 16048, 16049, -1, 16050, 16051, 0 };   /* bug 1 */
static const char * pitch_lab[] = { "Normal", "Compressed", "Expanded", NULL };
static const LONG pitch_lab_id[] = { 16052, 16053, 16054, 0 };
static const char * orient_lab[] = { "Portrait", "Landscape", NULL };
static const LONG orient_lab_id[] = { 16055, 16056, 0 };
static const char * tab_lab[] = { "4 Characters", "8 Characters", "1/4 Inch", "1/2 Inch", "1 Inch", NULL };
static const LONG tab_lab_id[] = { 16057, 16058, 16059, 16060, 16061, 0 };
static const char * image_lab[] = { "Positive", "Negative", NULL };
static const LONG image_lab_id[] = { 16077, 16078, 0 };
static const char * shade_lab[] = { "Black & White", "Grey Scale", "Color", NULL };
static const LONG shade_lab_id[] = { 16079, 16080, 16081, 0 };
static const char * dither_lab[] = { "Default", "Dotty", "Vertical", "Horizontal", "Diagonal", NULL };
static const LONG dither_lab_id[] = { 16082, 16083, 16084, 16085, 16086, 0 };                  /* bug 2 */
static const char * aspect_lab[] = { "Normal", "Sideways", NULL };
static const LONG aspect_lab_id[] = { 16062, 16063, 0 };
static const char * scaling_lab[] = { "None", "Aspect; Width", "Aspect; Height", "Aspect; Both",
                                      "Fits; Wide", "Fits; Tall", "Fits; Both", NULL };
static const LONG scaling_lab_id[] = { 16064, 16065, 16066, 16067, 16068, 16069, 16070, 0 };
static const char * center_lab[] = { "None", "Horizontal", "Vertical", "Both Directions", NULL };
static const LONG center_lab_id[] = { 16073, 16074, 16075, 16076, 0 };

#include <libraries/locale.h>
#define __NOLIBBASE__
#include <proto/locale.h>

/* ---- the lengths ----------------------------------------------------------------------------------
 * Kept in millipoints, shown in the unit of Settings > Measuring System (0x454a: cm, inches, points, two
 * decimals); Font Point Size and Line Leading always in points with one decimal (gadget user data 1, 0x465c). The
 * edit hook (0x2468) cuts Tab/Return-ended text to the field's decimals and writes it back ("%ld.%0Nld"); the
 * value is then read (0x48ee: cm to the nearest millipoint, inches int x 72000 + hundredths x 720, points int x
 * 1000 + hundredths x 10) and clamped to 0 .. bound with a beep and the field activated (0x3806). */
enum { F_PW, F_PH, F_LM, F_RM, F_TM, F_BM, F_FS, F_LD, F_GL, F_GT, F_GW, F_GH, NF };
static const char *const fkey[NF] = { "PaperWidth", "PaperHeight", "LeftMargin", "RightMargin", "TopMargin",
                                      "BottomMargin", "FontPointSize", "Leading", "LeftEdge", "TopEdge", "Width", "Height" };
static Object *fs[NF], *lpi_txt, *lpp_txt, *copies_s, *copies_t, *fmt_c, *shade_c, *dither_c;
static char lpi_buf[16], lpp_buf[16];
static Page *ppg;
static int unit;                         /* BSS 0x648: 0 cm, 1 inch, 2 points */
static s32 cust_w = 612000, cust_h = 792000;          /* BSS 0x64c/0x650 (bug 3) */
static const char *unit_lab[4];

static s32 fget(int f)
{
    const Key *k = key_find(ppg->m, fkey[f]);
    s32 v = 0;
    if (k) key_raw_get(&ppg->st, k, &v);
    return v;
}

static void fput(int f, s32 v)
{
    const Key *k = key_find(ppg->m, fkey[f]);
    s32 old = 0;
    if (k && (key_raw_get(&ppg->st, k, &old) || old != v)) { key_raw_set(&ppg->st, k, v); ppg->st.changed = 1; }
}

static int is_pt(int f) { return f == F_FS || f == F_LD; }

/* the full refresh's text (0x3130: 0x454a for lengths, 0x465c for the two point fields; bugs 4, 7) */
static void fshow(int f)
{
    char t[24];
    if (is_pt(f)) ps3_fmt_pt(fget(f), t, sizeof(t));
    else ps3_fmt_len(unit, fget(f), t, sizeof(t));
    nnset(fs[f], MUIA_String_Contents, (ULONG)t);
}

/* Lines Per Inch and Lines Per Page (0x302c): 72000 / (size + leading), (height - top - bottom) / (size +
 * leading), signed, truncated, "%ld"; empty when the line is 0 (bug 6) */
static void lines_show(void)
{
    s32 line = fget(F_FS) + fget(F_LD);
    if (line) {
        snprintf(lpi_buf, sizeof(lpi_buf), "%ld", (long)(72000 / line));
        snprintf(lpp_buf, sizeof(lpp_buf), "%ld", (long)((fget(F_PH) - fget(F_TM) - fget(F_BM)) / line));
    } else
        lpi_buf[0] = lpp_buf[0] = 0;
    set(lpi_txt, MUIA_Text_Contents, (ULONG)lpi_buf);
    set(lpp_txt, MUIA_Text_Contents, (ULONG)lpp_buf);
}

/* a length entered (0x3806 with the bounds of 0x3b9c..0x3f68) */
HOOK(len_func)
{
    int f = (int)args[0], dec = is_pt(f) ? 1 : 2, d = 0, bad = 0;
    char *t = NULL, norm[24];
    const char *s;
    unsigned long ip = 0, fr = 0;
    s32 v, hi = 0x7FFFFFFF, W = fget(F_PW), H = fget(F_PH);
    (void)h; (void)o;
    get(fs[f], MUIA_String_Contents, &t);
    s = t ? t : "";
    /* the edit hook's text: integer part, the fraction cut to the field's decimals (0x443a with the user data) */
    while (*s == ' ') s++;
    if (*s == '-' || *s == '+') s++;
    while (*s >= '0' && *s <= '9') { if (ip < 100000000UL) ip = ip * 10 + (*s - '0'); s++; }
    if (*s == '.')
        for (s++; *s >= '0' && *s <= '9'; s++) if (d < dec) { fr = fr * 10 + (*s - '0'); d++; }
    while (d++ < dec) fr *= 10;
    snprintf(norm, sizeof(norm), dec == 1 ? "%lu.%lu" : "%lu.%02lu", ip, fr);
    v = ps3_parse_len(is_pt(f) ? 2 : unit, t ? t : "");
    if (v >= 0) v = ps3_parse_len(is_pt(f) ? 2 : unit, norm);         /* bugs 4, 5: decimals are decimals */
    switch (f) {
    case F_LM: hi = W - fget(F_RM); break;
    case F_RM: hi = W - fget(F_LM); break;
    case F_TM: hi = H - fget(F_BM); break;
    case F_BM: hi = H - fget(F_TM); break;
    case F_FS: case F_LD: hi = H; break;
    case F_GL: hi = W - fget(F_GW); break;
    case F_GT: hi = H - fget(F_GH); break;
    case F_GW: hi = W - fget(F_GL); break;
    case F_GH: hi = H - fget(F_GT); break;
    }
    if (hi < 0) hi = 0;                                             /* bug 12 */
    if (v < 0) { v = 0; bad = 1; }                                  /* bug 8 */
    else if (v > hi) { v = hi; bad = 1; }
    fput(f, v);
    if (f == F_PW) cust_w = v;                                      /* 0x3bb8 */
    if (f == F_PH) cust_h = v;                                      /* 0x3bde */
    if (bad) {
        fshow(f);                                                   /* bug 9 */
        DisplayBeep(NULL);
        set(win, MUIA_Window_ActiveObject, (ULONG)fs[f]);
    } else
        nnset(fs[f], MUIA_String_Contents, (ULONG)norm);
    lines_show();                                                   /* bug 10 for the paper size */
    return 0;
}
HOOKDEF(len_hook, len_func);

/* Paper Format (0x3a88): a standard size (data 0x274), Custom the last custom size; Width/Height ghosted unless
 * Custom; the line counts */
static void format_ghost(void)
{
    LONG v = 0;
    get(fmt_c, MUIA_Cycle_Active, &v);
    set(fs[F_PW], MUIA_Disabled, v != 3);
    set(fs[F_PH], MUIA_Disabled, v != 3);
}

HOOK(format_func)
{
    static const s32 size[3][2] = { { 612000, 792000 }, { 612000, 1008000 }, { 595276, 841890 } };
    LONG v = (LONG)args[0];
    (void)h; (void)o;
    if (v >= 0 && v < 3) { fput(F_PW, size[v][0]); fput(F_PH, size[v][1]); }
    else { fput(F_PW, cust_w); fput(F_PH, cust_h); }
    fshow(F_PW); fshow(F_PH);
    format_ghost();
    lines_show();
    return 0;
}
HOOKDEF(format_hook, format_func);

static void dither_ghost(void)               /* Dithering only for Grey Scale (0x3720) */
{
    LONG v = 0;
    get(shade_c, MUIA_Cycle_Active, &v);
    set(dither_c, MUIA_Disabled, v != 1);
}
HOOK(shade_func) { (void)h; (void)o; (void)args; dither_ghost(); return 0; }     /* bug 11 */
HOOKDEF(shade_hook, shade_func);

/* Settings > Measuring System (menu user data 600-602, 0x394a): the unit, then the full refresh */
HOOK(unit_func)
{
    int f;
    (void)h; (void)o;
    unit = (int)args[0];
    ppg->setmenu.checked = unit;
    for (f = 0; f < NF; f++) fshow(f);
    return 0;
}
HOOKDEF(unit_hook, unit_func);

static Object *len_field(int f)
{
    /* string.gadget STRINGA_MaxChars 15 (data 0xb40...: 14 characters); the edit hook takes digits, one point and
     * a leading sign (0x443a), anything else beeps */
    fs[f] = StringObject, StringFrame, MUIA_String_MaxLen, 15, MUIA_CycleChain, 1,
        MUIA_String_Accept, "0123456789.+-", End;
    DoMethod(fs[f], MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&len_hook, f);
    return fs[f];
}

static Object *dpi_field(Page *p, const char *key)
{
    /* integer.gadget, INTEGER_MaxChars 5, no arrows (data 0xd20..0xd2c); '-' refused (bug 13) */
    Object *s = StringObject, StringFrame, MUIA_String_MaxLen, 6, MUIA_CycleChain, 1,
        MUIA_String_Accept, "0123456789", MUIA_String_Format, MUIV_String_Format_Right, End;
    bind(p, key, s, AD_STRING, NULL);
    return s;
}

#include "printerps_os3x9.h"            /* the preview (44.14 0x2af4, 0x2518; data 0x2a0, 0x310) */

static Object *page(Page *p)
{
    Object *g, *copies, *ncopies;
    int f;
    p->wintitle = TR(16000, "PostScript Printer Preferences");
    ppg = p;
    if (!sc_mcc) sc_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, 4, (APTR)sc_dispatch);
    sc_obj = sc_mcc ? NewObject(sc_mcc->mcc_Class, NULL, TAG_DONE) : NULL;
    if (!sc_obj) sc_obj = HVSpace;
    if (!tr_done) {             /* the lists in the catalog's language, once */
        TRL(tabs, tabs_id);
        TRL(mode_lab, mode_lab_id);
        TRL(format_lab, format_lab_id);
        TRL(font_lab, font_lab_id);
        TRL(pitch_lab, pitch_lab_id);
        TRL(orient_lab, orient_lab_id);
        TRL(tab_lab, tab_lab_id);
        TRL(image_lab, image_lab_id);
        TRL(shade_lab, shade_lab_id);
        TRL(dither_lab, dither_lab_id);
        TRL(aspect_lab, aspect_lab_id);
        TRL(scaling_lab, scaling_lab_id);
        TRL(center_lab, center_lab_id);
        tr_done = 1;
    }
    {   /* InitEdData (0x42ba): inches when the locale's measuring system is not MS_ISO, else (and without
         * locale.library) centimetres */
        struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
        struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
        unit = loc && loc->loc_MeasuringSystem != MS_ISO ? 1 : 0;
        if (loc) CloseLocale(loc);
        if (LocaleBase) CloseLibrary(LocaleBase);
    }
    /* menu Settings (data 0x3c8..0x40c): 16087 Measuring System, subitems 16088-16090 (CHECKIT, 600-602) */
    unit_lab[0] = TR(16088, "Centimeters"); unit_lab[1] = TR(16089, "Inches"); unit_lab[2] = TR(16090, "Points");
    p->setmenu.title = TR(16087, "Measuring System");
    p->setmenu.item[0] = unit_lab[0]; p->setmenu.item[1] = unit_lab[1]; p->setmenu.item[2] = unit_lab[2];
    p->setmenu.checked = unit;
    p->setmenu.hook = &unit_hook;
    /* Copies: a slider (SLIDER_Min 1, Max 99, data 0x910) whose level a read-only button shows (ICA_MAP
     * SLIDER_Level -> BUTTON_Integer, data 0x948) */
    copies = slider(1, 99, 1);
    ncopies = text_fixed("00");
    set(ncopies, MUIA_Text_PreParse, (ULONG)"\33l");
    DoMethod(copies, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (ULONG)ncopies, 4, MUIM_SetAsString,
             MUIA_Text_Contents, (ULONG)"%ld", MUIV_TriggerValue);
    bind(p, "Copies", copies, AD_SLIDER, NULL);
    copies_s = copies;
    copies_t = ncopies;
    for (f = 0; f < NF; f++) len_field(f);
    lpi_txt = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    lpp_txt = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    fmt_c = cycle(p, "PaperFormat", format_lab);
    DoMethod(fmt_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&format_hook, MUIV_TriggerValue);
    shade_c = cycle(p, "Shading", shade_lab);
    dither_c = cycle(p, "Dithering", dither_lab);
    DoMethod(shade_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&shade_hook);

    g = HGroup,
        Child, VGroup, MUIA_Weight, 40,
            Child, ColGroup(2),
                Child, Label1(TR(16003, "Driver Mode:")), Child, cycle(p, "DriverMode", mode_lab),
                Child, Label1(TR(16004, "Copies:")), Child, HGroup, Child, ncopies, Child, copies, End,
                Child, Label1(TR(16005, "Paper Format:")), Child, fmt_c,
                Child, Label2(TR(16006, "Paper Width:")), Child, fs[F_PW],
                Child, Label2(TR(16007, "Paper Height:")), Child, fs[F_PH],
                Child, Label2(TR(16008, "Horizontal DPI:")), Child, dpi_field(p, "HorizontalDPI"),
                Child, Label2(TR(16009, "Vertical DPI:")), Child, dpi_field(p, "VerticalDPI"),
                End,
            Child, VSpace(0),
            End,
        Child, RegisterGroup(tabs),
            Child, VGroup,
                Child, ColGroup(2),
                    Child, Label1(TR(16010, "Font:")), Child, cycle(p, "Font", font_lab),
                    Child, Label1(TR(16011, "Pitch:")), Child, cycle(p, "Pitch", pitch_lab),
                    Child, Label1(TR(16021, "Orientation:")), Child, cycle(p, "Orientation", orient_lab),
                    Child, Label1(TR(16012, "Tab:")), Child, cycle(p, "Tab", tab_lab),
                    End,
                Child, VSpace(0),
                End,
            Child, VGroup, Child, ColGroup(2),
                Child, Label2(TR(16013, "Left Margin:")), Child, fs[F_LM],
                Child, Label2(TR(16014, "Right Margin:")), Child, fs[F_RM],
                Child, Label2(TR(16015, "Top Margin:")), Child, fs[F_TM],
                Child, Label2(TR(16016, "Bottom Margin:")), Child, fs[F_BM],
                Child, Label2(TR(16017, "Font Point Size:")), Child, fs[F_FS],
                Child, Label2(TR(16018, "Line Leading:")), Child, fs[F_LD],
                Child, Label2(TR(16019, "Lines Per Inch:")), Child, lpi_txt,
                Child, Label2(TR(16020, "Lines Per Page:")), Child, lpp_txt,
                End, Child, VSpace(0), End,
            Child, VGroup,
                Child, ColGroup(2),
                    Child, Label2(TR(16027, "Left Edge:")), Child, fs[F_GL],
                    Child, Label2(TR(16028, "Top Edge:")), Child, fs[F_GT],
                    Child, Label2(TR(16029, "Width:")), Child, fs[F_GW],
                    Child, Label2(TR(16030, "Height:")), Child, fs[F_GH],
                    Child, Label1(TR(16031, "Image:")), Child, cycle(p, "Image", image_lab),
                    Child, Label1(TR(16032, "Shading:")), Child, shade_c,
                    Child, Label1(TR(16033, "Dithering:")), Child, dither_c,
                    End,
                Child, VSpace(0),
                End,
            Child, VGroup,
                Child, ColGroup(2),
                    Child, Label1(TR(16022, "Aspect:")), Child, asp_c = cycle(p, "Aspect", aspect_lab),
                    Child, Label1(TR(16023, "Scaling Type:")), Child, scl_c = cycle(p, "ScalingType", scaling_lab),
                    Child, Label1(TR(16024, "Centering:")), Child, cen_c = cycle(p, "Centering", center_lab),
                    End,
                Child, HGroup, Child, HSpace(0), Child, sc_obj, Child, HSpace(0), End,
                Child, VSpace(0),
                End,
            End,
        End;
    if (g && asp_c && scl_c && cen_c) {          /* the preview follows these three (0x3fea, 0x4016, 0x4042) */
        DoMethod(asp_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&sc_hook);
        DoMethod(scl_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&sc_hook);
        DoMethod(cen_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&sc_hook);
    }
    return g;
}

/* the full refresh (0x3130) after every read, Reset To Defaults, Restore and show */
static void after(Page *p)
{
    LONG n = 0;
    char t[8];
    int f;
    ppg = p;
    get(copies_s, MUIA_Numeric_Value, &n);       /* the bind set it quietly */
    snprintf(t, sizeof(t), "%ld", (long)n);
    set(copies_t, MUIA_Text_Contents, (ULONG)t);
    {   /* bug 3: a Custom file's own size is the last custom size (the original: US Letter, 0x41b2) */
        LONG v = 0;
        get(fmt_c, MUIA_Cycle_Active, &v);
        if (v == 3) { cust_w = fget(F_PW); cust_h = fget(F_PH); }
    }
    for (f = 0; f < NF; f++) fshow(f);
    format_ghost();
    dither_ghost();
    lines_show();
    sc_func(&sc_hook, NULL, NULL);                /* the host sets the cycles quietly */
}

static void ps39_exit(void)
{
    int f;
    for (f = 0; f < NF; f++) fs[f] = NULL;
    lpi_txt = lpp_txt = copies_s = copies_t = fmt_c = shade_c = dither_c = NULL;
    cust_w = 612000; cust_h = 792000;
    sc_exit();
}

#endif

static const Module mod = {
    .name = "PrinterPS_OS39", .title = "PostScript printer", .version = "0.8", .kind = MK_IFF,
    /* PSPD under 124 bytes: the count returned ends the parse as an IFF error (0x41a8 -> 0xd56); PRHD version 0
     * only (0xd3a); e cleared on ENVARC and Save As, not ENV (0xee6); Save = ENVARC, then ENV if that worked
     * (0x4150); Use = ENV (0x416e); Restore = the start-up copy (0x4286): the host's defaults */
    .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER,
    .cat_load = 16001, .cat_save = 16002,
    .txt_load = "Load PostScript Printer Preferences", .txt_save = "Save PostScript Printer Preferences",
    .file = "printerps.prefs",           /* "ENV:Sys/printerps.prefs", "ENVARC:Sys/printerps.prefs" (0x43e6, 0x43fe) */
    .editor = "SYS:Prefs/Printing/PrinterPS",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "PostScript Printer Preferences", .after = AFTER(after),
    .exit = EXIT(ps39_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.9 PrinterPS 44.14",
           "Settings of the PostScript printer driver: paper, margins, fonts and graphics (printerps.prefs), as the AmigaOS 3.9 editor.",
           "AmigaOS 3.9")
AP_MODULE(mod, PrinterPS_OS39, "0.8 (28.11.2026)")
