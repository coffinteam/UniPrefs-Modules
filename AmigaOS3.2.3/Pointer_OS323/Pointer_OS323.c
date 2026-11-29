/* Pointer_OS323 - Pointer.prefs as AmigaOS 3.2.3 Prefs/Pointer 47.30 (22.3.2025) edits it: the 40 pointer types
 * of intuition V47 (POINTERTYPE_NORMAL .. POINTERTYPE_SMUDGE), each a PNTR chunk with its image, hot spot and a
 * "Default Image" flag (bit 14 of pp_Which); one size and one set of colours for all of them.
 * Offsets are in the 47.30 load file: code hunk 0, "D:" hunk 1 (data + BSS, the code addresses it as a4 + n),
 * "C:" hunk 2 (chip data). docs/pointer-os323-spec-2026-11-24.md has the facts and the original's bugs. */
#include "kit.h"

/* ---- Pointer.prefs: FORM PREF, PRHD (6 zero bytes, 0x535c), then PNTR 39, 38, ... 0 (writer 0x53ca) -------
 * A PNTR: struct PointerPrefs (32 bytes) as kept by the editor (D:0x11e8 + type * 32), pp_Which = type, | 0x4000
 * when the type shows "Default Image" (0x53fa), pp_Size = size index + 5, pp_Width x pp_Height 16 x 24 or 32 x 48
 * (D:0x28ca, D:0x28cc), pp_Depth 2; 3 RGB triples (colours 1-3 of the one table, D:0x1753); 2 planes of
 * BytesPerRow x Height bytes (AllocBitMap(W, H, 2), 0x54be). 137 bytes in low res, 425 in high res (odd: a pad). */
#define PT_N     40                     /* POINTERTYPE_COUNT; the reader takes pp_Which & 0x3fff < 40 (0x515e) */
#define PT_HDR   32
#define PT_IMG   (PT_HDR + 9)
#define PT_BPR(w) ((((w) + 15) >> 4) << 1)
#define PT_LOW   5                      /* pp_Size of "Low Res" (index 0, 0x5440: index + 5) */
#define PT_HIGH  6                      /* "High Res" (index 1) */
#define PT_DEF   0x4000                 /* pp_Which: "Default Image" (0x5400); the reader takes either top bit (0x5174) */
#define PT_CH(t) (PT_N - 1 - (t))       /* chunks[] is in the writer's order: type 39 first */

/* told apart by the low byte of pp_Which (the high byte holds the flag) */
#define PT_SEL(t) { PF_ID('P','N','T','R'), PT_IMG + 96, 17, 1, t }
static const PChunkSel pt_ch[PT_N] = {
    PT_SEL(39), PT_SEL(38), PT_SEL(37), PT_SEL(36), PT_SEL(35), PT_SEL(34), PT_SEL(33), PT_SEL(32), PT_SEL(31),
    PT_SEL(30), PT_SEL(29), PT_SEL(28), PT_SEL(27), PT_SEL(26), PT_SEL(25), PT_SEL(24), PT_SEL(23), PT_SEL(22),
    PT_SEL(21), PT_SEL(20), PT_SEL(19), PT_SEL(18), PT_SEL(17), PT_SEL(16), PT_SEL(15), PT_SEL(14), PT_SEL(13),
    PT_SEL(12), PT_SEL(11), PT_SEL(10), PT_SEL(9), PT_SEL(8), PT_SEL(7), PT_SEL(6), PT_SEL(5), PT_SEL(4),
    PT_SEL(3), PT_SEL(2), PT_SEL(1), PT_SEL(0),
};

static u32 pt_g16(const u8 *p) { return (u32)p[0] << 8 | p[1]; }
static void pt_p16(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static u32 pt_imgsize(u32 w, u32 h) { return (u32)PT_BPR(w) * h * 2; }
static u32 pt_w(int hi) { return hi ? 32 : 16; }
static u32 pt_h(int hi) { return hi ? 48 : 24; }

/* colour c of pixel x,y of an image w x h of depth planes (rows of PT_BPR(w) bytes); 0 past the end */
static int pt_px(const u8 *img, u32 n, u32 w, u32 h, u32 depth, u32 x, u32 y)
{
    u32 bpr = PT_BPR(w), p, o;
    int c = 0;
    for (p = 0; p < depth; p++) {
        o = (p * h + y) * bpr + x / 8;
        if (o < n && (img[o] & (0x80 >> (x & 7)))) c |= 1 << p;
    }
    return c;
}
static void pt_setpx(u8 *img, u32 w, u32 h, u32 x, u32 y, int c)
{
    u32 bpr = PT_BPR(w), pl;
    for (pl = 0; pl < 2; pl++) {
        u8 *b = &img[(pl * h + y) * bpr + x / 8];
        if (c & (1 << pl)) *b |= (u8)(0x80 >> (x & 7));
        else *b &= (u8)~(0x80 >> (x & 7));
    }
}

/* the chunk of type t brought to the writer's form (0x53ca) for size value `size` and the colours col: its
 * image as the reader leaves it in the 32 x 48 drawing area (0x5280: the area cleared, at most 32 x 48 of
 * the file's image blitted at the top left, colours & 3 once written in 2 planes), cut to the drawing size;
 * pp_Which t, | 0x4000 for either top bit; pp_Reserved, pp_YSize, pp_X, pp_Y kept. 0 = out of memory */
static int pt_fix(PFile *pf, int t, u32 size, const u8 *col)
{
    u32 n, w0, h0, d0, nc, x, y, hi = size != PT_LOW, w = pt_w(hi), h = pt_h(hi), sz = pt_imgsize(w, h), off;
    u8 *d = pf_need(pf, &pt_ch[PT_CH(t)], &n), *img, hdr[PT_HDR];
    if (!d) return 0;
    memset(hdr, 0, sizeof(hdr));
    memcpy(hdr, d, n < PT_HDR ? n : PT_HDR);
    w0 = pt_g16(hdr + 20);
    h0 = pt_g16(hdr + 22);
    d0 = pt_g16(hdr + 24);
    nc = d0 < 31 ? (1UL << d0) - 1 : 0;       /* (1 << pp_Depth) - 1 colours (0x51ac) */
    off = PT_HDR + 3 * nc;
    if (!(img = calloc(1, sz))) return 0;
    if (n > off && d0 < 9)
        for (y = 0; y < h0 && y < 48 && y < h; y++)
            for (x = 0; x < w0 && x < 32 && x < w; x++)
                pt_setpx(img, w, h, x, y, pt_px(d + off, n - off, w0, h0, d0, x, y) & 3);
    if (!(d = pf_resize(pf, &pt_ch[PT_CH(t)], PT_IMG + sz))) { free(img); return 0; }
    memcpy(d, hdr, PT_HDR);
    pt_p16(d + 16, (u32)t | (pt_g16(hdr + 16) & 0xC000 ? PT_DEF : 0));
    pt_p16(d + 18, size);
    pt_p16(d + 20, w);
    pt_p16(d + 22, h);
    pt_p16(d + 24, 2);
    memcpy(d + PT_HDR, col, 9);
    memcpy(d + PT_IMG, img, sz);
    free(img);
    return 1;
}

/* after every file read (MF_AFTERLOAD): what the reader (0x537e, 0x5114) and the writer make of it. One size
 * and one colour table for all types: the last chunk read sets them (0x5326, 0x51e6); in the editor's own
 * files that is the Normal one, written last. pp_Size 0 reads as index 0 (written 5). */
static void pt_after_load(PFile *pf)
{
    u32 n, size = PT_LOW;
    u8 col[9] = { 0xE0, 0x40, 0x40, 0x00, 0x00, 0x00, 0xE0, 0xE0, 0xC0 };
    u8 *d = pf_find(pf, &pt_ch[PT_CH(0)], &n);
    int t;
    if (d && n >= PT_HDR) {
        if (pt_g16(d + 18)) size = pt_g16(d + 18);
        if (pt_g16(d + 24) >= 2 && n >= PT_IMG) memcpy(col, d + PT_HDR, 9);
        else if (pt_g16(d + 24) == 1 && n >= PT_HDR + 3) memcpy(col, d + PT_HDR, 3);
    }
    for (t = 0; t < PT_N; t++) pt_fix(pf, t, size, col);
}

/* Size (cycle 30, 0x4870): pp_Size = index + 5 and pp_YSize = 0 or 2 in all 40 headers; the images kept at the
 * top left; back to low res a hot spot of 16 or more pixels (24 down) moves to the last column (row): pp_X -15,
 * pp_Y -23 (0x48d4). The editor does that for the type shown only (bug 5); the module for all of them. */
static int pt_size_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n, v;
    int t;
    u8 *d = pf_find(&st->pf, &pt_ch[PT_CH(0)], &n), col[9];
    (void)k;
    if (!d || n < PT_IMG) return 0;
    v = pt_g16(d + 18);
    memcpy(col, d + PT_HDR, 9);
    for (t = 0; t < PT_N; t++) {
        if (!pt_fix(&st->pf, t, v, col)) {
            snprintf(err, errlen, "Resolution: not enough memory");
            return 10;
        }
        d = pf_find(&st->pf, &pt_ch[PT_CH(t)], &n);
        pt_p16(d + 26, v == PT_HIGH ? 2 : 0);
        if (v != PT_HIGH) {
            u32 x = pt_g16(d + 28), y = pt_g16(d + 30);
            if (x && 65536 - x >= 16) pt_p16(d + 28, (u32)-15 & 0xFFFF);
            if (y && 65536 - y >= 24) pt_p16(d + 30, (u32)-23 & 0xFFFF);
        }
    }
    return 0;
}

