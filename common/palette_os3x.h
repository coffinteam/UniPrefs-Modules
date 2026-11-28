/* palette_os3x.h - the Palette editor of AmigaOS 3.1 (palette 40.2, 22.4.93) and of AmigaOS 3.0 (palette 39.6,
 * 13.8.92), shared by Palette_OS31 and Palette_OS30. docs/palette-os31-os30-spec-2026-11-24.md has the editors'
 * behaviour with the code offsets (T = code hunk 0, D = data hunk 1 of 40.2; 39.6 has the same file code at the
 * same offsets, see the spec for its differences).
 *
 * Define PAL3_V31 (1 = 40.2, 0 = 39.6) and include it after kit.h. It gives the chunk, the keys, the defaults
 * (pal3_init), and the page (pal3_page, pal3_after, pal3_before, pal3_exit).
 * PAL3_V47 = 1 (with PAL3_V31 = 1): AmigaOS 3.2.3 palette 47.22 (docs/palette-os323-spec-2026-11-24.md, offsets
 * C+0x.. in its only code hunk): 13 pens per set (pen 12 = Menu bright edges, Menu dark edges = BARTRIMPEN edited
 * on its own), 11 list rows, Classic and NewLook presets, the 3.2 sample's title bar and menu; pal3_afterload.
 *
 * Original bugs not copied (numbers of the spec):
 *  1 a PALT chunk shorter than 400 bytes is refused after ReadChunkBytes() already copied its bytes over the
 *    settings: refused, nothing changed (MF_SIZE_ERROR);
 *  2 a CMAP chunk read from an ILBM picture takes 8 colours but leaves the colours of a shorter CMAP and the
 *    error of a broken one half applied: not applicable (UniPrefs opens settings files only, spec 5);
 *  3 the 8-colour pens are rewritten as value + 0xFEF8 when 4 or more, so a pen above 7 found in a file is
 *    garbled at the next Save (8 -> 0xFF00 -> read back 8, 0x200 -> 0xF8): pens are 0..7 here (the keys' range);
 *  4 the editor quits when colorwheel.gadget or gradientslider.gadget V39 is missing: the page works without
 *    them (no wheel, the sliders only);
 *  5 no PUBSCREEN/K in the ReadArgs template although its slot is read, and the PUBSCREEN tool type is never
 *    used: the page is on UniPrefs' screen.
 */
#ifndef PALETTE_OS3X_H
#define PALETTE_OS3X_H

#define PAL3_EDITOR "SYS:Prefs/Palette"
#ifndef PAL3_V47
#define PAL3_V47 0
#endif

/* ---- palette.prefs: FORM PREF, PRHD (6 zero bytes, D+0x346), PALT (400 bytes, struct PalettePrefs) -------- */

static const PChunkSel pal3_ch[] = { { PF_ID('P','A','L','T'), 400, 0, 0, 0 } };

#define PAL3_NCOLORS 8
#if PAL3_V47
#define PAL3_NPENS 13                       /* DrawInfo pens DETAILPEN..pen 12 (C+0x1a88: 13 pens, ~0 after) */
#else
#define PAL3_NPENS 12                       /* DrawInfo pens DETAILPEN..BARTRIMPEN */
#endif
#define PAL3_PENS4 16                       /* pap_4ColorPens */
#define PAL3_PENS8 80                       /* pap_8ColorPens */
#define PAL3_COLORS 144                     /* pap_Colors: ColorSpec { index, red, green, blue } */

/* the 8-colour pens: the editor keeps 0..7 and writes 4..7 as 4 + 0xFEF8 = 0xFEFC (PEN_C3) .. 0xFEFF (PEN_C0)
 * (T+0x133a), and reads 0xFEFC..0xFFFF back as 4..7 (T+0x1380) */
static const char *const pal3_pen8_names[] = { "0", "1", "2", "3", "4", "5", "6", "7", NULL };
static const s32 pal3_pen8_values[] = { 0, 1, 2, 3, 0xFEFC, 0xFEFD, 0xFEFE, 0xFEFF };

#if !PAL3_V47
/* the editor writes BARTRIMPEN = BARDETAILPEN in both sets (T+0x15b4): Menu text sets Menu trim */
static int pal3_trim(ModState *st, const Key *k, char *err, int errlen);
#endif

#define PAL3_COLOR(i) { .name = "Color" #i, .label = "Color " #i, .type = KT_RGB, \
                        .off = PAL3_COLORS + 8 * (i) + 2, .size = 6, .min = NOR }
#define PAL3_PEN4(i, n, l, x) { .name = "Pen4." n, .label = l, .type = KT_INT, .off = PAL3_PENS4 + 2 * (i), \
                                .size = 2, .min = 0, .max = 3, x }
#define PAL3_PEN8(i, n, l, x) { .name = "Pen8." n, .label = l, .type = KT_ENUM, .off = PAL3_PENS8 + 2 * (i), \
                                .size = 2, .names = pal3_pen8_names, .values = pal3_pen8_values, .min = NOR, x }
#define PAL3_TRIMHELP .help = "The editor writes the Menu text pen here (BARTRIMPEN = BARDETAILPEN)"
#if PAL3_V47
/* 47.22: the list rows of C+0x1376 (pen 12 = Menu bright edges, 11 = Menu dark edges), then Detail and Block */
#define PAL3_PENS(P) \
    P(7, "Background", "Background", .help = NULL), P(2, "Text", "Text", .help = NULL), \
    P(8, "ImportantText", "Important text", .help = NULL), P(3, "BrightEdges", "Bright edges", .help = NULL), \
    P(4, "DarkEdges", "Dark edges", .help = NULL), P(5, "ActiveTitleBars", "Active window title bars", .help = NULL), \
    P(6, "ActiveTitles", "Active window titles", .help = NULL), P(10, "MenuBackground", "Menu background", .help = NULL), \
    P(9, "MenuText", "Menu text", .help = NULL), P(12, "MenuBrightEdges", "Menu bright edges", .help = NULL), \
    P(11, "MenuDarkEdges", "Menu dark edges", .help = NULL), P(0, "Detail", "Detail", .help = NULL), \
    P(1, "Block", "Block", .help = NULL)
#else
#define PAL3_PENS(P) \
    P(7, "Background", "Background", .help = NULL), P(2, "Text", "Text", .help = NULL), \
    P(8, "ImportantText", "Important text", .help = NULL), P(3, "BrightEdges", "Bright edges", .help = NULL), \
    P(4, "DarkEdges", "Dark edges", .help = NULL), P(5, "ActiveTitleBars", "Active window title bars", .help = NULL), \
    P(6, "ActiveTitles", "Active window titles", .help = NULL), P(10, "MenuBackground", "Menu background", .help = NULL), \
    P(9, "MenuText", "Menu text", .hook = pal3_trim), P(0, "Detail", "Detail", .help = NULL), \
    P(1, "Block", "Block", .help = NULL), P(11, "MenuTrim", "Menu trim", PAL3_TRIMHELP)
#endif

static const Key pal3_keys[] = {
    PAL3_COLOR(0), PAL3_COLOR(1), PAL3_COLOR(2), PAL3_COLOR(3),
    PAL3_COLOR(4), PAL3_COLOR(5), PAL3_COLOR(6), PAL3_COLOR(7),
    PAL3_PENS(PAL3_PEN4), PAL3_PENS(PAL3_PEN8),
};
#define PAL3_K_PEN4 PAL3_NCOLORS
#define PAL3_K_PEN8 (PAL3_NCOLORS + PAL3_NPENS)
#if PAL3_V47
#define PAL3_NROWS 11                       /* 47.22's list: the first eleven (20025..20033, 20058, 20059; C+0x2ec6) */
#else
#define PAL3_ROW_MENUTEXT 8                 /* index of MenuText in PAL3_PENS() */
#define PAL3_ROW_MENUTRIM 11
#define PAL3_NROWS 9                        /* the editor's list: the first nine of PAL3_PENS() (20025..20033) */

/* Menu text changed: Menu trim takes the same raw value (the editor's write rule, T+0x15b4) */
static int pal3_trim(ModState *st, const Key *k, char *err, int errlen)
{
    s32 v = 0;
    int set = k == &pal3_keys[PAL3_K_PEN8 + PAL3_ROW_MENUTEXT];
    (void)err; (void)errlen;
    if (!key_raw_get(st, k, &v))
        key_raw_set(st, &pal3_keys[(set ? PAL3_K_PEN8 : PAL3_K_PEN4) + PAL3_ROW_MENUTRIM], v);
    return 0;
}
#endif

/* the defaults (InitEdData T+0x10dc): colours from the 12-bit table D+0x1fe (each nibble repeated over 16 bits,
 * T+0x2d36), colour indices 0..7 and -1 after them, the pens of D+0x1f1 in both sets, ~0 after each list */
static void pal3_init(PFile *pf)
{
    static const u16 rgb12[PAL3_NCOLORS] = { 0xAAA, 0x000, 0xFFF, 0x68B, 0xE44, 0x5D5, 0x04D, 0xE90 };
#if PAL3_V47
    /* 47.22 InitEdData C+0x19cc: the same colours (C+0x13d0), the pens of C+0x138e (pen 12 = 2) */
    static const u8 pens[PAL3_NPENS] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1, 2 };
#else
    static const u8 pens[PAL3_NPENS] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };
#endif
    u32 n;
    int i, j;
    u8 *d = pf_need(pf, &pal3_ch[0], &n);
    if (!d) return;
    for (i = 0; i < PAL3_NPENS; i++) {
        d[PAL3_PENS4 + 2 * i + 1] = pens[i];
        d[PAL3_PENS8 + 2 * i + 1] = pens[i];
    }
    d[PAL3_PENS4 + 2 * PAL3_NPENS] = d[PAL3_PENS4 + 2 * PAL3_NPENS + 1] = 0xFF;
    d[PAL3_PENS8 + 2 * PAL3_NPENS] = d[PAL3_PENS8 + 2 * PAL3_NPENS + 1] = 0xFF;
    for (i = 0; i < PAL3_NCOLORS; i++) {
        u8 *c = d + PAL3_COLORS + 8 * i;
        c[1] = (u8)i;
        for (j = 0; j < 3; j++) {
            unsigned nib = (rgb12[i] >> (8 - 4 * j)) & 15;
            c[2 + 2 * j] = c[3 + 2 * j] = (u8)(nib * 0x11);
        }
    }
    d[PAL3_COLORS + 8 * PAL3_NCOLORS] = d[PAL3_COLORS + 8 * PAL3_NCOLORS + 1] = 0xFF;
}

