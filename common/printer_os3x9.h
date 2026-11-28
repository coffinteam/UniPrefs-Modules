/* printer_os3x9.h - the Printer editor of AmigaOS 3.9 (Prefs/Printer 45.2 (17.08.2001)), shared by Printer_OS39
 * and Printer_OS35. printer.prefs (unit 0) and printer1-9.prefs: printer driver, port, page, text and graphics
 * settings; the page is laid out like the 3.9 editor, whose three tabs also replace PrinterGfx (a stub that starts
 * Printer). Formats: <prefs/printertxt.h>, <prefs/printergfx.h>. Behaviour from Printer 45.2's code:
 * docs/printer-spec-2026-11-23.md (sections cited as "spec N").
 * AmigaOS 3.5's Prefs/Printer 44.20 (30.9.99) is the same source built by another compiler: the same data hunk
 * (defaults, paper table, ReAction resource, pictures; 8 bytes further from 0x47c), the same catalog strings and
 * numbers, the same reader, writer, units, ghosting, ranges and previews (docs/printer-os35-spec-2026-11-24.md).
 * Moved here unchanged from Printer_OS39.c; a module may define, before the include:
 *   PRINTER9_RAWNAMES 1: the name fields and the start unit written as 45.2 writes them (audit 25.11,
 *                    docs/printer-os39-spec-2026-11-24.md D1-D4); 0 keeps the code as it was */
#ifndef PRINTER9_RAWNAMES
#define PRINTER9_RAWNAMES 0
#endif


enum { CH_PTXT, CH_PUNT, CH_PDEV, CH_PGFX };
static const PChunkSel ch[] = {
    [CH_PTXT] = { PF_ID('P','T','X','T'), 64, 0, 0, 0 },
    [CH_PUNT] = { PF_ID('P','U','N','T'), 56, 0, 0, 0 },
    [CH_PDEV] = { PF_ID('P','D','E','V'), 52, 0, 0, 0 },
    [CH_PGFX] = { PF_ID('P','G','F','X'), 38, 0, 0, 0 },
};

static const char *const port_names[] = { "Parallel", "Serial", NULL };
static const char *const ptype_names[] = { "Continuous", "Single", NULL };
static const char *const psize_names[] = { "USLetter", "USLegal", "NarrowTractor", "WideTractor", "Custom",
                                           "A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", NULL };
static const char *const pitch_names[] = { "Pica", "Elite", "Fine", NULL };
static const char *const spacing_names[] = { "6LPI", "8LPI", NULL };
static const char *const quality_names[] = { "Draft", "Letter", NULL };
static const char *const aspect_names[] = { "Horizontal", "Vertical", NULL };
static const char *const shade_names[] = { "BlackWhite", "GreyScale1", "Color", "GreyScale2", NULL };
static const char *const image_names[] = { "Positive", "Negative", NULL };
static const char *const dim_names[] = { "Ignore", "Bounded", "Absolute", "Pixels", "Multiply", NULL };
static const char *const dither_names[] = { "Ordered", "Halftone", "FloydSteinberg", NULL };
static const char *const scaling_names[] = { "Fraction", "Integer", NULL };

#define T(o) .chunk = CH_PTXT, .off = (o)
#define G(o) .chunk = CH_PGFX, .off = (o)
static const Key keys[] = {
    /* PTXT */
    { .name = "Driver", .label = "Printer type", .type = KT_STR, T(16), .size = 30, .min = NOR,
      .help = "Driver file in PRINTERS:" },
    { .name = "Port", .label = "Printer port", .type = KT_ENUM, T(46), .size = 1, .names = port_names, .min = NOR },
    { .name = "PaperType", .label = "Paper type", .type = KT_ENUM, T(48), .size = 2, .names = ptype_names, .min = NOR },
    { .name = "PaperFormat", .label = "Paper format", .type = KT_ENUM, T(50), .size = 2, .names = psize_names, .min = NOR },
    { .name = "PaperLength", .label = "Paper length (lines)", .type = KT_INT, T(52), .size = 2, .min = 1, .max = 999 },
    { .name = "Pitch", .label = "Print pitch", .type = KT_ENUM, T(54), .size = 2, .names = pitch_names, .min = NOR },
    { .name = "Spacing", .label = "Print spacing", .type = KT_ENUM, T(56), .size = 2, .names = spacing_names, .min = NOR },
    { .name = "LeftMargin", .label = "Left margin (characters)", .type = KT_INT, T(58), .size = 2, .min = 1, .max = 999 },
    { .name = "RightMargin", .label = "Right margin (characters)", .type = KT_INT, T(60), .size = 2, .min = 1, .max = 999 },
    { .name = "Quality", .label = "Print quality", .type = KT_ENUM, T(62), .size = 2, .names = quality_names, .min = NOR },
    /* PUNT: the device the printer is on */
    { .name = "PortUnit", .label = "Port unit", .type = KT_INT, .chunk = CH_PUNT, .off = 16, .size = 4, .min = 0, .max = 255 },
    { .name = "PortDevice", .label = "Port device", .type = KT_STR, .chunk = CH_PUNT, .off = 24, .size = 32, .min = NOR,
      .help = "Custom device for the printer port (empty: parallel.device or serial.device)" },
    /* PDEV */
#if PRINTER9_RAWNAMES   /* strncpy(PDEV + 20, text, 29) (0x4ebe-0x4ede, MaxChars 29 data 0x7e8): bytes 49-51 never written */
    { .name = "UnitName", .label = "Unit name", .type = KT_STR, .chunk = CH_PDEV, .off = 20, .size = 29, .min = NOR },
#else
    { .name = "UnitName", .label = "Unit name", .type = KT_STR, .chunk = CH_PDEV, .off = 20, .size = 32, .min = NOR },
#endif
    /* PGFX */
    { .name = "Aspect", .label = "Aspect", .type = KT_ENUM, G(16), .size = 2, .names = aspect_names, .min = NOR },
    { .name = "Shade", .label = "Shade", .type = KT_ENUM, G(18), .size = 2, .names = shade_names, .min = NOR },
    { .name = "Image", .label = "Image", .type = KT_ENUM, G(20), .size = 2, .names = image_names, .min = NOR },
    { .name = "Threshold", .label = "Threshold", .type = KT_INT, G(22), .size = 2, .min = 1, .max = 15 },
    { .name = "CorrectRed", .label = "Color correction: red", .type = KT_BOOL, G(24), .size = 1, .mask = 0x01, .min = NOR },
    { .name = "CorrectGreen", .label = "Color correction: green", .type = KT_BOOL, G(24), .size = 1, .mask = 0x02, .min = NOR },
    { .name = "CorrectBlue", .label = "Color correction: blue", .type = KT_BOOL, G(24), .size = 1, .mask = 0x04, .min = NOR },
    { .name = "Limits", .label = "Limits type", .type = KT_ENUM, G(25), .size = 1, .names = dim_names, .min = NOR },
    { .name = "Dithering", .label = "Dithering", .type = KT_ENUM, G(26), .size = 1, .names = dither_names, .min = NOR },
    { .name = "CenterPicture", .label = "Center picture", .type = KT_BOOL, G(28), .size = 2, .mask = 0x0001, .min = NOR },
    { .name = "Scaling", .label = "Scaling", .type = KT_ENUM, G(28), .size = 2, .mask = 0x0002, .names = scaling_names, .min = NOR },
    { .name = "Smoothing", .label = "Smoothing", .type = KT_BOOL, G(28), .size = 2, .mask = 0x0004, .min = NOR },
    { .name = "Density", .label = "Density", .type = KT_INT, G(30), .size = 1, .min = 1, .max = 7 },
    { .name = "LimitWidth", .label = "Limits width", .type = KT_INT, G(32), .size = 2, .min = 0, .max = 9999 },
    { .name = "LimitHeight", .label = "Limits height", .type = KT_INT, G(34), .size = 2, .min = 0, .max = 9999 },
    { .name = "LeftEdge", .label = "Left edge (inches/10)", .type = KT_INT, G(36), .size = 1, .min = 0, .max = 255 },
    { .name = "TopEdge", .label = "Top edge (inches/10)", .type = KT_INT, G(37), .size = 1, .min = 0, .max = 255 },
};

/* a new file: the 3.9 editor's defaults (generic driver, parallel, continuous, narrow tractor, 66 lines, pica,
 * 6 lpi, margins 5-75, draft, threshold 7, density 1) */
