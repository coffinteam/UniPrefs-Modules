/* palette_os39.h - the Palette editor of AmigaOS 3.9 (Prefs/Palette 44.16 (30.9.99)), shared by Palette_OS39 and
 * Palette_OS35: AmigaOS 3.5 ships the same binary (MD5 a7938865a944e77f6606e06737744a3f, 43564 bytes, both
 * originals; docs/palette-os35-spec-2026-11-24.md). Moved here unchanged from Palette_OS39.c; each module gives
 * only its descriptor (name, category, info).
 *
 * Palette - palette.prefs: the 8 screen colours and the pens the system
 * draws with, one set for 4-colour screens and one for more colours. Page
 * laid out like the 3.9 Palette editor: sample, colour strip and wheel,
 * pen list. Format: <prefs/palette.h>.
 *
 * docs/palette-os39-spec-2026-11-24.md has the editor's behaviour with the offsets (H1+x or plain 0x.. = code hunk 1, D+x =
 * data hunk 2 of 44.16). Original bugs not copied (numbers of the spec):
 *  1 the multicolour pens of 4 or more are written as value + 0xFEF8 (H1+0x1ffa), so a pen above 7 found in a file
 *    is garbled at the next Save (0x200 -> 0x00F8): pens are 0..7 here (the keys' range);
 *  2 a pen read from a file is not clamped: selecting its row makes it the colour edited (H1+0x3054), so a pen
 *    of 8 or more edits memory past the 8 colours: 4-colour pens 0..3, multicolour 0..7 (the pen palettes);
 *  3 a click in the sample on Detail, Block or Bar trim selects the Background row (D+0x21d) while the colour
 *    shown is that pen's: no row is selected, the pen palettes are ghosted;
 *  4 the editor does not start without colorwheel.gadget 44 / gradientslider.gadget 40 (H1+0x18a2, 0x18be): the
 *    page works without them (sliders only).
 */

static const PChunkSel ch[] = { { PF_ID('P','A','L','T'), 400, 0, 0, 0 } };

#define NCOLORS 8
#define NPENS 12                          /* DrawInfo pens DETAILPEN..BARTRIMPEN */
#define COLORS_OFF 144                    /* pap_Colors: ColorSpec { index, r, g, b } */

/* the multicolour pens: the editor keeps 0..7 and writes 4..7 as 4 + 0xFEF8 = 0xFEFC (PEN_C3) .. 0xFEFF (PEN_C0)
 * (H1+0x1ffa, before PushChunk H1+0x36b8), and reads 0xFEFC..0xFFFF back as 4..7 (H1+0x203a, after the read
 * H1+0x3824 and after the write H1+0x370c) */
static const char *const pen8_names[] = { "0", "1", "2", "3", "4", "5", "6", "7", NULL };
static const s32 pen8_values[] = { 0, 1, 2, 3, 0xFEFC, 0xFEFD, 0xFEFE, 0xFEFF };

#define COLOR(i) { .name = "Color" #i, .label = "Color " #i, .type = KT_RGB, .off = COLORS_OFF + 8 * (i) + 2, \
                   .size = 6, .min = NOR }
/* the pen palettes have 4 or 8 colours (PALETTE_NumColours, H1+0x2a18) */
#define PEN4(i, n, l) { .name = "Pen4." n, .label = l, .type = KT_INT, .off = 16 + 2 * (i), .size = 2, .min = 0, .max = 3 }
#define PEN8(i, n, l) { .name = "Pen8." n, .label = l, .type = KT_ENUM, .off = 80 + 2 * (i), .size = 2, \
                        .names = pen8_names, .values = pen8_values, .min = NOR }
#define PEN(set, i, n, l) PEN##set(i, n, l)
#define PENS(set) \
    PEN(set, 7, "Background", "Background"), PEN(set, 2, "Text", "Text"), \
    PEN(set, 8, "ImportantText", "Important text"), PEN(set, 3, "BrightEdges", "Bright edges"), \
    PEN(set, 4, "DarkEdges", "Dark edges"), PEN(set, 5, "ActiveTitleBars", "Active window title bars"), \
    PEN(set, 6, "ActiveTitles", "Active window titles"), PEN(set, 10, "MenuBackground", "Menu background"), \
    PEN(set, 9, "MenuText", "Menu text"), PEN(set, 0, "Detail", "Detail"), PEN(set, 1, "Block", "Block"), \
    PEN(set, 11, "MenuTrim", "Menu trim")

static const Key keys[] = {
    COLOR(0), COLOR(1), COLOR(2), COLOR(3), COLOR(4), COLOR(5), COLOR(6), COLOR(7),
    PENS(4), PENS(8),
};
#define K_PEN4 NCOLORS
#define K_PEN8 (NCOLORS + NPENS)
#define NSHOWN 9                          /* pens in the editor's list: the first nine of PENS() */

/* Palette 44.16's defaults (InitEdData H1+0x3a10): its 4-bit colour table (D+0x236, each nibble repeated by
 * H1+0x1fc8), indices 0..7 and -1 after them (H1+0x3ac6), the same pens for both sets (D+0x229, H1+0x3ad0), ~0
 * after each list (H1+0x3b18); pap_Reserved zero (BSS) */
static void init(PFile *pf)
{
    static const u16 rgb[NCOLORS][3] = {
        { 0xAAAA, 0xAAAA, 0xAAAA }, { 0x0000, 0x0000, 0x0000 }, { 0xFFFF, 0xFFFF, 0xFFFF },
        { 0x5555, 0x7777, 0xAAAA }, { 0x6666, 0x6666, 0x6666 }, { 0xEEEE, 0xEEEE, 0xEEEE },
        { 0xDDDD, 0x7777, 0x4444 }, { 0xFFFF, 0xEEEE, 0x1111 },
    };
    static const u16 pens4[NPENS] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };
    static const u16 pens8[NPENS] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };
    u32 n;
    int i, j;
    u8 *d = pf_need(pf, &ch[0], &n);
    if (!d) return;
    for (i = 0; i < NPENS; i++) {
        d[16 + 2 * i + 1] = (u8)pens4[i];
        d[80 + 2 * i + 1] = (u8)pens8[i];
    }
    d[16 + 2 * NPENS] = d[16 + 2 * NPENS + 1] = 0xFF;      /* ~0 ends the pen lists */
    d[80 + 2 * NPENS] = d[80 + 2 * NPENS + 1] = 0xFF;
    for (i = 0; i < NCOLORS; i++) {
        u8 *c = d + COLORS_OFF + 8 * i;
        c[1] = (u8)i;
        for (j = 0; j < 3; j++) c[2 + 2 * j] = rgb[i][j] >> 8, c[3 + 2 * j] = (u8)rgb[i][j];
    }
    d[COLORS_OFF + 8 * NCOLORS] = d[COLORS_OFF + 8 * NCOLORS + 1] = 0xFF;   /* index -1 ends the colours */
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
static int tr_done;
#include <gadgets/colorwheel.h>
#include <gadgets/gradientslider.h>
#include <graphics/gfx.h>
#include <libraries/gadtools.h>
#define IN_OBJ(o, x, y) ((x) >= _mleft(o) && (x) <= _mright(o) && (y) >= _mtop(o) && (y) <= _mbottom(o))
#define __NOLIBBASE__
#include <proto/colorwheel.h>
static struct Library *ColorWheelBase;
#include <intuition/icclass.h>
#include <intuition/gadgetclass.h>