/* a pen's colour as the editor holds it: 0xFEFC..0xFFFF read as 4..7 (T+0x1380) */
static __inline__ int pal3_pen_color(u32 raw, int set8)
{
    if (raw >= 0xFEFC && raw <= 0xFFFF) raw -= 0xFEF8;
    return (int)(raw & (set8 ? 7 : 3));
}

#if PAL3_V47
/* 47.22's reader, after a PALT chunk (C+0x1c34): a file of 12 pens (~0 at pen 12, as 3.1 and 3.9 write it) gets
 * pen 12 (Menu bright edges) = pen 10 (BARBLOCKPEN, Menu background) and ~0 after it, in both sets */
static void pal3_afterload(PFile *pf)
{
    u8 *d = pf_find(pf, &pal3_ch[0], NULL);
    int s;
    if (!d) return;
    for (s = PAL3_PENS4; s <= PAL3_PENS8; s += PAL3_PENS8 - PAL3_PENS4)
        if (d[s + 24] == 0xFF && d[s + 25] == 0xFF) {
            d[s + 24] = d[s + 20]; d[s + 25] = d[s + 21];
            d[s + 26] = d[s + 27] = 0xFF;
        }
}
#endif

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"         /* the editor's, by its own numbers (table D+0x6bc) */
#include <gadgets/colorwheel.h>
#include <gadgets/gradientslider.h>
#include <graphics/gfx.h>
#include <libraries/gadtools.h>
#include <intuition/icclass.h>
#include <intuition/gadgetclass.h>
#define __NOLIBBASE__
#include <proto/colorwheel.h>
static struct Library *ColorWheelBase;

#if PAL3_V31
#define PAL3_TALL 299                       /* T+0x2692: the tall window (sample inside) from this height */
#else
#define PAL3_TALL 279                       /* 39.6 T+0x1b2c */
#endif
#define PAL3_IN(o, x, y) ((x) >= _mleft(o) && (x) <= _mright(o) && (y) >= _mtop(o) && (y) <= _mbottom(o))

#if PAL3_V47
/* the DrawInfo pen of each PAL3_PENS() entry (the list's eleven: C+0x1376), and a click in the sample: the list
 * row of the DrawInfo pen clicked (C+0x1381) */
static const unsigned char pal3_dri[PAL3_NPENS] = { 7, 2, 8, 3, 4, 5, 6, 10, 9, 12, 11, 0, 1 };
static const unsigned char pal3_dri_row[PAL3_NPENS] = { 0, 0, 1, 3, 4, 5, 6, 0, 2, 8, 7, 10, 9 };
#else
/* the DrawInfo pen of each PAL3_PENS() entry (the list's nine: D+0x1dc) */
static const unsigned char pal3_dri[PAL3_NPENS] = { 7, 2, 8, 3, 4, 5, 6, 10, 9, 0, 1, 11 };
#if PAL3_V31
/* a click in the sample: the list row of the DrawInfo pen clicked (D+0x1e5, 40.2 only) */
static const unsigned char pal3_dri_row[PAL3_NPENS] = { 0, 0, 1, 3, 4, 5, 6, 0, 2, 8, 7, 0 };
#endif
#endif
static const char *pal3_set_lab[] = { "4 Color Settings", "Multicolor Settings", NULL };
static const LONG pal3_set_lab_id[] = { 20053, 20054, 0 };
static const char *pal3_pen_lab[] = {
    "Background", "Text", "Important Text", "Bright Edges", "Dark Edges",
#if PAL3_V31
    "Active Window Title Bars",
#else
    "Active Window Titlebars",
#endif
    "Active Window Titles", "Menu Background", "Menu Text",
#if PAL3_V47
    "Menu Bright Edges", "Menu Dark Edges",
#endif
};
#if PAL3_V47
static const LONG pal3_pen_lab_id[] = { 20025, 20026, 20027, 20028, 20029, 20030, 20031, 20032, 20033, 20058, 20059, 0 };
#else
static const LONG pal3_pen_lab_id[] = { 20025, 20026, 20027, 20028, 20029, 20030, 20031, 20032, 20033, 0 };
#endif

static Page *pal3_p;
static Bind *pal3_cb[PAL3_NCOLORS], *pal3_pb[2][PAL3_NPENS];
static Object *pal3_list, *pal3_cyc, *pal3_sample, *pal3_cstrip[2], *pal3_cgroup, *pal3_pstrip[2], *pal3_pgroup;
static Object *pal3_wheel, *pal3_grad, *pal3_sl[3], *pal3_slt[3], *pal3_sll[3];
static Object *pal3_swin, *pal3_wwin, *pal3_wbutton;
static struct Library *pal3_wheel_base, *pal3_grad_base;
static int pal3_color, pal3_row, pal3_set = 1, pal3_shown, pal3_hsb, pal3_depth, pal3_tr;
static int pal3_bits[3] = { 8, 8, 8 };     /* the guns' bits of the display mode, 2..16 (T+0x26fc) */
static int pal3_wheelwin;                   /* 40.2: the mode has fewer than 5 planes: the wheel in a window of its own */
static ULONG pal3_hue, pal3_sat, pal3_bri;  /* the colour being edited, 16 bits */
static u8 pal3_wkeep[6];                    /* the colour when the wheel window opened (Cancel, T+0x3e8e) */

static u8 *pal3_data(void)
{
    return pal3_p ? pf_find(&pal3_p->st.pf, &pal3_ch[0], NULL) : NULL;
}

/* colour i as 16-bit guns, from the bytes (the binds hold #RRGGBB; the field keeps all 16 bits) */
static void pal3_rgb16(int i, ULONG *c)
{
    const u8 *d = pal3_data();
    int j;
    if (d) {
        for (j = 0; j < 3; j++) c[j] = ((ULONG)d[PAL3_COLORS + 8 * i + 2 + 2 * j] << 8) | d[PAL3_COLORS + 8 * i + 3 + 2 * j];
        return;
    }
    for (j = 0; j < 3; j++) c[j] = 0;
}

static void pal3_rgb32(int i, ULONG *c)
{
    int j;
    pal3_rgb16(i, c);
    for (j = 0; j < 3; j++) c[j] = (c[j] << 16) | c[j];
}

/* a pen's colour, from its bind ("0".."7"; a value outside the names shows as its number) */
static int pal3_pen(int set, int i)
{
    Bind *b = pal3_pb[set ? 1 : 0][i];
    return b ? pal3_pen_color((u32)strtoul(value_get(b), NULL, 10), set) : 0;
}

/* ---- the sample: screen title bar (40.2), an active and an inactive window, the Restaurant menu ------- */
/* drawn in the editor's frame of 640 x 120 pixels (T+0x556a), scaled to the space the page gives it */

struct Pal3Sample { LONG pen[PAL3_NCOLORS]; int got, excl; };
static struct MUI_CustomClass *pal3_sclass;

/* the sample's pens: on a screen of 6 planes or more (39.6: 5) 8 exclusive pens that follow the edits; else
 * the best pens. The editor opens a screen of its own ("PALETTE") when it cannot have them (T+0x1714): not done,
 * the page is one window on the Workbench */
static void pal3_spens(struct IClass *cl, Object *obj, int get_them)
{
    struct Pal3Sample *d = INST_DATA(cl, obj);
    struct Screen *scr = _screen(obj);
    struct ColorMap *cm = scr->ViewPort.ColorMap;
    int i;
    if (d->got && (!get_them || !d->excl)) {
        for (i = 0; i < PAL3_NCOLORS; i++) if (d->pen[i] >= 0) ReleasePen(cm, d->pen[i]);
        d->got = d->excl = 0;
    }
    if (!get_them) return;
    if (!d->got && GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) >= (PAL3_V31 ? 6 : 5)) {
        for (i = 0; i < PAL3_NCOLORS; i++)
            if ((d->pen[i] = ObtainPen(cm, (ULONG)-1, 0, 0, 0, PEN_EXCLUSIVE | PEN_NO_SETCOLOR)) < 0) break;
        if (i == PAL3_NCOLORS) d->excl = d->got = 1;
        else while (--i >= 0) ReleasePen(cm, d->pen[i]);
    }
    for (i = 0; i < PAL3_NCOLORS; i++) {
        ULONG c[3];
        pal3_rgb32(i, c);
        if (d->excl) SetRGB32(&scr->ViewPort, d->pen[i], c[0], c[1], c[2]);
        else d->pen[i] = ObtainBestPen(cm, c[0], c[1], c[2], OBP_Precision, PRECISION_EXACT, TAG_DONE);
    }
    d->got = 1;
}

static __attribute__((noinline)) void pal3_box(struct RastPort *rp, LONG pen, int x0, int y0, int x1, int y1)
{
    if (x1 < x0 || y1 < y0) return;
    SetAPen(rp, pen);
    RectFill(rp, x0, y0, x1, y1);
}

static void pal3_bevel(struct RastPort *rp, LONG shine, LONG shadow, int x0, int y0, int x1, int y1)
{
    SetAPen(rp, shine);
    Move(rp, x0, y1); Draw(rp, x0, y0); Draw(rp, x1, y0);
    SetAPen(rp, shadow);
    Move(rp, x1, y0 + 1); Draw(rp, x1, y1); Draw(rp, x0 + 1, y1);
}

static void pal3_text(struct RastPort *rp, LONG pen, int x, int y, const char *s)
{
    SetAPen(rp, pen);
    Move(rp, x, y + rp->TxBaseline);
    Text(rp, (STRPTR)s, strlen(s));
}

#if !PAL3_V47
static void pal3_dots(struct RastPort *rp, LONG pen, int x0, int x1, int y)
{
    int x;
    SetAPen(rp, pen);
    for (x = x0; x <= x1; x += 2) WritePixel(rp, x, y);
}
#endif