/* one colour table (D:0x1750): the Normal chunk's colour into every other one */
static int pt_color_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n, m;
    int t;
    u8 *s = pf_find(&st->pf, &pt_ch[PT_CH(0)], &n), *d;
    if (!s || n < (u32)k->off + 3) return 0;
    for (t = 1; t < PT_N; t++) {
        d = pf_need(&st->pf, &pt_ch[PT_CH(t)], &m);
        s = pf_find(&st->pf, &pt_ch[PT_CH(0)], &n);
        if (!d || !s || m < (u32)k->off + 3) {
            snprintf(err, errlen, "%s: not enough memory", k->name);
            return 10;
        }
        memcpy(d + k->off, s + k->off, 3);
    }
    return 0;
}

/* the planes must fill the drawing size, 2 planes */
static int pt_image_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n, w, h;
    u8 *d = pf_find(&st->pf, &pt_ch[k->chunk], &n);
    if (!d || n < PT_IMG) return 0;
    w = pt_g16(d + 20);
    h = pt_g16(d + 22);
    if (n - PT_IMG != pt_imgsize(w, h)) {
        snprintf(err, errlen, "%s: %lu bytes for a %lu x %lu pointer", k->name, (unsigned long)pt_imgsize(w, h),
                 (unsigned long)w, (unsigned long)h);
        return 10;
    }
    return 0;
}

static const char *const pt_size_names[] = { "LowRes", "HighRes", NULL };
static const s32 pt_size_values[] = { PT_LOW, PT_HIGH };
static const char *const pt_kind_names[] = { "Default", "Custom", NULL };
static const s32 pt_kind_values[] = { 1, 0 };           /* pp_Which bit 14 (mask 0xc000, 0x5174) */

/* per type: the cycle "Default Image" / "Custom Image" (37, 0x4908), the hot spot as Set Point leaves it (pp_X,
 * pp_Y = minus the sketchboard's SGA_HotSpot, 0x57f2: 0 to -31, 0 to -47), the image */
#define PT_PTR(t, P) \
    { .name = P ".Kind", .label = P ": image", .type = KT_ENUM, .chunk = PT_CH(t), .off = 16, .size = 2, \
      .mask = 0xC000, .names = pt_kind_names, .values = pt_kind_values, .min = NOR, \
      .help = "Default Image (the system's) or Custom Image (the one below)" }, \
    { .name = P ".HotX", .label = P ": hot spot x", .type = KT_INT, .chunk = PT_CH(t), .off = 28, .size = 2, \
      .flags = KF_SIGNED, .min = -31, .max = 0, .help = "Minus the hot spot's column" }, \
    { .name = P ".HotY", .label = P ": hot spot y", .type = KT_INT, .chunk = PT_CH(t), .off = 30, .size = 2, \
      .flags = KF_SIGNED, .min = -47, .max = 0, .help = "Minus the hot spot's row" }, \
    { .name = P ".Image", .label = P ": image", .type = KT_BYTES, .chunk = PT_CH(t), .off = PT_IMG, .size = 0, \
      .min = NOR, .hook = pt_image_hook, .help = "2 planes in hex: 16x24 (96 bytes) or 32x48 (384 bytes)" }

#define PT_KRES 0                       /* Resolution, Color1..3, then 4 keys per type, in type order */
#define PT_KCOL 1
#define PT_KPTR 4
#define PT_KPER 4
static const Key pt_keys[] = {
    { .name = "Resolution", .label = "Size", .type = KT_ENUM, .chunk = PT_CH(0), .off = 18, .size = 2,
      .names = pt_size_names, .values = pt_size_values, .min = NOR, .hook = pt_size_hook,
      .help = "All pointers: 16x24 low res or 32x48 high res pixels" },
    { .name = "Color1", .label = "Colour 1", .type = KT_RGB, .chunk = PT_CH(0), .off = 32, .size = 3, .min = NOR,
      .hook = pt_color_hook },
    { .name = "Color2", .label = "Colour 2", .type = KT_RGB, .chunk = PT_CH(0), .off = 35, .size = 3, .min = NOR,
      .hook = pt_color_hook },
    { .name = "Color3", .label = "Colour 3", .type = KT_RGB, .chunk = PT_CH(0), .off = 38, .size = 3, .min = NOR,
      .hook = pt_color_hook },
    PT_PTR(0, "Normal"), PT_PTR(1, "Busy"), PT_PTR(2, "Alias"), PT_PTR(3, "Cell"), PT_PTR(4, "ColumnResize"),
    PT_PTR(5, "ContextMenu"), PT_PTR(6, "Copy"), PT_PTR(7, "Crosshair"), PT_PTR(8, "DragAndDrop"),
    PT_PTR(9, "ResizeEast"), PT_PTR(10, "ResizeHorizontal"), PT_PTR(11, "Hand"), PT_PTR(12, "Help"),
    PT_PTR(13, "Link"), PT_PTR(14, "Menu"), PT_PTR(15, "NoDrop"), PT_PTR(16, "None"),
    PT_PTR(17, "ResizeNorthEast"), PT_PTR(18, "ResizeDiagonalFwd"), PT_PTR(19, "ResizeNorth"),
    PT_PTR(20, "ResizeVertical"), PT_PTR(21, "ResizeNorthWest"), PT_PTR(22, "ResizeDiagonalBwd"),
    PT_PTR(23, "NotAllowed"), PT_PTR(24, "Progress"), PT_PTR(25, "RowResize"), PT_PTR(26, "ScrollAll"),
    PT_PTR(27, "ResizeSouthEast"), PT_PTR(28, "ResizeSouth"), PT_PTR(29, "ResizeSouthWest"),
    PT_PTR(30, "TextArea"), PT_PTR(31, "VerticalText"), PT_PTR(32, "ResizeWest"), PT_PTR(33, "ZoomIn"),
    PT_PTR(34, "ZoomOut"), PT_PTR(35, "Pen"), PT_PTR(36, "Rotate"), PT_PTR(37, "Eraser"), PT_PTR(38, "Select"),
    PT_PTR(39, "Smudge"),
};