/* the DrawInfo pen number of each PENS() entry */
static const unsigned char pen_dri[NPENS] = { 7, 2, 8, 3, 4, 5, 6, 10, 9, 0, 1, 11 };
static const char * set_lab[] = { "4 Color Settings", "Multicolor Settings", NULL };
static const LONG set_lab_id[] = { 20047, 20048, 0 };
static const char * pen_lab[] = {
    "Background", "Text", "Important Text", "Bright Edges", "Dark Edges",
    "Active Window Title Bars", "Active Window Titles", "Menu Background", "Menu Text",
};
static const LONG pen_lab_id[] = { 20023, 20024, 20025, 20026, 20027, 20028, 20029, 20030, 20031, 0 };

static Bind *color_b[NCOLORS], *pen_b[2][NPENS];
static Object *penlist, *setcyc, *sample;
static int cur_color, cur_set = 1, shown_once, hsb_model, set_depth_low;
static Page *ppg;

static ULONG hex2(const char *s)
{
    int v = 0, i;
    for (i = 0; i < 2; i++) {
        int c = s[i];
        v = v * 16 + (c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0');
    }
    return (ULONG)v;
}

/* "#RRGGBB" -> 32-bit components, as MUI wants them */
static void rgb_of(int i, ULONG *rgb)
{
    const char *t = color_b[i] ? value_get(color_b[i]) : "#000000";
    int j;
    if (*t == '#') t++;
    for (j = 0; j < 3; j++) rgb[j] = hex2(t + 2 * j) * 0x01010101UL;
}

static int pen_color(int set, int pen)
{
    return pen_b[set][pen] ? (int)strtol(value_get(pen_b[set][pen]), NULL, 10) : 0;
}

/* ---- the sample: title bar, an active and an inactive window, a menu --- */

struct SampleData { LONG pen[NCOLORS]; int got, excl; };
static struct MUI_CustomClass *sample_class;

/* as the editor (0x3b48): on a screen of 6 planes or more, 8 exclusive pens whose colours follow the edits
 * exactly (SetRGB32); otherwise the best pens (its own "PALETTE" screen and its mapping of Workbench pens 0-3
 * and the top 4 are not done: UniPrefs is one window on the Workbench) */
static void sample_pens(struct IClass *cl, Object *obj, int get_them)
{
    struct SampleData *d = INST_DATA(cl, obj);
    struct Screen *scr = _screen(obj);
    struct ColorMap *cm = scr->ViewPort.ColorMap;
    int i;
    if (d->got && (!get_them || !d->excl)) {
        for (i = 0; i < NCOLORS; i++) if (d->pen[i] >= 0) ReleasePen(cm, d->pen[i]);
        d->got = d->excl = 0;
    }
    if (!get_them) return;
    if (!d->got && GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) >= 6) {
        for (i = 0; i < NCOLORS; i++)
            if ((d->pen[i] = ObtainPen(cm, (ULONG)-1, 0, 0, 0, PEN_EXCLUSIVE | PEN_NO_SETCOLOR)) < 0) break;
        if (i == NCOLORS) d->excl = d->got = 1;
        else while (--i >= 0) ReleasePen(cm, d->pen[i]);
    }
    for (i = 0; i < NCOLORS; i++) {
        ULONG rgb[3];
        rgb_of(i, rgb);
        if (d->excl) SetRGB32(&scr->ViewPort, d->pen[i], rgb[0], rgb[1], rgb[2]);
        else d->pen[i] = ObtainBestPen(cm, rgb[0], rgb[1], rgb[2], OBP_Precision, PRECISION_EXACT, TAG_DONE);
    }
    d->got = 1;
}

static __attribute__((noinline)) void box(struct RastPort *rp, LONG pen, int x0, int y0, int x1, int y1)
{
    if (x1 < x0 || y1 < y0) return;
    SetAPen(rp, pen);
    RectFill(rp, x0, y0, x1, y1);
}

static void bevel(struct RastPort *rp, LONG shine, LONG shadow, int x0, int y0, int x1, int y1)
{
    SetAPen(rp, shine);
    Move(rp, x0, y1); Draw(rp, x0, y0); Draw(rp, x1, y0);
    SetAPen(rp, shadow);
    Move(rp, x1, y0 + 1); Draw(rp, x1, y1); Draw(rp, x0 + 1, y1);
}

static void text_at(struct RastPort *rp, LONG pen, int x, int y, const char *s)
{
    SetAPen(rp, pen);
    Move(rp, x, y + rp->TxBaseline);
    Text(rp, (STRPTR)s, strlen(s));
}

static void frame_box(struct RastPort *rp, LONG shine, LONG shadow, LONG fill, int x0, int y0, int x1, int y1)
{
    if (fill >= 0) box(rp, fill, x0, y0, x1, y1);
    bevel(rp, shine, shadow, x0, y0, x1, y1);
}

static void centred(struct RastPort *rp, LONG pen, int x0, int x1, int y, const char *s)
{
    int w = TextLength(rp, (STRPTR)s, strlen(s));
    text_at(rp, pen, x0 + (x1 - x0 + 1 - w) / 2, y, s);
}

static void dotted(struct RastPort *rp, LONG pen, int x0, int x1, int y)
{
    int x;
    SetAPen(rp, pen);
    for (x = x0; x <= x1; x++) WritePixel(rp, x, y + (x & 1));
}

/* the Amiga key of a menu shortcut: a black cap with a white A */
static void amiga_key(struct RastPort *rp, LONG ink, LONG paper, int x, int y)
{
    static const char *const a[5] = { "...xx..", "..x.x..", ".xxxx..", "x...x..", "x...xx." };
    int i, j;
    box(rp, ink, x, y, x + 11, y + 6);
    SetAPen(rp, paper);
    for (i = 0; i < 5; i++)
        for (j = 0; a[i][j]; j++)
            if (a[i][j] == 'x') WritePixel(rp, x + 3 + j, y + 1 + i);
}