#if PAL3_V47
static int pal3_pn[PAL3_NPENS];             /* the pen numbers of the set (DrawInfo order): the 3.2 sample's tests */
static int pal3_wide;                       /* dri_Resolution.Y >= 2 x .X: 2-pixel side edges (C+0x5f74) */

/* the menu separator (C+0x5d62): Menu text, the pattern 0x8888 / 0x2222 (data hunk 0) in Menu background */
static void pal3_sep(struct RastPort *rp, LONG a, LONG b, int x0, int y0, int x1, int y1)
{
    int xx, yy;
    pal3_box(rp, a, x0, y0, x1, y1);
    SetAPen(rp, b);
    for (yy = y0; yy <= y1; yy++)
        for (xx = x0; xx <= x1; xx++)
            if ((((yy & 1) ? 0x2222 : 0x8888) >> (15 - (xx & 15))) & 1) WritePixel(rp, xx, yy);
}
#endif

/* the sample in the pens P (DrawInfo order) */
static void pal3_paint(struct RastPort *rp, int x, int y, int w, int h, LONG *P)
{
#if PAL3_V31
    const int vy = 0, vh = 120;
#else
    const int vy = 20, vh = 100;            /* 39.6: no screen title bar (its sample window is 93 high, 40.2's 113) */
#endif
#define SX(v) (x + (v) * w / 640)
#define SY(v) (y + ((v) - vy) * h / vh)
    static const LONG item_id[6] = { 20036, 20037, 20038, 20039, 20040, 20041 };
    static const char *const item_def[6] = { "S\0Order Soup...", "B\0Order Bread...", "M\0Start Meal",
                                             "T\0Stop Meal", " \0Overeat?", "P\0Pay Bill" };
#if !PAL3_V47
    static const short item_y[6] = { 39, 48, 63, 72, 82, 96 };   /* T+0x5854.. (baselines 46..103) */
#endif
    static const LONG food_id[4] = { 20048, 20049, 20050, 20051 };
    static const char *const food_def[4] = { "Bacon", "Lettuce", "Tomatoes", "Salt" };
    const char *s;
    int i, tw;
    SetDrMd(rp, JAM1);
    pal3_box(rp, P[BACKGROUNDPEN], x, y, x + w - 1, y + h - 1);
#if PAL3_V47
    /* the screen title bar (C+0x6740): 82..524 x 8..17, Menu bright edges on its top and left when that pen is
     * neither Menu background nor Menu dark edges, a line of Menu dark edges under it, the text at 87 */
    if (pal3_pn[12] != pal3_pn[BARBLOCKPEN] && pal3_pn[12] != pal3_pn[BARTRIMPEN]) {
        pal3_box(rp, P[12], SX(82), SY(8), SX(524), SY(8));
        pal3_box(rp, P[12], SX(82), SY(8), SX(82), SY(17));
        pal3_box(rp, P[BARBLOCKPEN], SX(83), SY(9), SX(524), SY(17));
    } else
        pal3_box(rp, P[BARBLOCKPEN], SX(82), SY(8), SX(524), SY(17));
    pal3_box(rp, P[BARTRIMPEN], SX(82), SY(18), SX(524), SY(18));
    pal3_text(rp, P[BARDETAILPEN], SX(87), SY(15) - rp->TxBaseline, TR(20056, "Screen Title Bar"));
#define SW(v) SY(26 + ((v) - 14) * 78 / 103)  /* the windows: 3.1's drawing in 47.22's band (26..104) */
#elif PAL3_V31
    /* the screen title bar (20056) */
    pal3_box(rp, P[BARBLOCKPEN], SX(0), SY(0), SX(639), SY(10));
    pal3_text(rp, P[BARDETAILPEN], SX(15), SY(1), TR(20056, "Screen Title Bar"));
    SetAPen(rp, P[BARTRIMPEN]);
    Move(rp, SX(0), SY(11)); Draw(rp, SX(639), SY(11));
#endif
#ifndef SW
#define SW(v) SY(v)
#endif
    /* the active window (20042): filled title bar, a highlighted text, a button, a number */
    pal3_box(rp, P[FILLPEN], SX(12), SW(14), SX(265), SW(117));
    pal3_box(rp, P[BACKGROUNDPEN], SX(16), SW(26), SX(250), SW(114));
    pal3_bevel(rp, P[SHINEPEN], P[SHADOWPEN], SX(12), SW(14), SX(265), SW(117));
    pal3_bevel(rp, P[SHADOWPEN], P[SHINEPEN], SX(16), SW(26), SX(250), SW(114));
    pal3_bevel(rp, P[SHINEPEN], P[SHADOWPEN], SX(12), SW(14), SX(30), SW(25));
    pal3_bevel(rp, P[SHINEPEN], P[SHADOWPEN], SX(229), SW(14), SX(265), SW(25));
    pal3_text(rp, P[FILLTEXTPEN], SX(39), SW(15), TR(20042, "Active"));
    pal3_text(rp, P[HIGHLIGHTTEXTPEN], SX(51), SW(30), TR(20044, "Special Offer!"));
    pal3_bevel(rp, P[SHINEPEN], P[SHADOWPEN], SX(42), SW(44), SX(209), SW(57));
    s = TR(20045, "Eat Food");
    tw = TextLength(rp, (STRPTR)s, strlen(s));
    pal3_text(rp, P[TEXTPEN], (SX(42) + SX(209) - tw) / 2, SW(46), s);
    s = TR(20046, "Calories:");
    tw = TextLength(rp, (STRPTR)s, strlen(s));
    pal3_text(rp, P[TEXTPEN], SX(107) - tw, SW(66), s);
    pal3_bevel(rp, P[SHADOWPEN], P[SHINEPEN], SX(113), SW(64), SX(209), SW(77));
    pal3_text(rp, P[TEXTPEN], SX(118), SW(66), TR(20047, "9674"));
    pal3_bevel(rp, P[SHINEPEN], P[SHADOWPEN], SX(252), SW(26), SX(263), SW(114));
    /* the inactive window (20043): plain title bar, a list */
    pal3_box(rp, P[BACKGROUNDPEN], SX(271), SW(20), SX(428), SW(117));
    pal3_bevel(rp, P[SHINEPEN], P[SHADOWPEN], SX(271), SW(20), SX(428), SW(117));
    pal3_bevel(rp, P[SHADOWPEN], P[SHINEPEN], SX(275), SW(32), SX(412), SW(114));
    pal3_bevel(rp, P[SHINEPEN], P[SHADOWPEN], SX(379), SW(20), SX(400), SW(31));
    pal3_bevel(rp, P[SHINEPEN], P[SHADOWPEN], SX(401), SW(20), SX(428), SW(31));
    pal3_text(rp, P[TEXTPEN], SX(299), SW(21), TR(20043, "Inactive"));
    pal3_bevel(rp, P[SHADOWPEN], P[SHINEPEN], SX(290), SW(46), SX(400), SW(104));
    for (i = 0; i < 4; i++) pal3_text(rp, P[TEXTPEN], SX(299), SW(50 + 13 * i), TR(food_id[i], food_def[i]));
#if PAL3_V47
    /* the menu (C+0x612c..0x63b8): the title on Menu text; without a bright edge (pen 12 = Menu background) a
     * 2-pixel frame of Menu text, else Menu bright edges top and left, Menu dark edges bottom and right (their
     * corners by pen 12 = pen 11 and the side width, C+0x61a4); six items, two patterned separators */
    {
        static const short iy[6] = { 44, 53, 68, 77, 87, 101 };     /* baselines, C+0x62be.. */
        int e = 1, thin = pal3_pn[12] == pal3_pn[BARTRIMPEN];
        s = TR(20035, "Restaurant");
        pal3_box(rp, P[BARDETAILPEN], SX(435), SY(26), SX(442 + 8 * (int)strlen(s)), SY(34));
        if (pal3_pn[12] == pal3_pn[BARBLOCKPEN]) {
            pal3_box(rp, P[BARDETAILPEN], SX(435), SY(35), SX(611), SY(35));
            pal3_box(rp, P[BARDETAILPEN], SX(435), SY(104), SX(611), SY(104));
            pal3_box(rp, P[BARDETAILPEN], SX(435), SY(35), SX(436), SY(104));
            pal3_box(rp, P[BARDETAILPEN], SX(610), SY(35), SX(611), SY(104));
        } else {
            e = pal3_wide;
            pal3_box(rp, P[12], SX(435), SY(35), SX(610), SY(35));
            pal3_box(rp, P[12], SX(435), SY(35), SX(435 + e), SY(103));
            if (e || thin) pal3_box(rp, P[12], SX(435), SY(104), SX(435), SY(104));
            pal3_box(rp, P[BARTRIMPEN], SX(436), SY(104), SX(611), SY(104));
            pal3_box(rp, P[BARTRIMPEN], SX(611 - e), SY(36), SX(611), SY(104));
            if (e || thin) pal3_box(rp, P[BARTRIMPEN], SX(611), SY(35), SX(611), SY(35));
            else {
                pal3_box(rp, P[BARBLOCKPEN], SX(435), SY(104), SX(435), SY(104));
                pal3_box(rp, P[BARBLOCKPEN], SX(611), SY(35), SX(611), SY(35));
            }
        }
        pal3_text(rp, P[BARBLOCKPEN], SX(439), SY(33) - rp->TxBaseline, s);
        pal3_box(rp, P[BARBLOCKPEN], SX(436 + e), SY(36), SX(610 - e), SY(103));
        for (i = 0; i < 6; i++) {
            char k = 0;
            const char *t = cat_menu(CATALOG, item_id[i], item_def[i] + 2, &k);
            int by = SY(iy[i]) - rp->TxBaseline;
            pal3_text(rp, P[BARDETAILPEN], SX(i == 4 ? 460 : 441), by, t);
            if (i == 4) {                            /* the checkmark image of Overeat? at 441, 81 */
                SetAPen(rp, P[BARDETAILPEN]);
                Move(rp, SX(443), SY(85)); Draw(rp, SX(446), SY(88)); Draw(rp, SX(453), SY(81));
            } else if (k || item_def[i][0] != ' ') {  /* the Amiga key image at 573, the key at 598 (C+0x5d20) */
                char kk[2] = { k ? k : item_def[i][0], 0 };
                pal3_text(rp, P[BARDETAILPEN], SX(575), by, "A");
                pal3_text(rp, P[BARDETAILPEN], SX(598), by, kk);
            }
        }
        pal3_sep(rp, P[BARDETAILPEN], P[BARBLOCKPEN], SX(441), SY(57), SX(605), SY(58));
        pal3_sep(rp, P[BARDETAILPEN], P[BARBLOCKPEN], SX(441), SY(90), SX(605), SY(91));
        SetDrMd(rp, COMPLEMENT);                       /* Start Meal selected (C+0x6358) */
        rp->Mask = (UBYTE)(P[BARDETAILPEN] ^ P[BARBLOCKPEN]);
        RectFill(rp, SX(439), SY(70), SX(606), SY(79));
        rp->Mask = 0xFF;
        SetDrMd(rp, JAM1);
    }
#else
    /* the menu (T+0x571a..0x59e4): its title, the panel, six items, two separators, Start Meal selected */
    s = TR(20035, "Restaurant");
    pal3_box(rp, P[BARDETAILPEN], SX(435), SY(28), SX(442 + 8 * (int)strlen(s)), SY(36));
    pal3_text(rp, P[BARBLOCKPEN], SX(439), SY(28), s);
    pal3_box(rp, P[BARDETAILPEN], SX(435), SY(37), SX(611), SY(106));
    pal3_box(rp, P[BARBLOCKPEN], SX(437), SY(38), SX(609), SY(105));
    for (i = 0; i < 6; i++) {
        char k = 0;
        const char *t = cat_menu(CATALOG, item_id[i], item_def[i] + 2, &k);
        pal3_text(rp, P[BARDETAILPEN], SX(i == 4 ? 460 : 441), SY(item_y[i]), t);
        if (i == 4) {                                /* the checkmark of Overeat? */
            SetAPen(rp, P[BARDETAILPEN]);
            Move(rp, SX(443), SY(item_y[i] + 4)); Draw(rp, SX(446), SY(item_y[i] + 7)); Draw(rp, SX(453), SY(item_y[i]));
        } else {
            char kk[3] = { 'A', k ? k : item_def[i][0], 0 };
            pal3_text(rp, P[BARDETAILPEN], SX(585), SY(item_y[i]), kk);
        }
    }
    pal3_dots(rp, P[BARDETAILPEN], SX(441), SX(605), SY(59));
    pal3_dots(rp, P[BARDETAILPEN], SX(442), SX(605), SY(60));
    pal3_dots(rp, P[BARDETAILPEN], SX(441), SX(605), SY(92));
    pal3_dots(rp, P[BARDETAILPEN], SX(442), SX(605), SY(93));
    SetDrMd(rp, COMPLEMENT);                           /* Start Meal selected (T+0x5940) */
    rp->Mask = (UBYTE)(P[BARDETAILPEN] ^ P[BARBLOCKPEN]);
    RectFill(rp, SX(439), SY(62), SX(606), SY(71));
    rp->Mask = 0xFF;
    SetDrMd(rp, JAM1);
#endif
#undef SX
#undef SY
#undef SW
}