/* defaults (0x559c, the start-up state D:0xc00): every header zero but pp_Depth 2 of Normal and Busy and the
 * Busy hot spot -5,0 (0x567a); colours 0-3 from 0x5372: 000000 (not written), E04040, 000000, E0E0C0; the
 * Normal and Busy images: a 16 x 16 two-plane image each at the top left, where the editor puts the two of its
 * chip hunk (C:0x00/0x20 at x 0, C:0x40/0x60 at x 32, 0x55fc-0x5676): the AmigaOS default pointers copied (common/pointer_art.h,
 * from tools/pointer_art.py), nothing read from SYS:Prefs/Pointer; the other 38 images empty. Written by 0x53ca
 * as low res 16 x 24 (pp_Size 0 -> 5), depth 2; every type "Default Image": the start-up read (0x537e, also when
 * no file is found) sets all 40 flags (0x5388). */
#ifndef AP_NO_GUI
#include "pointer_art.h"
#include "pointer323_art.h"
#endif
static void pt_init(PFile *pf)
{
    static const u8 col[9] = { 0xE0, 0x40, 0x40, 0x00, 0x00, 0x00, 0xE0, 0xE0, 0xC0 };
    int t;
#ifndef AP_NO_GUI
    const u8 *img = ptr_art_default;
#endif
    for (t = 0; t < PT_N; t++) {
        u8 *d = pf_resize(pf, &pt_ch[PT_CH(t)], PT_IMG + 96);
        if (!d) continue;
        memset(d, 0, PT_IMG + 96);
        pt_p16(d + 16, (u32)t | PT_DEF);
        pt_p16(d + 18, PT_LOW);
        pt_p16(d + 20, 16);
        pt_p16(d + 22, 24);
        pt_p16(d + 24, 2);
        if (t == 1) pt_p16(d + 28, (u32)-5 & 0xFFFF);
        memcpy(d + PT_HDR, col, 9);
#ifndef AP_NO_GUI
        if (t < 2) {
            memcpy(d + PT_IMG, img + t * 0x40, 0x20);              /* plane 0: rows 0-15 of 24 */
            memcpy(d + PT_IMG + 48, img + t * 0x40 + 0x20, 0x20);  /* plane 1 */
        }
#endif
    }
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers (code hunk table 0x141e) */
#include <datatypes/datatypes.h>
#include <datatypes/pictureclass.h>
#include <graphics/displayinfo.h>
#include <intuition/pointerclass.h>
#include <libraries/gadtools.h>

struct Library *DataTypesBase;

/* ---- the page --------------------------------------------------------------
 * As the editor's window (0x3160, gadget table 0x2706, created by 0x3a06): at the left the list of the 40 types
 * (GadTools listview 29, in the order of the table 0x24f6, texts 17015, 17016, 17023-17060), below it the cycle
 * "Default Image" / "Custom Image" (37, 17067/17068), the Size cycle (30, Low Res / High Res, 17018/17019; only
 * with cybergraphics.library 41 or a display that can change the sprite resolution, 0x3b32) and the Red, Green,
 * Blue sliders (25-27, 17011-17013; levels of the display's bits per gun, 0x3848); in the middle two columns of
 * image buttons (penmap images of D:0x4, 0x34de): hot spot 22 and freehand 34, fill 36 and line 35, select 38
 * and move 39, erase 21 and undo 17, the 4-colour palette (24) and the preview toggle (20); at the right the
 * sketchboard (28: 16 x 24 or 32 x 48 cells, 0x3c5a). Edit menu (0x25e6): Cut, Copy, Paste, Erase, Undo, Redo,
 * Load Image..., Reset Colors. */

static Page *pg;
static Object *lv, *lst, *kindcyc, *sizecyc, *strip, *edgrp, *ed[2], *sl[3], *btn[9];
static int cur, hi, pen, tool = 1, bits[3] = { 8, 8, 8 }, sizes, tr_done, built;
static u8 area[PT_N][384];               /* the 32 x 48 drawing area of each type (D:0x16e8, 1280 x 48) */
static struct FileRequester *fr;
static char img_path[300];               /* the last image opened (D:0x28d8) */
static Object *pv_obj;                   /* the preview pointer (D:0x2ada) */
static struct BitMap *pv_bm;
static struct Window *pv_win;
static struct Screen *pv_scr;
static char rgb_lab[3][24];

/* the list's order (0x24f6): its entry i shows type order[i] */
static const UBYTE order[PT_N] = { 0, 1, 24, 14, 5, 12, 2, 6, 13, 8, 15, 23, 3, 4, 25, 19, 17, 9, 27, 28, 29, 32, 21,
                                   20, 18, 10, 22, 33, 34, 36, 26, 38, 30, 31, 7, 35, 37, 11, 39, 16 };
static const char *type_lab[PT_N + 1] = {
    "Normal", "Busy", "Alias", "Cell", "Column Resize", "Context Menu", "Copy", "Crosshair", "Drag and Drop",
    "Resize East", "Resize Horizontal", "Hand", "Help", "Link", "Menu", "No Drop", "None", "Resize NorthEast",
    "Resize Diagonal Fwd", "Resize North", "Resize Vertical", "Resize NorthWest", "Resize Diagonal Bwd",
    "Not Allowed", "Progress", "Row Resize", "Scroll All", "Resize SouthEast", "Resize South", "Resize SouthWest",
    "Text Area", "Vertical Text", "Resize West", "Zoom In", "Zoom Out", "Pen", "Rotate", "Eraser", "Select", "Smudge",
    NULL };
static LONG type_id[PT_N + 1];           /* 17015, 17016, then 17023 + type - 2 (0x2546) */
static const char *kind_lab[] = { "Default Image", "Custom Image", NULL };
static const LONG kind_id[] = { 17067, 17068, 0 };
static const char *size_lab[] = { "Low Res", "High Res", NULL };
static const LONG size_lab_id[] = { 17018, 17019, 0 };

/* the image buttons: gadget id, penmap image (0x3568-0x35d8), toggle (Activation TOGGLESELECT, 0x3a82) */
enum { B_HOT, B_FREE, B_FILL, B_LINE, B_SELECT, B_MOVE, B_ERASE, B_UNDO, B_PREVIEW };
static const UBYTE btn_img[9] = { 0, 1, 3, 2, 6, 7, 5, 4, 8 };
static const char *const btn_txt[9] = { "+", "~", "F", "/", "[]", "<>", "E", "U", "P" };   /* without the images */

static u8 *chunk(int t, u32 *n) { return pf_find(&pg->st.pf, &pt_ch[PT_CH(t)], n); }

static int hexval(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
static u32 unhex(const char *t, u8 *out, u32 max)
{
    u32 n = 0;
    while (t && t[0] && t[1] && n < max && hexval(t[0]) >= 0 && hexval(t[1]) >= 0) {
        out[n++] = (u8)(hexval(t[0]) * 16 + hexval(t[1]));
        t += 2;
    }
    return n;
}
static char *tohex(const u8 *b, u32 n)
{
    static const char dig[] = "0123456789ABCDEF";
    char *t = malloc(2 * n + 1);
    u32 i;
    if (!t) return NULL;
    for (i = 0; i < n; i++) { t[2 * i] = dig[b[i] >> 4]; t[2 * i + 1] = dig[b[i] & 15]; }
    t[2 * n] = 0;
    return t;
}

static void error(LONG id, const char *def)
{
    MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)TR(22, "OK"), (STRPTR)"%s", (ULONG)TR(id, def));
}