/* a window of the sample: border, title bar gadgets, scroll bars, size gadget */
static void sample_window(struct RastPort *rp, LONG *P, int x0, int y0, int x1, int y1, int th, int active,
                          const char *title, const char *const *lines)
{
    LONG fill = active ? P[FILLPEN] : P[BACKGROUNDPEN], sh = P[SHINEPEN], sd = P[SHADOWPEN];
    int g = th + 2, rb = 14, bb = active ? 10 : 4, i, ly, cy;
    frame_box(rp, sh, sd, fill, x0, y0, x1, y1);
    /* close gadget */
    frame_box(rp, sh, sd, -1, x0, y0, x0 + g - 1, y0 + th);
    box(rp, sd, x0 + g / 2 - 3, y0 + th / 2 - 2, x0 + g / 2 + 2, y0 + th / 2 + 2);
    box(rp, sh, x0 + g / 2 - 2, y0 + th / 2 - 1, x0 + g / 2 + 1, y0 + th / 2 + 1);
    /* zoom and depth gadgets */
    frame_box(rp, sh, sd, -1, x1 - 2 * g - 4, y0, x1 - g - 3, y0 + th);
    frame_box(rp, sh, sd, -1, x1 - g - 2, y0, x1, y0 + th);
    SetAPen(rp, sd);
    Move(rp, x1 - 2 * g + 1, y0 + 3); Draw(rp, x1 - g - 7, y0 + 3); Draw(rp, x1 - g - 7, y0 + th - 3);
    Draw(rp, x1 - 2 * g + 1, y0 + th - 3); Draw(rp, x1 - 2 * g + 1, y0 + 3);
    box(rp, sd, x1 - 2 * g + 2, y0 + 4, x1 - 2 * g + 5, y0 + th - 4);
    Move(rp, x1 - g + 2, y0 + 3); Draw(rp, x1 - 7, y0 + 3); Draw(rp, x1 - 7, y0 + th - 5);
    Draw(rp, x1 - g + 2, y0 + th - 5); Draw(rp, x1 - g + 2, y0 + 3);
    box(rp, sh, x1 - g + 6, y0 + 6, x1 - 4, y0 + th - 3);
    Move(rp, x1 - g + 6, y0 + 6); Draw(rp, x1 - 4, y0 + 6); Draw(rp, x1 - 4, y0 + th - 2);
    Draw(rp, x1 - g + 6, y0 + th - 2); Draw(rp, x1 - g + 6, y0 + 6);
    text_at(rp, active ? P[FILLTEXTPEN] : P[TEXTPEN], x0 + g + 4, y0 + 1, title);
    /* the contents */
    frame_box(rp, sd, sh, P[BACKGROUNDPEN], x0 + 3, y0 + th + 1, x1 - rb, y1 - bb);
    cy = y0 + th + 1 + (y1 - bb - y0 - th - 1 - 3 * rp->TxHeight) / 2;
    for (i = 0; lines[i]; i++)
        centred(rp, i == 0 && active ? P[HIGHLIGHTTEXTPEN] : P[TEXTPEN], x0 + 3, x1 - rb, cy + i * rp->TxHeight, lines[i]);
    /* right border: scroller, arrows, size gadget */
    ly = y1 - 3 * 9;
    frame_box(rp, sh, sd, -1, x1 - rb + 3, y0 + th + 2, x1 - 3, ly - 2);
    for (i = 0; i < 3; i++) {
        int t = ly + i * 9, mx = x1 - rb / 2;
        frame_box(rp, sh, sd, -1, x1 - rb + 1, t, x1 - 1, t + 8);
        SetAPen(rp, sd);
        if (i == 0) { Move(rp, mx - 3, t + 5); Draw(rp, mx, t + 2); Draw(rp, mx + 3, t + 5); }
        else if (i == 1) { Move(rp, mx - 3, t + 3); Draw(rp, mx, t + 6); Draw(rp, mx + 3, t + 3); }
        else { Move(rp, x1 - 3, t + 2); Draw(rp, x1 - 3, t + 6); Draw(rp, x1 - rb + 4, t + 6); Draw(rp, x1 - 3, t + 2); }
    }
    /* bottom border of the active window: a horizontal scroller and its arrows */
    if (active) {
        int b0 = y1 - bb + 2;
        frame_box(rp, sh, sd, -1, x0 + 4, b0, x1 - rb - 26, y1 - 2);
        for (i = 0; i < 2; i++) {
            int l = x1 - rb - 24 + i * 12, my = (b0 + y1 - 2) / 2;
            frame_box(rp, sh, sd, -1, l, b0, l + 11, y1 - 2);
            SetAPen(rp, sd);
            if (!i) { Move(rp, l + 7, my - 2); Draw(rp, l + 4, my); Draw(rp, l + 7, my + 2); }
            else { Move(rp, l + 4, my - 2); Draw(rp, l + 7, my); Draw(rp, l + 4, my + 2); }
        }
    }
}

static void sample_paint(struct RastPort *rp, int x, int y, int w, int h, LONG *P);

static void sample_draw(struct IClass *cl, Object *obj)
{
    struct SampleData *d = INST_DATA(cl, obj);
    LONG P[NPENS];
    int i;
    if (!d->got) return;
    for (i = 0; i < NPENS; i++) P[pen_dri[i]] = d->pen[pen_color(cur_set, i) & (NCOLORS - 1)];
    sample_paint(_rp(obj), _mleft(obj), _mtop(obj), _mwidth(obj), _mheight(obj), P);
}