#define MUIM_Pal3_Update 0x8A610001         /* colours changed: new pens, redraw */
#if PAL3_V31
static void pal3_row_set(int row);
#endif

static void pal3_sdraw(struct IClass *cl, Object *obj)
{
    struct Pal3Sample *d = INST_DATA(cl, obj);
    LONG P[PAL3_NPENS];
    int i;
    if (!d->got) return;
    for (i = 0; i < PAL3_NPENS; i++) P[pal3_dri[i]] = d->pen[pal3_pen(pal3_set, i)];
#if PAL3_V47
    for (i = 0; i < PAL3_NPENS; i++) pal3_pn[pal3_dri[i]] = pal3_pen(pal3_set, i);
    {
        struct DrawInfo *dri = GetScreenDrawInfo(_screen(obj));
        pal3_wide = dri && dri->dri_Resolution.Y >= 2 * dri->dri_Resolution.X;
        if (dri) FreeScreenDrawInfo(_screen(obj), dri);
    }
#endif
    pal3_paint(_rp(obj), _mleft(obj), _mtop(obj), _mwidth(obj), _mheight(obj), P);
}

#if PAL3_V31
/* a click in the sample: the pen drawn there, from a hidden bitmap drawn with the pen numbers (T+0x63ca) */
static int pal3_pick(Object *obj, int mx, int my)
{
    struct BitMap *bm = AllocBitMap(_mwidth(obj), _mheight(obj), 4, BMF_CLEAR, NULL);
    struct RastPort rp;
    LONG P[PAL3_NPENS];
    int i, dri;
    if (!bm) return -1;
    InitRastPort(&rp);
    rp.BitMap = bm;
    SetFont(&rp, _font(obj));
    for (i = 0; i < PAL3_NPENS; i++) P[i] = i;
    pal3_paint(&rp, 0, 0, _mwidth(obj), _mheight(obj), P);
    dri = ReadPixel(&rp, mx, my);
    FreeBitMap(bm);
    return dri;
}
#endif

static ULONG pal3_sdispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                            register Msg msg __asm("a1"))
{
    switch (msg->MethodID) {
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        DoSuperMethodA(cl, obj, msg);
        m->MinMaxInfo->MinWidth += 320;
        m->MinMaxInfo->DefWidth += 616;
        m->MinMaxInfo->MaxWidth += 640;
        m->MinMaxInfo->MinHeight += PAL3_V31 ? 70 : 60;
        m->MinMaxInfo->DefHeight += PAL3_V31 ? 113 : 93;     /* the sample window's inner height */
        m->MinMaxInfo->MaxHeight += 120;
        return 0;
    }
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        pal3_spens(cl, obj, 1);
        MUI_RequestIDCMP(obj, IDCMP_MOUSEBUTTONS);
        return TRUE;
    case MUIM_Cleanup:
        MUI_RejectIDCMP(obj, IDCMP_MOUSEBUTTONS);
        pal3_spens(cl, obj, 0);
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_HandleInput: {
#if PAL3_V31
        struct MUIP_HandleInput *hi = (struct MUIP_HandleInput *)msg;
        if (hi->imsg && hi->imsg->Class == IDCMP_MOUSEBUTTONS && hi->imsg->Code == SELECTDOWN &&
            PAL3_IN(obj, hi->imsg->MouseX, hi->imsg->MouseY)) {
            int dri = pal3_pick(obj, hi->imsg->MouseX - _mleft(obj), hi->imsg->MouseY - _mtop(obj));
            if (dri >= 0 && dri < PAL3_NPENS) pal3_row_set(pal3_dri_row[dri]);   /* T+0x4024 */
        }
#endif
        return 0;
    }
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) pal3_sdraw(cl, obj);
        return 0;
    case MUIM_Pal3_Update:
        if (_win(obj) && ((struct Pal3Sample *)INST_DATA(cl, obj))->got) {
            pal3_spens(cl, obj, 1);
            MUI_Redraw(obj, MADF_DRAWOBJECT);
        }
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static void pal3_sample_update(void)
{
    LONG open = 0;
    if (!pal3_sample) return;
    if (pal3_swin) get(pal3_swin, MUIA_Window_Open, &open);
    else open = 1;
    if (open) DoMethod(pal3_sample, MUIM_Pal3_Update);
}

/* ---- colours, sliders, wheel ----------------------------------------------------------------------------- */

static void pal3_rgb2hsb(const ULONG *c16, ULONG *h, ULONG *s, ULONG *v)
{
    struct ColorWheelRGB r;
    struct ColorWheelHSB hs;
    if (ColorWheelBase) {
        r.cw_Red = (c16[0] << 16) | c16[0]; r.cw_Green = (c16[1] << 16) | c16[1]; r.cw_Blue = (c16[2] << 16) | c16[2];
        ConvertRGBToHSB(&r, &hs);
        *h = hs.cw_Hue >> 16; *s = hs.cw_Saturation >> 16; *v = hs.cw_Brightness >> 16;
        return;
    }
    {
        LONG mx = c16[0], mn = c16[0], d, hh;
        int i;
        for (i = 1; i < 3; i++) { if ((LONG)c16[i] > mx) mx = c16[i]; if ((LONG)c16[i] < mn) mn = c16[i]; }
        *v = (ULONG)mx;
        d = mx - mn;
        *s = mx ? (ULONG)((d >> 4) * 65535L / (mx >> 4 ? mx >> 4 : 1)) : 0;
        if (!d) { *h = 0; return; }
        d >>= 4;
        if (!d) d = 1;
        if (mx == (LONG)c16[0]) hh = ((LONG)c16[1] - (LONG)c16[2]) / 16 * 10923L / d;
        else if (mx == (LONG)c16[1]) hh = 21845L + ((LONG)c16[2] - (LONG)c16[0]) / 16 * 10923L / d;
        else hh = 43691L + ((LONG)c16[0] - (LONG)c16[1]) / 16 * 10923L / d;
        if (hh < 0) hh += 65536L;
        *h = (ULONG)hh & 0xFFFF;
    }
}

static void pal3_hsb2rgb(ULONG h, ULONG s, ULONG v, ULONG *c32)
{
    struct ColorWheelRGB r;
    struct ColorWheelHSB hs;
    if (ColorWheelBase) {
        hs.cw_Hue = h * 65537UL; hs.cw_Saturation = s * 65537UL; hs.cw_Brightness = v * 65537UL;
        ConvertHSBToRGB(&hs, &r);
        c32[0] = r.cw_Red; c32[1] = r.cw_Green; c32[2] = r.cw_Blue;
        return;
    }
    {
        ULONG sec = h * 6, i = sec >> 16, f = sec & 0xFFFF, R, G, B;
        ULONG p = v * (65535 - s) / 65535, q = v * (65535 - s * f / 65535) / 65535,
              t = v * (65535 - s * (65535 - f) / 65535) / 65535;
        switch (i % 6) {
        case 0: R = v; G = t; B = p; break;
        case 1: R = q; G = v; B = p; break;
        case 2: R = p; G = v; B = t; break;
        case 3: R = p; G = q; B = v; break;
        case 4: R = t; G = p; B = v; break;
        default: R = v; G = p; B = q; break;
        }
        c32[0] = R * 65537UL; c32[1] = G * 65537UL; c32[2] = B * 65537UL;
    }
}