/* colour c (1-3) of the one table */
static void color_of(int c, int *rgb)
{
    u32 n;
    u8 *d = chunk(0, &n);
    int j;
    for (j = 0; j < 3; j++) rgb[j] = d && n >= PT_IMG ? d[PT_HDR + 3 * (c - 1) + j] : 0;
}

/* the screen's pen 0: colour 0 is transparent and shows the background */
static void color0(int *rgb)
{
    ULONG c[3] = { 0, 0, 0 };
    struct Screen *s = strip && muiRenderInfo(strip) ? _screen(strip) : NULL;
    if (s) GetRGB32(s->ViewPort.ColorMap, 0, 1, c);
    rgb[0] = (int)(c[0] >> 24); rgb[1] = (int)(c[1] >> 24); rgb[2] = (int)(c[2] >> 24);
}

static void show_colors(void)
{
    ULONG rgb[12];
    int i, j, c[3];
    rgb[0] = rgb[1] = rgb[2] = 0;
    for (i = 1; i < 4; i++) {
        color_of(i, c);
        for (j = 0; j < 3; j++) rgb[3 * i + j] = (ULONG)c[j] * 0x01010101UL;
    }
    set(strip, PXA_Colors, (ULONG)rgb);
    set(ed[0], PXA_Colors, (ULONG)rgb);
    set(ed[1], PXA_Colors, (ULONG)rgb);
}

/* a gun's level <-> 8 bits (0x298a: the level repeated down to 8 bits; 0x3880: the top bits) */
static int from_level(int l, int b)
{
    int v, r = 0;
    if (b >= 8) return l;
    for (v = l << (8 - b); v; v >>= b) r |= v;
    return r & 255;
}

/* the sliders show the selected colour; ghosted while colour 0 is selected (0x384e) */
static void sliders(void)
{
    int c[3] = { 0, 0, 0 }, j;
    if (pen > 0) color_of(pen, c);
    for (j = 0; j < 3; j++) {
        nnset(sl[j], MUIA_Numeric_Value, c[j] >> (8 - bits[j]));
        set(sl[j], MUIA_Disabled, pen == 0);
    }
}

/* the image of the type shown, as the drawing size: from its area */
static void area_cut(int t, u8 *img)
{
    u32 x, y, w = pt_w(hi), h = pt_h(hi);
    memset(img, 0, pt_imgsize(w, h));
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) pt_setpx(img, w, h, x, y, pt_px(area[t], 384, 32, 48, 2, x, y));
}

/* the chunk's image of type t from its area (the writer's blit, 0x54fa) */
static void area_to_chunk(int t)
{
    u32 n, sz = pt_imgsize(pt_w(hi), pt_h(hi));
    u8 *d = chunk(t, &n);
    if (d && n == PT_IMG + sz) area_cut(t, d + PT_IMG);
}

/* the type shown into the editor of the drawing size (0x5690), its controls as the type is (0x4444) */
static void show_type(void)
{
    u32 n, sz = pt_imgsize(pt_w(hi), pt_h(hi));
    u8 *d = chunk(cur, &n), img[384];
    char *t;
    int def = d && n >= PT_HDR && (pt_g16(d + 16) & 0xC000), i;
    area_cut(cur, img);
    if ((t = tohex(img, sz)) != NULL) { set(ed[hi], PXA_Data, (ULONG)t); free(t); }
    set(ed[hi], PXA_HotX, d && n >= PT_HDR ? -(WORD)pt_g16(d + 28) : 0);
    set(ed[hi], PXA_HotY, d && n >= PT_HDR ? -(WORD)pt_g16(d + 30) : 0);
    set(ed[hi], PXA_SetPoint, tool == B_HOT);
    set(edgrp, MUIA_Group_ActivePage, hi);
    nnset(kindcyc, MUIA_Cycle_Active, def ? 0 : 1);
    /* "Default Image": the drawing tools and the sketchboard ghosted, the preview stays (0x4444) */
    for (i = 0; i < 8; i++) if (btn[i]) set(btn[i], MUIA_Disabled, def || i == B_SELECT || i == B_MOVE);
    set(ed[0], MUIA_Disabled, def);
    set(ed[1], MUIA_Disabled, def);
}

static void preview(int on);

/* any other gadget or menu ends a preview (0x45ee) */
static void stop_preview(void)
{
    if (!pv_obj) return;
    preview(0);
    if (btn[B_PREVIEW]) nnset(btn[B_PREVIEW], MUIA_Selected, FALSE);
}

/* drawn on, or the hot spot set (0x575a: the sketchboard's bitmap and SGA_HotSpot back into the state) */
HOOK(draw_func)
{
    int j = (int)args[0];
    char *s = NULL, v[12];
    LONG x = 0, y = 0;
    u8 img[384];
    u32 w = pt_w(j), hh = pt_h(j), sz = pt_imgsize(w, hh), xx, yy, n;
    u8 *d;
    (void)h; (void)o;
    if (j != hi) return 0;
    stop_preview();
    get(ed[j], PXA_Data, &s);
    memset(img, 0, sizeof(img));
    if (s && unhex(s, img, sz) == sz) {
        for (yy = 0; yy < hh; yy++)
            for (xx = 0; xx < w; xx++) pt_setpx(area[cur], 32, 48, xx, yy, pt_px(img, sz, w, hh, 2, xx, yy));
        if ((d = chunk(cur, &n)) != NULL && n == PT_IMG + sz && memcmp(d + PT_IMG, img, sz)) {
            memcpy(d + PT_IMG, img, sz);
            pg->st.changed = 1;
        }
    }
    get(ed[j], PXA_HotX, &x);
    get(ed[j], PXA_HotY, &y);
    if ((d = chunk(cur, &n)) != NULL && n >= PT_HDR && x >= 0 && y >= 0 &&
        ((WORD)pt_g16(d + 28) != -x || (WORD)pt_g16(d + 30) != -y)) {
        char err[100];
        snprintf(v, sizeof(v), "%ld", (long)-x);
        key_set(&pg->st, &pt_keys[PT_KPTR + cur * PT_KPER + 1], v, err, sizeof(err));
        snprintf(v, sizeof(v), "%ld", (long)-y);
        key_set(&pg->st, &pt_keys[PT_KPTR + cur * PT_KPER + 2], v, err, sizeof(err));
    }
    if (tool == B_HOT) set(ed[j], PXA_SetPoint, TRUE);     /* the hot spot tool stays chosen (SGTOOL_HOTSPOT) */
    return 0;
}
HOOKDEF(draw_hook, draw_func);

HOOK(type_func)                         /* the list (29, 0x4832) */
{
    LONG a = MUIV_List_Active_Off;
    (void)h; (void)o; (void)args;
    get(lst, MUIA_List_Active, &a);
    if (a < 0 || a >= PT_N) return 0;
    stop_preview();
    cur = order[a];
    show_type();
    return 0;
}
HOOKDEF(type_hook, type_func);

HOOK(kind_func)                         /* Default Image / Custom Image (37, 0x4908 -> 0x4444) */
{
    char err[100];
    (void)h; (void)o;
    stop_preview();
    key_set(&pg->st, &pt_keys[PT_KPTR + cur * PT_KPER], args[0] ? "Custom" : "Default", err, sizeof(err));
    show_type();
    return 0;
}
HOOKDEF(kind_hook, kind_func);