/* the sample in the pens P (DrawInfo order) */
static void sample_paint(struct RastPort *rp, int x, int y, int w, int h, LONG *P)
{
    const char *const act[] = { TR(20040, "Attention!"), TR(20041, "This is only"), TR(20042, "an example."), NULL };
    const char *const ina[] = { TR(20043, "Click into"), TR(20044, "sample to select"), TR(20045, "a color."), NULL };
    static const LONG item_id[4] = { 20034, 20035, 20036, 20037 };
    static const char *const item_def[4] = { "N\0New...", "O\0Open...", "S\0Save", "Q\0Quit" };
    const char *item[4];
    char key[4];
    int th = rp->TxHeight + 2, ww = (w - 12) / 3;
    int i, wx, wy, wh, iy;
    for (i = 0; i < 4; i++) {                 /* its catalog's texts and keys (20034-20037) */
        char k = 0;
        item[i] = cat_menu(CATALOG, item_id[i], item_def[i] + 2, &k);
        key[i] = k ? k : item_def[i][0];
    }
    SetDrMd(rp, JAM1);
    box(rp, P[BACKGROUNDPEN], x, y, x + w - 1, y + h - 1);
    /* screen title bar */
    box(rp, P[BARBLOCKPEN], x, y, x + w - 1, y + th - 1);
    text_at(rp, P[BARDETAILPEN], x + 4, y + 1, TR(20050, "Screen Title Bar"));
    SetAPen(rp, P[BARTRIMPEN]);
    Move(rp, x, y + th); Draw(rp, x + w - 1, y + th);
    wy = y + th + 4;
    wh = h - th - 6;
    sample_window(rp, P, x + 3, wy, x + 2 + ww, wy + wh - 1, th, 1, TR(20038, "Active"), act);
    sample_window(rp, P, x + 6 + ww, wy, x + 5 + 2 * ww, wy + wh - 1, th, 0, TR(20039, "Inactive"), ina);
    /* menu */
    wx = x + 3 + 2 * (ww + 3);
    box(rp, P[BARBLOCKPEN], wx, wy + th, wx + ww - 1, wy + wh - 1);
    SetAPen(rp, P[BARDETAILPEN]);
    Move(rp, wx, wy + th); Draw(rp, wx + ww - 1, wy + th); Draw(rp, wx + ww - 1, wy + wh - 1);
    Draw(rp, wx, wy + wh - 1); Draw(rp, wx, wy + th);
    box(rp, P[BARDETAILPEN], wx, wy, wx + TextLength(rp, (STRPTR)TR(20033, "Menu"), 4) + 7, wy + th - 1);
    text_at(rp, P[BARBLOCKPEN], wx + 4, wy + 1, TR(20033, "Menu"));
    iy = wy + th + 3;
    for (i = 0; i < 4; i++) {
        int kw = TextLength(rp, (STRPTR)"W", 1);
        text_at(rp, P[BARDETAILPEN], wx + 4, iy, item[i]);
        amiga_key(rp, P[BARDETAILPEN], P[BARBLOCKPEN], wx + ww - kw - 17, iy + (rp->TxHeight - 7) / 2);
        {
            char k[2] = { key[i], 0 };
            text_at(rp, P[BARDETAILPEN], wx + ww - kw - 3, iy, k);
        }
        iy += rp->TxHeight + 1;
        if (i == 1 || i == 2) {         /* the separators */
            dotted(rp, P[BARDETAILPEN], wx + 3, wx + ww - 4, iy);
            iy += 4;
        }
    }
}

#define MUIM_Sample_Update 0x8A600001     /* colours changed: new pens, redraw */
static void pen_clicked(int dri);

/* a click in the sample: the pen drawn there, from a hidden bitmap drawn with the pen numbers */
static int sample_pick(Object *obj, int mx, int my)
{
    struct BitMap *bm = AllocBitMap(_mwidth(obj), _mheight(obj), 4, BMF_CLEAR, NULL);
    struct RastPort rp;
    LONG P[NPENS];
    int i, dri = -1;
    if (!bm) return -1;
    InitRastPort(&rp);
    rp.BitMap = bm;
    SetFont(&rp, _font(obj));
    for (i = 0; i < NPENS; i++) P[i] = i;
    sample_paint(&rp, 0, 0, _mwidth(obj), _mheight(obj), P);
    dri = ReadPixel(&rp, mx, my);
    FreeBitMap(bm);
    return dri;
}

static ULONG sample_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                             register Msg msg __asm("a1"))
{
    switch (msg->MethodID) {
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        DoSuperMethodA(cl, obj, msg);
        m->MinMaxInfo->MinWidth += 240;
        m->MinMaxInfo->DefWidth += 300;
        m->MinMaxInfo->MaxWidth += MUI_MAXMAX;
        m->MinMaxInfo->MinHeight += 84;
        m->MinMaxInfo->DefHeight += 88;
        m->MinMaxInfo->MaxHeight += 100;
        return 0;
    }
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        sample_pens(cl, obj, 1);
        MUI_RequestIDCMP(obj, IDCMP_MOUSEBUTTONS);
        return TRUE;
    case MUIM_Cleanup:
        MUI_RejectIDCMP(obj, IDCMP_MOUSEBUTTONS);
        sample_pens(cl, obj, 0);
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_HandleInput: {
        struct MUIP_HandleInput *hi = (struct MUIP_HandleInput *)msg;
        if (hi->imsg && hi->imsg->Class == IDCMP_MOUSEBUTTONS && hi->imsg->Code == SELECTDOWN &&
            IN_OBJ(obj, hi->imsg->MouseX, hi->imsg->MouseY)) {
            int dri = sample_pick(obj, hi->imsg->MouseX - _mleft(obj), hi->imsg->MouseY - _mtop(obj));
            if (dri >= 0 && dri < NPENS) pen_clicked(dri);
        }
        return 0;
    }
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) sample_draw(cl, obj);
        return 0;
    case MUIM_Sample_Update:
        if (_win(obj) && INST_DATA(cl, obj) && ((struct SampleData *)INST_DATA(cl, obj))->got) {
            sample_pens(cl, obj, 1);
            MUI_Redraw(obj, MADF_DRAWOBJECT);
        }
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static void sample_update(void)
{
    if (sample) DoMethod(sample, MUIM_Sample_Update);
}

/* ---- colours and pens ---------------------------------------------------- */
/* as the 3.9 editor: the colour strip, the wheel with its brightness slider
 * and the Red/Green/Blue rows under it; the pens with their colour, and the
 * strip of the colours a pen can take */

static Object *cstrip, *cstrip4, *cgroup, *pstrip[2], *pgroup, *wheel, *grad, *rgbs[3], *rgbt[3], *rgbl[3];
static struct Library *wheel_base, *grad_base;
static ULONG hue, sat, bri;              /* the colour being edited, 16 bits */
static UWORD grad_pens[7] = { 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF };
static struct ColorMap *grad_cm;

static void rgb8(int i, int *c)
{
    ULONG rgb[3];
    int j;
    rgb_of(i, rgb);
    for (j = 0; j < 3; j++) c[j] = (int)(rgb[j] >> 24);
}

static void rgb2hsb(const int *c, ULONG *h, ULONG *s, ULONG *v)
{
    int mx = c[0], mn = c[0], i;
    LONG d, hh;
    for (i = 1; i < 3; i++) { if (c[i] > mx) mx = c[i]; if (c[i] < mn) mn = c[i]; }
    *v = (ULONG)mx * 257;
    d = mx - mn;
    *s = mx ? (ULONG)(d * 65535L / mx) : 0;
    if (!d) { *h = 0; return; }
    if (mx == c[0]) hh = (LONG)(c[1] - c[2]) * 10923L / d;
    else if (mx == c[1]) hh = 21845L + (LONG)(c[2] - c[0]) * 10923L / d;
    else hh = 43691L + (LONG)(c[0] - c[1]) * 10923L / d;
    if (hh < 0) hh += 65536L;
    *h = (ULONG)hh & 0xFFFF;
}

static void hsb2rgb(ULONG h, ULONG s, ULONG v, int *c)
{
    ULONG sec = h * 6, i = sec >> 16, f = sec & 0xFFFF;
    ULONG p = v * (65535 - s) / 65535, q = v * (65535 - s * f / 65535) / 65535,
          t = v * (65535 - s * (65535 - f) / 65535) / 65535;
    ULONG r, g, b;
    switch (i % 6) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    c[0] = (int)((r + 128) / 257); c[1] = (int)((g + 128) / 257); c[2] = (int)((b + 128) / 257);
}

