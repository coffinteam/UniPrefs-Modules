/* printergfx_os3x.h - printergfx.prefs as AmigaOS 3.0 and 3.1 Prefs/PrinterGfx 39.1 edit it (one binary, the
 * same MD5 in Workbench 39.29 and 40.42). Included by PrinterGfx_OS30.c and PrinterGfx_OS31.c, which add only
 * their descriptor, by PrinterGfx_OS314.c (AmigaOS 3.1.4 PrinterGfx 45.1, the same code recompiled: only the
 * file name differs, PG3_FILE; docs/printergfx-os314-spec-2026-11-24.md), by PrinterGfx_OS323.c (AmigaOS 3.2.3
 * PrinterGfx 47.9, the same file, keys and page; docs/printergfx-os323-spec-2026-11-24.md) and by
 * tests/test_core.c (pure helpers). Offsets "0x..." are in 39.1's code hunk (hunk 0, 12024 bytes), "data 0x..."
 * in its data hunk (hunk 1); the whole analysis, with the original's bugs and what is done instead:
 * docs/printergfx-os31-os30-spec-2026-11-24.md.
 *
 * The editor writes ENV:Sys/printergfx.prefs (and ENVARC:) only: FORM PREF, PRHD 6, PGFX 38. It never reads
 * or writes printer.prefs (that file is Prefs/Printer's: PRHD, PTXT, PUNT). */

#ifndef PRINTERGFX_OS3X_H
#define PRINTERGFX_OS3X_H

#define PG3_SIZE 38                     /* ReadChunkBytes / WriteChunkBytes 38 (0x11f2, 0x1284) */
#define PG3_MAXNUM 2539                 /* the three integer gadgets: 0..2539, a beep outside (0x1de4) */

/* the 38 bytes of a new file (0x111c on a MEMF_CLEAR state, 0x94): Threshold 7 (0x1130), PrintDensity 1
 * (0x1148), every other field 0: B&W, Positive, Horizontal, Ordered, Fraction, Ignore, no correction */
static inline void pg3_defaults(unsigned char *d)
{
    memset(d, 0, PG3_SIZE);
    d[23] = 7;                          /* pg_Threshold (word 22) */
    d[30] = 1;                          /* pg_PrintDensity */
}

/* 1/10 inch <-> mm for Left Edge, and Width/Height when the Type is Bounded or Absolute, with "Use Metric
 * System?" checked. The editor: mm = t * 3050000 / 1200000 (0x15e6, truncated, 32-bit overflow from 1409),
 * back t = (mm * 1200000 + 3049999) / 3050000 (0x1614, rounded up): factor 2.5417 (bugs 3 and 4 of the
 * spec). Here 2.54 with the same rounding (down to mm, up to 1/10 inch), so that a shown value reads back
 * unchanged, as Printer_OS39 does */
static inline long pg3_to_mm(long t) { return t * 254 / 100; }
static inline long pg3_from_mm(long mm) { return (mm * 100 + 253) / 254; }

/* "Colors:" (0x15ac): 4096 less 308 for each corrected colour */
static inline long pg3_colors(unsigned cc)
{
    return 4096 - 308L * (long)(((cc & 1) != 0) + ((cc & 2) != 0) + ((cc & 4) != 0));
}

/* the catalog numbers of the Width and Height labels (0x17a2): Bounded and Absolute in mm or 1/10 inch,
 * the others by the Type (9018 + 2 * Type) */
static inline long pg3_dim_label(int type, int metric, int height)
{
    long id = (type == 1 || type == 2) ? (metric ? 9020 : 9022) : 9018 + 2L * type;
    return id + (height ? 1 : 0);
}
static inline int pg3_dim_mm(int type, int metric) { return metric && (type == 1 || type == 2); }

#endif /* PRINTERGFX_OS3X_H */

#ifdef PG3_MODULE

/* the file name: "printergfx.prefs" for 39.1 (0x75c, 0x7ac); PrinterGfx 45.1 of AmigaOS 3.1.4 writes
 * "PrinterGfx.prefs" (its 0x6f0, 0x740) and defines it before including this file */