HOOK(size_func)                         /* Size (30, 0x4870) */
{
    int nh = (int)args[0] ? 1 : 0, t;
    char err[100];
    (void)h; (void)o;
    if (nh == hi) return 0;
    stop_preview();
    key_set(&pg->st, &pt_keys[PT_KRES], nh ? "HighRes" : "LowRes", err, sizeof(err));
    hi = nh;
    for (t = 0; t < PT_N; t++) area_to_chunk(t);           /* the area keeps what low res does not show */
    show_type();
    return 0;
}
HOOKDEF(size_hook_gui, size_func);

static void pick_tool(int b)
{
    int i;
    for (i = 0; i < 6; i++) if (btn[i]) nnset(btn[i], MUIA_Selected, i == b);
    tool = b;
    set(ed[0], PXA_SetPoint, b == B_HOT);
    set(ed[1], PXA_SetPoint, b == B_HOT);
    if (b != B_HOT) {
        LONG pt = b == B_FILL ? PXT_FILL : b == B_LINE ? PXT_LINE : PXT_FREE;
        set(ed[0], PXA_Tool, pt);
        set(ed[1], PXA_Tool, pt);
    }
}

/* erase (21, 0x4bdc: SGM_Clear in colour 0) */
static void erase(void)
{
    set(ed[hi], PXA_Clear, TRUE);
    draw_func(NULL, NULL, (ULONG[]){ (ULONG)hi });
}

HOOK(btn_func)                          /* the image buttons (0x45d8: 17, 20, 21, 22, 34-36, 38, 39) */
{
    int b = (int)args[0];
    (void)h; (void)o;
    if (b != B_PREVIEW) stop_preview();
    switch (b) {
    case B_ERASE: erase(); break;
    case B_UNDO: set(ed[hi], PXA_Undo, TRUE); draw_func(NULL, NULL, (ULONG[]){ (ULONG)hi }); break;
    case B_PREVIEW: preview((int)args[1]); break;
    default:
        if (args[1]) pick_tool(b);
        else if (b == tool) nnset(btn[b], MUIA_Selected, TRUE);     /* one tool is always chosen (0x4340) */
        break;
    }
    return 0;
}
HOOKDEF(btn_hook, btn_func);

HOOK(pen_func)                          /* the palette (24, 0x473c) */
{
    (void)h; (void)o;
    stop_preview();
    pen = (int)args[0] & 3;
    set(ed[0], PXA_Pen, pen);
    set(ed[1], PXA_Pen, pen);
    sliders();
    return 0;
}
HOOKDEF(pen_hook, pen_func);

HOOK(rgb_func)                          /* Red, Green, Blue (25-27, 0x476e) */
{
    int c[3], j;
    char t[8], err[100];
    (void)h; (void)o; (void)args;
    if (pen < 1) return 0;
    stop_preview();
    color_of(pen, c);
    for (j = 0; j < 3; j++) {
        LONG v = 0;
        get(sl[j], MUIA_Numeric_Value, &v);
        /* each gun with its own bits (blue with the green ones in the editor, 0x47b8: bug 7) */
        if ((c[j] >> (8 - bits[j])) != v) c[j] = from_level((int)v, bits[j]);
    }
    snprintf(t, sizeof(t), "#%02X%02X%02X", c[0], c[1], c[2]);
    key_set(&pg->st, &pt_keys[PT_KCOL + pen - 1], t, err, sizeof(err));
    show_colors();
    return 0;
}
HOOKDEF(rgb_hook, rgb_func);

HOOK(resetcol_func)                     /* Reset Colors (menu 23, 0x432e): the colours of start-up */
{
    u32 n;
    u8 *d = pg->start_ok ? pf_find(&pg->start.pf, &pt_ch[PT_CH(0)], &n) : NULL;
    char t[8], err[100];
    int c;
    (void)h; (void)o; (void)args;
    if (!d || n < PT_IMG) return 0;
    for (c = 0; c < 3; c++) {
        snprintf(t, sizeof(t), "#%02X%02X%02X", d[PT_HDR + 3 * c], d[PT_HDR + 3 * c + 1], d[PT_HDR + 3 * c + 2]);
        key_set(&pg->st, &pt_keys[PT_KCOL + c], t, err, sizeof(err));
        d = pf_find(&pg->start.pf, &pt_ch[PT_CH(0)], &n);
    }
    show_colors();
    sliders();
    return 0;
}
HOOKDEF(resetcol_hook, resetcol_func);

/* ---- preview (20 or the space bar, 0x3f52): the window's pointer is the one drawn -------------------------- */

static void set_sprite_colors(struct Screen *scr, const u8 *col)
{
    int c;
    for (c = 0; c < 3; c++)                /* sprite colours 17-19 (0x408c) */
        SetRGB32(&scr->ViewPort, 17 + c, col[3 * c] * 0x01010101UL, col[3 * c + 1] * 0x01010101UL,
                 col[3 * c + 2] * 0x01010101UL);
}

static void preview(int on)
{
    u32 n, x, y, w = pt_w(hi), hh = pt_h(hi);
    u8 *d = chunk(cur, &n), img[384];
    if (pv_obj) {
        u8 *s = pg->start_ok ? pf_find(&pg->start.pf, &pt_ch[PT_CH(0)], &n) : NULL;
        SetWindowPointer(pv_win, TAG_DONE);
        DisposeObject(pv_obj);
        pv_obj = NULL;
        if (s && n >= PT_IMG) set_sprite_colors(pv_scr, s + PT_HDR);    /* the colours of start-up (0x4198) */
    }
    if (pv_bm) { FreeBitMap(pv_bm); pv_bm = NULL; }
    if (!on || !d || n < PT_IMG || !muiRenderInfo(ed[hi])) return;
    pv_win = _window(ed[hi]);
    pv_scr = pv_win->WScreen;
    if (!(pv_bm = AllocBitMap(w, hh, 2, BMF_CLEAR, NULL))) return;
    area_cut(cur, img);
    for (y = 0; y < hh; y++)
        for (x = 0; x < w; x++) {
            int c = pt_px(img, sizeof(img), w, hh, 2, x, y), p;
            for (p = 0; p < 2; p++)
                if (c & (1 << p)) pv_bm->Planes[p][y * pv_bm->BytesPerRow + x / 8] |= (UBYTE)(0x80 >> (x & 7));
        }
    pv_obj = NewObject(NULL, (STRPTR)"pointerclass", POINTERA_BitMap, (ULONG)pv_bm,
                       POINTERA_XOffset, (LONG)(WORD)pt_g16(d + 28), POINTERA_YOffset, (LONG)(WORD)pt_g16(d + 30),
                       POINTERA_WordWidth, (w + 15) >> 4, POINTERA_XResolution, pt_g16(d + 18),
                       POINTERA_YResolution, hi ? POINTERYRESN_HIGH : POINTERYRESN_DEFAULT, TAG_DONE);
    if (!pv_obj) return;
    set_sprite_colors(pv_scr, d + PT_HDR);
    SetWindowPointer(pv_win, WA_Pointer, (ULONG)pv_obj, TAG_DONE);
}

/* ---- clipboard and images (datatypes) ------------------------------------ */

/* Copy (14, 0x4c60): a picture into the clipboard. The editor copies the area selected with the Select tool;
 * the module, which has no selection, the whole pointer shown: its size, 2 planes, colour 0 the screen's
 * background, 1-3 the pointer's colours. 0 = done, else a catalog number */