static void grad_free(void)
{
    int i;
    if (grad_cm)
        for (i = 0; i < 6; i++) if (grad_pens[i] != 0xFFFF) ReleasePen(grad_cm, grad_pens[i]);
    for (i = 0; i < 7; i++) grad_pens[i] = 0xFFFF;
    grad_cm = NULL;
}

/* the brightness slider: the wheel's colour at full brightness down to black */
static void grad_colors(void)
{
    struct Screen *scr;
    int c[3];
    if (!grad || !muiRenderInfo(grad) || !(scr = _screen(grad))) return;
    grad_free();
    grad_cm = scr->ViewPort.ColorMap;
    {   /* the ramp (H1+0x2696): five pens, pen k at brightness (6 - k) / 6 of the wheel's colour, then black (the
         * editor's pens 25..29 and a best pen for black, H1+0x21cc) */
        int k;
        for (k = 0; k < 5; k++) {
            hsb2rgb(hue, sat, (ULONG)(6 - k) * 65535 / 6, c);
            grad_pens[k] = (UWORD)ObtainBestPen(grad_cm, c[0] * 0x01010101UL, c[1] * 0x01010101UL, c[2] * 0x01010101UL,
                                                OBP_Precision, PRECISION_EXACT, TAG_DONE);
        }
        grad_pens[5] = (UWORD)ObtainBestPen(grad_cm, 0, 0, 0, OBP_Precision, PRECISION_EXACT, TAG_DONE);
    }
    set(grad, GRAD_PenArray, (ULONG)grad_pens);
    MUI_Redraw(grad, MADF_DRAWOBJECT);
}

/* the page was filled before its gadgets were made: the slider's pens, later */
HOOK(gradopen_func)
{
    (void)h; (void)o; (void)args;
    grad_colors();
    return 0;
}
HOOKDEF(gradopen_hook, gradopen_func);

/* every view of the 8 colours */
static void colors_shown(void)
{
    ULONG rgb[NCOLORS * 3];
    int i;
    for (i = 0; i < NCOLORS; i++) rgb_of(i, &rgb[3 * i]);
    set(cstrip, PXA_Colors, (ULONG)rgb);
    if (cstrip4) set(cstrip4, PXA_Colors, (ULONG)rgb);
    set(pstrip[0], PXA_Colors, (ULONG)rgb);
    set(pstrip[1], PXA_Colors, (ULONG)rgb);
    DoMethod(penlist, MUIM_List_Redraw, MUIV_List_Redraw_All);
}

/* the three sliders: R G B, or H S B (ConvertRGBToHSB >> 24) in the HSB model */
static void sliders_show(const int *c)
{
    int j, v[3];
    char t[8];
    if (hsb_model) {
        struct ColorWheelRGB r; struct ColorWheelHSB hs;
        r.cw_Red = c[0] * 0x01010101UL; r.cw_Green = c[1] * 0x01010101UL; r.cw_Blue = c[2] * 0x01010101UL;
        if (ColorWheelBase) ConvertRGBToHSB(&r, &hs);
        else { ULONG a, b, d; rgb2hsb(c, &a, &b, &d); hs.cw_Hue = a << 16; hs.cw_Saturation = b << 16; hs.cw_Brightness = d << 16; }
        v[0] = hs.cw_Hue >> 24; v[1] = hs.cw_Saturation >> 24; v[2] = hs.cw_Brightness >> 24;
    } else
        for (j = 0; j < 3; j++) v[j] = c[j];
    for (j = 0; j < 3; j++) {
        nnset(rgbs[j], MUIA_Numeric_Value, v[j]);
        snprintf(t, sizeof(t), "%d", v[j]);
        set(rgbt[j], MUIA_Text_Contents, (ULONG)t);
    }
}

static void controls_show(void)
{
    int c[3];
    rgb8(cur_color, c);
    rgb2hsb(c, &hue, &sat, &bri);
    if (wheel) { nnset(wheel, WHEEL_Hue, hue * 65537UL); nnset(wheel, WHEEL_Saturation, sat * 65537UL); }
    if (grad) nnset(grad, GRAD_CurVal, 65535 - bri);
    sliders_show(c);
    grad_colors();
}

/* a colour taken in 16 bits (the wheel's own values, 0x2c86), the field's high bytes in the bind */
static void color_take16(ULONG r, ULONG g, ULONG b, int sliders)
{
    char t[8];
    int c[3];
    u8 *f;
    if (!color_b[cur_color]) return;
    c[0] = r >> 24; c[1] = g >> 24; c[2] = b >> 24;
    snprintf(t, sizeof(t), "#%02X%02X%02X", c[0], c[1], c[2]);
    value_set(color_b[cur_color], t);
    if (ppg && (f = pf_find(&ppg->st.pf, &ch[0], NULL)) != NULL) {
        u8 *q = f + COLORS_OFF + 8 * cur_color + 2;
        q[0] = r >> 24; q[1] = r >> 16; q[2] = g >> 24; q[3] = g >> 16; q[4] = b >> 24; q[5] = b >> 16;
        ppg->st.changed = 1;
    }
    if (sliders) sliders_show(c);
    else {
        int j; char u[8];
        for (j = 0; j < 3; j++) { LONG v = 0; get(rgbs[j], MUIA_Numeric_Value, &v); snprintf(u, sizeof(u), "%ld", (long)v); set(rgbt[j], MUIA_Text_Contents, (ULONG)u); }
    }
    colors_shown();
    sample_update();
}

static void color_take(const int *c, int sliders)
{
    color_take16(c[0] * 0x01010101UL, c[1] * 0x01010101UL, c[2] * 0x01010101UL, sliders);
}

static LONG pick_func(register struct Hook *h __asm("a0"), register Object *o __asm("a2"), register ULONG *args __asm("a1"));
static struct Hook pick_hook;

static void show_pen(void)
{
    LONG a = 0;
    get(penlist, MUIA_List_Active, &a);
    set(pgroup, MUIA_Group_ActivePage, cur_set);
    set(pstrip[0], MUIA_Disabled, a <= 1);   /* Background and Text: not chosen here (0x30a0) */
    set(pstrip[1], MUIA_Disabled, a <= 1);
    if (a < 0 || a >= NSHOWN) return;
    nnset(pstrip[cur_set], PXA_Pen, pen_color(cur_set, (int)a) & (cur_set ? 7 : 3));
    {   /* the selected colour becomes the pen's (0x2fee) */
        ULONG c[1];
        c[0] = (ULONG)(pen_color(cur_set, (int)a) & (cur_set ? 7 : 3));
        pick_func(&pick_hook, NULL, c);
    }
}