/* a level of n bits over 16 bits, the bits repeated (T+0x2d36) */
static ULONG pal3_rep(ULONG level, int bits)
{
    ULONG v = 0;
    if (bits >= 16) return level & 0xFFFF;
    level <<= 16 - bits;
    while (level) { v |= level; level >>= bits; }
    return v & 0xFFFF;
}

static void pal3_colors_shown(void)
{
    ULONG rgb[PAL3_NCOLORS * 3];
    int i;
    for (i = 0; i < PAL3_NCOLORS; i++) pal3_rgb32(i, &rgb[3 * i]);
    for (i = 0; i < 2; i++) {
        if (pal3_cstrip[i]) set(pal3_cstrip[i], PXA_Colors, (ULONG)rgb);
        if (pal3_pstrip[i]) set(pal3_pstrip[i], PXA_Colors, (ULONG)rgb);
    }
    if (pal3_list) DoMethod(pal3_list, MUIM_List_Redraw, MUIV_List_Redraw_All);
}

/* the three sliders (T+0x2fb8): RGB = the colour >> (16 - bits of the gun), 0..2^bits - 1; HSB 0..255 */
static void pal3_sliders_show(void)
{
    ULONG c[3], h, s, v;
    LONG lv[3], mx[3];
    char t[12];
    int j;
    pal3_rgb16(pal3_color, c);
    if (!pal3_hsb)
        for (j = 0; j < 3; j++) { lv[j] = (LONG)(c[j] >> (16 - pal3_bits[j])); mx[j] = (1L << pal3_bits[j]) - 1; }
    else {
        pal3_rgb2hsb(c, &h, &s, &v);
        lv[0] = (LONG)(h >> 8); lv[1] = (LONG)(s >> 8); lv[2] = (LONG)(v >> 8);
        mx[0] = mx[1] = mx[2] = 255;
    }
    for (j = 0; j < 3; j++) {
        if (!pal3_sl[j]) continue;
        nnset(pal3_sl[j], MUIA_Numeric_Max, mx[j]);
        nnset(pal3_sl[j], MUIA_Numeric_Value, lv[j]);
        snprintf(t, sizeof(t), "%3ld", (long)lv[j]);          /* GTSL_LevelFormat "%3ld" */
        set(pal3_slt[j], MUIA_Text_Contents, (ULONG)t);
    }
}

/* the brightness slider's pens: the colour at full brightness down to black (T+0x2ec6) */
static UWORD pal3_gpens[7] = { 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF };
static struct ColorMap *pal3_gcm;

static void pal3_grad_free(void)
{
    int i;
    if (pal3_gcm)
        for (i = 0; i < 6; i++) if (pal3_gpens[i] != 0xFFFF) ReleasePen(pal3_gcm, pal3_gpens[i]);
    for (i = 0; i < 7; i++) pal3_gpens[i] = 0xFFFF;
    pal3_gcm = NULL;
}

static void pal3_grad_colors(void)
{
    struct Screen *scr;
    ULONG c[3];
    int k;
    if (!pal3_grad || !muiRenderInfo(pal3_grad) || !(scr = _screen(pal3_grad))) return;
    pal3_grad_free();
    pal3_gcm = scr->ViewPort.ColorMap;
    for (k = 0; k < 5; k++) {
        pal3_hsb2rgb(pal3_hue, pal3_sat, 65535 - (ULONG)k * 65535 / 5, c);
        pal3_gpens[k] = (UWORD)ObtainBestPen(pal3_gcm, c[0], c[1], c[2], OBP_Precision, PRECISION_EXACT, TAG_DONE);
    }
    pal3_gpens[5] = (UWORD)ObtainBestPen(pal3_gcm, 0, 0, 0, OBP_Precision, PRECISION_EXACT, TAG_DONE);
    set(pal3_grad, GRAD_PenArray, (ULONG)pal3_gpens);
    MUI_Redraw(pal3_grad, MADF_DRAWOBJECT);
}

HOOK(pal3_gradopen_func)
{
    (void)h; (void)o; (void)args;
    pal3_grad_colors();
    return 0;
}
HOOKDEF(pal3_gradopen_hook, pal3_gradopen_func);

/* the wheel shows the colour (WHEEL_Red/Green/Blue = 16 bits repeated, T+0x2e3e) */
static void pal3_wheel_show(void)
{
    ULONG c[3];
    pal3_rgb16(pal3_color, c);
    pal3_rgb2hsb(c, &pal3_hue, &pal3_sat, &pal3_bri);
    if (pal3_wheel) { nnset(pal3_wheel, WHEEL_Hue, pal3_hue * 65537UL); nnset(pal3_wheel, WHEEL_Saturation, pal3_sat * 65537UL); }
    if (pal3_grad) nnset(pal3_grad, GRAD_CurVal, 65535 - pal3_bri);
    pal3_grad_colors();
}

static void pal3_controls_show(void)
{
    pal3_sliders_show();
    pal3_wheel_show();
}

/* the colour being edited takes 16-bit guns: the field gets all 16 bits, the bind its #RRGGBB */
static void pal3_take16(ULONG r, ULONG g, ULONG b)
{
    char t[8];
    u8 *d = pal3_data();
    if (!pal3_cb[pal3_color]) return;
    snprintf(t, sizeof(t), "#%02X%02X%02X", (unsigned)((r >> 8) & 0xFF), (unsigned)((g >> 8) & 0xFF), (unsigned)((b >> 8) & 0xFF));
    value_set(pal3_cb[pal3_color], t);
    if (d) {
        u8 *q = d + PAL3_COLORS + 8 * pal3_color + 2;
        q[0] = (u8)(r >> 8); q[1] = (u8)r; q[2] = (u8)(g >> 8); q[3] = (u8)g; q[4] = (u8)(b >> 8); q[5] = (u8)b;
        pal3_p->st.changed = 1;
    }
    pal3_colors_shown();
    pal3_sample_update();
}

static void pal3_pick_color(int c)
{
    if (pal3_set == 0 && c > 3) c = 3;
    pal3_color = c;
    if (pal3_cstrip[0]) nnset(pal3_cstrip[0], PXA_Pen, c & 3);
    if (pal3_cstrip[1]) nnset(pal3_cstrip[1], PXA_Pen, c);
    pal3_controls_show();
}

HOOK(pal3_cstrip_func)                       /* the colour palette gadget (18, T+0x4134) */
{
    (void)h; (void)o;
    pal3_pick_color((int)args[0]);
    return 0;
}
HOOKDEF(pal3_cstrip_hook, pal3_cstrip_func);

/* the wheel or its brightness slider moved (IDCMPUPDATE = command 14, T+0x3cbc): the wheel's RGB, 16 bits */
HOOK(pal3_wheel_func)
{
    ULONG c[3];
    (void)h; (void)o;
    if (args[0] == 0) pal3_hue = (ULONG)args[1] >> 16;
    else if (args[0] == 1) pal3_sat = (ULONG)args[1] >> 16;
    else pal3_bri = 65535 - ((ULONG)args[1] & 0xFFFF);
    pal3_hsb2rgb(pal3_hue, pal3_sat, pal3_bri, c);
    pal3_take16(c[0] >> 16, c[1] >> 16, c[2] >> 16);
    pal3_sliders_show();
    if (args[0] != 2) pal3_grad_colors();
    return 0;
}
HOOKDEF(pal3_wheel_hook, pal3_wheel_func);

/* a slider (19..21, T+0x416e): RGB = the level's bits repeated over 16; HSB = the three levels x 0x01010101
 * through ConvertHSBToRGB(), the high words (T+0x4418) */
HOOK(pal3_slider_func)
{
    ULONG c[3];
    LONG v[3];
    int j;
    (void)h; (void)o; (void)args;
    for (j = 0; j < 3; j++) { v[j] = 0; get(pal3_sl[j], MUIA_Numeric_Value, &v[j]); }
    if (!pal3_hsb) {
        for (j = 0; j < 3; j++) c[j] = pal3_rep((ULONG)v[j], pal3_bits[j]);
    } else {
        pal3_hsb2rgb((ULONG)v[0] * 257, (ULONG)v[1] * 257, (ULONG)v[2] * 257, c);
        for (j = 0; j < 3; j++) c[j] >>= 16;
    }
    pal3_take16(c[0], c[1], c[2]);
    for (j = 0; j < 3; j++) {
        char t[12];
        snprintf(t, sizeof(t), "%3ld", (long)v[j]);
        set(pal3_slt[j], MUIA_Text_Contents, (ULONG)t);
    }
    pal3_wheel_show();
    return 0;
}
HOOKDEF(pal3_slider_hook, pal3_slider_func);

/* ---- pens ------------------------------------------------------------------------------------------------- */

/* a row of the list (16, T+0x406c): the pen strip shows its pen (ghosted for Background and Text) and, when
 * the user picked the row, the colour palette selects that colour */
static void pal3_show_row(int pick)
{
    int c;
    set(pal3_pgroup, MUIA_Group_ActivePage, pal3_set);
    set(pal3_pstrip[0], MUIA_Disabled, pal3_row < 2);
    set(pal3_pstrip[1], MUIA_Disabled, pal3_row < 2);
    if (pal3_row < 0 || pal3_row >= PAL3_NROWS) return;
    c = pal3_pen(pal3_set, pal3_row);
    nnset(pal3_pstrip[pal3_set], PXA_Pen, c);
    if (pick) pal3_pick_color(c);
}

#if PAL3_V31
static void pal3_row_set(int row)
{
    set(pal3_list, MUIA_List_Active, row);   /* notifies pal3_list_func */
}
#endif

HOOK(pal3_list_func)
{
    LONG a = 0;
    (void)h; (void)o; (void)args;
    get(pal3_list, MUIA_List_Active, &a);
    if (a < 0) return 0;
    pal3_row = (int)a;
    pal3_show_row(1);
    return 0;
}
HOOKDEF(pal3_list_hook, pal3_list_func);