static void init(PFile *pf)
{
    u32 n;
    u8 *t = pf_need(pf, &ch[CH_PTXT], &n), *g;
    if (t) {
        /* Printer 45.2's defaults (its data 0x2c0): Generic, Narrow Tractor, Draft, length 66,
         * margins 5/75, threshold 7, density 1 */
        memcpy(t + 16, "Generic", 8);
        t[51] = 2;
        t[53] = 66;
        t[59] = 5;
        t[61] = 75;
        t[63] = 0;
    }
    pf_need(pf, &ch[CH_PUNT], &n);
    pf_need(pf, &ch[CH_PDEV], &n);
    if ((g = pf_need(pf, &ch[CH_PGFX], &n)) != NULL) {
        g[23] = 7;
        g[30] = 1;
    }
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
#include <libraries/locale.h>
#include <dos/exall.h>
#include <devices/printer.h>
#include <devices/prtbase.h>
#include <intuition/preferences.h>
#define __NOLIBBASE__
#include <proto/locale.h>
static int tr_done;

static const char * tabs[] = { "Printer Type", "Page Size & Margins", "Settings", NULL };
static const LONG tabs_id[] = { 8006, 8007, 8008, 0 };
/* ---- the ten units (spec 1): unit 0 printer.prefs, unit N printerN.prefs; the page shows one ---- */
#define NUNITS 10
static ModState ust[NUNITS], ustart[NUNITS];     /* the units not shown (the shown one is the page's) */
static int uloaded, cur_unit;
static char ufile[NUNITS][20], ulab[NUNITS][48];
static const char *ulabp[NUNITS + 1];
static Object *unit_cyc, *unitname_str;
static Page *upage;
static void init(PFile *pf);
#if PRINTER9_RAWNAMES
static int unit_switching;                  /* page_reload by the unit chooser: the unit's memory is kept */
static u8 dev_keep[NUNITS][32];             /* pu_DeviceName while "Use custom device" is off (0x5d34-0x5d7c) */
static int dev_kept[NUNITS];
#endif

static int st_dup(ModState *d, const ModState *s0)
{
    u8 *b = NULL;
    memset(d, 0, sizeof(*d));
    d->m = s0->m;
    d->file = s0->file;
    d->changed = s0->changed;
    d->fresh = s0->fresh;
    pf_init(&d->pf);
    if (s0->pf.data && s0->pf.len) {
        if (!(b = malloc(s0->pf.len))) return 0;
        memcpy(b, s0->pf.data, s0->pf.len);
        if (!pf_take(&d->pf, b, s0->pf.len)) return 0;
    }
    return 1;
}

static void st_drop(ModState *st)
{
    pf_free(&st->pf);
    memset(st, 0, sizeof(*st));
}

/* a unit's file read as Printer reads it: its defaults, then each chunk of exactly its size (0x5e50) */
static void unit_read(ModState *st, const Module *m, int u)
{
    u8 *buf;
    u32 len, n;
    PFile f;
    int c;
    char path[60];
    memset(st, 0, sizeof(*st));
    st->m = m;
    st->file = ufile[u];
    pf_init(&st->pf);
    {   /* an empty FORM PREF with PRHD, then the defaults */
        static const u8 empty[] = { 'F','O','R','M', 0,0,0,18, 'P','R','E','F', 'P','R','H','D', 0,0,0,6, 0,0,0,0,0,0 };
        u8 *e = malloc(sizeof(empty));
        if (e) { memcpy(e, empty, sizeof(empty)); pf_take(&st->pf, e, sizeof(empty)); }
    }
    init(&st->pf);
    st->fresh = 1;
    snprintf(path, sizeof(path), "ENV:Sys/%s", ufile[u]);
    if (!io_load(path, &buf, &len)) return;
    pf_init(&f);
    if (!pf_take(&f, buf, len)) return;
    st->fresh = 0;
    for (c = 0; c < (int)SIZEOF(ch); c++) {
        u8 *src = pf_find(&f, &ch[c], &n), *dst;
        if (src && n == ch[c].size && (dst = pf_need(&st->pf, &ch[c], &n)) != NULL) memcpy(dst, src, ch[c].size);
    }
    pf_free(&f);
}

/* the chooser's texts: 8004 "%2$s - Unit %1$ld" with a unit name, else 8102 "Unit %ld" (0x3802) */
static void fmt_loc(char *buf, int len, const char *fmt, LONG *args);
static void unit_labels(Page *p)
{
    int u, diff = 0;
    for (u = 0; u < NUNITS; u++) {
        char old[48];
        const ModState *st = u == cur_unit ? &p->st : &ust[u];
        u32 n;
        const u8 *d = st->pf.data ? pf_find((PFile *)&st->pf, &ch[CH_PDEV], &n) : NULL;
        char name[30];
        LONG a[2];
        snprintf(old, sizeof(old), "%s", ulab[u]);
        name[0] = 0;
        if (d && n >= 52) { memcpy(name, d + 20, 29); name[28] = 0; }
        if (u == cur_unit && unitname_str) {     /* the shown unit: as typed */
            char *t = NULL;
            get(unitname_str, MUIA_String_Contents, &t);
            snprintf(name, sizeof(name), "%s", t ? t : "");
        }
        a[0] = u; a[1] = (LONG)name;
        if (name[0]) fmt_loc(ulab[u], sizeof(ulab[u]), TR(8004, "%2$s - Unit %1$ld"), a);
        else fmt_loc(ulab[u], sizeof(ulab[u]), TR(8102, "Unit %ld"), a);
        if (!ulab[u][0]) snprintf(ulab[u], sizeof(ulab[u]), "Unit %d", u);
        diff |= strcmp(old, ulab[u]) != 0;
        ulabp[u] = ulab[u];
    }
    ulabp[NUNITS] = NULL;
    if (unit_cyc) {
        LONG a = -1;
        if (diff) {                          /* only when a text changed; MUI 3.8 then shows entry 0 */
            nnset(unit_cyc, MUIA_Cycle_Entries, (ULONG)ulabp);
            nnset(unit_cyc, MUIA_Cycle_Active, (cur_unit + 1) % NUNITS);
        }
        get(unit_cyc, MUIA_Cycle_Active, &a);
        if (a != cur_unit) nnset(unit_cyc, MUIA_Cycle_Active, cur_unit);
    }
}

static void units_load(Page *p)
{
    int u;
    if (uloaded) return;
    for (u = 0; u < NUNITS; u++) {
        if (u) snprintf(ufile[u], sizeof(ufile[u]), "printer%d.prefs", u);
        else snprintf(ufile[u], sizeof(ufile[u]), "printer.prefs");
    }
    for (u = 1; u < NUNITS; u++) {
        unit_read(&ust[u], p->m, u);
        st_dup(&ustart[u], &ust[u]);
    }
    cur_unit = 0;
    uloaded = 1;
}

/* another unit chosen: the shown one kept with its changes, the other shown (0x4e76: nothing saved) */
HOOK(unit_func)
{
    int nu = (int)args[0];
    ModState n;
    Page *p = upage;
    (void)h; (void)o;
    if (!p || nu == cur_unit || nu < 0 || nu >= NUNITS) return 0;
    if (page_collect(p)) { nnset(unit_cyc, MUIA_Cycle_Active, cur_unit); return 0; }
    st_drop(&ust[cur_unit]);
    st_dup(&ust[cur_unit], &p->st);
    if (!p->st.file) ust[cur_unit].file = ufile[cur_unit];
    st_drop(&ustart[cur_unit]);
    st_dup(&ustart[cur_unit], &p->start);
    if (!ustart[cur_unit].file) ustart[cur_unit].file = ufile[cur_unit];
    {   /* the page's start state: the new unit's */
        ModState sn;
        if (st_dup(&sn, &ustart[nu])) {
            pf_free(&p->start.pf);
            p->start = sn;
            p->start_ok = 1;
        }
    }
    cur_unit = nu;
#if PRINTER9_RAWNAMES
    unit_switching = 1;
#endif
    if (st_dup(&n, &ust[nu])) page_reload(p, &n, ust[nu].changed);
#if PRINTER9_RAWNAMES
    unit_switching = 0;
#endif
    unit_labels(p);
    return 0;
}
HOOKDEF(unit_hook, unit_func);

HOOK(uname_func)                             /* the unit name typed: the chooser follows (0x4ea4) */
{
    (void)h; (void)o; (void)args;
    unit_labels(upage);
    return 0;
}
HOOKDEF(uname_hook, uname_func);

/* Save/Use: the other units changed are written too (0x5d8e, 0x5df4) */
static int units_before(Page *p)
{
    int u;
    char err[256];
    for (u = 0; u < NUNITS; u++) {
#if PRINTER9_RAWNAMES   /* the start unit (0) keeps the modified flag its load set (0x17c6 -> 0x615a): written too */
        if (u == cur_unit || !(ust[u].changed || u == 0)) continue;
#else
        if (u == cur_unit || !ust[u].changed) continue;
#endif
        if (st_save(&ust[u], p->saving, err, sizeof(err))) {
            MUI_Request(app, win, 0, (STRPTR)cat_str("Sys/prefs.catalog", 1, "Program Error"),
                        (STRPTR)cat_str("Sys/prefs.catalog", 28, "OK"), (STRPTR)"%s", (ULONG)err);
            return 0;
        }
        ust[u].changed = 0;
        st_drop(&ustart[u]);
        st_dup(&ustart[u], &ust[u]);
    }
    return 1;
}

static int units_pending(Page *p)
{
    int u;
    (void)p;
    for (u = 0; u < NUNITS; u++) if (u != cur_unit && ust[u].changed) return 1;
    return 0;
}

/* unit 0: a PGFX missing from printer.prefs comes from printergfx.prefs (0x6086) */
static void gfx_from_printergfx(Page *p)
{
    u8 *buf;
    u32 len, n;
    PFile f;
    int has = 0;
    if (io_load("ENV:Sys/printer.prefs", &buf, &len)) {
        pf_init(&f);
        if (pf_take(&f, buf, len)) { u8 *g = pf_find(&f, &ch[CH_PGFX], &n); has = g && n == 38; }
        pf_free(&f);
    }
    if (has || !io_load("ENV:Sys/printergfx.prefs", &buf, &len)) return;
    pf_init(&f);
    if (pf_take(&f, buf, len)) {
        u8 *g = pf_find(&f, &ch[CH_PGFX], &n), *d;
        if (g && n == 38) {
            if ((d = pf_need(&p->st.pf, &ch[CH_PGFX], &n)) != NULL) memcpy(d, g, 38);
            if (p->start_ok && (d = pf_need(&p->start.pf, &ch[CH_PGFX], &n)) != NULL) memcpy(d, g, 38);
        }
    }
    pf_free(&f);
}
static const char * port_lab[] = { "Parallel", "Serial", NULL };
static const LONG port_lab_id[] = { 8010, 8011, 0 };
static const char * ptype_lab[] = { "Continuous", "Single", NULL };
static const LONG ptype_lab_id[] = { 8026, 8027, 0 };
static const char * psize_lab[] = { "U.S. Letter", "U.S. Legal", "Narrow Tractor", "Wide Tractor", "Custom",
                                         "DIN A0", "DIN A1", "DIN A2", "DIN A3", "DIN A4", "DIN A5", "DIN A6",
                                         "DIN A7", "DIN A8", NULL };
static const LONG psize_lab_id[] = { 8029, 8030, 8031, 8032, 8033, 8034, 8035, 8036, 8037, 8038, 8039, 8040, 8041, 8042, 0 };
static const char * pitch_lab[] = { "Pica (10 cpi)", "Elite (12 cpi)", "Fine (15-17 cpi)", NULL };
static const LONG pitch_lab_id[] = { 8019, 8020, 8021, 0 };
static const char * spacing_lab[] = { "6 Lines Per Inch", "8 Lines Per Inch", NULL };
static const LONG spacing_lab_id[] = { 8023, 8024, 0 };
static const char * quality_lab[] = { "Draft", "Letter", NULL };
static const LONG quality_lab_id[] = { 8054, 8055, 0 };
static const char * dither_lab[] = { "Ordered", "Halftone", "Floyd-Steinberg", NULL };
static const LONG dither_lab_id[] = { 8057, 8058, 8059, 0 };
static const char * scaling_lab[] = { "Fraction", "Integer", NULL };
static const LONG scaling_lab_id[] = { 8061, 8062, 0 };
static const char * image_lab[] = { "Positive", "Negative", NULL };
static const LONG image_lab_id[] = { 8064, 8065, 0 };
static const char * aspect_lab[] = { "Horizontal", "Vertical", NULL };
static const LONG aspect_lab_id[] = { 8067, 8068, 0 };
/* the editor lists the shades in this order, not in the file's */
static const char * shade_lab[] = { "Black & White", "Grey Scale 1", "Grey Scale 2", "Color", NULL };
static const LONG shade_lab_id[] = { 8070, 8071, 8072, 8073, 0 };
static const char *const shade_val[] = { "BlackWhite", "GreyScale1", "GreyScale2", "Color", NULL };
static const char * dim_lab[] = { "Ignore", "Bounded", "Absolute", "Pixels", "Multiply", NULL };
static const LONG dim_lab_id[] = { 8084, 8085, 8086, 8087, 8088, 0 };

/* Printer 45.2's paper table (data 0x3cc): width, height in 1/100 inch, by PaperFormat; its Narrow, Wide and
 * Custom rows repeat Letter (bug 3): Narrow 9.5 x 11", Wide 14.875 x 11", Custom no size (user 11-23) */
static const short paper_hi[][2] = {
    { 850, 1100 }, { 850, 1400 }, { 950, 1100 }, { 1488, 1100 }, { 0, 0 },
    { 3311, 4681 }, { 2338, 3311 }, { 1654, 2338 }, { 1169, 1654 }, { 827, 1169 },
    { 583, 827 }, { 413, 583 }, { 291, 413 }, { 207, 291 },
};
static char size_txt[60];
static Object *size_obj, *dev_str, *dev_btn, *unit_str;
static int metric;                          /* loc_MeasuringSystem == MS_ISO (no locale: inches, data 0x392) */
static char decpt = '.';

static ULONG fs_put(register struct Hook *h __asm("a0"), register APTR o __asm("a2"), register ULONG c __asm("a1"))
{
    char **q = (char **)h->h_Data;
    (void)o;
    *(*q)++ = (char)c;
    return 0;
}

/* the catalog's format through the locale (positional arguments) */
static void fmt_loc(char *buf, int len, const char *fmt, LONG *args)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    char tmp[200], *q = tmp;
    buf[0] = 0;
    if (loc) {
        struct Hook h = { { NULL, NULL }, (APTR)fs_put, NULL, NULL };
        h.h_Data = &q;
        FormatString(loc, (STRPTR)fmt, (APTR)args, &h);
        *q = 0;
        snprintf(buf, len, "%s", tmp);
        CloseLocale(loc);
    }
    if (LocaleBase) CloseLibrary(LocaleBase);
}