HOOK(pick_func)                    /* a colour of the strip: edit it */
{
    (void)h; (void)o;
    cur_color = (int)args[0];
    if (cur_set == 0 && cur_color > 3) cur_color = 3;
    nnset(cstrip, PXA_Pen, cur_color);
    if (cstrip4) nnset(cstrip4, PXA_Pen, cur_color & 3);
    controls_show();
    return 0;
}
HOOKDEF(pick_hook, pick_func);

HOOK(wheel_func)                   /* hue (0) or saturation (1) on the wheel */
{
    int c[3];
    (void)h; (void)o;
    if (args[0] == 0) hue = (ULONG)args[1] >> 16;
    else sat = (ULONG)args[1] >> 16;
    if (ColorWheelBase) {
        struct ColorWheelHSB hs; struct ColorWheelRGB r;
        hs.cw_Hue = hue * 65537UL; hs.cw_Saturation = sat * 65537UL; hs.cw_Brightness = bri * 65537UL;
        ConvertHSBToRGB(&hs, &r);
        color_take16(r.cw_Red, r.cw_Green, r.cw_Blue, 1);
    } else { hsb2rgb(hue, sat, bri, c); color_take(c, 1); }
    grad_colors();
    return 0;
}
HOOKDEF(wheel_hook, wheel_func);

HOOK(grad_func)                    /* brightness */
{
    int c[3];
    (void)h; (void)o;
    bri = 65535 - ((ULONG)args[0] & 0xFFFF);
    if (ColorWheelBase) {
        struct ColorWheelHSB hs; struct ColorWheelRGB r;
        hs.cw_Hue = hue * 65537UL; hs.cw_Saturation = sat * 65537UL; hs.cw_Brightness = bri * 65537UL;
        ConvertHSBToRGB(&hs, &r);
        color_take16(r.cw_Red, r.cw_Green, r.cw_Blue, 1);
    } else { hsb2rgb(hue, sat, bri, c); color_take(c, 1); }
    return 0;
}
HOOKDEF(grad_hook, grad_func);

HOOK(rgb_func)                     /* a Red, Green or Blue slider */
{
    int c[3], j;
    LONG v;
    (void)h; (void)o; (void)args;
    for (j = 0; j < 3; j++) { v = 0; get(rgbs[j], MUIA_Numeric_Value, &v); c[j] = (int)v; }
    if (hsb_model) {                     /* H S B sliders: through colorwheel's ConvertHSBToRGB */
        struct ColorWheelHSB hs; struct ColorWheelRGB r;
        hs.cw_Hue = c[0] * 0x01010101UL; hs.cw_Saturation = c[1] * 0x01010101UL; hs.cw_Brightness = c[2] * 0x01010101UL;
        if (ColorWheelBase) ConvertHSBToRGB(&hs, &r);
        else { int q[3]; hsb2rgb(c[0] * 257, c[1] * 257, c[2] * 257, q); r.cw_Red = q[0] * 0x01010101UL; r.cw_Green = q[1] * 0x01010101UL; r.cw_Blue = q[2] * 0x01010101UL; }
        color_take16(r.cw_Red, r.cw_Green, r.cw_Blue, 0);
        c[0] = r.cw_Red >> 24; c[1] = r.cw_Green >> 24; c[2] = r.cw_Blue >> 24;
    } else
        color_take(c, 0);
    rgb2hsb(c, &hue, &sat, &bri);
    if (wheel) { nnset(wheel, WHEEL_Hue, hue * 65537UL); nnset(wheel, WHEEL_Saturation, sat * 65537UL); }
    if (grad) nnset(grad, GRAD_CurVal, 65535 - bri);
    grad_colors();
    return 0;
}
HOOKDEF(rgb_hook, rgb_func);

HOOK(penpick_func)                 /* a colour of the pen strip: the selected pen takes it */
{
    LONG a = 0;
    char t[8];
    (void)h; (void)o;
    get(penlist, MUIA_List_Active, &a);
    if (a < 0 || a >= NSHOWN || !pen_b[cur_set][a]) return 0;
    snprintf(t, sizeof(t), "%ld", (long)args[0]);
    value_set(pen_b[cur_set][a], t);
    if (a == 8 && pen_b[cur_set][11]) value_set(pen_b[cur_set][11], t);   /* Menu Text sets BARTRIMPEN too (0x3138) */
    {   /* the selected colour becomes that colour */
        ULONG c[1];
        c[0] = (ULONG)args[0];
        pick_func(&pick_hook, NULL, c);
    }
    DoMethod(penlist, MUIM_List_Redraw, MUIV_List_Redraw_All);
    sample_update();
    return 0;
}
HOOKDEF(penpick_hook, penpick_func);

HOOK(pen_func)
{
    (void)h; (void)o; (void)args;
    show_pen();
    return 0;
}
HOOKDEF(pen_hook, pen_func);

HOOK(set_func)
{
    (void)h; (void)o;
    cur_set = (int)args[0];
    set(cgroup, MUIA_Group_ActivePage, cur_set ? 0 : 1);
    if (cur_set == 0 && cur_color > 3) { ULONG c[1]; c[0] = 3; pick_func(&pick_hook, NULL, c); }   /* H1+0x2fce */
    show_pen();
    DoMethod(penlist, MUIM_List_Redraw, MUIV_List_Redraw_All);
    sample_update();
    return 0;
}
HOOKDEF(set_hook, set_func);

/* a pen of the list: its colour in a box, then its name */
static LONG pendisp_func(register struct Hook *h __asm("a0"), register char **array __asm("a2"),
                         register char *entry __asm("a1"))
{
    static char buf[96];
    int i;
    (void)h;
    if (!entry) return 0;
    for (i = 0; i < NSHOWN; i++)
        if (entry == pen_lab[i]) break;
    if (i < NSHOWN) {
        ULONG rgb[3];
        rgb_of(pen_color(cur_set, i) & (NCOLORS - 1), rgb);
        snprintf(buf, sizeof(buf), "\33I[2:%08lx,%08lx,%08lx] %s", (unsigned long)rgb[0], (unsigned long)rgb[1],
                 (unsigned long)rgb[2], entry);
        array[0] = buf;
    } else
        array[0] = entry;
    return 0;
}
static struct Hook pendisp_hook = { { NULL, NULL }, (APTR)pendisp_func, NULL, NULL };

/* a pen picked in the sample (0x31e2): its row and its colour; pens 0, 1 and 11 have no row */
static void pen_clicked(int dri)
{
    int r, key = -1;
    for (r = 0; r < NPENS; r++) if (pen_dri[r] == dri) key = r;
    if (key < 0) return;
    if (key < NSHOWN) set(penlist, MUIA_List_Active, key);
    else {
        ULONG c[1];
        nnset(penlist, MUIA_List_Active, MUIV_List_Active_Off);
        set(pstrip[0], MUIA_Disabled, TRUE);
        set(pstrip[1], MUIA_Disabled, TRUE);
        c[0] = (ULONG)(pen_color(cur_set, key) & (cur_set ? 7 : 3));
        pick_func(&pick_hook, NULL, c);
    }
}