/* the pen palette gadget (17, T+0x3fb4): the row's pen takes the colour; the selected colour stays */
HOOK(pal3_pstrip_func)
{
    char t[8];
    Bind *b;
    (void)h; (void)o;
    if (pal3_row < 2 || pal3_row >= PAL3_NROWS || !(b = pal3_pb[pal3_set][pal3_row])) return 0;
    snprintf(t, sizeof(t), "%ld", (long)args[0]);
    value_set(b, t);
#if !PAL3_V47
    if (pal3_row == PAL3_ROW_MENUTEXT && pal3_pb[pal3_set][PAL3_ROW_MENUTRIM])
        value_set(pal3_pb[pal3_set][PAL3_ROW_MENUTRIM], t);    /* written so (T+0x15b4) */
#endif
    DoMethod(pal3_list, MUIM_List_Redraw, MUIV_List_Redraw_All);
    pal3_sample_update();
    return 0;
}
HOOKDEF(pal3_pstrip_hook, pal3_pstrip_func);

/* 4 Color / Multicolor (13, T+0x3ef8): the colour palette and pen palette of 4 or 8 colours, the colour <= 3 */
HOOK(pal3_set_func)
{
    (void)h; (void)o;
    pal3_set = (int)args[0];
    set(pal3_cgroup, MUIA_Group_ActivePage, pal3_set);
    pal3_show_row(0);
    pal3_pick_color(pal3_color);
    DoMethod(pal3_list, MUIM_List_Redraw, MUIV_List_Redraw_All);
    pal3_sample_update();
    return 0;
}
HOOKDEF(pal3_set_hook, pal3_set_func);

/* a row: the box of its pen's colour, then its name (the list's render hook, T+0x2a44) */
static LONG pal3_disp_func(register struct Hook *h __asm("a0"), register char **array __asm("a2"),
                           register char *entry __asm("a1"))
{
    static char buf[96];
    int i;
    (void)h;
    if (!entry) return 0;
    for (i = 0; i < PAL3_NROWS; i++) if (entry == pal3_pen_lab[i]) break;
    if (i < PAL3_NROWS) {
        ULONG c[3];
        pal3_rgb32(pal3_pen(pal3_set, i), c);
        snprintf(buf, sizeof(buf), "\33I[2:%08lx,%08lx,%08lx] %s", (unsigned long)c[0], (unsigned long)c[1],
                 (unsigned long)c[2], entry);
        array[0] = buf;
    } else
        array[0] = entry;
    return 0;
}
static struct Hook pal3_disp_hook = { { NULL, NULL }, (APTR)pal3_disp_func, NULL, NULL };

/* ---- menus ----------------------------------------------------------------------------------------------- */

#if !PAL3_V47
/* Edit > Presets (24..32, T+0x420a): the 8 colours of the preset (D+0x20e, 0x00RRGGBB, each gun x 0x101), both
 * pen sets their defaults (D+0x1f1). The table is a copy of the editor's (40.2 D+0x20e, 39.6 D+0x202, the same
 * 288 bytes): palette_presets.h */
#define PAL_PRESETS_288
#include "palette_presets.h"
#define pal3_presets() pal_presets288

HOOK(pal3_preset_func)
{
    static const u8 pens[PAL3_NPENS] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };
    const u8 *t = pal3_presets();
    int k = (int)args[0], i, keep = pal3_color, s;
    char v[8];
    (void)h; (void)o;
    if (k == 8) return 0;                     /* the separator */
    if (k > 8) k = 8;                         /* A2024, after the separator */
    for (i = 0; i < PAL3_NCOLORS; i++) {
        const u8 *e = t + 32 * k + 4 * i;
        pal3_color = i;
        pal3_take16(e[1] * 0x101UL, e[2] * 0x101UL, e[3] * 0x101UL);
    }
    pal3_color = keep;
    pal3_controls_show();
    for (s = 0; s < 2; s++)
        for (i = 0; i < PAL3_NPENS; i++) {
            snprintf(v, sizeof(v), "%d", pens[pal3_dri[i]]);
            if (pal3_pb[s][i]) value_set(pal3_pb[s][i], v);
        }
    pal3_show_row(0);
    DoMethod(pal3_list, MUIM_List_Redraw, MUIV_List_Redraw_All);
    pal3_sample_update();
    return 0;
}
HOOKDEF(pal3_preset_hook, pal3_preset_func);
#endif

#if PAL3_V47
/* 47.22's presets (C+0x4586): command 26 Magic, 27..35 the Classic presets (3.1's nine), 36..43 the NewLook ones;
 * the colours of C+0x10a0 + 32 x command (0x00RRGGBB, each gun x 0x101), the pens of the tables C+0x138e..0x13cf:
 * 36..41 4-colour C+0x139b, multicolour C+0x13c2; 42 C+0x13b5; 43 C+0x13a8; the others C+0x138e (the defaults).
 * Both tables are a copy of 47.22's C+0x138e..0x161f (pens 0x138e..0x13cf, 0x13d0 the default colours, then the
 * colours of 26..43 from 0x13e0): palette_presets.h */
#define PAL_PRESETS_47
#include "palette_presets.h"
#define pal3_presets47() pal_presets47

static void pal3_preset47(int cmd)
{
    const u8 *t = pal3_presets47();
    int i, keep = pal3_color, s;
    char v[8];
    for (i = 0; i < PAL3_NCOLORS; i++) {
        const u8 *e = t + (0x13e0 - 0x138e) + 32 * (cmd - 26) + 4 * i;
        pal3_color = i;
        pal3_take16(e[1] * 0x101UL, e[2] * 0x101UL, e[3] * 0x101UL);
    }
    pal3_color = keep;
    pal3_controls_show();
    for (s = 0; s < 2; s++) {
        int off = cmd >= 36 && cmd <= 41 ? (s ? 0x13c2 : 0x139b) : cmd == 42 ? 0x13b5 : cmd == 43 ? 0x13a8 : 0x138e;
        for (i = 0; i < PAL3_NPENS; i++) {
            snprintf(v, sizeof(v), "%d", t[off - 0x138e + pal3_dri[i]]);
            if (pal3_pb[s][i]) value_set(pal3_pb[s][i], v);
        }
    }
    pal3_show_row(0);
    DoMethod(pal3_list, MUIM_List_Redraw, MUIV_List_Redraw_All);
    pal3_sample_update();
}

HOOK(pal3_classic_func)                      /* Classic Presets: Magic, Tint..Wine, ---, A2024 (C+0x16aa) */
{
    int k = (int)args[0];
    (void)h; (void)o;
    if (k == 9) return 0;                    /* the separator */
    pal3_preset47(26 + (k > 9 ? 9 : k));
    return 0;
}
HOOKDEF(pal3_classic_hook, pal3_classic_func);

HOOK(pal3_newlook_func)                      /* NewLook Presets: 36..43 (C+0x173a) */
{
    (void)h; (void)o;
    pal3_preset47(36 + (int)args[0]);
    return 0;
}
HOOKDEF(pal3_newlook_hook, pal3_newlook_func);
#endif

/* Settings > Slider Color Model: RGB (22) or HSB (23), T+0x436a; the labels 20006..20008 or 20009..20011 */
static void pal3_labels(void)
{
    static const LONG id[2][3] = { { 20006, 20007, 20008 }, { 20009, 20010, 20011 } };
    static const char *const def[2][3] = { { "       Red:", "     Green:", "      Blue:" },
                                           { "       Hue:", "Saturation:", "Brightness:" } };
    int j;
    for (j = 0; j < 3; j++)
        if (pal3_sll[j]) set(pal3_sll[j], MUIA_Text_Contents, (ULONG)TR(id[pal3_hsb][j], def[pal3_hsb][j]));
}

HOOK(pal3_model_func)
{
    (void)h; (void)o;
    pal3_hsb = (int)args[0] == 1;
    if (pal3_p) pal3_p->setmenu.checked = pal3_hsb;
    pal3_labels();
    pal3_sliders_show();
    return 0;
}
HOOKDEF(pal3_model_hook, pal3_model_func);

static Object *pal3_wheel_new(void);
static Object *pal3_grad_new(void);
static void pal3_wheel_notify(void);

/* ---- the windows: Show Sample... (12, T+0x3d6c), Color Wheel... (33, 40.2 T+0x1f90) ------------------- */

HOOK(pal3_sopen_func)
{
    (void)h; (void)o; (void)args;
    if (!pal3_swin && pal3_sclass && app) {
        pal3_sample = NewObject(pal3_sclass->mcc_Class, NULL, TextFrame, TAG_DONE);
        if (pal3_sample)
            pal3_swin = WindowObject, MUIA_Window_Title, (ULONG)TR(20034, "Sample Palette"),
                MUIA_Window_ID, MAKE_ID('P','3','S','A'), WindowContents, VGroup, Child, pal3_sample, End, End;
        if (pal3_swin) {
            DoMethod(app, OM_ADDMEMBER, (ULONG)pal3_swin);
            DoMethod(pal3_swin, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, MUIV_Notify_Self, 3, MUIM_Set,
                     MUIA_Window_Open, FALSE);
        } else
            pal3_sample = NULL;
    }
    if (!pal3_swin) { DisplayBeep(NULL); return 0; }   /* the editor's failure (T+0x3e80) */
    set(pal3_swin, MUIA_Window_Open, TRUE);
    DoMethod(pal3_swin, MUIM_Window_ToFront);
    pal3_sample_update();
    return 0;
}
HOOKDEF(pal3_sopen_hook, pal3_sopen_func);

static Object *pal3_wheel_row(void);
HOOK(pal3_wclose_func);
static struct Hook pal3_wclose_hook;