static void measure_read(void)
{
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    metric = 0;
    decpt = '.';
    if (loc) {
        metric = loc->loc_MeasuringSystem == MS_ISO;
        if (loc->loc_DecimalPoint && loc->loc_DecimalPoint[0]) decpt = loc->loc_DecimalPoint[0];
        CloseLocale(loc);
    }
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* a size in 1/100 inch as Printer shows it: mm (2.54, to the nearest mm: user 11-23, not the 2.5417 of
 * 0x405a) with 8096, or inches to the tenth with 8097 and the locale's decimal point */
static void size_text(char *buf, int len, LONG w, LONG h)
{
    LONG a[5];
    if (metric) {
        a[0] = (w * 254 + 500) / 1000;
        a[1] = (h * 254 + 500) / 1000;
        fmt_loc(buf, len, TR(8096, "%ld mm \327 %ld mm"), a);
    } else {
        a[0] = w / 100; a[1] = h / 100; a[2] = (w / 10) % 10; a[3] = (h / 10) % 10; a[4] = decpt;
        fmt_loc(buf, len, TR(8097, "%1$ld%5$lc%3$ld\" \327 %2$ld%5$lc%4$ld\""), a);
    }
}

HOOK(size_func)
{
    LONG i = (LONG)args[0];
    (void)h; (void)o;
    if (i >= 0 && i < (LONG)SIZEOF(paper_hi) && paper_hi[i][0]) size_text(size_txt, sizeof(size_txt), paper_hi[i][0], paper_hi[i][1]);
    else size_txt[0] = 0;
    set(size_obj, MUIA_Text_Contents, (ULONG)size_txt);
    return 0;
}
HOOKDEF(size_hook, size_func);

static Bind *dev_b;
static void dev_from_field(void);
static void ghosts(void);

/* TR(8013, "Use custom device"): off ghosts the device and its unit; the name stays shown and is written
 * empty (0x503e, 0x5d4c), on writes it again */
#if PRINTER9_RAWNAMES
static void dev_shown(void);
static u8 *punt_of(Page *p)
{
    u32 n;
    u8 *d = p ? pf_find(&p->st.pf, &ch[CH_PUNT], &n) : NULL;
    return d && n == 56 ? d : NULL;
}
#endif
HOOK(custom_func)
{
    LONG on = (LONG)args[0];
#if PRINTER9_RAWNAMES
    /* the editor keeps the name in memory and clears only pu_DeviceName[0] while it writes (0x5d34-0x5d7c):
     * the file keeps the rest of the name; the name comes back when the box is ticked again */
    Page *p = upage;
    const Key *k = p ? key_find(p->m, "PortDevice") : NULL;
    u8 *d;
    char err[80];
    (void)h; (void)o;
    if (!on && k) {
        key_set(&p->st, k, value_get(dev_b), err, sizeof(err));     /* the name as last chosen (0x5140) */
        if ((d = punt_of(p)) != NULL) {
            memcpy(dev_keep[cur_unit], d + 24, 32);
            dev_kept[cur_unit] = 1;
            d[24] = 0;
            p->st.changed = 1;
        }
        value_set(dev_b, "");
    } else if (on && dev_kept[cur_unit] && (d = punt_of(p)) != NULL) {
        char t[33];
        memcpy(d + 24, dev_keep[cur_unit], 32);
        dev_kept[cur_unit] = 0;
        memcpy(t, d + 24, 32);
        t[32] = 0;
        t[31] = 0;
        value_set(dev_b, t);
        dev_shown();
    } else if (on) dev_from_field();
    else value_set(dev_b, "");
#else
    (void)h; (void)o;
    if (on) dev_from_field();
    else value_set(dev_b, "");
#endif
    ghosts();
    return 0;
}
HOOKDEF(custom_hook, custom_func);

static Object *cyc_vals(Page *p, const char *key, const char *const *labels, const char *const *vals)
{
    Object *o = CycleObject, MUIA_Cycle_Entries, labels, MUIA_CycleChain, 1, End;
    Bind *b = bind(p, key, o, AD_CYCLE, NULL);
    if (b) b->vals = vals;
    return o;
}

static Object *num_obj(Page *p, const char *key, int maxlen, Object **str)
{
    Object *s = int_string(maxlen);
    bind(p, key, s, AD_STRING, NULL);
    if (str) *str = s;
    return stepper(s);
}
#define num(p, k, m) num_obj(p, k, m, NULL)

static Object *custom_chk, *drv_list, *drv_icon, *drv_name;

/* the printer's name (ped_PrinterName) and the icon of the driver the device loaded (PRINTERS:<its
 * PrinterFilename>), only while the device is open (0x2350, 0x451e) */
static const UBYTE *pq_pd;                  /* struct PrinterData */
static const struct PrinterExtendedData *pq_ped;
static void driver_shown(void)
{
    static char name[40], path[60];
    name[0] = 0;
    if (pq_ped && pq_ped->ped_PrinterName) snprintf(name, sizeof(name), "%s", pq_ped->ped_PrinterName);
    if (pq_pd) {
        snprintf(path, sizeof(path), "PRINTERS:%s", ((const struct PrinterData *)pq_pd)->pd_Preferences.PrinterFilename);
        set(drv_icon, ARTA_IconPath, (ULONG)path);
    } else set(drv_icon, ARTA_IconPath, 0);
    set(drv_name, MUIA_Text_Contents, (ULONG)name);
}

static Page *ppg;
static void pq_later(int full);
HOOK(driver_func)                            /* a driver chosen: the device asked again, full refresh (0x4fa0) */
{
#if PRINTER9_RAWNAMES
    /* CopyMem(name, PTXT + 16, strlen + 1) (0x4fde-0x5000): the bytes after the new name's 0 stay as they were
     * (the original copies past the 30 bytes for a longer name, bug 5: at most 29 characters here); a
     * selection that only shows the file's name (Stricmp-equal, refresh 0x44ac) writes nothing */
    char *e = NULL;
    u32 n;
    u8 *t;
    Page *p = upage;
    DoMethod(drv_list, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    if (e && p && (t = pf_find(&p->st.pf, &ch[CH_PTXT], &n)) != NULL && n == 64) {
        char cur[31];
        memcpy(cur, t + 16, 30);
        cur[30] = 0;
        if (Stricmp((STRPTR)e, (STRPTR)cur)) {
            size_t l = strlen(e);
            if (l > 29) l = 29;
            memcpy(t + 16, e, l);
            t[16 + l] = 0;
            p->st.changed = 1;
        }
    }
#endif
    (void)h; (void)o; (void)args;
    pq_later(1);
    return 0;
}
HOOKDEF(driver_hook, driver_func);

/* the file keeps the device's name, the editor shows DEVS:<name>.device */
static void dev_shown(void)
{
    char t[80];
    const char *v = value_get(dev_b);
    if (!*v) t[0] = 0;
    else if (strchr(v, ':') || strstr(v, ".device")) snprintf(t, sizeof(t), "%s", v);
    else snprintf(t, sizeof(t), "DEVS:%s.device", v);
    nnset(dev_str, MUIA_String_Contents, (ULONG)t);
}

static void dev_from_field(void)          /* the name the file keeps, from the field */
{
    char *s = NULL, t[80], *d;
    size_t n;
    get(dev_str, MUIA_String_Contents, &s);
    snprintf(t, sizeof(t), "%s", s ? s : "");
    d = t;
    if (!Strnicmp((STRPTR)d, (STRPTR)"DEVS:", 5) && !strchr(d + 5, '/')) d += 5;
    n = strlen(d);
    if (n >= 7 && !Stricmp((STRPTR)(d + n - 7), (STRPTR)".device")) d[n - 7] = 0;
    d[31] = 0;                               /* 32 bytes, terminated (bug 6 of the original not copied) */
    value_set(dev_b, d);
}

HOOK(dev_func)                       /* typed or chosen: back to the name the file keeps */
{
    LONG on = 0;
    (void)h; (void)o; (void)args;
    get(custom_chk, MUIA_Selected, &on);
    if (on) dev_from_field();
    return 0;
}
HOOKDEF(dev_hook, dev_func);

static UBYTE acc_pat[40];
HOOK(devfile_func)                   /* the button left of the device: the file requester */
{
    struct FileRequester *fr;
    (void)h; (void)o; (void)args;
    ParsePatternNoCase((STRPTR)"#?.device", acc_pat, sizeof(acc_pat));
    fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)TR(8015, "Select Device"),
        ASLFR_InitialDrawer, (ULONG)"DEVS:", ASLFR_InitialPattern, (ULONG)"#?.device", ASLFR_AcceptPattern,
        (ULONG)acc_pat, ASLFR_RejectIcons, TRUE, TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE) && fr->fr_File[0])
        set(dev_str, MUIA_String_Contents, (ULONG)fr->fr_File);     /* the file only (GETFILE_File) */
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(devfile_hook, devfile_func);