#ifndef PG3_FILE
#define PG3_FILE "printergfx.prefs"
#endif

static const PChunkSel pg3_ch[] = { { PF_ID('P','G','F','X'), PG3_SIZE, 0, 0, 0 } };

/* the key names are Printer_OS39's for the same fields; the cycles store their index (0x20d6 ...), except
 * Shade, whose cycle lists Grey Scale 2 before Color (labels 9040, 9041, 9043, 9042 at 0x13c4-0x13fc; the
 * editor swaps 2 and 3 after reading, 0x1202, and around writing, 0x125c, 0x12b0) */
static const char *const pg3_dither_names[] = { "Ordered", "Halftone", "FloydSteinberg", NULL };
static const char *const pg3_scaling_names[] = { "Fraction", "Integer", NULL };
static const char *const pg3_image_names[] = { "Positive", "Negative", NULL };
static const char *const pg3_aspect_names[] = { "Horizontal", "Vertical", NULL };
static const char *const pg3_shade_names[] = { "BlackWhite", "GreyScale1", "GreyScale2", "Color", NULL };
static const s32 pg3_shade_vals[] = { 0, 1, 3, 2 };
static const char *const pg3_dim_names[] = { "Ignore", "Bounded", "Absolute", "Pixels", "Multiply", NULL };

static const Key pg3_keys[] = {
    { .name = "Dithering", .label = "Dithering", .type = KT_ENUM, .off = 26, .size = 1, .names = pg3_dither_names,
      .min = NOR },
    { .name = "Scaling", .label = "Scaling", .type = KT_ENUM, .off = 28, .size = 2, .mask = 0x0002,
      .names = pg3_scaling_names, .min = NOR },
    { .name = "Image", .label = "Image", .type = KT_ENUM, .off = 20, .size = 2, .names = pg3_image_names, .min = NOR },
    { .name = "Aspect", .label = "Aspect", .type = KT_ENUM, .off = 16, .size = 2, .names = pg3_aspect_names,
      .min = NOR },
    { .name = "Shade", .label = "Shade", .type = KT_ENUM, .off = 18, .size = 2, .names = pg3_shade_names,
      .values = pg3_shade_vals, .min = NOR },
    /* the sliders (data 0x3ae, 0x3c6): GTSL_Min 1, GTSL_Max 15 / 7 (0x1a02, 0x1b96) */
    { .name = "Threshold", .label = "Threshold", .type = KT_INT, .off = 22, .size = 2, .min = 1, .max = 15 },
    { .name = "Density", .label = "Density", .type = KT_INT, .off = 30, .size = 1, .min = 1, .max = 7 },
    { .name = "Smoothing", .label = "Smoothing", .type = KT_BOOL, .off = 28, .size = 2, .mask = 0x0004, .min = NOR },
    { .name = "CenterPicture", .label = "Center Picture", .type = KT_BOOL, .off = 28, .size = 2, .mask = 0x0001,
      .min = NOR },
    { .name = "CorrectRed", .label = "Red", .type = KT_BOOL, .off = 24, .size = 1, .mask = 0x01, .min = NOR },
    { .name = "CorrectGreen", .label = "Green", .type = KT_BOOL, .off = 24, .size = 1, .mask = 0x02, .min = NOR },
    { .name = "CorrectBlue", .label = "Blue", .type = KT_BOOL, .off = 24, .size = 1, .mask = 0x04, .min = NOR },
    /* pg_PrintXOffset is a UBYTE: the editor takes 0..2539 and keeps the low byte (bug 2); here the field's
     * range, in 1/10 inch */
    { .name = "LeftEdge", .label = "Left Edge (inches/10)", .type = KT_INT, .off = 36, .size = 1, .min = 0,
      .max = 255 },
    { .name = "Limits", .label = "Type", .type = KT_ENUM, .off = 25, .size = 1, .names = pg3_dim_names, .min = NOR },
    { .name = "LimitWidth", .label = "Width", .type = KT_INT, .off = 32, .size = 2, .min = 0, .max = PG3_MAXNUM,
      .help = "1/10 inch (Bounded, Absolute), pixels or a factor, by the Type" },
    { .name = "LimitHeight", .label = "Height", .type = KT_INT, .off = 34, .size = 2, .min = 0, .max = PG3_MAXNUM,
      .help = "1/10 inch (Bounded, Absolute), pixels or a factor, by the Type" },
    /* pg_PrintYOffset: no gadget in this editor, kept as read; a CLI/ARexx key like Printer_OS39's */
    { .name = "TopEdge", .label = "Top Edge (inches/10)", .type = KT_INT, .off = 37, .size = 1, .min = 0, .max = 255,
      .help = "Not on the editor's page: kept as read" },
};