static LONG copy(void)
{
    u32 w = pt_w(hi), hh = pt_h(hi), x, y;
    struct BitMap *bm;
    struct BitMapHeader *bmh = NULL;
    struct ColorRegister *cm = NULL;
    ULONG *cr = NULL;
    struct RastPort rp;
    struct dtGeneral msg;
    Object *dto;
    u8 img[384];
    int i, c[3];
    LONG r = 17002;
    if (!DataTypesBase) return 32;
    area_cut(cur, img);
    if (!(bm = AllocBitMap(w, hh, 2, BMF_CLEAR, NULL))) return 24;
    dto = NewDTObject((APTR)"Pointer_Prefs", DTA_SourceType, DTST_RAM, DTA_GroupID, GID_PICTURE,
                      PDTA_NumColors, 4, PDTA_BitMap, (ULONG)bm, PDTA_ModeID, 0, TAG_DONE);
    if (!dto) { FreeBitMap(bm); return 24; }
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_ColorRegisters, (ULONG)&cm, PDTA_CRegs, (ULONG)&cr,
                   TAG_DONE) == 3 && bmh && cm && cr) {
        bmh->bmh_Width = (UWORD)w; bmh->bmh_Height = (UWORD)hh; bmh->bmh_Depth = 2;
        bmh->bmh_PageWidth = 320; bmh->bmh_PageHeight = 200;          /* 0x4d6e */
        for (i = 0; i < 4; i++) {
            if (i) color_of(i, c);
            else color0(c);
            cm[i].red = (UBYTE)c[0]; cm[i].green = (UBYTE)c[1]; cm[i].blue = (UBYTE)c[2];
            cr[3 * i] = (ULONG)c[0] * 0x01010101UL; cr[3 * i + 1] = (ULONG)c[1] * 0x01010101UL;
            cr[3 * i + 2] = (ULONG)c[2] * 0x01010101UL;
        }
        InitRastPort(&rp);
        rp.BitMap = bm;
        for (y = 0; y < hh; y++)
            for (x = 0; x < w; x++)
                if ((i = pt_px(img, sizeof(img), w, hh, 2, x, y)) != 0) {
                    SetAPen(&rp, (ULONG)i);
                    WritePixel(&rp, (LONG)x, (LONG)y);
                }
        msg.MethodID = DTM_COPY;
        msg.dtg_GInfo = NULL;
        if (DoDTMethodA(dto, NULL, NULL, (Msg)&msg)) r = 0;
    }
    DisposeDTObject(dto);
    return r;
}

/* Paste (15) and Load Image... (19) (0x4e9e): the picture, remapped onto the pointer's colours (PDTA_Remap,
 * PDTA_SparseTable of the editor's pens), becomes a layer the user moves with the Move tool; the module puts
 * it at the top left of the pointer at once, each pixel the nearest of colour 0 (the background) and the
 * pointer's colours, at most 32 x 48 */
static LONG paste(int clip, const char *path)
{
    struct gpLayout gpl;
    struct BitMapHeader *bmh = NULL;
    struct BitMap *bm = NULL;
    ULONG *cr = NULL, ncol = 0;
    struct RastPort rp;
    Object *dto;
    int pal[4][3], i, j;
    u32 x, y, w, hh;
    LONG r = 17002;
    if (!DataTypesBase) return 32;
    dto = NewDTObject(clip ? (APTR)0 : (APTR)path, DTA_SourceType, clip ? DTST_CLIPBOARD : DTST_FILE,
                      DTA_GroupID, GID_PICTURE, PDTA_Remap, FALSE, TAG_DONE);
    if (!dto) return clip ? 17003 : 17004;     /* the editor says 17002 for a file (bug 9) */
    gpl.MethodID = DTM_PROCLAYOUT;
    gpl.gpl_GInfo = NULL;
    gpl.gpl_Initial = 1;
    if (DoDTMethodA(dto, NULL, NULL, (Msg)&gpl) &&
        GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_BitMap, (ULONG)&bm, PDTA_CRegs, (ULONG)&cr,
                   PDTA_NumColors, (ULONG)&ncol, TAG_DONE) >= 2 && bmh && bm) {
        color0(pal[0]);
        for (i = 1; i < 4; i++) color_of(i, pal[i]);
        InitRastPort(&rp);
        rp.BitMap = bm;
        w = bmh->bmh_Width < 32 ? bmh->bmh_Width : 32;
        hh = bmh->bmh_Height < 48 ? bmh->bmh_Height : 48;
        for (y = 0; y < hh; y++)
            for (x = 0; x < w; x++) {
                ULONG v = (ULONG)ReadPixel(&rp, (LONG)x, (LONG)y);
                long best = -1, dd;
                int c = 0, rgb[3] = { 0, 0, 0 };
                if (cr && v < ncol)
                    for (j = 0; j < 3; j++) rgb[j] = (int)(cr[3 * v + j] >> 24);
                for (i = 0; i < 4; i++) {
                    dd = 0;
                    for (j = 0; j < 3; j++) dd += (long)(rgb[j] - pal[i][j]) * (rgb[j] - pal[i][j]);
                    if (best < 0 || dd < best) { best = dd; c = i; }
                }
                pt_setpx(area[cur], 32, 48, x, y, c);
            }
        area_to_chunk(cur);
        pg->st.changed = 1;
        show_type();
        r = 0;
    }
    DisposeDTObject(dto);
    return r;
}

/* the requester's filter: drawers, and files whose datatype is a picture (0x2ae6) */
static LONG filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *f __asm("a2"),
                        register struct AnchorPath *ap __asm("a1"))
{
    char path[300];
    BPTR l;
    struct DataType *dt;
    LONG ok = FALSE;
    (void)h;
    snprintf(path, sizeof(path), "%s", (char *)f->fr_Drawer);
    AddPart((STRPTR)path, ap->ap_Info.fib_FileName, sizeof(path));
    if ((l = Lock((STRPTR)path, ACCESS_READ)) != 0) {
        if (ap->ap_Info.fib_DirEntryType >= 0) ok = TRUE;
        else if ((dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL)) != NULL) {
            ok = dt->dtn_Header->dth_GroupID == GID_PICTURE;
            ReleaseDataType(dt);
        }
        UnLock(l);
    }
    return ok;
}
static struct Hook filter_hook = { { NULL, NULL }, (APTR)filter_func, NULL, NULL };

static void report(LONG e)
{
    if (!e) return;
    if (e == 24) error(24, "Not enough memory");
    else if (e == 32) error(32, "Requires datatypes.library V38+");
    else if (e == 17002) error(17002, "Could not open clipboard");
    else if (e == 17003) error(17003, "Clipboard does not contain graphics");
    else error(17004, "Does not contain graphics");
}

HOOK(copy_func) { (void)h; (void)o; (void)args; stop_preview(); report(copy()); return 0; }
HOOKDEF(copy_hook, copy_func);
HOOK(cut_func)                          /* Cut (13, 0x4e5c): Copy, then Erase when it worked */
{
    LONG e;
    (void)h; (void)o; (void)args;
    stop_preview();
    e = copy();
    if (!e) erase();
    report(e);
    return 0;
}
HOOKDEF(cut_hook, cut_func);
HOOK(paste_func) { (void)h; (void)o; (void)args; stop_preview(); report(paste(1, NULL)); return 0; }
HOOKDEF(paste_hook, paste_func);
HOOK(erase_func) { (void)h; (void)o; (void)args; stop_preview(); erase(); return 0; }
HOOKDEF(erase_hook, erase_func);
HOOK(undo_func)                         /* Undo (17), Redo (18): SGM_Undo / SGM_Redo when available */
{
    (void)h; (void)o; (void)args;
    set(ed[hi], PXA_Undo, TRUE);
    draw_func(NULL, NULL, (ULONG[]){ (ULONG)hi });
    return 0;
}
HOOKDEF(undo_hook, undo_func);
HOOK(redo_func)
{
    (void)h; (void)o; (void)args;
    set(ed[hi], PXA_Redo, TRUE);
    draw_func(NULL, NULL, (ULONG[]){ (ULONG)hi });
    return 0;
}
HOOKDEF(redo_hook, redo_func);