static LONG cmp_func(register struct Hook *h __asm("a0"), register char *b __asm("a2"), register char *a __asm("a1"))
{
    (void)h;
    return Stricmp((STRPTR)a, (STRPTR)b);
}
static struct Hook cmp_hook = { { NULL, NULL }, (APTR)cmp_func, NULL, NULL };

/* PRINTERS: (every directory of the assign), files but icons, sorted without case, duplicates kept (0x3944) */
static void drivers_fill(Object *lst)
{
    struct DevProc *dp = NULL;
    UBYTE pat[40];
    ParsePatternNoCase((STRPTR)"~(#?.info)", pat, sizeof(pat));
    set(lst, MUIA_List_CompareHook, (ULONG)&cmp_hook);
    DoMethod(lst, MUIM_List_Clear);
    while ((dp = GetDeviceProc((STRPTR)"PRINTERS:", dp)) != NULL) {
        struct ExAllControl *eac;
        UBYTE *buf;
        BPTR old;
        if (!dp->dvp_Lock) continue;
        if (!(eac = (struct ExAllControl *)AllocDosObject(DOS_EXALLCONTROL, NULL))) break;
        if (!(buf = AllocVec(2048, MEMF_ANY))) { FreeDosObject(DOS_EXALLCONTROL, eac); break; }
        old = CurrentDir(dp->dvp_Lock);
        {
            BPTR l = Lock((STRPTR)"", SHARED_LOCK);
            CurrentDir(old);
            if (l) {
                int more;
                eac->eac_LastKey = 0;
                do {
                    struct ExAllData *ed;
                    more = ExAll(l, (struct ExAllData *)buf, 2048, ED_TYPE, eac);
                    if (!more && IoErr() != ERROR_NO_MORE_ENTRIES) break;
                    if (!eac->eac_Entries) continue;
                    for (ed = (struct ExAllData *)buf; ed; ed = ed->ed_Next)
                        if (ed->ed_Type < 0 && MatchPatternNoCase(pat, ed->ed_Name))
                            DoMethod(lst, MUIM_List_InsertSingle, (ULONG)ed->ed_Name, MUIV_List_Insert_Sorted);
                } while (more);
                UnLock(l);
            }
        }
        FreeVec(buf);
        FreeDosObject(DOS_EXALLCONTROL, eac);
    }
    if (dp) FreeDeviceProc(dp);
}

/* Left Edge always in mm (metric locale) or 1/10 inch (0x4af2, 0x5654); Width, Height so in Bounded/Absolute,
 * raw with no label in Ignore/Pixels/Multiply (0x4cf0) (0x2242 shows, 0x2286 stores; 2.54 per 1/10 inch,
 * user 11-23) */
enum { L_EDGE, L_W, L_H, NL };
static const char *const lkey[NL] = { "LeftEdge", "LimitWidth", "LimitHeight" };
static Object *lstr[NL], *llab[NL], *cent_chk, *shade_cyc, *rgb_chk[3], *dith_cyc, *smooth_chk, *lim_cyc,
              *lm_str, *rm_str;
static LONG raw_get(const char *key)
{
    const Key *k = key_find(ppg->m, key);
    s32 v = 0;
    if (k) key_raw_get(&ppg->st, k, &v);
    return v;
}

static void raw_set(const char *key, LONG v)
{
    const Key *k = key_find(ppg->m, key);
    if (k) { key_raw_set(&ppg->st, k, v); ppg->st.changed = 1; }
}

static LONG cyc(Object *c)
{
    LONG v = 0;
    if (c) get(c, MUIA_Cycle_Active, &v);
    return v;
}

static int lim_dim(int i)                    /* the field is a length */
{
    LONG t = cyc(lim_cyc);                   /* the cycle's order is the file's (Ignore ... Multiply) */
    return i == L_EDGE || t == 1 || t == 2;
}
#define lim_mm(i) (metric && lim_dim(i))

static void limits_show(void)
{
    int i;
    const char *unit = metric ? TR(8091, "mm") : TR(8090, "inches/10");
    for (i = 0; i < NL; i++) {
        char b[12];
        LONG v = raw_get(lkey[i]);
        if (lim_mm(i)) v = (v * 254 + 50) / 100;
        snprintf(b, sizeof(b), "%ld", (long)v);
        nnset(lstr[i], MUIA_String_Contents, (ULONG)b);
        set(llab[i], MUIA_Text_Contents, (ULONG)(lim_dim(i) ? unit : ""));
    }
}

HOOK(lim_entry_func)                      /* a value typed: 0..9999 shown, stored in its field's range */
{
    int i = (int)args[0];
    char *t = NULL;
    LONG v;
    (void)h; (void)o;
    get(lstr[i], MUIA_String_Contents, &t);
    v = t ? atol(t) : 0;
    if (v < 0) v = 0;
    if (v > 9999) v = 9999;
    if (lim_mm(i)) v = (v * 100 + 127) / 254;
    if (i == L_EDGE && v > 255) v = 255;  /* a UBYTE (the original wraps, bug 4) */
    raw_set(lkey[i], v);
    limits_show();
    pq_later(0);                             /* the settings preview follows (0x5654, 0x5a0c, 0x5a76) */
    return 0;
}
HOOKDEF(lim_entry_hook, lim_entry_func);

/* the ghosting of Printer's full refresh (0x4374), applied after every change (its single-gadget handlers
 * use reduced rules, bug 10) */
static Object *port_cyc, *scal_cyc, *img_cyc, *asp_cyc, *dens_sl, *thr_sl;
static int dith_named;
static int pq_nogfx(void);
static int pq_noio(void);
static int pq_nocc(void);
static void ghosts(void)
{
    int nogfx = pq_nogfx(), noio = pq_noio(), nocc = pq_nocc(), i;
    LONG cust = 0, cen = 0;
    Object *g[] = { dens_sl, dith_cyc, scal_cyc, img_cyc, asp_cyc, shade_cyc, thr_sl, cent_chk, lim_cyc };
    get(custom_chk, MUIA_Selected, &cust);
    set(port_cyc, MUIA_Disabled, noio);
    set(custom_chk, MUIA_Disabled, noio);
    set(dev_str, MUIA_Disabled, !cust || noio);
    set(dev_btn, MUIA_Disabled, !cust || noio);
    set(unit_str, MUIA_Disabled, !cust || noio);
    for (i = 0; i < (int)SIZEOF(g); i++) if (g[i]) set(g[i], MUIA_Disabled, nogfx);
    get(cent_chk, MUIA_Selected, &cen);
    set(lstr[L_EDGE], MUIA_Disabled, cen || nogfx);
    set(smooth_chk, MUIA_Disabled, nogfx || (!dith_named && cyc(dith_cyc) == 2));   /* Floyd-Steinberg */
    for (i = 0; i < 3; i++) set(rgb_chk[i], MUIA_Disabled, cyc(shade_cyc) != 3 || nogfx || nocc);   /* shown 3 = Color */
    set(lstr[L_W], MUIA_Disabled, cyc(lim_cyc) == 0 || nogfx);
    set(lstr[L_H], MUIA_Disabled, cyc(lim_cyc) == 0 || nogfx);
}

HOOK(ghost_func)
{
    (void)h; (void)o;
    ghosts();
    if (args[0]) limits_show();              /* the Limits type: labels and units follow */
    return 0;
}
HOOKDEF(ghost_hook, ghost_func);

/* margins: Left at most Right-1, Right at least Left+1 (0x528c, 0x52da) */
HOOK(margin_func)
{
    int left = (int)args[0];
    char *t = NULL, b[8];
    LONG l, r;
    (void)h; (void)o;
    get(lm_str, MUIA_String_Contents, &t); l = t ? atol(t) : 1;
    get(rm_str, MUIA_String_Contents, &t); r = t ? atol(t) : 2;
    if (left && l > r - 1) { l = r - 1; if (l < 1) l = 1; snprintf(b, sizeof(b), "%ld", (long)l); set(lm_str, MUIA_String_Contents, (ULONG)b); }
    if (!left && r < l + 1) { r = l + 1; if (r > 999) r = 999; snprintf(b, sizeof(b), "%ld", (long)r); set(rm_str, MUIA_String_Contents, (ULONG)b); }
    return 0;
}
HOOKDEF(margin_hook, margin_func);

/* ---- the driver, asked through printer.device as Printer asks it (spec "Device query", 0x2430) ---- */
static struct MsgPort *pq_port;
static struct IOStdReq *pq_io;              /* a struct IODRPReq (62 bytes), open while the page lives */
static UBYTE pq_txt[64], pq_unt[56], pq_dev[52], pq_gfx[38];   /* the shown unit: the device reads them */
static int pq_ext;                          /* ps_Version >= 44 and PPCB_EXTENDED */

static void pq_close(void)                  /* 0x23ba */
{
    if (pq_io) {
        CloseDevice((struct IORequest *)pq_io);
        DeleteIORequest((struct IORequest *)pq_io);
        pq_io = NULL;
    }
    if (pq_port) { DeleteMsgPort(pq_port); pq_port = NULL; }
    pq_pd = NULL;
    pq_ped = NULL;
    pq_ext = 0;
}

/* the four chunks of the shown unit as the gadgets show them (a value being typed may be invalid: skipped) */
static void pq_fill(Page *p)
{
    ModState t;
    u32 n;
    int i;
    u8 *d;
    if (!st_dup(&t, &p->st)) return;
    for (i = 0; i < p->nb; i++) {
        char g[400], err[80];
        Bind *b = &p->b[i];
        if (!b->k || b->ad == AD_FONT) continue;
        bind_text(b, g, sizeof(g));
        key_set(&t, b->k, g, err, sizeof(err));
    }
    if ((d = pf_find(&t.pf, &ch[CH_PTXT], &n)) && n == 64) memcpy(pq_txt, d, 64);
    if ((d = pf_find(&t.pf, &ch[CH_PUNT], &n)) && n == 56) memcpy(pq_unt, d, 56);
    if ((d = pf_find(&t.pf, &ch[CH_PDEV], &n)) && n == 52) memcpy(pq_dev, d, 52);
    if ((d = pf_find(&t.pf, &ch[CH_PGFX], &n)) && n == 38) memcpy(pq_gfx, d, 38);
    st_drop(&t);
}

/* OpenDevice("printer.device", -1) with the unit's own preferences, then a dump that prints nothing to load
 * the driver; a failure asks 8099 with Retry|Cancel (0x25ca) */