/* Edit > Presets (H1+0x332c, commands 601..609 of the menu template D+0x3e6): the eight colours of a preset from
 * the table D+0x246 (9 x 8 x 0x00RRGGBB, each gun x 0x101 by H1+0x1fc8), both pen sets their defaults (D+0x229).
 * The table is a copy of the editor's (288 bytes, CRC $c162f043, the same as 3.1's): palette_presets.h */
#define PAL_PRESETS_288
#include "palette_presets.h"
#define presets() pal_presets288

HOOK(preset_func)
{
    static const u16 pens4[NPENS] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };
    const u8 *tab = presets();
    int k = (int)args[0], i, keep = cur_color;
    char t[8];
    (void)h; (void)o;
    if (k == 8) return 0;                   /* the separator is item 8 of the sub-menu */
    if (k > 8) k = 8;                       /* A2024 (609) */
    for (i = 0; i < NCOLORS; i++) {
        const u8 *e = tab + 32 * k + 4 * i;
        cur_color = i;
        color_take16(e[1] * 0x01010101UL, e[2] * 0x01010101UL, e[3] * 0x01010101UL, 0);
    }
    cur_color = keep;
    for (i = 0; i < NPENS; i++) {
        snprintf(t, sizeof(t), "%d", pens4[pen_dri[i]]);
        if (pen_b[0][i]) value_set(pen_b[0][i], t);
        if (pen_b[1][i]) value_set(pen_b[1][i], t);
    }
    controls_show();
    show_pen();
    DoMethod(penlist, MUIM_List_Redraw, MUIV_List_Redraw_All);
    sample_update();
    return 0;
}
HOOKDEF(preset_hook, preset_func);

/* Settings > Slider Color Model: RGB or HSB (ids 610/611) */
HOOK(model_func)
{
    static const LONG id[2][3] = { { 20004, 20005, 20006 }, { 20007, 20008, 20009 } };
    static const char *const def[2][3] = { { "Red:", "Green:", "Blue:" }, { "Hue:", "Saturation:", "Brightness:" } };
    int j;
    (void)h; (void)o;
    hsb_model = (int)args[0] == 1;
    if (ppg) ppg->setmenu.checked = hsb_model;
    for (j = 0; j < 3; j++) set(rgbl[j], MUIA_Text_Contents, (ULONG)TR(id[hsb_model][j], def[hsb_model][j]));
    controls_show();
    return 0;
}
HOOKDEF(model_hook, model_func);

static Object *rgb_row(Object *cols, int j)
{
    const char *const lab[3] = { TR(20004, "Red:"), TR(20005, "Green:"), TR(20006, "Blue:") };
    rgbt[j] = text_fixed("000");
    rgbs[j] = slider(0, 255, 1);
    rgbl[j] = TextObject, MUIA_Text_PreParse, "\33r", MUIA_Text_Contents, lab[j], MUIA_FixWidthTxt, "Brightness:", End;
    DoMethod(cols, OM_ADDMEMBER, (ULONG)rgbl[j]);
    DoMethod(cols, OM_ADDMEMBER, (ULONG)rgbt[j]);
    DoMethod(cols, OM_ADDMEMBER, (ULONG)rgbs[j]);
    DoMethod(rgbs[j], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&rgb_hook);
    return cols;
}