static void pg3_init(PFile *pf)
{
    u8 *d = pf_need(pf, &pg3_ch[0], NULL);
    if (d) pg3_defaults(d);
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* PrinterGfx 39.1's catalog (0x6fa) and numbers (data 0x470) */
#include <libraries/locale.h>
#define __NOLIBBASE__
#include <proto/locale.h>

static Page *pg3_p;
static int pg3_metric;                 /* "Use Metric System?" (state+1352): the locale's MS_ISO at start (0x1184) */
static int pg3_catok = -1, pg3_tr;
static Bind *pg3_b[3];                 /* LeftEdge, LimitWidth, LimitHeight: AD_VALUE, shown in pg3_num[] */
static Object *pg3_num[3], *pg3_lab[3], *pg3_colors_o, *pg3_rgb[3], *pg3_smooth, *pg3_center;
static Object *pg3_dither, *pg3_shade, *pg3_type;
static char pg3_labtxt[3][48], pg3_trim_txt[2][48];
static char pg3_menu_key[2];

/* a 3.0/3.1 Sys/prefs.catalog has 9049 as a menu text, "<key>\0Use Metric System?" (every language of both
 * systems has it). Another catalog (AmigaOS 3.9's, whose numbers belong to other editors) does not: its texts
 * are not this editor's, the built-in English is used (spec section 7) */
static const char *T(LONG id, const char *s)
{
    if (pg3_catok < 0) {
        const char *m = cat_str(CATALOG, 9049, NULL);
        pg3_catok = m && strlen(m) <= 1 && m[strlen(m) + 1] != 0;
    }
    return pg3_catok ? TR(id, s) : s;
}

/* the labels pad with blanks to line up the colons in topaz 8 ("Width  (mm)       :"); MUI aligns its labels
 * itself: runs of blanks become one, a blank before the colon and trailing blanks go */
static const char *pg3_tidy(char *buf, int len, const char *s)
{
    int n = 0;
    for (; *s && n < len - 1; s++) {
        if (*s == ' ' && (n == 0 || buf[n - 1] == ' ')) continue;
        if (*s == ':' && n > 0 && buf[n - 1] == ' ') n--;
        buf[n++] = *s;
    }
    while (n > 0 && buf[n - 1] == ' ') n--;
    buf[n] = 0;
    return buf;
}

static const char *pg3_dither_lab[] = { "Ordered", "Halftone", "Floyd-Steinberg", NULL };
static const LONG pg3_dither_id[] = { 9031, 9032, 9033, 0 };
static const char *pg3_scaling_lab[] = { "Fraction", "Integer", NULL };
static const LONG pg3_scaling_id[] = { 9034, 9035, 0 };
static const char *pg3_image_lab[] = { "Positive", "Negative", NULL };
static const LONG pg3_image_id[] = { 9036, 9037, 0 };
static const char *pg3_aspect_lab[] = { "Horizontal", "Vertical", NULL };
static const LONG pg3_aspect_id[] = { 9038, 9039, 0 };
static const char *pg3_shade_lab[] = { "Black & White", "Grey Scale 1", "Grey Scale 2", "Color", NULL };
static const LONG pg3_shade_id[] = { 9040, 9041, 9043, 9042, 0 };
static const char *pg3_dim_lab[] = { "Ignore", "Bounded", "Absolute", "Pixels", "Multiply", NULL };
static const LONG pg3_dim_id[] = { 9044, 9045, 9046, 9047, 9048, 0 };
static const char *const pg3_dim_def[10] = {
    "Width             :", "Height            :", "Width  (mm)       :", "Height (mm)       :",
    "Width  (inches/10):", "Height (inches/10):", "Width  (pixels)   :", "Height (pixels)   :",
    "Width  (times)    :", "Height (times)    :" };

static LONG pg3_get(Object *o, ULONG attr) { LONG v = 0; if (o) get(o, attr, &v); return v; }
static int pg3_typev(void) { return (int)pg3_get(pg3_type, MUIA_Cycle_Active); }

/* a number in mm or not for field i (0 Left Edge, 1 Width, 2 Height) */
static int pg3_inmm(int i) { return i == 0 ? pg3_metric : pg3_dim_mm(pg3_typev(), pg3_metric); }

/* the shown number of field i from its value (0x15e6 on the creation, 0x1c64, 0x1cee) */
static void pg3_show(int i)
{
    long v;
    if (!pg3_b[i] || !pg3_num[i]) return;
    v = strtol(value_get(pg3_b[i]), NULL, 10);
    nnset(pg3_num[i], MUIA_String_Integer, pg3_inmm(i) ? pg3_to_mm(v) : v);
}

/* the shown number of field i taken (0x1d9c): 0..2539, then from mm when shown in mm; Left Edge also back
 * from mm and limited to its byte (bugs 1, 2) */
static void pg3_take(int i)
{
    long v = pg3_get(pg3_num[i], MUIA_String_Integer);
    char t[12];
    if (!pg3_b[i] || !pg3_num[i]) return;
    if (v < 0) v = 0;
    if (v > PG3_MAXNUM) v = PG3_MAXNUM;
    if (pg3_inmm(i)) v = pg3_from_mm(v);
    if (i == 0 && v > 255) v = 255;
    snprintf(t, sizeof(t), "%ld", v);
    value_set(pg3_b[i], t);
    pg3_show(i);
}

/* the texts drawn beside the integer gadgets (0x17a2): Left Edge 9014/9015, Width and Height by the Type */
static void pg3_labels(void)
{
    int type = pg3_typev(), k;
    if (pg3_lab[0]) set(pg3_lab[0], MUIA_Text_Contents, (ULONG)pg3_tidy(pg3_labtxt[0], 48,
        pg3_metric ? T(9014, "Left Edge (mm)       :") : T(9015, "Left Edge (inches/10):")));
    for (k = 0; k < 2; k++) {
        long id = pg3_dim_label(type, pg3_metric, k);
        if (pg3_lab[k + 1]) set(pg3_lab[k + 1], MUIA_Text_Contents,
                                (ULONG)pg3_tidy(pg3_labtxt[k + 1], 48, T(id, pg3_dim_def[id - 9018])));
    }
}

/* ghosting (0x193a, 0x1c00, 0x1c6a, 0x1cf8): Red/Green/Blue only with Color, Smoothing not with
 * Floyd-Steinberg, Left Edge not with Center Picture, Width/Height not with Ignore; and "Colors:" (0x15ac) */
static void pg3_ghosts(void)
{
    unsigned cc = 0;
    int k, color = pg3_get(pg3_shade, MUIA_Cycle_Active) == 3;
    for (k = 0; k < 3; k++) {
        if (pg3_rgb[k]) set(pg3_rgb[k], MUIA_Disabled, !color);
        if (pg3_get(pg3_rgb[k], MUIA_Selected)) cc |= 1u << k;
    }
    if (pg3_smooth) set(pg3_smooth, MUIA_Disabled, pg3_get(pg3_dither, MUIA_Cycle_Active) == 2);
    if (pg3_num[0]) set(pg3_num[0], MUIA_Disabled, pg3_get(pg3_center, MUIA_Selected) != 0);
    if (pg3_num[1]) set(pg3_num[1], MUIA_Disabled, pg3_typev() == 0);
    if (pg3_num[2]) set(pg3_num[2], MUIA_Disabled, pg3_typev() == 0);
    if (pg3_colors_o) {
        static char t[12];
        snprintf(t, sizeof(t), "%ld", pg3_colors(cc));
        set(pg3_colors_o, MUIA_Text_Contents, (ULONG)t);
    }
}

HOOK(pg3_change_func)                  /* a cycle or checkbox changed (0x1fd2) */
{
    (void)h; (void)o;
    if (args[0] == 1 && pg3_get(pg3_dither, MUIA_Cycle_Active) == 2 && pg3_smooth)
        set(pg3_smooth, MUIA_Selected, FALSE);              /* Floyd-Steinberg chosen: Smoothing off (0x20ee) */
    if (args[0] == 2) {                                     /* Type: the labels (0x220e); the numbers shown
                                                             * again in the new unit (bug 5) */
        pg3_labels();
        pg3_show(1);
        pg3_show(2);
    }
    pg3_ghosts();
    return 0;
}
HOOKDEF(pg3_change_hook, pg3_change_func);

HOOK(pg3_num_func) { (void)h; (void)o; pg3_take((int)args[0]); return 0; }
HOOKDEF(pg3_num_hook, pg3_num_func);

/* Settings > Use Metric System? (command 27, 0x2218): the units of the texts and numbers, not in the file */
HOOK(pg3_metric_func)
{
    int k;
    (void)h; (void)o;
    for (k = 0; k < 3; k++) pg3_take(k);                    /* 0x1fac: the numbers typed so far, first */
    pg3_metric = args[0] != 0;
    if (pg3_p) pg3_p->setmenu.checked = pg3_metric;
    pg3_labels();
    for (k = 0; k < 3; k++) pg3_show(k);
    return 0;
}
HOOKDEF(pg3_metric_hook, pg3_metric_func);

static void pg3_notify(Object *o, ULONG attr, int what)
{
    if (o) DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                    (ULONG)&pg3_change_hook, what);
}