static void pq_open(Page *p)
{
    pq_fill(p);
    for (;;) {
        pq_close();
        if ((pq_port = CreateMsgPort()) != NULL &&
            (pq_io = (struct IOStdReq *)CreateIORequest(pq_port, sizeof(struct IODRPReq))) != NULL) {
            pq_io->io_Actual = (ULONG)pq_txt;
            pq_io->io_Length = (ULONG)pq_unt;
            pq_io->io_Data = pq_dev;
            pq_io->io_Offset = (ULONG)pq_gfx;
            if (!OpenDevice((STRPTR)"printer.device", (ULONG)-1, (struct IORequest *)pq_io, 0)) {
                struct IODRPReq *r = (struct IODRPReq *)pq_io;
                const struct PrinterSegment *ps;
                r->io_Command = PRD_DUMPRPORT;
                r->io_Flags = 0;
                r->io_RastPort = NULL;
                r->io_ColorMap = NULL;
                r->io_Modes = 0;
                r->io_SrcX = r->io_SrcY = 0;
                r->io_SrcWidth = r->io_SrcHeight = 1;
                r->io_DestCols = r->io_DestRows = 0;
                r->io_Special = SPECIAL_NOPRINT | SPECIAL_FULLCOLS;     /* 0x2004 */
                DoIO((struct IORequest *)r);
                pq_pd = (const UBYTE *)r->io_Device;
                ps = ((const struct PrinterData *)pq_pd)->pd_SegmentData;
                pq_ped = &ps->ps_PED;
                pq_ext = ps->ps_Version >= 44 && (pq_ped->ped_PrinterClass & (1 << PPCB_EXTENDED));
                /* as Printer does after the dump (0x2570): the device's PrintXOffset and CENTER_IMAGE cleared */
                ((struct PrinterData *)pq_pd)->pd_Preferences.PrintXOffset = 0;
                ((struct PrinterData *)pq_pd)->pd_Preferences.PrintFlags &= ~CENTER_IMAGE;
                return;
            }
            DeleteIORequest((struct IORequest *)pq_io);
            pq_io = NULL;
        }
        if (pq_port) { DeleteMsgPort(pq_port); pq_port = NULL; }
        /* (the original retries without asking when the port or request cannot be made: an endless loop) */
        if (!MUI_Request(app, win, 0, (STRPTR)cat_str("Sys/prefs.catalog", 1, "Program Error"),
                         (STRPTR)cat_str("Sys/prefs.catalog", 29, "Retry|Cancel"), (STRPTR)"%s",
                         (ULONG)TR(8099, "Failed to open printer device."))) return;
    }
}

static int pq_nogfx(void) { return pq_ped && !(pq_ped->ped_PrinterClass & PPCF_GFX); }
static ULONG pq_tag(Tag t, ULONG def) { return pq_ped && pq_ext ? GetTagData(t, def, pq_ped->ped_TagList) : def; }
static int pq_noio(void) { return pq_ext && pq_tag(PRTA_NoIO, 0); }
static int pq_nocc(void) { return pq_ext && !pq_tag(PRTA_ColorCorrect, 1); }
static STRPTR *pq_names(Tag t) { return pq_ped && pq_ext ? (STRPTR *)GetTagData(t, 0, pq_ped->ped_TagList) : NULL; }

static UWORD pw16(const UBYTE *b, int o) { return (UWORD)(b[o] << 8 | b[o + 1]); }

/* the page geometry in 1/100 inch (0x3ce2): paper, borders, graphics printable area, text area */
static struct {
    LONG pw, ph;                    /* paper */
    int borders;
    LONG lb, tb;                    /* left, top border */
    LONG prw, prh;                  /* graphics printable area */
    LONG mx, my;                    /* its dots (ped_MaxX/YDots, or DPI x paper) */
    int gfx;
    LONG tx, ty, tw, th;            /* text area */
    int text;
} geo;

static void geom_compute(void)
{
    UWORD f = pw16(pq_txt, 50);
    memset(&geo, 0, sizeof(geo));
    if (f < SIZEOF(paper_hi)) { geo.pw = paper_hi[f][0]; geo.ph = paper_hi[f][1]; }   /* bug 9: index checked */
    if (!pq_ped) return;
    if (!pq_nogfx()) {
        struct TagItem *ti;
        ULONG mx, my;
        UWORD xd = pq_ped->ped_XDotsInch, yd = pq_ped->ped_YDotsInch;
        if (pq_ext && (ti = FindTagItem(PRTA_TopBorder, pq_ped->ped_TagList)) != NULL) { geo.tb = ti->ti_Data / 10; geo.borders = 1; }
        if (pq_ext && (ti = FindTagItem(PRTA_LeftBorder, pq_ped->ped_TagList)) != NULL) { geo.lb = ti->ti_Data / 10; geo.borders = 1; }
        mx = pq_ped->ped_MaxXDots;
        if (!mx) mx = (ULONG)xd * geo.pw / 100;
        my = pq_ped->ped_MaxYDots;
        if (!my) my = (ULONG)yd * geo.ph / 100;
        geo.mx = (LONG)mx;
        geo.my = (LONG)my;
        geo.prw = xd ? (LONG)(mx * 100 / xd) : 0;        /* (the original divides by a zero DPI) */
        geo.prh = yd ? (LONG)(my * 100 / yd) : 0;
        geo.gfx = 1;
    }
    {
        LONG l = pw16(pq_txt, 58), r = pw16(pq_txt, 60);
        static const int cpi[3] = { 10, 12, 15 };
        UWORD pitch = pw16(pq_txt, 54), sp = pw16(pq_txt, 56);
        geo.tw = (r - l + 1) * 100;
        geo.tx = (l - 1) * 100;
        geo.th = (LONG)pw16(pq_txt, 52) * 100;
        if (pitch < 3) { geo.tw /= cpi[pitch]; geo.tx /= cpi[pitch]; }
        if (sp == 0) geo.th /= 6;
        else if (sp == 1) geo.th /= 8;
        geo.tx += geo.lb;
        geo.ty = geo.tb;
        geo.text = 1;
    }
}

/* the page preview and its two legend boxes (hook 0x272a) */
static struct MUI_CustomClass *prev_mcc;
struct PrevData {
    int kind;                       /* 0 page, 1 text legend, 2 gfx legend, 3 settings preview */
    struct ColorMap *cm;            /* 3: the pens of the two pictures, held until the next drawing */
    LONG pen[2][256];
    int npen[2];
};
#define PREVA_Kind (TAG_USER | 0x41508001)

static void dotted(struct RastPort *rp, int on)
{
    rp->LinePtrn = on ? 0x5555 : 0xffff;
    rp->Flags |= FRST_DOT;
    rp->linpatcnt = 15;
}

static void outline(struct RastPort *rp, LONG x, LONG y, LONG w, LONG h)
{
    Move(rp, x, y);
    Draw(rp, x + w, y);
    Draw(rp, x + w, y + h);
    Draw(rp, x, y + h);
    Draw(rp, x, y);
}

static void page_draw(Object *obj)
{
    struct RastPort *rp = _rp(obj);
    UWORD *pen = _dri(obj)->dri_Pens;
    LONG x = _mleft(obj), y = _mtop(obj), aw = _mwidth(obj) - 10, ah = _mheight(obj) - 10;
    LONG rx = 1, ry = 1, pw, ph, num, den, px, py;
    LONG lb, tb, prw, prh, tx, ty, tw, th;
    ULONG id = GetVPModeID(&_screen(obj)->ViewPort);
    struct DisplayInfo di;
    if (id != (ULONG)INVALID_ID && GetDisplayInfoData(NULL, (UBYTE *)&di, sizeof(di), DTAG_DISP, id)) {
        rx = di.Resolution.x;
        ry = di.Resolution.y;
    }
    if (!geo.pw || !geo.ph || rx <= 0 || ry <= 0) return;
    /* the monitor's aspect on every height (the original leaves the text area's out) */
    ph = geo.ph * rx / ry;
    tb = geo.tb * rx / ry; prh = geo.prh * rx / ry; ty = geo.ty * rx / ry; th = geo.th * rx / ry;
    lb = geo.lb; prw = geo.prw; tx = geo.tx; tw = geo.tw;
    if (!ph) return;
    /* fitted to the height, else to the width */
    pw = geo.pw * ah / ph; num = ah; den = ph;
    if (aw < pw) { pw = aw; num = aw; den = geo.pw; }
    ph = ph * num / den;
    if (ah < ph) return;
    lb = lb * num / den; tb = tb * num / den; prw = prw * num / den; prh = prh * num / den;
    tx = tx * num / den; ty = ty * num / den; tw = tw * num / den; th = th * num / den;
    px = x + (aw - pw) / 2;
    py = y + (ah - ph) / 2;
    SetAPen(rp, pen[SHINEPEN]);
    SetDrMd(rp, JAM1);
    if (pen[SHADOWPEN] == pen[SHINEPEN]) {
        dotted(rp, 1);
        outline(rp, px, py, pw - 1, ph - 1);
        dotted(rp, 0);
    } else RectFill(rp, px, py, px + pw - 1, py + ph - 1);
    if (geo.gfx) {
        if (lb + prw >= pw + 10) prw = pw - (lb - 10) - 1;
        if (tb + prh >= ph + 10) prh = ph - (tb - 10) - 1;
        SetAPen(rp, pen[SHADOWPEN]);
        outline(rp, px + lb, py + tb, prw, prh);
    }
    if (geo.text) {
        if (tx + tw >= pw + 10) tw = pw - (tx - 10) - 1;
        if (ty + th >= ph + 10) th = ph - (ty - 10) - 1;
        SetAPen(rp, pen[FILLPEN]);
        if (pen[SHADOWPEN] == pen[FILLPEN]) dotted(rp, 1);
        outline(rp, px + tx, py + ty, tw, th);
        dotted(rp, 0);
    }
}

/* ---- the settings preview (the subprocess "Nicole", 0x2ca0; its values from 0x42a0) ----
 * Printer's sample picture is a penmap image of its GUI resource: object 4 (84 x 124, 256 colours) on a screen
 * deeper than 5 planes, else object 5 (38 x 37, 8 colours); each is UWORD width, height, the pens, then the
 * palette (ULONG count, count x R, G, B 32-bit). UniPrefs draws its own two in that layout (printer_art.h, from
 * tools/printer_art.py): nothing is read from the installed editor. */
#include "printer_art.h"
static const u8 *const nic_data[2] = { prt_art_big, prt_art_small };
static const u32 nic_pal[2] = { 4 + 84 * 124, 4 + 38 * 37 };
static u8 *nic_rot[2];                      /* the picture turned for Vertical (0x3008) */
static ULONG nic_pal32[1 + 3 * 256];

static void nic_free(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (nic_rot[i]) free(nic_rot[i]);
        nic_rot[i] = NULL;
    }
}