HOOK(load_func)                         /* Load Image... (19, 0x4ebe) */
{
    char dir[300], path[300];
    BPTR l;
    (void)h; (void)o; (void)args;
    snprintf(dir, sizeof(dir), "%s", img_path);
    *PathPart((STRPTR)dir) = 0;
    if (!fr && !(fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) { report(24); return 0; }
    set(app, MUIA_Application_Sleep, TRUE);
    if (!MUI_AslRequestTags(fr, ASLFR_TitleText, (ULONG)TR(17022, "Select Image to Open"),
                            ASLFR_Window, (ULONG)_window(win), ASLFR_InitialDrawer, (ULONG)dir,
                            ASLFR_InitialFile, (ULONG)FilePart((STRPTR)img_path), ASLFR_SleepWindow, TRUE,
                            ASLFR_RejectIcons, TRUE,
                            ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &filter_hook : NULL), TAG_DONE)) {
        set(app, MUIA_Application_Sleep, FALSE);
        return 0;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
    AddPart((STRPTR)path, fr->fr_File, sizeof(path));
    /* the full name kept for the next time (0x4fb0); a name that cannot be locked: nothing (0x4fa6) */
    if (!(l = Lock((STRPTR)path, ACCESS_READ))) return 0;
    if (NameFromLock(l, (STRPTR)dir, sizeof(dir))) snprintf(img_path, sizeof(img_path), "%s", dir);
    UnLock(l);
    report(paste(0, img_path[0] ? img_path : path));
    return 0;
}
HOOKDEF(load_hook, load_func);

/* "Red:    " (17011-17013): the label without the room the GadTools level text needed */
static const char *rgb_label(int j)
{
    static const char *const def[3] = { "Red:    ", "Green:    ", "Blue:    " };
    char *s = rgb_lab[j];
    int n;
    snprintf(s, sizeof(rgb_lab[j]), "%s", TR(17011 + j, def[j]));
    for (n = (int)strlen(s); n > 0 && s[n - 1] == ' '; n--) s[n - 1] = 0;
    return s;
}

/* an image button: penmap image i in the layout of the editor's (D:0x4 + i * 184: 17 x 10 pens, ' ' = 0, '1'-'3',
 * 0x24d4), UniPrefs' own images (pointer323_art.h, from tools/pointer_art.py); without them a short text */
static Object *image_button(const u8 *imgs, int b)
{
    Object *o;
    u8 planes[2 * 10 * 4];
    char *hex;
    int x, y, toggle = b < 6 || b == B_PREVIEW;
    if (!imgs)
        return TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_Font, MUIV_Font_Button,
            MUIA_Text_Contents, btn_txt[b], MUIA_Text_PreParse, "\33c",
            MUIA_InputMode, toggle ? MUIV_InputMode_Toggle : MUIV_InputMode_RelVerify, MUIA_CycleChain, 1, End;
    memset(planes, 0, sizeof(planes));
    for (y = 0; y < 10; y++)
        for (x = 0; x < 17; x++) {
            int v = imgs[btn_img[b] * 184 + 4 + y * 17 + x], c = v == ' ' || v < '0' || v > '3' ? 0 : v - '0';
            if (c & 1) planes[y * 4 + x / 8] |= (u8)(0x80 >> (x & 7));
            if (c & 2) planes[40 + y * 4 + x / 8] |= (u8)(0x80 >> (x & 7));
        }
    hex = tohex(planes, sizeof(planes));
    o = pixels_new(PXA_Width, 17, PXA_Height, 10, PXA_Depth, 2, PXA_Preview, 1, PXA_Cell, 1, PXA_Data, (ULONG)hex,
                   MUIA_Frame, MUIV_Frame_ImageButton,
                   MUIA_InputMode, toggle ? MUIV_InputMode_Toggle : MUIV_InputMode_RelVerify, MUIA_CycleChain, 1, TAG_DONE);
    free(hex);
    return o;
}

/* before the window goes: no preview left (its pointer, the sprite colours) */
static void closing(Page *p)
{
    (void)p;
    stop_preview();
}

static Object *pt_page(Page *p)
{
    struct Screen *scr;
    Object *cols, *bgrid;
    struct Library *cgx;
    const u8 *imgs;
    static char key[12][2];
    static const LONG mid[12] = { 9, 10, 11, 0, 12, 0, 13, 35, 0, 17021, 0, 17066 };
    static const char *const mdef[12] = { "X\0Cut", "C\0Copy", "V\0Paste", NULL, " \0Erase", NULL, "Z\0Undo",
                                          "Y\0Redo", NULL, "J\0Load Image...", NULL, "B\0Reset Colors" };
    static struct Hook *const mhook[12] = { &cut_hook, &copy_hook, &paste_hook, NULL, &erase_hook, NULL, &undo_hook,
                                            &redo_hook, NULL, &load_hook, NULL, &resetcol_hook };
    int i, j;
    pg = p;
    built = 0;
    p->closing = closing;
    p->wintitle = TR(17000, "Pointer Preferences");
    if (!tr_done) {
        for (i = 0; i < PT_N; i++) type_id[i] = i < 2 ? 17015 + i : 17023 + i - 2;
        TRL(type_lab, type_id);
        TRL(kind_lab, kind_id);
        TRL(size_lab, size_lab_id);
        tr_done = 1;
    }
    /* Edit menu (0x25e6): the page's items, then UniPrefs' Reset To Defaults, Last Saved, Restore */
    for (i = 0; i < 12; i++) {
        char k = 0;
        if (!mid[i]) { p->edit[i].label = (const char *)NM_BARLABEL; continue; }
        p->edit[i].label = cat_menu(CATALOG, mid[i], mdef[i], &k);
        key[i][0] = k == ' ' ? 0 : k; key[i][1] = 0;
        p->edit[i].key = key[i][0] ? key[i] : NULL;
        p->edit[i].hook = mhook[i];
    }
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 38);
    /* the display's bits per gun (D:0x20b8, clamped 2-8, 0x2972) and whether it can change the sprite
     * resolution (DIPF_IS_SPRITES_CHNG_RES, or cybergraphics.library 41: 0x3b32) */
    sizes = 0;
    if ((cgx = OpenLibrary((STRPTR)"cybergraphics.library", 41)) != NULL) { sizes = 1; CloseLibrary(cgx); }
    if ((scr = LockPubScreen(NULL)) != NULL) {
        struct DisplayInfo di;
        ULONG id = GetVPModeID(&scr->ViewPort);
        if (id != INVALID_ID && GetDisplayInfoData(NULL, (UBYTE *)&di, sizeof(di), DTAG_DISP, id)) {
            int b[3] = { di.RedBits, di.GreenBits, di.BlueBits };
            for (j = 0; j < 3; j++) bits[j] = b[j] > 8 ? 8 : b[j] < 2 ? 2 : b[j];
            if (di.PropertyFlags & DIPF_IS_SPRITES_CHNG_RES) sizes = 1;
        }
        UnlockPubScreen(NULL, scr);
    }
    lst = str_list();
    lv = lst ? listview(lst) : NULL;
    if (lst) {
        for (i = 0; i < PT_N; i++) DoMethod(lst, MUIM_List_InsertSingle, (ULONG)type_lab[order[i]], MUIV_List_Insert_Bottom);
        DoMethod(lst, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&type_hook);
    }
    kindcyc = CycleObject, MUIA_Cycle_Entries, kind_lab, MUIA_CycleChain, 1, End;
    sizecyc = CycleObject, MUIA_Cycle_Entries, size_lab, MUIA_CycleChain, 1, MUIA_ShowMe, sizes, End;
    cols = ColGroup(2), End;
    for (j = 0; j < 3; j++) {
        sl[j] = slider(0, (1 << bits[j]) - 1, 0);
        DoMethod(cols, OM_ADDMEMBER, (ULONG)Label1(rgb_label(j)));
        DoMethod(cols, OM_ADDMEMBER, (ULONG)sl[j]);
        DoMethod(sl[j], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                 (ULONG)&rgb_hook);
    }
    /* the sketchboard: 16 x 24 cells of 12 pixels or 32 x 48 of 6 (SGA_Scale, D:0x28c8, 0x3a0e) */
    for (j = 0; j < 2; j++) {
        ed[j] = pixels_new(PXA_Width, pt_w(j), PXA_Height, pt_h(j), PXA_Depth, 2, PXA_Transparent, TRUE,
                           PXA_Cell, j ? 6 : 12, PXA_Pen, pen, PXA_Tool, PXT_FREE, TextFrame, TAG_DONE);
        if (ed[j])
            DoMethod(ed[j], MUIM_Notify, PXA_Changed, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&draw_hook, j);
    }
    strip = pixels_new(PXA_Width, 4, PXA_Height, 1, PXA_Depth, 2, PXA_Transparent, TRUE, PXA_Preview, 3,
                       PXA_Pen, pen, TextFrame, TAG_DONE);
    if (strip)
        DoMethod(strip, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&pen_hook,
                 MUIV_TriggerValue);
    imgs = pt323_art_buttons;                 /* UniPrefs' own button images, nothing read from SYS:Prefs/Pointer */
    bgrid = ColGroup(2), MUIA_Group_Spacing, 1, End;
    for (i = 0; i < 9; i++) {
        btn[i] = image_button(imgs, i);
        if (!btn[i]) continue;
        if (i < 6 || i == B_PREVIEW)
            DoMethod(btn[i], MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                     (ULONG)&btn_hook, i, MUIV_TriggerValue);
        else
            DoMethod(btn[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 4, MUIM_CallHook, (ULONG)&btn_hook, i, 0);
        if (i < 8 && bgrid) DoMethod(bgrid, OM_ADDMEMBER, (ULONG)btn[i]);
    }
    if (btn[B_FREE]) set(btn[B_FREE], MUIA_Selected, TRUE);  /* freehand chosen at start (SGA_Tool 1, 0x3d16) */
    tool = B_FREE;
    DoMethod(kindcyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&kind_hook, MUIV_TriggerValue);
    DoMethod(sizecyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&size_hook_gui, MUIV_TriggerValue);
    built = 1;
    return HGroup,
        Child, VGroup,
            Child, lv,
            Child, kindcyc,
            Child, sizecyc,
            Child, cols,
            End,
        Child, VGroup,
            Child, bgrid,
            Child, strip,
            Child, HGroup, Child, HSpace(0), Child, btn[B_PREVIEW] ? btn[B_PREVIEW] : HSpace(0), Child, HSpace(0), End,
            Child, VSpace(0),
            End,
        Child, VGroup,
            Child, edgrp = VGroup, MUIA_Group_PageMode, TRUE, Child, ed[0], Child, ed[1], End,
            Child, VSpace(0),
            End,
        End;
}

/* the values read (start-up, Open..., the Edit menu): every type's area from its image (0x5280), the type
 * shown kept (D:0x28bc) */
static void pt_after(Page *p)
{
    u32 n, x, y;
    u8 *d;
    int t;
    pg = p;
    if (!built) return;
    stop_preview();
    d = chunk(0, &n);
    hi = d && n >= PT_HDR && pt_g16(d + 20) == 32;
    for (t = 0; t < PT_N; t++) {
        u32 w = pt_w(hi), hh = pt_h(hi), sz = pt_imgsize(w, hh);
        memset(area[t], 0, sizeof(area[t]));
        if ((d = chunk(t, &n)) != NULL && n >= PT_IMG + sz)
            for (y = 0; y < hh; y++)
                for (x = 0; x < w; x++) pt_setpx(area[t], 32, 48, x, y, pt_px(d + PT_IMG, sz, w, hh, 2, x, y));
    }
    nnset(sizecyc, MUIA_Cycle_Active, hi);
    for (t = 0; t < PT_N; t++) if (order[t] == cur) nnset(lst, MUIA_List_Active, t);
    show_colors();
    sliders();
    show_type();
}

static void pt_exit(void)
{
    if (pv_obj) { DisposeObject(pv_obj); pv_obj = NULL; }       /* the window has gone with its pointer */
    if (pv_bm) { FreeBitMap(pv_bm); pv_bm = NULL; }
    if (fr) { MUI_FreeAslRequest(fr); fr = NULL; }
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    lv = lst = kindcyc = sizecyc = strip = edgrp = ed[0] = ed[1] = NULL;
    memset(sl, 0, sizeof(sl));
    memset(btn, 0, sizeof(btn));
    pg = NULL;
    built = 0;
}
#endif /* AP_NO_GUI */

/* the PNTR reader 0x5114: the 32-byte header first (0x514a), fewer bytes = error 4, nothing taken; pp_Which & 0x3fff
 * of 40 or more: the chunk ignored, success (0x5156-0x5160); colours or planes short: error 6 (0x51f4, 0x5254), as
 * the 3.0-3.1.4 readers (measured with 40.x on the V4, 25.11) */
static int p3_full(const u8 *d, u32 n)
{
    u32 w = (u32)d[20] << 8 | d[21], h = (u32)d[22] << 8 | d[23], dep = (u32)d[24] << 8 | d[25];
    u32 cnt = dep >= 16 ? 0xFFFF : (1UL << dep) - 1, need;
    if (dep > 16) return 0;
    need = 32 + 3 * cnt + dep * ((((w + 15) >> 4) << 1) * h);
    return n >= need;
}
static int p323_check(u32 id, const u8 *d, u32 n)
{
    (void)id;
    if (n < 32) return -1;
    if (((d[16] << 8 | d[17]) & 0x3fff) >= 40) return 1;
    return p3_full(d, n) ? 0 : -1;
}

static const Module mod = {
    .name = "Pointer_OS323", .title = "Pointer", .version = "0.3", .kind = MK_IFF,
    .file = "Pointer.prefs",                                                /* "ENV:Sys/Pointer.prefs" (0x996, 0x9e2) */
    .cat_load = 17005, .cat_save = 17006, .txt_load = "Load Pointer Preferences", .txt_save = "Save Pointer Preferences",
    .editor = "SYS:Prefs/Pointer",
    /* the chunks grow with the image (137 or 425 bytes); SetProtection(name, FIBF_EXECUTE) on every file written
     * (0x4bcc); PRHD content not checked (0x4aea); the reader's work on the values after every file (0x537e) */
    .mflags = MF_VARCHUNKS | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD, .xflags = XF_OS3X_READER, .check_chunk = p323_check,
    .after_load = pt_after_load,
    .chunks = pt_ch, .nchunks = SIZEOF(pt_ch), .keys = pt_keys, .nkeys = SIZEOF(pt_keys), .init = pt_init,
    .categories = AP_CATEGORY_OS323,      /* an editor of AmigaOS 3.2.3: that category only */
    .page = PAGE(pt_page), .wintitle = "Pointer Preferences", .after = AFTER(pt_after),
    .exit = EXIT(pt_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Pointer 47.30",
           "The 40 mouse pointer types of AmigaOS 3.2: each one's image or the system's default, hot spot, one size and one set of colours (Pointer.prefs).",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Pointer_OS323, "0.3 (28.11.2026)")