static Object *pg3_check(Page *p, const char *key)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, key, c, AD_CHECK, NULL);
    return c;
}

/* an integer gadget (GTIN_MaxChars 4, 0x1c74) and the text the editor draws left of it, right-aligned */
static Object *pg3_numrow(Page *p, int i, const char *key)
{
    pg3_b[i] = bind(p, key, NULL, AD_VALUE, NULL);
    pg3_num[i] = int_string(4);
    pg3_lab[i] = TextObject, MUIA_Text_PreParse, (ULONG)"\33r", MUIA_Text_Contents, (ULONG)"", End;
    if (pg3_num[i]) {
        set(pg3_num[i], MUIA_CycleChain, 1);
        set(pg3_num[i], MUIA_HorizWeight, 0);
        DoMethod(pg3_num[i], MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3,
                 MUIM_CallHook, (ULONG)&pg3_num_hook, i);
    }
    return HGroup, Child, pg3_lab[i], Child, pg3_num[i], End;
}

/* a heading the editor draws itself (0x16b0 with centring, 0x1878): HIGHLIGHTTEXTPEN */
static Object *pg3_head(LONG id, const char *s)
{
    return TextObject, MUIA_Text_PreParse, (ULONG)"\33c\33" "8", MUIA_Text_Contents, (ULONG)T(id, s), End;
}