static void nic_pens_free(struct PrevData *d, int which)
{
    int i;
    for (i = 0; i < d->npen[which]; i++) if (d->pen[which][i] >= 0) ReleasePen(d->cm, d->pen[which][i]);
    d->npen[which] = 0;
}

/* a penmap drawn at tw x th (penmap.image: its pens from the screen, the pixels scaled to the size set) */
static void nic_draw(struct PrevData *d, int which, struct RastPort *rp, const u8 *img, const ULONG *pal,
                     LONG x, LONG y, LONG tw, LONG th)
{
    LONG sw = img[0] << 8 | img[1], sh = img[2] << 8 | img[3], n = (LONG)pal[0], i, cx, cy;
    UBYTE *buf;
    if (tw <= 0 || th <= 0 || sw <= 0 || sh <= 0) return;
    if (n > 256) n = 256;
    nic_pens_free(d, which);
    for (i = 0; i < n; i++)
        d->pen[which][i] = ObtainBestPen(d->cm, pal[1 + 3 * i], pal[2 + 3 * i], pal[3 + 3 * i],
                                         OBP_Precision, PRECISION_IMAGE, TAG_DONE);
    d->npen[which] = n;
    if (!(buf = AllocVec(tw * th, MEMF_ANY))) return;
    for (cy = 0; cy < th; cy++)
        for (cx = 0; cx < tw; cx++) {
            int c = img[4 + (cy * sh / th) * sw + cx * sw / tw];
            LONG pn = c < n ? d->pen[which][c] : -1;
            buf[cy * tw + cx] = (UBYTE)(pn >= 0 ? pn : 1);
        }
    WriteChunkyPixels(rp, x, y, x + tw - 1, y + th - 1, buf, tw);
    FreeVec(buf);
}

static void nic_paint(Object *obj, struct PrevData *d)
{
    static const UBYTE shade_mode[4] = { 2, 1, 0, 1 };      /* data 0x43c: B&W, grey, colour, grey */
    struct RastPort *rp = _rp(obj);
    struct DrawInfo *dri = _dri(obj);
    UWORD *pen = dri->dri_Pens;
    LONG x = _mleft(obj), y = _mtop(obj), w = _mwidth(obj), h = _mheight(obj);
    LONG rx = 1, ry = 1, disp_h, rw, rh, d5, d6, bw, bh, srcw, srch, d7, r7, px, X, top, mid, k;
    ULONG id = GetVPModeID(&_screen(obj)->ViewPort);
    struct DisplayInfo di;
    struct IODRPReq *r = (struct IODRPReq *)pq_io;
    int which = dri->dri_Depth > 5 ? 0 : 1, vert = pw16(pq_gfx, 16) != 0, mode, neg = pw16(pq_gfx, 20) != 0;
    const u8 *img, *src;
    ULONG n, i;
    UWORD sh = pw16(pq_gfx, 18);
    if (!r || !geo.pw || !geo.ph) return;     /* (0x2e7a) */
    if (id != (ULONG)INVALID_ID && GetDisplayInfoData(NULL, (UBYTE *)&di, sizeof(di), DTAG_DISP, id)) {
        rx = di.Resolution.x;
        ry = di.Resolution.y;
    }
    if (rx <= 0 || ry <= 0) return;
    img = nic_data[which];
    n = (ULONG)img[nic_pal[which]] << 24 | (ULONG)img[nic_pal[which] + 1] << 16 |
        (ULONG)img[nic_pal[which] + 2] << 8 | img[nic_pal[which] + 3];
    if (n > 256) n = 256;
    disp_h = rx * 124 / (3 * ry);             /* the picture shown 28 wide (0x2f64) */
    src = img;
    rw = 28; rh = disp_h;
    if (vert) {                                /* turned a quarter clockwise (0x3008) */
        LONG sw = img[0] << 8 | img[1], shh = img[2] << 8 | img[3], cx, cy;
        if (!nic_rot[which] && (nic_rot[which] = malloc(4 + sw * shh)) != NULL) {
            u8 *o = nic_rot[which];
            o[0] = shh >> 8; o[1] = shh; o[2] = sw >> 8; o[3] = sw;
            for (cx = 0; cx < sw; cx++)
                for (cy = 0; cy < shh; cy++) o[4 + cx * shh + cy] = img[4 + (shh - 1 - cy) * sw + cx];
        }
        if (!nic_rot[which]) return;
        src = nic_rot[which];
        rw = disp_h; rh = 28;
    }
    /* the palette as printed: grey (mean of R, G, B), B&W by the threshold, Negative inverts (0x313e) */
    nic_pal32[0] = n;
    for (i = 0; i < 3 * n; i++) {
        const u8 *q = img + nic_pal[which] + 4 + 4 * i;
        nic_pal32[1 + i] = (ULONG)q[0] << 24 | (ULONG)q[1] << 16 | (ULONG)q[2] << 8 | q[3];
    }
    mode = sh < 4 ? shade_mode[sh] : 0;
    for (i = 0; i < n; i++) {
        ULONG *c = &nic_pal32[1 + 3 * i];
        if (mode) {
            ULONG g = (((c[0] >> 8) + (c[1] >> 8) + (c[2] >> 8)) / 3) << 8;
            if (mode == 2) g = ((ULONG)pw16(pq_gfx, 22) << 28) > g ? 0 : 0xffffffffUL;
            c[0] = c[1] = c[2] = g;
        }
        if (neg) { c[0] ^= 0xffffffffUL; c[1] ^= 0xffffffffUL; c[2] ^= 0xffffffffUL; }
    }
    if (w < 28 + 56) return;                   /* (0x3260) */
    if (geo.gfx) { bw = geo.prw; bh = geo.prh * rx / ry; }
    else { bw = geo.pw; bh = geo.ph * rx / ry; }
    if (!bw || !bh) return;
    d6 = h;                                    /* the paper fitted right of the picture and the arrow */
    d5 = bw * d6 / bh;
    if (w - 52 < d5) { d5 = w - 52; d6 = d5 * bh / bw; }
    if (h < d6 || !d5 || !d6) return;
    if (!geo.mx || !geo.my) return;
    srcw = rw * geo.mx / d5;                   /* the picture's size in printer dots (0x32d8) */
    srch = rh * geo.my / d6;
    if (!srcw || !srch) return;
    {   /* the driver tells what it would print: a dump that prints nothing (0x3314) */
        r->io_Command = PRD_DUMPRPORT;
        r->io_Flags = 0;
        r->io_RastPort = NULL;
        r->io_ColorMap = NULL;
        r->io_Modes = 0;
        r->io_SrcX = r->io_SrcY = 0;
        r->io_SrcWidth = (UWORD)srcw;
        r->io_SrcHeight = (UWORD)srch;
        r->io_DestCols = r->io_DestRows = 0;
        r->io_Special = SPECIAL_NOPRINT;
        if (DoIO((struct IORequest *)r)) return;
    }
    d7 = d5 * r->io_DestCols / geo.mx;
    if (d7 > d5) d7 = d5;
    r7 = d6 * r->io_DestRows / geo.my;
    if (r7 > d6) r7 = d6;
    d->cm = _screen(obj)->ViewPort.ColorMap;
    px = x + (w - (52 + d5)) / 2;              /* the colour picture, as it is (0x3496) */
    {
        static ULONG op[1 + 3 * 256];      /* (static: not 3 KB on the stack) */
        op[0] = n;
        for (i = 0; i < 3 * n; i++) {
            const u8 *q = img + nic_pal[which] + 4 + 4 * i;
            op[1 + i] = (ULONG)q[0] << 24 | (ULONG)q[1] << 16 | (ULONG)q[2] << 8 | q[3];
        }
        nic_draw(d, 0, rp, img, op, px, y + (h - disp_h) / 2, 28, disp_h);
    }
    X = px + 52;
    top = y + (h - d6) / 2;
    mid = top + d6 / 2;
    SetAPen(rp, pen[TEXTPEN]);                 /* (the original leaves the pen of the gadget's rastport) */
    SetDrMd(rp, JAM1);
    RectFill(rp, X - 21, mid - 1, X - 9, mid + 2);          /* the arrow (0x3502) */
    for (k = 0; k < 5; k++) RectFill(rp, X - 8 + k, mid - 4 + k, X - 8 + k, mid + 5 - k);
    SetAPen(rp, pen[SHINEPEN]);                /* the paper (0x359e) */
    if (pen[SHADOWPEN] == pen[SHINEPEN]) {
        Move(rp, X, top);
        Draw(rp, X + d5 - 1, top);
        Draw(rp, X + d5 - 1, top + d6 - 1);
        Draw(rp, X, top + d6 - 1);
        Draw(rp, X, top);
    } else RectFill(rp, X, top, X + d5 - 1, top + d6 - 1);
    if (d7 > 0 && r7 > 0) {                    /* the picture as printed: centred, or at the left edge (0x3646) */
        LONG off;
        if (pq_gfx[29] & 1) off = (d5 - d7) / 2;
        else {
            off = d5 * 10 * pq_gfx[36] / bw;
            if (off + d7 > d5) off = d5 - d7;
        }
        nic_draw(d, 1, rp, src, nic_pal32, X + off, top, d7, r7);
    }
}