HOOK(pal3_wopen_func)
{
    u8 *d = pal3_data();
    Object *wok = NULL, *wcancel = NULL;
    (void)h; (void)o; (void)args;
    if (!pal3_wwin && app) {
        pal3_wheel = pal3_wheel_new();
        pal3_grad = pal3_grad_new();
        pal3_wheel_notify();
        pal3_wwin = WindowObject, MUIA_Window_Title, (ULONG)TR(20000, "Palette Preferences"),
            MUIA_Window_ID, MAKE_ID('P','3','W','H'),
            WindowContents, VGroup,
                Child, pal3_wheel_row(),
                Child, HGroup,
                    Child, wok = SimpleButton(cat_str(CATALOG, 22, "OK")),
                    Child, HSpace(0),
                    Child, wcancel = SimpleButton(cat_str(CATALOG, 21, "Cancel")),
                    End,
                End,
            End;
        if (pal3_wwin) {
            DoMethod(app, OM_ADDMEMBER, (ULONG)pal3_wwin);
            DoMethod(wok, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&pal3_wclose_hook, 0);
            DoMethod(wcancel, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&pal3_wclose_hook, 1);
            DoMethod(pal3_wwin, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&pal3_wclose_hook, 1);
        } else
            pal3_wheel = pal3_grad = NULL;
    }
    if (!pal3_wwin) { DisplayBeep(NULL); return 0; }   /* the editor's failure (T+0x23ec) */
    if (d) memcpy(pal3_wkeep, d + PAL3_COLORS + 8 * pal3_color + 2, 6);
    set(pal3_wwin, MUIA_Window_Open, TRUE);
    pal3_wheel_show();
    return 0;
}
HOOKDEF(pal3_wopen_hook, pal3_wopen_func);

/* OK (34) keeps the colour; Cancel (35) and the close gadget put back the colour of the opening */
HOOK(pal3_wclose_func)
{
    (void)h; (void)o;
    if (pal3_wwin) set(pal3_wwin, MUIA_Window_Open, FALSE);
    if (args[0]) {
        const u8 *k = pal3_wkeep;
        pal3_take16(((ULONG)k[0] << 8) | k[1], ((ULONG)k[2] << 8) | k[3], ((ULONG)k[4] << 8) | k[5]);
        pal3_controls_show();
    }
    return 0;
}
HOOKDEF(pal3_wclose_hook, pal3_wclose_func);

/* ---- the page ------------------------------------------------------------------------------------------ */

static Object *pal3_wheel_new(void)
{
    if (!pal3_wheel_base) return NULL;
    return BoopsiObject,
        MUIA_Boopsi_ClassID, "colorwheel.gadget",
        MUIA_Boopsi_MinWidth, 30, MUIA_Boopsi_MinHeight, 91,          /* 91 high, 30..272 wide (T+0x1b42) */
        MUIA_Boopsi_MaxWidth, 272, MUIA_Boopsi_MaxHeight, 91,
        MUIA_Boopsi_Remember, WHEEL_Saturation, MUIA_Boopsi_Remember, WHEEL_Hue,
        MUIA_Boopsi_TagScreen, WHEEL_Screen, WHEEL_Screen, NULL,
        WHEEL_Abbrv, (ULONG)TR(20052, "GCBMRY"), WHEEL_MaxPens, 0x62,
        GA_Left, 0, GA_Top, 0, GA_Width, 0, GA_Height, 0,
        ICA_TARGET, ICTARGET_IDCMP, MUIA_FillArea, TRUE, End;
}

static Object *pal3_grad_new(void)
{
    if (!pal3_grad_base) return NULL;
    return BoopsiObject,
        MUIA_Boopsi_ClassID, "gradientslider.gadget",
        MUIA_Boopsi_MinWidth, 18, MUIA_Boopsi_MinHeight, 91,          /* 18 x 91, 3 right of the wheel */
        MUIA_Boopsi_MaxWidth, 18, MUIA_Boopsi_MaxHeight, 91,
        MUIA_Boopsi_Remember, GRAD_CurVal, MUIA_Boopsi_Remember, GRAD_PenArray,
        GA_Left, 0, GA_Top, 0, GA_Width, 0, GA_Height, 0,
        PGA_Freedom, LORIENT_VERT, GRAD_KnobPixels, 10, GRAD_MaxVal, 65535,
        ICA_TARGET, ICTARGET_IDCMP, MUIA_FillArea, TRUE, End;
}

static void pal3_wheel_notify(void)
{
    if (pal3_wheel) {
        DoMethod(pal3_wheel, MUIM_Notify, WHEEL_Hue, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&pal3_wheel_hook, 0, MUIV_TriggerValue);
        DoMethod(pal3_wheel, MUIM_Notify, WHEEL_Saturation, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&pal3_wheel_hook, 1, MUIV_TriggerValue);
    }
    if (pal3_grad)
        DoMethod(pal3_grad, MUIM_Notify, GRAD_CurVal, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&pal3_wheel_hook, 2, MUIV_TriggerValue);
}

static Object *pal3_wheel_row(void)
{
    return HGroup,
        Child, HSpace(0),
        Child, pal3_wheel ? pal3_wheel : TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, "-", End,
        Child, HSpace(3),
        Child, pal3_grad ? pal3_grad : HSpace(0),
        Child, HSpace(0),
        End;
}

/* what the screen gives (T+0x1a62, 0x25a0): the planes (2..3 = the pen set), the mode's guns and planes */
static int pal3_screen(int *tall)
{
    struct Screen *scr = LockPubScreen(NULL);
    int depth = 8, j;
    *tall = 0;
    pal3_wheelwin = 0;
    if (!scr) return depth;
    {
        struct DisplayInfo di;
        struct DimensionInfo dim;
        ULONG id = GetVPModeID(&scr->ViewPort);
        depth = scr->RastPort.BitMap->Depth;
        if (GetDisplayInfoData(NULL, (UBYTE *)&di, sizeof(di), DTAG_DISP, id)) {
            pal3_bits[0] = di.RedBits; pal3_bits[1] = di.GreenBits; pal3_bits[2] = di.BlueBits;
        }
        for (j = 0; j < 3; j++) pal3_bits[j] = pal3_bits[j] > 16 ? 16 : pal3_bits[j] < 2 ? 2 : pal3_bits[j];
#if PAL3_V31
        if (GetDisplayInfoData(NULL, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, id) && dim.MaxDepth < 5
            && (id & 0xFFFF1000UL) != 0x41000UL)
            pal3_wheelwin = 1;                       /* Color Wheel... (T+0x395a; not on an A2024 mode) */
#else
        (void)dim;
#endif
#if PAL3_V47
        /* 47.22 (C+0x2dda): the window, 1632 design units high scaled by ScaleGadgetRectA() to the system font
         * (design font 8 x 8, C+0x4d4), with 115 more for the sample when the screen has room for it */
        *tall = scr->Height - (scr->WBorTop + scr->Font->ta_YSize + 1) >=
                1632 * (int)GfxBase->DefaultFont->tf_YSize / 64 + 115;
#else
        *tall = scr->Height - (scr->WBorTop + scr->Font->ta_YSize + 1) >= PAL3_TALL;
#endif
    }
    UnlockPubScreen(NULL, scr);
    return depth;
}