static Object *page(Page *p)
{
    Object *cols;
    LONG wheel_w = 80;
    p->wintitle = TR(20000, "Palette Preferences");
    ppg = p;
    {   /* Edit: ---, Presets > Tint 1 ... Wine 8, ---, A2024 9 (the last two when 0x41000 is available) */
        static const LONG pid[9] = { 20010, 20011, 20012, 20013, 20014, 20015, 20016, 20017, 20018 };
        static const char *const pdef[9] = { "1\0Tint", "2\0Pharaoh", "3\0Sunset", "4\0Ocean", "5\0Steel",
                                             "6\0Chocolate", "7\0Pewter", "8\0Wine", "9\0A2024" };
        static char pkey[9][2];
        int k, n = 0;
        p->edit_after = 1;
        p->edit[0].label = cat_menu(CATALOG, 20003, "Presets", NULL);
        p->edit[0].key = NULL;
        p->edit[0].hook = &preset_hook;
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
        p->setmenu.title = cat_menu(CATALOG, 20019, "Slider Color Model", NULL);
        /* catalog texts " \0RGB", " \0HSB" (no key, built-in table H0+0x433, 0x439): menu texts */
        p->setmenu.item[0] = cat_menu(CATALOG, 20020, "RGB", NULL);
        p->setmenu.item[1] = cat_menu(CATALOG, 20021, "HSB", NULL);
        p->setmenu.item[2] = NULL;
        p->setmenu.checked = hsb_model;
        p->setmenu.hook = &model_hook;
    }
    if (!tr_done) {             /* the lists in the catalog's language, once */
        TRL(set_lab, set_lab_id);
        TRL(pen_lab, pen_lab_id);
        tr_done = 1;
    }
    int i, j;
    if (!sample_class)
        sample_class = MUI_CreateCustomClass(NULL, MUIC_Area, NULL, sizeof(struct SampleData), (APTR)sample_dispatch);
    {   /* the wheel and its slider only on screens of 6 planes or more (H1+0x2088); the wheel 80 high and 80 x
         * Resolution.Y / Resolution.X wide, the slider 16 x 80, both at their minimum size (H1+0x2256..0x2304) */
        struct Screen *scr = LockPubScreen(NULL);
        int depth = scr ? scr->RastPort.BitMap->Depth : 8;
        if (scr) {
            struct DrawInfo *dri = GetScreenDrawInfo(scr);
            if (dri && dri->dri_Resolution.X) wheel_w = 80 * dri->dri_Resolution.Y / dri->dri_Resolution.X;
            if (dri) FreeScreenDrawInfo(scr, dri);
            UnlockPubScreen(NULL, scr);
        }
        if (depth >= 6 && !wheel_base) wheel_base = OpenLibrary((STRPTR)"gadgets/colorwheel.gadget", 39);
        ColorWheelBase = wheel_base;
        if (!shown_once) cur_set = depth > 2;  /* Multicolor above 2 planes (0x3f80) */
        set_depth_low = depth <= 2;
    }
    if (wheel_base && !grad_base) grad_base = OpenLibrary((STRPTR)"gadgets/gradientslider.gadget", 39);
    for (i = 0; i < NCOLORS; i++) color_b[i] = bind(p, keys[i].name, NULL, AD_VALUE, NULL);
    for (i = 0; i < NPENS; i++) {
        pen_b[0][i] = bind(p, keys[K_PEN4 + i].name, NULL, AD_VALUE, NULL);
        pen_b[1][i] = bind(p, keys[K_PEN8 + i].name, NULL, AD_VALUE, NULL);
    }
    sample = sample_class ? NewObject(sample_class->mcc_Class, NULL, TextFrame, TAG_DONE) : NULL;
    cstrip = pixels_new(PXA_Width, 8, PXA_Height, 1, PXA_Depth, 3, PXA_Preview, 3, TextFrame, TAG_DONE);
    cstrip4 = pixels_new(PXA_Width, 4, PXA_Height, 1, PXA_Depth, 2, PXA_Preview, 3, TextFrame, TAG_DONE);   /* 4 Color Settings */
    if (cstrip4)
        DoMethod(cstrip4, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&pick_hook, MUIV_TriggerValue);
    for (j = 0; j < 2; j++) {
        /* PALETTE_NumColours 4 or 8 (H1+0x2a18) */
        pstrip[j] = pixels_new(PXA_Width, j ? 8 : 4, PXA_Height, 1, PXA_Depth, j ? 3 : 2, PXA_Preview, 3, TextFrame, TAG_DONE);
        if (pstrip[j])
            DoMethod(pstrip[j], MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&penpick_hook, MUIV_TriggerValue);
    }
    if (cstrip)
        DoMethod(cstrip, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&pick_hook, MUIV_TriggerValue);
    wheel = wheel_base ? BoopsiObject,
        MUIA_Boopsi_ClassID, "colorwheel.gadget",
        MUIA_Boopsi_MinWidth, wheel_w, MUIA_Boopsi_MinHeight, 80,
        MUIA_Boopsi_MaxWidth, wheel_w, MUIA_Boopsi_MaxHeight, 80,
        MUIA_Boopsi_Remember, WHEEL_Saturation, MUIA_Boopsi_Remember, WHEEL_Hue,
        MUIA_Boopsi_TagScreen, WHEEL_Screen, WHEEL_Screen, NULL,
        WHEEL_Abbrv, (ULONG)TR(20046, "GCBMRY"), WHEEL_MaxPens, 0x62,
        GA_Left, 0, GA_Top, 0, GA_Width, 0, GA_Height, 0,
        ICA_TARGET, ICTARGET_IDCMP, MUIA_FillArea, TRUE, End : NULL;
    grad = grad_base ? BoopsiObject,
        MUIA_Boopsi_ClassID, "gradientslider.gadget",
        MUIA_Boopsi_MinWidth, 16, MUIA_Boopsi_MinHeight, 80,
        MUIA_Boopsi_MaxWidth, 16, MUIA_Boopsi_MaxHeight, 80,
        MUIA_Boopsi_Remember, GRAD_CurVal, MUIA_Boopsi_Remember, GRAD_PenArray,
        GA_Left, 0, GA_Top, 0, GA_Width, 0, GA_Height, 0,
        PGA_Freedom, LORIENT_VERT, GRAD_KnobPixels, 10, GRAD_MaxVal, 65535,
        ICA_TARGET, ICTARGET_IDCMP, MUIA_FillArea, TRUE, End : NULL;
    if (wheel) {
        DoMethod(wheel, MUIM_Notify, WHEEL_Hue, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&wheel_hook, 0, MUIV_TriggerValue);
        DoMethod(wheel, MUIM_Notify, WHEEL_Saturation, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&wheel_hook, 1, MUIV_TriggerValue);
    }
    if (grad)
        DoMethod(grad, MUIM_Notify, GRAD_CurVal, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&grad_hook, MUIV_TriggerValue);
    cols = ColGroup(3), End;
    for (j = 0; j < 3; j++) rgb_row(cols, j);
    penlist = ListObject, InputListFrame, MUIA_List_DisplayHook, (ULONG)&pendisp_hook, End;
    for (i = 0; i < NSHOWN; i++) DoMethod(penlist, MUIM_List_InsertSingle, (ULONG)pen_lab[i], MUIV_List_Insert_Bottom);
    setcyc = CycleObject, MUIA_Cycle_Entries, set_lab, MUIA_Cycle_Active, cur_set, MUIA_Disabled, set_depth_low, End;
    DoMethod(penlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&pen_hook);
    DoMethod(setcyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&set_hook, MUIV_TriggerValue);
    return VGroup,
        sample ? Child : TAG_IGNORE, (ULONG)sample,
        Child, HGroup,
            Child, VGroup,
                Child, cgroup = VGroup, MUIA_Group_PageMode, TRUE, MUIA_Group_ActivePage, cur_set ? 0 : 1,
                    Child, cstrip, Child, cstrip4 ? cstrip4 : HSpace(0), End,
                Child, HGroup,
                    Child, HSpace(0),
                    Child, wheel ? wheel : TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, TR(20052, "No Color Wheel!"), End,
                    Child, HSpace(8),
                    Child, grad ? grad : HSpace(0),
                    Child, HSpace(0),
                    End,
                Child, cols,
                End,
            Child, VGroup,
                Child, setcyc,
                Child, listview(penlist),
                Child, pgroup = VGroup, MUIA_Group_PageMode, TRUE, Child, pstrip[0], Child, pstrip[1], End,
                End,
            End,
        End;
}

/* the binds hold their values now: fill the strips, select colour 0 and the first pen */
static void after(Page *p)
{
    /* the slider's gadget exists once the page is shown: set its pens from the main loop */
    if (app && grad) DoMethod(app, MUIM_Application_PushMethod, (ULONG)grad, 2, MUIM_CallHook, (ULONG)&gradopen_hook);
    ULONG a[1];
    (void)p;
    colors_shown();
    if (!shown_once) {                      /* the start: colour 0, Background; later reads keep them */
        a[0] = 0;
        pick_func(&pick_hook, NULL, a);
        set(penlist, MUIA_List_Active, 0);
        shown_once = 1;
    } else
        controls_show();
    show_pen();
    sample_update();
}

/* Save, Use: the multicolour pens 4..7 written as 0xFEFC..0xFEFF, as the editor writes them (H1+0x1ffa); the
 * keys already hold that form, this catches a raw 4..7 read from another program's file */
static int palette_before(Page *p)
{
    u8 *d = pf_find(&p->st.pf, &ch[0], NULL);
    int i;
    if (!d) return 1;
    for (i = 0; i < NPENS; i++) {
        u8 *q = d + 80 + 2 * i;
        unsigned v = ((unsigned)q[0] << 8) | q[1];
        if (v >= 4 && v <= 7) { v += 0xFEF8; q[0] = (u8)(v >> 8); q[1] = (u8)v; }
    }
    return 1;
}

static void palette_exit(void)
{
    grad_free();
    if (grad_base) CloseLibrary(grad_base);
    if (wheel_base) CloseLibrary(wheel_base);
    grad_base = wheel_base = NULL;
    if (sample_class) MUI_DeleteCustomClass(sample_class);
    sample_class = NULL;
    sample = NULL;
    ColorWheelBase = NULL;
    shown_once = 0;
}

#endif