static ULONG prev_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                           register Msg msg __asm("a1"))
{
    switch (msg->MethodID) {
    case OM_NEW: {
        Object *o = (Object *)DoSuperMethodA(cl, obj, msg);
        if (o) ((struct PrevData *)INST_DATA(cl, o))->kind =
            (int)GetTagData(PREVA_Kind, 0, ((struct opSet *)msg)->ops_AttrList);
        return (ULONG)o;
    }
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        int k = ((struct PrevData *)INST_DATA(cl, obj))->kind;
        DoSuperMethodA(cl, obj, msg);
        if (k == 3) {                        /* the picture, the arrow and a paper beside: 84 wide at least */
            m->MinMaxInfo->MinWidth += 84; m->MinMaxInfo->DefWidth += 160; m->MinMaxInfo->MaxWidth += MUI_MAXMAX;
            m->MinMaxInfo->MinHeight += 44; m->MinMaxInfo->DefHeight += 80; m->MinMaxInfo->MaxHeight += MUI_MAXMAX;
        } else if (k) {                      /* a 16 x 16 box */
            m->MinMaxInfo->MinWidth += 16; m->MinMaxInfo->DefWidth += 16; m->MinMaxInfo->MaxWidth += 16;
            m->MinMaxInfo->MinHeight += 16; m->MinMaxInfo->DefHeight += 16; m->MinMaxInfo->MaxHeight += 16;
        } else {
            m->MinMaxInfo->MinWidth += 60; m->MinMaxInfo->DefWidth += 100; m->MinMaxInfo->MaxWidth += MUI_MAXMAX;
            m->MinMaxInfo->MinHeight += 80; m->MinMaxInfo->DefHeight += 130; m->MinMaxInfo->MaxHeight += MUI_MAXMAX;
        }
        return 0;
    }
    case MUIM_Draw: {
        int k = ((struct PrevData *)INST_DATA(cl, obj))->kind;
        DoSuperMethodA(cl, obj, msg);
        if (!(((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT)) return 0;
        if (k == 3) nic_paint(obj, (struct PrevData *)INST_DATA(cl, obj));
        else if (k) {
            struct RastPort *rp = _rp(obj);
            SetAPen(rp, _dri(obj)->dri_Pens[k == 1 ? FILLPEN : SHADOWPEN]);
            SetDrMd(rp, JAM1);
            outline(rp, _mleft(obj), _mtop(obj), _mwidth(obj) - 1, _mheight(obj) - 1);
        } else page_draw(obj);
        return 0;
    }
    case MUIM_Cleanup: {
        struct PrevData *d = INST_DATA(cl, obj);
        if (d->kind == 3) { nic_pens_free(d, 0); nic_pens_free(d, 1); }
        break;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

static Object *nic_obj;
static Object *prev_obj, *res_txt, *densinfo_txt, *top_txt, *left_txt, *area_txt;
static char res_s[60], densinfo_s[80], top_s[40], left_s[40], area_s[60];

/* a border in 1/100 inch: 8094 mm, or 8095 in inches to the tenth (the original shows tenths as inches,
 * bug 2) */
static void border_text(char *buf, int len, LONG v)
{
    LONG a[1];
    if (metric) {
        a[0] = (v * 254 + 500) / 1000;
        fmt_loc(buf, len, TR(8094, "%ld mm"), a);
    } else {
        char fmt[40], num[16], *q;
        snprintf(fmt, sizeof(fmt), "%s", TR(8095, "%ld inches"));
        snprintf(num, sizeof(num), "%ld%c%ld", (long)(v / 100), decpt, (long)((v / 10) % 10));
        if ((q = strstr(fmt, "%ld")) != NULL) {
            char tail[40];
            snprintf(tail, sizeof(tail), "%s", q + 3);
            *q = 0;
            snprintf(buf, len, "%s%s%s", fmt, num, tail);
        } else snprintf(buf, len, "%s", fmt);
    }
}

/* the cycle's labels changed in place: MUI 3.8 shows entry 0 after new entries, the active one set back */
static void cyc_entries(Object *c, const char **e, int n)
{
    LONG a = 0;
    if (!c) return;
    get(c, MUIA_Cycle_Active, &a);
    nnset(c, MUIA_Cycle_Entries, (ULONG)e);
    nnset(c, MUIA_Cycle_Active, (a + 1) % n);
    nnset(c, MUIA_Cycle_Active, a);
}

static const char *dith_drv[4], *shade_drv[5];
static int shade_named;

static void names_show(void)               /* dithering and shade names from the driver (0x4888, 0x49d0) */
{
    STRPTR *d = pq_names(PRTA_DitherNames), *s = pq_names(PRTA_ShadingNames);
    int i;
    if (d) { for (i = 0; i < 3; i++) dith_drv[i] = d[i] ? (const char *)d[i] : ""; dith_drv[3] = NULL; }
    if (d || dith_named) cyc_entries(dith_cyc, d ? dith_drv : (const char **)dither_lab, 3);
    dith_named = d != NULL;
    if (s) {                                 /* the shown order: name 0, 1, 3, 2 */
        shade_drv[0] = s[0] ? (const char *)s[0] : ""; shade_drv[1] = s[1] ? (const char *)s[1] : "";
        shade_drv[2] = s[3] ? (const char *)s[3] : ""; shade_drv[3] = s[2] ? (const char *)s[2] : "";
        shade_drv[4] = NULL;
    }
    if (s || shade_named) cyc_entries(shade_cyc, s ? shade_drv : (const char **)shade_lab, 4);
    shade_named = s != NULL;
}

/* what the driver tells: name, icon, resolution, density text, borders, printable area, preview */
static void info_show(void)
{
    int gfx = pq_ped && !pq_nogfx();
    LONG a[2];
    geom_compute();
    res_s[0] = 0;
    if (gfx) {                               /* 0x3bb8 */
        a[0] = pq_ped->ped_XDotsInch;
        a[1] = pq_ped->ped_YDotsInch;
        fmt_loc(res_s, sizeof(res_s), TR(8098, "%ld DPI \327 %ld DPI"), a);
    }
    set(res_txt, MUIA_Text_Contents, (ULONG)res_s);
    densinfo_s[0] = 0;
    if (gfx && pq_ext) {
        STRPTR *di = pq_names(PRTA_DensityInfo);
        if (di && di[pq_gfx[30]]) snprintf(densinfo_s, sizeof(densinfo_s), "%s", (char *)di[pq_gfx[30]]);
    }
    set(densinfo_txt, MUIA_Text_Contents, (ULONG)densinfo_s);
    top_s[0] = left_s[0] = area_s[0] = 0;
    if (geo.borders) {
        border_text(top_s, sizeof(top_s), geo.tb);
        border_text(left_s, sizeof(left_s), geo.lb);
    }
    if (gfx && geo.prw && geo.prh) size_text(area_s, sizeof(area_s), geo.prw, geo.prh);
    set(top_txt, MUIA_Text_Contents, (ULONG)top_s);
    set(left_txt, MUIA_Text_Contents, (ULONG)left_s);
    set(area_txt, MUIA_Text_Contents, (ULONG)area_s);
    if (prev_obj) MUI_Redraw(prev_obj, MADF_DRAWOBJECT);
    if (nic_obj) MUI_Redraw(nic_obj, MADF_DRAWOBJECT);
}

static void ghosts(void);
static void driver_shown(void);

/* the device asked again, everything it tells shown (driver, unit: 0x4df6) */
static void pq_refresh(Page *p)
{
    pq_open(p);
    driver_shown();
    names_show();
    ghosts();
    info_show();
}

/* asked once the main loop runs again: a page being loaded sets the driver and the density first, then
 * after() runs; every request in between makes one query */
static int pq_want, pq_queued, pq_seen;     /* pq_seen: the page was shown once, the device may be asked */
HOOK(later_func)
{
    int w = pq_want;
    (void)h; (void)o; (void)args;
    pq_queued = 0;
    if (!pq_seen) return 0;                  /* not before the page is first shown (printer_first_shown) */
    pq_want = 0;
    if (!ppg || !w) return 0;
    if (w & 2) pq_refresh(ppg);
    else { pq_open(ppg); ghosts(); info_show(); }
    return 0;
}
HOOKDEF(later_hook, later_func);

static void pq_later(int full)
{
    pq_want |= full ? 2 : 1;
    if (pq_queued) return;
    pq_queued = 1;
    DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 2, MUIM_CallHook, (ULONG)&later_hook);
}

HOOK(requery_func)                           /* page and text settings, density: asked again (0x4e02, 0x4e0e) */
{
    (void)h; (void)o; (void)args;
    pq_later(0);
    return 0;
}
HOOKDEF(requery_hook, requery_func);

HOOK(thr_func)                               /* the threshold: only Black & White shows it (0x55f6) */
{
    (void)h; (void)o; (void)args;
    if (cyc(shade_cyc) == 0) pq_later(0);
    return 0;
}
HOOKDEF(thr_hook, thr_func);

static void requery_on(Object *o, ULONG attr)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&requery_hook);
}

static Object *lim_field(int i)
{
    lstr[i] = int_string(5);                 /* 0..9999 */
    llab[i] = TextObject, MUIA_Text_Contents, "", MUIA_FixWidthTxt, "inches/10", End;
    DoMethod(lstr[i], MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&lim_entry_hook, i);
    return lstr[i];
}

static Object *page(Page *p)
{
    Object *drivers = str_list(), *unitname, *dens, *thr, *fmt, *pg, *ptype_cyc, *pitch_cyc, *spc_cyc, *len_str;
    Object *pop;
    p->wintitle = TR(8000, "Printer Preferences");
    if (!tr_done) {             /* the lists in the catalog's language, once */
        TRL(tabs, tabs_id);
        TRL(port_lab, port_lab_id);
        TRL(ptype_lab, ptype_lab_id);
        TRL(psize_lab, psize_lab_id);
        TRL(pitch_lab, pitch_lab_id);
        TRL(spacing_lab, spacing_lab_id);
        TRL(quality_lab, quality_lab_id);
        TRL(dither_lab, dither_lab_id);
        TRL(scaling_lab, scaling_lab_id);
        TRL(image_lab, image_lab_id);
        TRL(aspect_lab, aspect_lab_id);
        TRL(shade_lab, shade_lab_id);
        TRL(dim_lab, dim_lab_id);
        tr_done = 1;
    }
    custom_chk = MUI_MakeObject(MUIO_Checkmark, NULL);
    dev_str = StringObject, StringFrame, MUIA_String_MaxLen, 80, MUIA_CycleChain, 1, End;
    {
        Object *bdev = dev_btn = PopButton(MUII_PopFile);
        pop = HGroup, MUIA_Group_Spacing, 0, Child, bdev, Child, dev_str, End;
        DoMethod(bdev, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&devfile_hook);
    }
    DoMethod(dev_str, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&dev_hook);
    drv_list = drivers;
    drv_icon = art_new(ART_ICON, TAG_DONE);
    drv_name = TextObject, MUIA_Text_Contents, "", End;
    DoMethod(drivers, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&driver_hook);
    unitname = unitname_str = StringObject, StringFrame, MUIA_String_MaxLen, 29, MUIA_CycleChain, 1, End;   /* 28 characters */
    upage = p;
    if (!uloaded) { units_load(p); gfx_from_printergfx(p); }
    unit_labels(p);
    /* a width for a name of about 20 characters: MUI 3.8 does not lay the chooser out again for a new name */
    unit_cyc = CycleObject, MUIA_Cycle_Entries, (ULONG)ulabp, MUIA_Cycle_Active, cur_unit,
        MUIA_FixWidthTxt, (ULONG)"nnnnnnnnnnnnnnnnnnnn - Unit 9", End;
    p->pending = units_pending;
    dens = dens_sl = slider(1, 7, 0);
    thr = thr_sl = slider(1, 15, 0);
    if (!prev_mcc) prev_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, sizeof(struct PrevData),
                                                    (APTR)prev_dispatch);
    if (!prev_mcc) return NULL;
    prev_obj = NewObject(prev_mcc->mcc_Class, NULL, PREVA_Kind, 0, TAG_DONE);
    res_txt = TextObject, MUIA_Text_Contents, "", End;
    densinfo_txt = TextObject, MUIA_Text_Contents, "", End;
    top_txt = TextObject, MUIA_Text_Contents, "", End;
    left_txt = TextObject, MUIA_Text_Contents, "", End;
    area_txt = TextObject, MUIA_Text_Contents, "", End;
    ppg = p;
    measure_read();
    drivers_fill(drivers);
    lim_field(L_EDGE); lim_field(L_W); lim_field(L_H);
    cent_chk = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, "CenterPicture", cent_chk, AD_CHECK, NULL);
    bind(p, "Driver", drivers, AD_LIST, NULL);
    dev_b = bind(p, "PortDevice", NULL, AD_VALUE, NULL);
    bind(p, "UnitName", unitname, AD_STRING, NULL);
    bind(p, "Density", dens, AD_SLIDER, NULL);
    bind(p, "Threshold", thr, AD_SLIDER, NULL);
    size_obj = TextObject, MUIA_Text_Contents, "", End;
    fmt = cycle(p, "PaperFormat", psize_lab);
    DoMethod(fmt, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&size_hook, MUIV_TriggerValue);
    DoMethod(custom_chk, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&custom_hook, MUIV_TriggerValue);

    pg = VGroup,
        Child, HGroup,
            Child, Label1(TR(8003, "Printer Device Unit:")),
            Child, unit_cyc,
            Child, Label2(TR(8005, "Unit Name:")), Child, unitname,
            End,
        Child, RegisterGroup(tabs),
            /* Printer Type */
            Child, HGroup,
                Child, VGroup, GroupFrameT(TR(8009, "Printer Type")), Child, listview(drivers), End,
                Child, VGroup,
                    Child, drv_icon,
                    Child, ColGroup(2),
                        Child, Label1(TR(8017, "Printer Name:")), Child, drv_name,
                        Child, Label1(TR(8012, "Printer Port:")), Child, port_cyc = cycle(p, "Port", port_lab),
                        Child, HSpace(0), Child, HGroup, Child, custom_chk, Child, LLabel1(TR(8013, "Use custom device")),
                                                       Child, HSpace(0), End,
                        Child, Label2(TR(8014, "Port Device:")), Child, pop,
                        Child, Label2(TR(8016, "Port Unit:")), Child, num_obj(p, "PortUnit", 4, &unit_str),
                        End,
                    Child, VSpace(0),
                    End,
                End,
            /* Page Size & Margins */
            Child, HGroup,
                Child, VGroup,
                    Child, ColGroup(2),
                        Child, Label1(TR(8025, "Paper Type:")), Child, ptype_cyc = cycle(p, "PaperType", ptype_lab),
                        Child, Label1(TR(8028, "Paper Format:")), Child, fmt,
                        Child, Label1(TR(8018, "Print Pitch:")), Child, pitch_cyc = cycle(p, "Pitch", pitch_lab),
                        Child, Label1(TR(8022, "Print Spacing:")), Child, spc_cyc = cycle(p, "Spacing", spacing_lab),
                        Child, Label2(TR(8047, "Paper Length (lines):")), Child, num_obj(p, "PaperLength", 4, &len_str),
                        Child, Label2(TR(8048, "Left Margin (characters):")), Child, num_obj(p, "LeftMargin", 4, &lm_str),
                        Child, Label2(TR(8049, "Right Margin (characters):")), Child, num_obj(p, "RightMargin", 4, &rm_str),
                        End,
                    Child, HGroup, Child, Label1(TR(8050, "Density:")), Child, dens, Child, densinfo_txt, End,
                    Child, HGroup, Child, Label1(TR(8051, "Resolution:")), Child, res_txt, End,
                    Child, VSpace(0),
                    End,
                Child, VGroup,
                    Child, HGroup,
                        Child, prev_obj,
                        Child, VGroup,
                            Child, HGroup, Child, NewObject(prev_mcc->mcc_Class, NULL, PREVA_Kind, 1, TAG_DONE),
                                           Child, LLabel1(TR(8100, "= Text")), End,
                            Child, HGroup, Child, NewObject(prev_mcc->mcc_Class, NULL, PREVA_Kind, 2, TAG_DONE),
                                           Child, LLabel1(TR(8101, "= Gfx")), End,
                            Child, VSpace(0),
                            End,
                        End,
                    Child, ColGroup(2),
                        Child, Label1(TR(8043, "Paper Size:")), Child, size_obj,
                        Child, Label1(TR(8044, "Top Border:")), Child, top_txt,
                        Child, Label1(TR(8045, "Left Border:")), Child, left_txt,
                        Child, Label1(TR(8046, "Printable Area:")), Child, area_txt,
                        End,
                    End,
                End,
            /* Settings */
            Child, HGroup,
                Child, ColGroup(2),
                    Child, Label1(TR(8053, "Print Quality:")), Child, cycle(p, "Quality", quality_lab),
                    Child, Label1(TR(8056, "Dithering:")), Child, dith_cyc = cycle(p, "Dithering", dither_lab),
                    Child, Label1(TR(8060, "Scaling:")), Child, scal_cyc = cycle(p, "Scaling", scaling_lab),
                    Child, Label1(TR(8063, "Image:")), Child, img_cyc = cycle(p, "Image", image_lab),
                    Child, Label1(TR(8066, "Aspect:")), Child, asp_cyc = cycle(p, "Aspect", aspect_lab),
                    Child, Label1(TR(8069, "Shade:")), Child, shade_cyc = cyc_vals(p, "Shade", shade_lab, shade_val),
                    Child, Label1(TR(8077, "Threshold:")), Child, thr,
                    Child, Label2(TR(8074, "Left Edge:")), Child, HGroup, Child, lstr[L_EDGE],
                                                       Child, llab[L_EDGE], End,
                    Child, HSpace(0), Child, HGroup, Child, cent_chk, Child, LLabel1(TR(8075, "Center Picture")),
                                                       Child, HSpace(0), End,
                    Child, HSpace(0), Child, smooth_chk = check_row(p, "Smoothing", TR(8076, "Smoothing")),
                    End,
                Child, VGroup,
                    Child, nic_obj = NewObject(prev_mcc->mcc_Class, NULL, PREVA_Kind, 3, TAG_DONE),
                    Child, HGroup, GroupFrameT(TR(8078, "Color Correction")),
                        Child, rgb_chk[0] = check_row(p, "CorrectRed", TR(8079, "Red")),
                        Child, rgb_chk[1] = check_row(p, "CorrectGreen", TR(8080, "Green")),
                        Child, rgb_chk[2] = check_row(p, "CorrectBlue", TR(8081, "Blue")),
                        End,
                    Child, ColGroup(2), GroupFrameT(TR(8082, "Limits")),
                        Child, Label1(TR(8083, "Type:")), Child, lim_cyc = cycle(p, "Limits", dim_lab),
                        Child, Label2(TR(8089, "Width:")), Child, HGroup, Child, lstr[L_W], Child, llab[L_W], End,
                        Child, Label2(TR(8092, "Height:")), Child, HGroup, Child, lstr[L_H], Child, llab[L_H], End,
                        End,
                    End,
                End,
            End,
        End;
    if (!pg) return NULL;
    DoMethod(unit_cyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&unit_hook, MUIV_TriggerValue);
    DoMethod(unitname_str, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&uname_hook);
    DoMethod(cent_chk, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ghost_hook, 0);
    DoMethod(shade_cyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ghost_hook, 0);
    DoMethod(dith_cyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ghost_hook, 0);
    DoMethod(lim_cyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ghost_hook, 1);
    DoMethod(lm_str, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&margin_hook, 1);
    DoMethod(rm_str, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&margin_hook, 0);
    /* the page and text settings and the density ask the device again (0x527a, 0x5330, 0x5338) */
    requery_on(ptype_cyc, MUIA_Cycle_Active);
    requery_on(fmt, MUIA_Cycle_Active);
    requery_on(pitch_cyc, MUIA_Cycle_Active);
    requery_on(spc_cyc, MUIA_Cycle_Active);
    requery_on(len_str, MUIA_String_Contents);
    requery_on(lm_str, MUIA_String_Contents);
    requery_on(rm_str, MUIA_String_Contents);
    requery_on(dens, MUIA_Numeric_Value);
    /* the settings preview follows (0x4e1a): Scaling, Image, Aspect, Shade, Center, Limits type, and the
     * Threshold with Shade = Black & White (0x55f6); Left Edge, Width, Height in lim_entry_func */
    requery_on(scal_cyc, MUIA_Cycle_Active);
    requery_on(img_cyc, MUIA_Cycle_Active);
    requery_on(asp_cyc, MUIA_Cycle_Active);
    requery_on(shade_cyc, MUIA_Cycle_Active);
    requery_on(cent_chk, MUIA_Selected);
    requery_on(lim_cyc, MUIA_Cycle_Active);
    DoMethod(thr, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&thr_hook);
    return pg;
}