static Object *pal3_page(Page *p)
{
    static const LONG pid[9] = { 20012, 20013, 20014, 20015, 20016, 20017, 20018, 20019, 20020 };
    static const char *const pdef[9] = { "1\0Tint", "2\0Pharaoh", "3\0Sunset", "4\0Ocean", "5\0Steel",
                                         "6\0Chocolate", "7\0Pewter", "8\0Wine", "9\0A2024" };
    static char pkey[9][2];
    Object *cols, *left, *right, *sbutton = NULL;
    int i, j, k, n = 0, tall;
    pal3_p = p;
    p->wintitle = TR(20000, "Palette Preferences");
#if PAL3_V47
    {   /* Edit: Classic Presets > 0 Magic, Tint ... Wine, ---, A2024 (the last two only when the A2024 mode
         * exists, C+0x2e56: NM_IGNORE); NewLook Presets > 1 Standard ECS 3D ... 8 Kick 1.x style (C+0x16aa) */
        static const LONG cid[10] = { 20057, 20012, 20013, 20014, 20015, 20016, 20017, 20018, 20019, 20020 };
        static const char *const cdef[10] = { "0\0Magic", " \0Tint", " \0Pharaoh", " \0Sunset", " \0Ocean",
                                              " \0Steel", " \0Chocolate", " \0Pewter", " \0Wine", " \0A2024" };
        static const char *const ndef[8] = { "1\0Standard ECS 3D", "2\0Standard AGA/RTG 3D", "3\0Warm", "4\0Ice",
                                             "5\0Green Moss", "6\0Red Light", "7\0Thin Menuborders",
                                             "8\0Kick 1.x style" };
        static char ckey[10][2], nkey[8][2];
        p->edit_after = 1;
        p->edit[0].label = cat_menu(CATALOG, 20005, "Classic Presets", NULL);
        p->edit[0].hook = &pal3_classic_hook;
        for (k = 0; k < 10; k++) {
            if (k == 9) {
                if (ModeNotAvailable(0x41000)) break;
                p->edit[0].sub[n] = (const char *)NM_BARLABEL; p->edit[0].subkey[n++] = NULL;
            }
            p->edit[0].sub[n] = cat_menu(CATALOG, cid[k], cdef[k] + 2, &ckey[k][0]);
            if (!ckey[k][0] && cdef[k][0] != ' ') ckey[k][0] = cdef[k][0];
            p->edit[0].subkey[n++] = ckey[k][0] ? ckey[k] : NULL;
        }
        p->edit[0].sub[n] = NULL;
        p->edit[1].label = cat_menu(CATALOG, 20060, "NewLook Presets", NULL);
        p->edit[1].hook = &pal3_newlook_hook;
        for (k = 0; k < 8; k++) {
            p->edit[1].sub[k] = cat_menu(CATALOG, 20061 + k, ndef[k] + 2, &nkey[k][0]);
            if (!nkey[k][0]) nkey[k][0] = ndef[k][0];
            p->edit[1].subkey[k] = nkey[k];
        }
        p->edit[1].sub[8] = NULL;
    }
    (void)pid; (void)pdef; (void)pkey;
#else
    /* Edit: Presets > 1 Tint ... 8 Wine, ---, 9 A2024 (the last two only when the A2024 mode exists, T+0x26a6) */
    p->edit_after = 1;
    p->edit[0].label = cat_menu(CATALOG, 20005, "Presets", NULL);
    p->edit[0].key = NULL;
    p->edit[0].hook = &pal3_preset_hook;
    for (k = 0; k < 9; k++) {
        if (k == 8) {
            if (ModeNotAvailable(0x41000)) break;
            p->edit[0].sub[n] = (const char *)NM_BARLABEL; p->edit[0].subkey[n++] = NULL;
        }
        p->edit[0].sub[n] = cat_menu(CATALOG, pid[k], pdef[k] + 2, &pkey[k][0]);
        if (!pkey[k][0]) pkey[k][0] = pdef[k][0];
        p->edit[0].subkey[n++] = pkey[k];
    }
    p->edit[0].sub[n] = NULL;
#endif
    /* Settings: Slider Color Model > RGB, HSB (RGB at start, T+0x1252) */
    p->setmenu.title = cat_menu(CATALOG, 20021, "Slider Color Model", NULL);
    p->setmenu.item[0] = cat_menu(CATALOG, 20022, "RGB", NULL);
    p->setmenu.item[1] = cat_menu(CATALOG, 20023, "HSB", NULL);
    p->setmenu.item[2] = NULL;
    p->setmenu.checked = pal3_hsb;
    p->setmenu.hook = &pal3_model_hook;
    if (!pal3_tr) {
        TRL(pal3_set_lab, pal3_set_lab_id);
        TRL(pal3_pen_lab, pal3_pen_lab_id);
        pal3_tr = 1;
    }
    pal3_depth = pal3_screen(&tall);
    if (!pal3_shown) pal3_set = pal3_depth > 2;   /* Multicolor above 2 planes (T+0x1a62) */
    if (pal3_depth <= 2) pal3_set = 0;
    if (!pal3_wheel_base) pal3_wheel_base = OpenLibrary((STRPTR)"gadgets/colorwheel.gadget", 39);
    if (!pal3_grad_base) pal3_grad_base = OpenLibrary((STRPTR)"gadgets/gradientslider.gadget", 39);
    ColorWheelBase = pal3_wheel_base;
    if (!pal3_sclass)
        pal3_sclass = MUI_CreateCustomClass(NULL, MUIC_Area, NULL, sizeof(struct Pal3Sample), (APTR)pal3_sdispatch);
    for (i = 0; i < PAL3_NCOLORS; i++) pal3_cb[i] = bind(p, pal3_keys[i].name, NULL, AD_VALUE, NULL);
    for (i = 0; i < PAL3_NPENS; i++) {
        pal3_pb[0][i] = bind(p, pal3_keys[PAL3_K_PEN4 + i].name, NULL, AD_VALUE, NULL);
        pal3_pb[1][i] = bind(p, pal3_keys[PAL3_K_PEN8 + i].name, NULL, AD_VALUE, NULL);
    }
    pal3_sample = tall && pal3_sclass ? NewObject(pal3_sclass->mcc_Class, NULL, TextFrame, TAG_DONE) : NULL;
    /* the colour palette (18) and the pen palette (17): 4 or 8 colours (GTPA_Depth 2 or 3) */
    for (j = 0; j < 2; j++) {
        pal3_cstrip[j] = pixels_new(PXA_Width, j ? 8 : 4, PXA_Height, 1, PXA_Depth, j ? 3 : 2, PXA_Preview, 3,
                                    TextFrame, TAG_DONE);
        pal3_pstrip[j] = pixels_new(PXA_Width, j ? 8 : 4, PXA_Height, 1, PXA_Depth, j ? 3 : 2, PXA_Preview, 3,
                                    TextFrame, TAG_DONE);
        if (pal3_cstrip[j])
            DoMethod(pal3_cstrip[j], MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&pal3_cstrip_hook, MUIV_TriggerValue);
        if (pal3_pstrip[j])
            DoMethod(pal3_pstrip[j], MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&pal3_pstrip_hook, MUIV_TriggerValue);
    }
    /* the sliders (19..21) with their labels and levels */
    cols = ColGroup(3), End;
    for (j = 0; j < 3; j++) {
        pal3_sll[j] = TextObject, MUIA_Text_PreParse, "\33r", MUIA_Text_Contents, "", MUIA_FixWidthTxt, "Brightness:", End;
        pal3_slt[j] = text_fixed("000");
        pal3_sl[j] = slider(0, 255, 1);
        DoMethod(cols, OM_ADDMEMBER, (ULONG)pal3_sll[j]);
        DoMethod(cols, OM_ADDMEMBER, (ULONG)pal3_slt[j]);
        DoMethod(cols, OM_ADDMEMBER, (ULONG)pal3_sl[j]);
        DoMethod(pal3_sl[j], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                 (ULONG)&pal3_slider_hook);
    }
    pal3_labels();
    if (pal3_wheelwin) {                         /* 40.2, a mode of fewer than 5 planes: Color Wheel... (33) */
        pal3_wbutton = SimpleButton(TR(20055, "Color Wheel..."));
        DoMethod(pal3_wbutton, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
                 (ULONG)&pal3_wopen_hook);
    } else {
        pal3_wheel = pal3_wheel_new();
        pal3_grad = pal3_grad_new();
        pal3_wheel_notify();
    }
    left = VGroup, GroupFrame,
        Child, pal3_cgroup = VGroup, MUIA_Group_PageMode, TRUE, MUIA_Group_ActivePage, pal3_set,
            Child, pal3_cstrip[0] ? pal3_cstrip[0] : HSpace(0), Child, pal3_cstrip[1] ? pal3_cstrip[1] : HSpace(0), End,
        Child, pal3_wheelwin ? VGroup, Child, VSpace(0), Child, pal3_wbutton, Child, VSpace(0), End : pal3_wheel_row(),
        Child, cols,
        End;
    /* the pen list (16): 9 rows */
    pal3_list = ListObject, InputListFrame, MUIA_List_DisplayHook, (ULONG)&pal3_disp_hook, End;
    for (i = 0; i < PAL3_NROWS; i++) DoMethod(pal3_list, MUIM_List_InsertSingle, (ULONG)pal3_pen_lab[i], MUIV_List_Insert_Bottom);
    DoMethod(pal3_list, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&pal3_list_hook);
    /* 4 Color / Multicolor (13): only on a screen of more than 2 planes (T+0x37ca) */
    pal3_cyc = CycleObject, MUIA_Cycle_Entries, pal3_set_lab, MUIA_Cycle_Active, pal3_set,
        MUIA_ShowMe, pal3_depth > 2, End;
    DoMethod(pal3_cyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&pal3_set_hook, MUIV_TriggerValue);
    /* the sample: in the page when the screen is tall enough, else Show Sample... opens its window (12) */
    if (!tall && pal3_sclass) {
        sbutton = SimpleButton(TR(20024, "Show Sample..."));
        DoMethod(sbutton, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&pal3_sopen_hook);
    }
    right = VGroup,
        Child, pal3_cyc,
        Child, listview(pal3_list),
        Child, pal3_pgroup = VGroup, MUIA_Group_PageMode, TRUE,
            Child, pal3_pstrip[0] ? pal3_pstrip[0] : HSpace(0), Child, pal3_pstrip[1] ? pal3_pstrip[1] : HSpace(0), End,
        sbutton ? Child : TAG_IGNORE, (ULONG)sbutton,
        End;
    return VGroup,
        Child, HGroup, Child, left, Child, right, End,
        (tall && pal3_sample) ? Child : TAG_IGNORE, (ULONG)pal3_sample,
        End;
}

/* the binds hold their values: fill the strips, colour 0 and the first row at the start (as the editor) */
static void pal3_after(Page *p)
{
    (void)p;
    if (app && pal3_grad) DoMethod(app, MUIM_Application_PushMethod, (ULONG)pal3_grad, 2, MUIM_CallHook,
                                   (ULONG)&pal3_gradopen_hook);
    pal3_colors_shown();
    if (!pal3_shown) {
        pal3_color = 0;
        pal3_row = 0;
        nnset(pal3_list, MUIA_List_Active, 0);
        pal3_shown = 1;
    }
    pal3_show_row(0);                          /* the row's pen; the colour edited stays (T+0x3b74) */
    pal3_pick_color(pal3_color);
    pal3_sample_update();
}

/* Save/Use: the bytes the editor writes (T+0x15ac, 0x133a): the 8-colour pens 4..7 as 0xFEFC..0xFEFF, Menu
 * trim = Menu text in both sets */
static int pal3_before(Page *p)
{
    u8 *d = pf_find(&p->st.pf, &pal3_ch[0], NULL);
    int i;
    if (!d) return 1;
    for (i = 0; i < PAL3_NPENS; i++) {
        u8 *q = d + PAL3_PENS8 + 2 * i;
        unsigned v = ((unsigned)q[0] << 8) | q[1];
        if (v >= 4 && v <= 7) { v += 0xFEF8; q[0] = (u8)(v >> 8); q[1] = (u8)v; }
    }
#if !PAL3_V47                                   /* 47.22 writes Menu dark edges as it is (C+0x1d18) */
    d[PAL3_PENS4 + 22] = d[PAL3_PENS4 + 18]; d[PAL3_PENS4 + 23] = d[PAL3_PENS4 + 19];
    d[PAL3_PENS8 + 22] = d[PAL3_PENS8 + 18]; d[PAL3_PENS8 + 23] = d[PAL3_PENS8 + 19];
#endif
    return 1;
}

static void pal3_exit(void)
{
    pal3_grad_free();
    if (pal3_grad_base) CloseLibrary(pal3_grad_base);
    if (pal3_wheel_base) CloseLibrary(pal3_wheel_base);
    pal3_grad_base = pal3_wheel_base = NULL;
    ColorWheelBase = NULL;
    if (pal3_sclass) MUI_DeleteCustomClass(pal3_sclass);
    pal3_sclass = NULL;
    pal3_sample = NULL;
    pal3_swin = pal3_wwin = NULL;              /* disposed with the application */
    pal3_wheel = pal3_grad = pal3_wbutton = NULL;
    pal3_shown = 0;
    pal3_p = NULL;
}

#endif /* AP_NO_GUI */
#endif /* PALETTE_OS3X_H */