static const char *pg3_trim(int i, LONG id, const char *def)
{
    return pg3_tidy(pg3_trim_txt[i], 48, T(id, def));
}

static void pg3_measure(void)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);     /* 0x1fc: version 38 */
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    pg3_metric = 0;                                          /* no locale.library: inches (0x1180) */
    if (loc) {
        pg3_metric = loc->loc_MeasuringSystem == MS_ISO;
        CloseLocale(loc);
    }
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* the window (0x12f8): 556 x 176 inside, topaz 8. Left: five cycles at x 127 (y 8 ... 64), the Threshold and
 * Density sliders (x 151, y 84, 97), Smoothing and Center Picture (y 117, 131, text on the right). Right:
 * "Color Correction" (centred over x 307..552), Red/Green/Blue (x 425, y 18/30/42, text on the left), the
 * "Colors:" number in a recessed box (x 464, y 33), Left Edge (y 65), "Limits" (y 94), Type (x 412, y 99),
 * Width and Height (y 115, 131); Save / Use / Cancel at y 159 (UniPrefs' own row) */
static Object *pg3_page(Page *p)
{
    Object *left, *right, *rgb, *thr = slider(1, 15, 0), *dens = slider(1, 7, 0);
    int k;
    pg3_p = p;
    pg3_measure();
    p->wintitle = T(9000, "Graphics Printer Preferences");
    if (!pg3_tr) {
        if (pg3_catok < 0) T(0, "");
        if (pg3_catok) {
            TRL(pg3_dither_lab, pg3_dither_id); TRL(pg3_scaling_lab, pg3_scaling_id);
            TRL(pg3_image_lab, pg3_image_id); TRL(pg3_aspect_lab, pg3_aspect_id);
            TRL(pg3_shade_lab, pg3_shade_id); TRL(pg3_dim_lab, pg3_dim_id);
        }
        pg3_tr = 1;
    }
    /* Settings > "Use Metric System?" (M, CHECKIT|MENUTOGGLE, data 0x276): one toggle item */
    p->setmenu.title = pg3_catok ? cat_menu(CATALOG, 9049, "Use Metric System?", pg3_menu_key)
                                 : "Use Metric System?";
    if (!pg3_catok) pg3_menu_key[0] = 'M';      /* a catalog's " \0..." = no shortcut (cat_menu gives 0) */
    p->setmenu.item[0] = NULL;
    p->setmenu.item[1] = pg3_menu_key;
    p->setmenu.checked = pg3_metric;
    p->setmenu.hook = &pg3_metric_hook;

    bind(p, "Threshold", thr, AD_SLIDER, NULL);
    bind(p, "Density", dens, AD_SLIDER, NULL);
    left = ColGroup(2),
        Child, Label1(T(9008, "Dithering:")), Child, pg3_dither = cycle(p, "Dithering", pg3_dither_lab),
        Child, Label1(T(9009, "Scaling:")), Child, cycle(p, "Scaling", pg3_scaling_lab),
        Child, Label1(T(9010, "Image:")), Child, cycle(p, "Image", pg3_image_lab),
        Child, Label1(T(9011, "Aspect:")), Child, cycle(p, "Aspect", pg3_aspect_lab),
        Child, Label1(T(9012, "Shade:")), Child, pg3_shade = cycle(p, "Shade", pg3_shade_lab),
        Child, Label1(pg3_trim(0, 9013, "Threshold:   ")), Child, thr,
        Child, Label1(pg3_trim(1, 9028, "Density:   ")), Child, dens,
        Child, HSpace(0), Child, HGroup, Child, pg3_smooth = pg3_check(p, "Smoothing"),
            Child, LLabel1(T(9007, "Smoothing")), Child, HSpace(0), End,
        Child, HSpace(0), Child, HGroup, Child, pg3_center = pg3_check(p, "CenterPicture"),
            Child, LLabel1(T(9016, "Center Picture")), Child, HSpace(0), End,
        End;
    rgb = ColGroup(2),
        Child, Label1(T(9003, "Red:")), Child, pg3_rgb[0] = pg3_check(p, "CorrectRed"),
        Child, Label1(T(9004, "Green:")), Child, pg3_rgb[1] = pg3_check(p, "CorrectGreen"),
        Child, Label1(T(9005, "Blue:")), Child, pg3_rgb[2] = pg3_check(p, "CorrectBlue"),
        End;
    pg3_colors_o = TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_PreParse, (ULONG)"\33r",
        MUIA_Text_Contents, (ULONG)"4096", MUIA_FixWidthTxt, (ULONG)"00000", End;
    right = VGroup,
        Child, pg3_head(9029, "Color Correction"),
        Child, HGroup,
            Child, HSpace(0), Child, rgb, Child, HSpace(0),
            Child, VGroup, Child, VSpace(0),
                Child, TextObject, MUIA_Text_PreParse, (ULONG)"\33c", MUIA_Text_Contents, (ULONG)T(9006, "Colors:"), End,
                Child, pg3_colors_o, Child, VSpace(0), End,
            End,
        Child, pg3_numrow(p, 0, "LeftEdge"),
        Child, pg3_head(9030, "Limits"),
        Child, HGroup, Child, HSpace(0), Child, Label1(T(9017, "Type:")),
            Child, pg3_type = cycle(p, "Limits", pg3_dim_lab), End,
        Child, pg3_numrow(p, 1, "LimitWidth"),
        Child, pg3_numrow(p, 2, "LimitHeight"),
        Child, VSpace(0),
        End;
    if (!left || !right) return NULL;
    pg3_notify(pg3_dither, MUIA_Cycle_Active, 1);
    pg3_notify(pg3_shade, MUIA_Cycle_Active, 0);
    pg3_notify(pg3_type, MUIA_Cycle_Active, 2);
    pg3_notify(pg3_center, MUIA_Selected, 0);
    for (k = 0; k < 3; k++) pg3_notify(pg3_rgb[k], MUIA_Selected, 0);
    return HGroup, Child, left, Child, HSpace(8), Child, right, End;
}

/* the values shown again (start, Open..., Reset To Defaults, Last Saved, Restore: 0xf26 -> 0x1a68) */
static void pg3_after(Page *p)
{
    int k;
    (void)p;
    pg3_labels();
    for (k = 0; k < 3; k++) pg3_show(k);
    pg3_ghosts();
}

/* every command first takes the three numbers as typed (0x92e -> 0x1fac): Save and Use too */
static int pg3_before(Page *p)
{
    int k;
    (void)p;
    for (k = 0; k < 3; k++) pg3_take(k);
    return 1;
}

static void pg3_exit(void)
{
    int k;
    for (k = 0; k < 3; k++) { pg3_b[k] = NULL; pg3_num[k] = pg3_lab[k] = pg3_rgb[k] = NULL; }
    pg3_colors_o = pg3_smooth = pg3_center = pg3_dither = pg3_shade = pg3_type = NULL;
    pg3_p = NULL;
    pg3_catok = -1;
    pg3_tr = 0;
}
#endif /* AP_NO_GUI */

/* what the two descriptors share: the editor's file handling (spec section 5): Save = ENVARC then ENV, stops
 * at the first failure (0x9c8); Use = ENV (0x9f6); Restore = the state at start-up (0xa72); Last Saved
 * without the file = an error, nothing changed (0xa5e); a PGFX shorter than 38 bytes = an IFF error (0x11fc);
 * file requester titles 9001/9002 (0x1064, 0x109c) */
#ifndef PG3_XFLAGS
#define PG3_XFLAGS 0                         /* more xflags of the including module (3.2.3: its units) */
#endif
#define PRINTERGFX3_COMMON \
    .kind = MK_IFF, .file = PG3_FILE, .editor = "SYS:Prefs/PrinterGfx", \
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER | PG3_XFLAGS, \
    .cat_load = 9001, .cat_save = 9002, .txt_load = "Load Graphics Printer Preferences", \
    .txt_save = "Save Graphics Printer Preferences", \
    .chunks = pg3_ch, .nchunks = SIZEOF(pg3_ch), .keys = pg3_keys, .nkeys = SIZEOF(pg3_keys), \
    .init = pg3_init, \
    .page = PAGE(pg3_page), .wintitle = "Graphics Printer Preferences", .after = AFTER(pg3_after), \
    .before_write = BEFORE(pg3_before), .exit = EXIT(pg3_exit)

#endif /* PG3_MODULE */