/* the page shows its values: fill the paper size and the custom device mark */
static void printer_first_shown(Page *p)
{
    p->on_show = NULL;
    pq_seen = 1;
    pq_later(1);
}

static void after(Page *p)
{
    char v[40];
    s32 i = 0;
    const Key *k = key_find(p->m, "PortDevice");
#if PRINTER9_RAWNAMES
    if (!unit_switching) dev_kept[cur_unit] = 0;     /* a file, Reset or Restore: the unit's memory replaced */
#endif
    if (k && !key_get(&p->st, k, v, sizeof(v))) nnset(custom_chk, MUIA_Selected, v[0] != 0);
    limits_show();
    unit_labels(p);
    dev_shown();
    (void)p;
    /* the device asked with the unit shown (0x69cc, 0x4e76): the editor does it at its start, the module when
     * the page is first shown (24.11: asked for every Printer page when the window opened, a "Failed to open
     * printer device" requester came up at each start of UniPrefs on a system whose printer does not open) */
    if (pq_seen) pq_later(1);
    else p->on_show = printer_first_shown;
    k = key_find(p->m, "PaperFormat");
    if (k && !key_raw_get(&p->st, k, &i)) {
        ULONG a[1];
        a[0] = (ULONG)i;
        size_func(&size_hook, NULL, a);
    }
}

static void pr_exit(void)
{
    int u;
    for (u = 0; u < NUNITS; u++) { st_drop(&ust[u]); st_drop(&ustart[u]); }
    uloaded = 0;
    cur_unit = 0;
#if PRINTER9_RAWNAMES
    memset(dev_kept, 0, sizeof(dev_kept));
#endif
    unit_cyc = unitname_str = NULL;
    upage = NULL;
    pq_close();
    prev_obj = NULL;
    ppg = NULL;
    pq_seen = 0;
    pq_want = 0;
    nic_obj = NULL;
    nic_free();
    if (prev_mcc) { MUI_DeleteCustomClass(prev_mcc); prev_mcc = NULL; }
}

#endif
