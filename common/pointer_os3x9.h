/* pointer_os3x9.h - the shared code of Pointer_OS35 and Pointer_OS39: Pointer.prefs as AmigaOS 3.5 Prefs/Pointer
 * 44.17 (30.9.99) and AmigaOS 3.9 Prefs/Pointer 44.20 (24.11.99) edit it: the normal and the busy pointer, their
 * image (16 x 24 or 32 x 48), hot spots, one size and one set of colours for both.
 * Specs: docs/pointer-os35-spec-2026-11-24.md, docs/pointer-os39-spec-2026-11-24.md.
 *
 * Offsets: "0x..." in the code hunk (hunk 1) of 44.17, "D:" data hunk (hunk 2), "C:" chip hunk (hunk 3), "B:" BSS
 * (hunk 4). 44.20 is the same code but for three places: the drawing area's refresh clip (0x11f2: 44.20 uses the
 * layer's EndUpdate/BeginUpdate), the iconify icon's position (0x1806: 44.20 NO_ICON_POSITION) and the version
 * string. Hunks 0, 2 and 3 are the same bytes but for relocated addresses; in hunk 1 a 44.17 offset from 0x1580 on
 * is 0x50 more than 44.20's (44.17 0x3c08 = 44.20 0x3bb8). None of the three matters to a MUI page (MUI draws the
 * page and iconifies the window): no behaviour switch. The including module gives the descriptor (name, category,
 * version, info) after including this file.
 *
 * The pure part (keys, reader/writer fix-ups) is outside AP_NO_GUI for the host tests (tests/test_core.c). */

/* ---- Pointer.prefs: FORM PREF, PRHD (6 zero bytes, B:0xe68), PNTR Normal, PNTR Busy (0x3f5a) -------------
 * A PNTR chunk as the writer 0x3c08 makes it: the pointer's 32-byte header as read (pp_Reserved, pp_Which,
 * pp_Size kept), pp_Width x pp_Height 16 x 24 (pp_Size 0 or 5) or 32 x 48 (any other pp_Size: 0x270c),
 * pp_Depth 2, pp_YSize 0 or 2, pp_X/pp_Y = minus the hot spot; colours 1-3 of the one colour table (top byte
 * of each gun); 2 planes of ((Width + 15) / 16) * 2 x Height bytes: 137 bytes in low res, 425 in high res */
#define PT_HDR   32
#define PT_IMG   (PT_HDR + 9)
#define PT_BPR(w) ((((w) + 15) >> 4) << 1)
#define PT_LOW   5                              /* cycle index 0 (0x2722: index + 5) */
#define PT_HIGH  6                              /* index 1 */
enum { PT_NORMAL, PT_BUSY, PT_N };

static const PChunkSel pt_ch[PT_N] = {
    { PF_ID('P','N','T','R'), PT_IMG + 96, 16, 2, 0 },
    { PF_ID('P','N','T','R'), PT_IMG + 96, 16, 2, 1 },
};

/* colours 1-3 of the default state (D:0x24c, 0x258, 0x264; colour 0 at D:0x240 is not written) */
static const u8 pt_defcol[9] = { 0xE0, 0x04, 0x40, 0x00, 0x00, 0x00, 0xE0, 0xE0, 0xC0 };

static u32 pt_g16(const u8 *p) { return (u32)p[0] << 8 | p[1]; }
static void pt_p16(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static int pt_hi(u32 size) { return size != 0 && size != PT_LOW; }     /* 0x270c: (size ? size - 5 : 0) != 0 */
static u32 pt_w(int hi) { return hi ? 32 : 16; }
static u32 pt_h(int hi) { return hi ? 48 : 24; }
static u32 pt_imgsize(u32 w, u32 h) { return (u32)PT_BPR(w) * h * 2; }

/* pointer i as the defaults set it (0x447e, D:0x1f8 header + 32 per pointer): pp_Which i, pp_Size 5, 16 x 24,
 * depth 2, pp_YSize 0, hot spot 0,0 (Normal) and 5,0 (Busy: D:0x234 = 5, kept as the hot spot at 0x45a0
 * and written as pp_X = -5), the default colours, the image 0 (the GUI puts the editor's in, init) */
static u8 *pt_default(PFile *pf, int i)
{
    u8 *d = pf_resize(pf, &pt_ch[i], PT_IMG + 96);
    if (!d) return NULL;
    memset(d, 0, PT_IMG + 96);
    pt_p16(d + 16, (u32)i);
    pt_p16(d + 18, PT_LOW);
    pt_p16(d + 20, 16);
    pt_p16(d + 22, 24);
    pt_p16(d + 24, 2);
    if (i == PT_BUSY) pt_p16(d + 28, (u32)-5 & 0xFFFF);
    memcpy(d + PT_HDR, pt_defcol, 9);
    return d;
}

/* chunk i as the reader (0x4064) and the writer (0x3c08) leave it: the file's image (any size, any depth,
 * ((w + 15) / 16) * 2 bytes a row, (1 << depth) - 1 colours before it) cleared into a 32 x 48 area at the top
 * left (0x4270-0x430e), the writer's size cut from it with planes 0 and 1; colours col; 0 = no memory */
static int pt_fix(PFile *pf, int i, const u8 *col)
{
    u32 n, w0, h0, d0, cnt, off, bpr0, w, h, x, y, p, sz;
    int hi;
    u8 *d = pf_find(pf, &pt_ch[i], &n), *img;
    if (!d || n < PT_HDR) {                             /* a header ReadChunkBytes cannot fill */
        if (!(d = pt_default(pf, i))) return 0;
        n = PT_IMG + 96;
    }
    w0 = pt_g16(d + 20);
    h0 = pt_g16(d + 22);
    d0 = pt_g16(d + 24);
    hi = pt_hi(pt_g16(d + 18));
    w = pt_w(hi);
    h = pt_h(hi);
    sz = pt_imgsize(w, h);
    cnt = d0 >= 16 ? 0xFFFF : (1UL << d0) - 1;
    off = PT_HDR + 3 * cnt;
    bpr0 = PT_BPR(w0);
    if (!(img = calloc(1, sz))) return 0;
    for (p = 0; p < 2 && p < d0; p++)
        for (y = 0; y < h0 && y < h; y++)
            for (x = 0; x < w0 && x < w; x++) {
                u32 at = off + (p * h0 + y) * bpr0 + x / 8;
                if (at < n && (d[at] >> (7 - (x & 7)) & 1)) img[(p * h + y) * PT_BPR(w) + x / 8] |= (u8)(0x80 >> (x & 7));
            }
    if (n != PT_IMG + sz && !(d = pf_resize(pf, &pt_ch[i], PT_IMG + sz))) { free(img); return 0; }
    pt_p16(d + 20, w);
    pt_p16(d + 22, h);
    pt_p16(d + 24, 2);
    pt_p16(d + 26, hi ? 2 : 0);
    memcpy(d + PT_HDR, col, 9);
    memcpy(d + PT_IMG, img, sz);
    free(img);
    return 1;
}

/* each PNTR chunk as the reader 0x4014 (44.20) takes it, before the host does (Module.check_chunk; spec 3.2):
 * the result of ReadChunkBytes ends the IFF loop when it is not 0 (0xae4, "Error in IFF file").
 * 0 bytes: nothing read, no error, the pointer stays (case 1); a header of 1-31 bytes: error (case 2); a part of a
 * colour triple (case 4) or of a plane (case 6): error; 0 bytes left at a colour or a plane: the loop ends, no
 * error. Planes: pp_Depth of them, ((pp_Width + 15) / 16) * 2 x pp_Height bytes each (AllocBitMap BMF_STANDARD,
 * 0x41a8; a depth over 8 fails there: no plane read, no error, case 5) */
static int pt_check(u32 id, const u8 *d, u32 n)
{
    u32 cnt, c, at, w, h, dep, pl, p;
    (void)id;
    if (n == 0) return 1;
    if (n < PT_HDR) return -1;
    w = pt_g16(d + 20);
    h = pt_g16(d + 22);
    dep = pt_g16(d + 24);
    cnt = dep >= 16 ? 0xFFFF : (1UL << dep) - 1;
    for (c = 0, at = PT_HDR; c < cnt; c++, at += 3) {
        if (at == n) return 0;
        if (n - at < 3) return -1;
    }
    if (dep > 8) return 0;
    pl = (u32)PT_BPR(w) * h;
    for (p = 0; p < dep; p++, at += pl) {
        if (at == n) return 0;
        if (n - at < pl) return -1;
    }
    return 0;
}

/* after every file read (MF_AFTERLOAD): one colour table, filled by each PNTR chunk in the order read, colours
 * 1 to (1 << depth) - 1 (0x40e4); the editor writes Normal then Busy, so Busy's win, Normal's where Busy has
 * fewer; then both chunks as the writer makes them */
static void pt_read(PFile *pf)
{
    u8 col[9];
    u32 n, cnt, c;
    int i;
    memcpy(col, pt_defcol, 9);
    for (i = 0; i < PT_N; i++) {
        u8 *d = pf_find(pf, &pt_ch[i], &n);
        if (!d || n < PT_HDR) continue;
        cnt = pt_g16(d + 24) >= 16 ? 0xFFFF : (1UL << pt_g16(d + 24)) - 1;
        for (c = 0; c < 3 && c < cnt; c++)
            if (n >= PT_HDR + 3 * (c + 1)) memcpy(col + 3 * c, d + PT_HDR + 3 * c, 3);
    }
    for (i = 0; i < PT_N; i++) pt_fix(pf, i, col);
}

/* Size cycle (gadget 12, 0x399e): pp_Size = index + 5 in both headers; the writer then gives 16 x 24 or
 * 32 x 48, pp_YSize 0 or 2. The hot spots stay as they are (no clamp, spec 6.3) */
static int pt_size_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n, v;
    u8 col[9], *d = pf_find(&st->pf, &pt_ch[PT_NORMAL], &n), *b;
    (void)k;
    if (!d || n < PT_IMG) return 0;
    v = pt_g16(d + 18);
    memcpy(col, d + PT_HDR, 9);
    b = pf_find(&st->pf, &pt_ch[PT_BUSY], &n);
    if (!b || n < PT_HDR) b = pt_default(&st->pf, PT_BUSY);
    if (b) pt_p16(b + 18, v);
    if (!b || !pt_fix(&st->pf, PT_NORMAL, col) || !pt_fix(&st->pf, PT_BUSY, col)) {
        snprintf(err, errlen, "Resolution: not enough memory");
        return 10;
    }
    return 0;
}

/* one colour table for both pointers: the Normal chunk's colour into the Busy one */
static int pt_color_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n, m;
    u8 *d = pf_find(&st->pf, &pt_ch[PT_NORMAL], &n), *b = pf_need(&st->pf, &pt_ch[PT_BUSY], &m);
    if (!d || !b || n < (u32)k->off + 3 || m < (u32)k->off + 3) {
        snprintf(err, errlen, "%s: not enough memory", k->name);
        return 10;
    }
    memcpy(b + k->off, d + k->off, 3);
    return 0;
}

/* the planes must fill the pointer's pp_Width x pp_Height, 2 planes */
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

/* pp_X, pp_Y: minus the hot spot, a cell of the drawing grid (0x75d4): 0 to -31, 0 to -47 */
#define PT_PTR(c, P) \
    { .name = P ".HotX", .label = P ": hot spot x", .type = KT_INT, .chunk = c, .off = 28, .size = 2, \
      .flags = KF_SIGNED, .min = -31, .max = 0, .help = "Minus the hot spot's column" }, \
    { .name = P ".HotY", .label = P ": hot spot y", .type = KT_INT, .chunk = c, .off = 30, .size = 2, \
      .flags = KF_SIGNED, .min = -47, .max = 0, .help = "Minus the hot spot's row" }, \
    { .name = P ".Image", .label = P ": image", .type = KT_BYTES, .chunk = c, .off = PT_IMG, .size = 0, \
      .min = NOR, .hook = pt_image_hook, .help = "2 planes in hex: 16x24 (96 bytes) or 32x48 (384 bytes)" }

#define PT_KRES 0                       /* Resolution, Color1..3, then 3 keys per pointer */
#define PT_KCOL 1
#define PT_KPTR 4
#define PT_KPER 3
static const Key pt_keys[] = {
    { .name = "Resolution", .label = "Size", .type = KT_ENUM, .chunk = PT_NORMAL, .off = 18, .size = 2,
      .names = pt_size_names, .values = pt_size_values, .min = NOR, .hook = pt_size_hook,
      .help = "Both pointers: 16x24 low res or 32x48 high res pixels" },
    { .name = "Color1", .label = "Colour 1", .type = KT_RGB, .chunk = PT_NORMAL, .off = 32, .size = 3, .min = NOR,
      .hook = pt_color_hook },
    { .name = "Color2", .label = "Colour 2", .type = KT_RGB, .chunk = PT_NORMAL, .off = 35, .size = 3, .min = NOR,
      .hook = pt_color_hook },
    { .name = "Color3", .label = "Colour 3", .type = KT_RGB, .chunk = PT_NORMAL, .off = 38, .size = 3, .min = NOR,
      .hook = pt_color_hook },
    PT_PTR(PT_NORMAL, "Normal"),
    PT_PTR(PT_BUSY, "Busy"),
};

/* a new file: the defaults (0x447e); with the GUI, a 16 x 16 two-plane image at the top left of each pointer,
 * where the editor puts the two of its chip hunk (C:0x00/0x20 Normal, C:0x40/0x60 Busy, 0x44ea): the AmigaOS
 * pointers, the AmigaOS ones copied (pointer_art.h, from tools/pointer_art.py), nothing read from SYS:Prefs/Pointer */
#ifndef AP_NO_GUI
#include "pointer_art.h"
#endif
static void pt_init(PFile *pf)
{
    int i;
#ifndef AP_NO_GUI
    const u8 *img = ptr_art_default;
#endif
    for (i = 0; i < PT_N; i++) {
        u8 *d = pt_default(pf, i);
#ifndef AP_NO_GUI
        if (d) {
            memcpy(d + PT_IMG, img + i * 0x40, 0x20);              /* plane 0: rows 0-15 of 24 */
            memcpy(d + PT_IMG + 48, img + i * 0x40 + 0x20, 0x20);  /* plane 1 */
        }
#else
        (void)d;
#endif
    }
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers (hunk 0 table 0x4d8) */
#include <gadgets/colorwheel.h>
#include <gadgets/gradientslider.h>
#include <intuition/icclass.h>
#include <intuition/gadgetclass.h>
#include <datatypes/datatypes.h>
#include <datatypes/pictureclass.h>
#include <graphics/gfx.h>
#include <libraries/gadtools.h>

struct Library *DataTypesBase;

/* ---- the page --------------------------------------------------------------
 * As the editor's window (layout tree D:0x8b0-0x2128): three columns. Left: the Normal/Busy chooser (gadget
 * 8) over the drawing area (16 x 24 cells of 6 pixels or 32 x 48 of 3, 0x2e7c). Middle: the size chooser
 * (12: Low Res, High Res), the pointer at 1:1, the tool bar (38-48), Test (15) and Set Point (17, a toggle).
 * Right: the palette (19), colour wheel and gradient slider, the Red/Green/Blue rows (label, value, slider,
 * 0x1438-0x1dd8) and Restore Colors (18). The editor keeps a 32 x 48 area per pointer (0x4492): low res
 * shows its top left. */

/* colour c (0-3) of pixel x,y of a 2-plane image w x h */
static int pt_px(const u8 *img, u32 w, u32 h, u32 x, u32 y)
{
    u32 bpr = PT_BPR(w);
    return ((img[y * bpr + x / 8] >> (7 - (x & 7))) & 1) | (((img[(h + y) * bpr + x / 8] >> (7 - (x & 7))) & 1) << 1);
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
/* an image w x h into another nw x nh, kept at the top left, the rest colour 0 */
static void pt_copyimg(const u8 *src, u32 w, u32 h, u8 *dst, u32 nw, u32 nh)
{
    u32 x, y;
    memset(dst, 0, pt_imgsize(nw, nh));
    for (y = 0; y < h && y < nh; y++)
        for (x = 0; x < w && x < nw; x++) pt_setpx(dst, nw, nh, x, y, pt_px(src, w, h, x, y));
}

static Page *pg;
static Object *whichcyc, *sizecyc, *edgrp, *prevgrp, *strip, *wheel, *grad, *tools, *bset;
static Object *rgbs[3], *rgbt[3];
static Object *ed[PT_N][2], *prev[PT_N][2];
static Bind *b_res, *b_col[3], *b_img[PT_N], *b_hx[PT_N], *b_hy[PT_N];
static int cur_ptr, cur_col = 1, ptr_hi[PT_N], tr_done;
static struct Library *wheel_base, *grad_base;
static ULONG hue, sat, bri;              /* the selected colour as the wheel and slider show it, 16 bits */
static UWORD grad_pens[3] = { 0xFFFF, 0xFFFF, 0xFFFF };
static struct ColorMap *grad_cm;
static struct FileRequester *pt_fr;
static char pt_path[300];                /* the last image opened (B:0x151e) */

static const char *which_lab[] = { "Normal", "Busy", NULL };
static const LONG which_lab_id[] = { 17016, 17017, 0 };
static const char *size_lab[] = { "Low Res", "High Res", NULL };    /* D:0xc80: two nodes */
static const LONG size_lab_id[] = { 17018, 17019, 0 };

static int hexval(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
/* hex text into bytes: the number of bytes read */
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

/* colour c (1-3) of the one table, 8 bits a gun */
static void color_of(int c, int *rgb)
{
    const char *t = value_get(b_col[c - 1]);
    u8 b[3] = { 0, 0, 0 };
    int j;
    if (t && *t == '#') t++;
    unhex(t, b, 3);
    for (j = 0; j < 3; j++) rgb[j] = b[j];
}

/* colour 0 is transparent: shown as the background */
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
    for (i = 0; i < PT_N; i++)
        for (j = 0; j < 2; j++) { set(ed[i][j], PXA_Colors, (ULONG)rgb); set(prev[i][j], PXA_Colors, (ULONG)rgb); }
}

static void show_page(void)
{
    int pgn = cur_ptr * 2 + ptr_hi[cur_ptr];
    set(edgrp, MUIA_Group_ActivePage, pgn);
    set(prevgrp, MUIA_Group_ActivePage, pgn);
    if (tools) set(tools, PXA_Target, (ULONG)ed[cur_ptr][ptr_hi[cur_ptr]]);
}

/* the image of pointer i in editor hi, as bytes: malloc'd */
static u8 *get_img(int i, int hi)
{
    char *t = NULL;
    u32 sz = pt_imgsize(pt_w(hi), pt_h(hi));
    u8 *b = calloc(1, sz);
    get(ed[i][hi], PXA_Data, &t);
    if (b) unhex(t, b, sz);
    return b;
}

/* an image into editor hi of pointer i and its preview; into the key when it is the size the pointer has */
static void put_img(int i, int hi, const u8 *b)
{
    char *t = tohex(b, pt_imgsize(pt_w(hi), pt_h(hi)));
    if (!t) return;
    set(ed[i][hi], PXA_Data, (ULONG)t);
    set(prev[i][hi], PXA_Data, (ULONG)t);
    if (hi == ptr_hi[i]) value_set(b_img[i], t);
    free(t);
}

static void put_hot(int i)
{
    int j;
    for (j = 0; j < 2; j++) {
        set(ed[i][j], PXA_HotX, -strtol(value_get(b_hx[i]), NULL, 10));
        set(ed[i][j], PXA_HotY, -strtol(value_get(b_hy[i]), NULL, 10));
    }
}

/* the 32 x 48 area and its top left 16 x 24 kept the same */
static void low_from_high(int i)
{
    u8 *h = get_img(i, 1), *l = malloc(96);
    if (h && l) { pt_copyimg(h, 32, 48, l, 16, 24); put_img(i, 0, l); }
    free(h); free(l);
}
static void high_from_low(int i)
{
    u8 *h = get_img(i, 1), *l = get_img(i, 0);
    u32 x, y;
    if (h && l) {
        for (y = 0; y < 24; y++)
            for (x = 0; x < 16; x++) pt_setpx(h, 32, 48, x, y, pt_px(l, 16, 24, x, y));
        put_img(i, 1, h);
    }
    free(h); free(l);
}

/* ---- HSB, 16 bits, as the colour wheel ---------------------------------- */

static void rgb2hsb(const int *c, ULONG *h, ULONG *s, ULONG *v)
{
    int mx = c[0], mn = c[0], i;
    LONG d, hh;
    for (i = 1; i < 3; i++) { if (c[i] > mx) mx = c[i]; if (c[i] < mn) mn = c[i]; }
    *v = (ULONG)mx * 257;
    d = mx - mn;
    *s = mx ? (ULONG)(d * 65535L / mx) : 0;
    if (!d) { *h = 0; return; }
    if (mx == c[0]) hh = (LONG)(c[1] - c[2]) * 10923L / d;          /* 65536 / 6 a sector */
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

/* the slider shows the brightness of the wheel's colour: from that colour at full brightness to black */
static void grad_colors(void)
{
    struct Screen *scr;
    int c[3];
    if (!grad || !muiRenderInfo(grad) || !(scr = _screen(grad))) return;
    if (grad_cm) {
        if (grad_pens[0] != 0xFFFF) ReleasePen(grad_cm, grad_pens[0]);
        if (grad_pens[1] != 0xFFFF) ReleasePen(grad_cm, grad_pens[1]);
    }
    grad_cm = scr->ViewPort.ColorMap;
    hsb2rgb(hue, sat, 65535, c);
    grad_pens[0] = (UWORD)ObtainBestPen(grad_cm, c[0] * 0x01010101UL, c[1] * 0x01010101UL, c[2] * 0x01010101UL,
                                        OBP_Precision, PRECISION_EXACT, TAG_DONE);
    grad_pens[1] = (UWORD)ObtainBestPen(grad_cm, 0, 0, 0, OBP_Precision, PRECISION_EXACT, TAG_DONE);
    grad_pens[2] = 0xFFFF;
    set(grad, GRAD_PenArray, (ULONG)grad_pens);
    MUI_Redraw(grad, MADF_DRAWOBJECT);
}

static void grad_free(void)
{
    if (grad_cm) {
        if (grad_pens[0] != 0xFFFF) ReleasePen(grad_cm, grad_pens[0]);
        if (grad_pens[1] != 0xFFFF) ReleasePen(grad_cm, grad_pens[1]);
    }
    grad_pens[0] = grad_pens[1] = 0xFFFF;
    grad_cm = NULL;
}

/* the page was filled before its gadgets were made: the slider's pens, later */
HOOK(gradopen_func)
{
    (void)h; (void)o; (void)args;
    grad_colors();
    return 0;
}
HOOKDEF(gradopen_hook, gradopen_func);

/* the controls show colour cur_col */
static void controls_show(void)
{
    int c[3] = { 0, 0, 0 }, j;
    char t[8];
    if (cur_col > 0) color_of(cur_col, c);
    rgb2hsb(c, &hue, &sat, &bri);
    if (wheel) { nnset(wheel, WHEEL_Hue, hue * 65537UL); nnset(wheel, WHEEL_Saturation, sat * 65537UL); }
    if (grad) nnset(grad, GRAD_CurVal, 65535 - bri);
    for (j = 0; j < 3; j++) {
        nnset(rgbs[j], MUIA_Numeric_Value, c[j]);
        snprintf(t, sizeof(t), "%d", c[j]);
        set(rgbt[j], MUIA_Text_Contents, (ULONG)t);
    }
    grad_colors();
}

/* the colour chosen with the controls: into the table and every view */
static void color_take(const int *c, int sliders)
{
    char t[8];
    int j;
    if (cur_col < 1) return;
    snprintf(t, sizeof(t), "#%02X%02X%02X", c[0], c[1], c[2]);
    value_set(b_col[cur_col - 1], t);
    for (j = 0; j < 3; j++) {
        if (sliders) nnset(rgbs[j], MUIA_Numeric_Value, c[j]);
        snprintf(t, sizeof(t), "%d", c[j]);
        set(rgbt[j], MUIA_Text_Contents, (ULONG)t);
    }
    show_colors();
}

static void select_color(int c)
{
    int i, j;
    cur_col = c;
    nnset(strip, PXA_Pen, c);
    for (i = 0; i < PT_N; i++)
        for (j = 0; j < 2; j++) set(ed[i][j], PXA_Pen, c);
    controls_show();
    /* colour 0 is transparent: nothing to adjust */
    if (wheel) set(wheel, MUIA_Disabled, c == 0);
    if (grad) set(grad, MUIA_Disabled, c == 0);
    for (i = 0; i < 3; i++) set(rgbs[i], MUIA_Disabled, c == 0);
}

static void setpoint_off(void)
{
    int i, j;
    nnset(bset, MUIA_Selected, FALSE);
    for (i = 0; i < PT_N; i++)
        for (j = 0; j < 2; j++) set(ed[i][j], PXA_SetPoint, FALSE);
}

HOOK(which_func)                        /* the Normal/Busy chooser (8, 0x3930) */
{
    LONG sel = 0;
    (void)h; (void)o;
    cur_ptr = (int)args[0] ? 1 : 0;
    show_page();
    get(bset, MUIA_Selected, &sel);
    set(ed[cur_ptr][ptr_hi[cur_ptr]], PXA_SetPoint, sel ? TRUE : FALSE);
    return 0;
}
HOOKDEF(which_hook, which_func);

HOOK(size_func)                         /* the size chooser (12, 0x399e): both pointers */
{
    int i, hi = (int)args[0] ? 1 : 0;
    (void)h; (void)o;
    for (i = 0; i < PT_N; i++) {
        if (hi == ptr_hi[i]) continue;
        if (hi) high_from_low(i);
        else low_from_high(i);
        ptr_hi[i] = hi;
        {
            u8 *b = get_img(i, hi);
            if (b) put_img(i, hi, b);
            free(b);
        }
    }
    value_set(b_res, hi ? "HighRes" : "LowRes");
    show_page();
    return 0;
}
HOOKDEF(size_hook, size_func);

HOOK(strip_func)
{
    (void)h; (void)o;
    select_color((int)args[0]);
    return 0;
}
HOOKDEF(strip_hook, strip_func);

HOOK(wheel_func)                        /* hue (0) or saturation (1) moved on the wheel */
{
    int c[3];
    (void)h; (void)o;
    if (args[0] == 0) hue = (ULONG)args[1] >> 16;
    else sat = (ULONG)args[1] >> 16;
    hsb2rgb(hue, sat, bri, c);
    color_take(c, 1);
    grad_colors();
    return 0;
}
HOOKDEF(wheel_hook, wheel_func);

HOOK(grad_func)                         /* brightness */
{
    int c[3];
    (void)h; (void)o;
    bri = 65535 - ((ULONG)args[0] & 0xFFFF);
    hsb2rgb(hue, sat, bri, c);
    color_take(c, 1);
    return 0;
}
HOOKDEF(grad_hook, grad_func);

HOOK(rgb_func)                          /* a Red, Green or Blue slider */
{
    int c[3], j;
    LONG v;
    (void)h; (void)o; (void)args;
    for (j = 0; j < 3; j++) { v = 0; get(rgbs[j], MUIA_Numeric_Value, &v); c[j] = (int)v; }
    color_take(c, 0);
    rgb2hsb(c, &hue, &sat, &bri);
    if (wheel) { nnset(wheel, WHEEL_Hue, hue * 65537UL); nnset(wheel, WHEEL_Saturation, sat * 65537UL); }
    if (grad) nnset(grad, GRAD_CurVal, 65535 - bri);
    grad_colors();
    return 0;
}
HOOKDEF(rgb_hook, rgb_func);

HOOK(draw_func)                         /* drawn on, or the hot spot set */
{
    int i = (int)args[0], hi = (int)args[1];
    char *s = NULL, t[12];
    LONG x = 0, y = 0;
    (void)h; (void)o;
    get(ed[i][hi], PXA_Data, &s);
    if (s) {
        set(prev[i][hi], PXA_Data, (ULONG)s);
        if (hi == ptr_hi[i]) value_set(b_img[i], s);
    }
    get(ed[i][hi], PXA_HotX, &x);
    get(ed[i][hi], PXA_HotY, &y);
    if (-x != strtol(value_get(b_hx[i]), NULL, 10) || -y != strtol(value_get(b_hy[i]), NULL, 10)) {
        snprintf(t, sizeof(t), "%ld", (long)-x);
        value_set(b_hx[i], t);
        snprintf(t, sizeof(t), "%ld", (long)-y);
        value_set(b_hy[i], t);
        put_hot(i);
        setpoint_off();                 /* the point is set: back to the tool of before (0x398e) */
    }
    return 0;
}
HOOKDEF(draw_hook, draw_func);

/* after a change made by the page itself: the other size of the pointer follows */
static void drawn(int i)
{
    int hi = ptr_hi[i];
    ULONG a[2];
    a[0] = (ULONG)i; a[1] = (ULONG)hi;
    draw_func(NULL, NULL, a);
    if (hi) low_from_high(i);
    else high_from_low(i);
}

HOOK(setpoint_func)                     /* Set Point, a toggle (17: BUTTON_PushButton, tool 8, 0x2f34) */
{
    (void)h; (void)o;
    set(ed[cur_ptr][ptr_hi[cur_ptr]], PXA_SetPoint, args[0] ? TRUE : FALSE);
    return 0;
}
HOOKDEF(setpoint_hook, setpoint_func);

HOOK(test_func)                         /* Test (15, 0x3028): the values into ENV: now, Cancel puts them back */
{
    (void)h; (void)o; (void)args;
    page_test(pg);
    return 0;
}
HOOKDEF(test_hook, test_func);

HOOK(restore_func)                      /* Restore Colors (18, 0x3b00): the colours read last */
{
    int i;
    (void)h; (void)o; (void)args;
    for (i = 0; i < 3; i++) value_set(b_col[i], b_col[i]->init ? b_col[i]->init : "");
    show_colors();
    select_color(cur_col);
    return 0;
}
HOOKDEF(restore_hook, restore_func);

/* the whole 32 x 48 area of the pointer shown to colour 0 (Erase 704, 0x340e) */
static void erase(void)
{
    u8 *b = calloc(1, 384);
    if (!b) return;
    put_img(cur_ptr, 1, b);
    low_from_high(cur_ptr);
    free(b);
}

HOOK(erase_func) { (void)h; (void)o; (void)args; erase(); return 0; }
HOOKDEF(erase_hook, erase_func);

HOOK(undo_func)                         /* Undo (705, 0x3a22) */
{
    (void)h; (void)o; (void)args;
    set(ed[cur_ptr][ptr_hi[cur_ptr]], PXA_Undo, TRUE);
    drawn(cur_ptr);
    return 0;
}
HOOKDEF(undo_hook, undo_func);
HOOK(redo_func)                         /* Redo (706, 0x3aba) */
{
    (void)h; (void)o; (void)args;
    set(ed[cur_ptr][ptr_hi[cur_ptr]], PXA_Redo, TRUE);
    drawn(cur_ptr);
    return 0;
}
HOOKDEF(redo_hook, redo_func);

/* ---- clipboard and images (datatypes) ------------------------------------ */

/* Copy (702, 0x3112): the pointer's 32 x 48 area as a picture in the clipboard (unit 0), its grab point the
 * hot spot, page 320 x 200; the module: 2 planes and 4 colours (colour 0 black); 0 = done */
static int pt_copy(void)
{
    struct BitMap *bm;
    struct BitMapHeader *bmh = NULL;
    struct ColorRegister *cm = NULL;
    ULONG *cr = NULL;
    struct RastPort rp;
    struct dtGeneral msg;
    Point grab;
    Object *dto;
    u8 *img;
    u32 x, y;
    int i, c[3], r = 1;
    if (!DataTypesBase) return 1;
    if (!(img = get_img(cur_ptr, 1))) return 1;
    if (!(bm = AllocBitMap(32, 48, 2, BMF_CLEAR, NULL))) { free(img); return 1; }
    grab.x = (WORD)-strtol(value_get(b_hx[cur_ptr]), NULL, 10);
    grab.y = (WORD)-strtol(value_get(b_hy[cur_ptr]), NULL, 10);
    dto = NewDTObject((APTR)"Pointer", DTA_SourceType, DTST_RAM, DTA_GroupID, GID_PICTURE,
                      PDTA_NumColors, 4, PDTA_BitMap, (ULONG)bm, PDTA_ModeID, 0, PDTA_Grab, (ULONG)&grab, TAG_DONE);
    if (!dto) { FreeBitMap(bm); free(img); return 1; }
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_ColorRegisters, (ULONG)&cm, PDTA_CRegs, (ULONG)&cr,
                   TAG_DONE) == 3 && bmh && cm && cr) {
        bmh->bmh_Width = 32; bmh->bmh_Height = 48; bmh->bmh_Depth = 2;
        bmh->bmh_PageWidth = 320; bmh->bmh_PageHeight = 200;          /* 0x32d6 */
        for (i = 0; i < 4; i++) {
            c[0] = c[1] = c[2] = 0;
            if (i) color_of(i, c);
            cm[i].red = (UBYTE)c[0]; cm[i].green = (UBYTE)c[1]; cm[i].blue = (UBYTE)c[2];
            cr[3 * i] = (ULONG)c[0] * 0x01010101UL; cr[3 * i + 1] = (ULONG)c[1] * 0x01010101UL;
            cr[3 * i + 2] = (ULONG)c[2] * 0x01010101UL;
        }
        InitRastPort(&rp);
        rp.BitMap = bm;
        for (y = 0; y < 48; y++)
            for (x = 0; x < 32; x++)
                if ((i = pt_px(img, 32, 48, x, y)) != 0) { SetAPen(&rp, (ULONG)i); WritePixel(&rp, (LONG)x, (LONG)y); }
        msg.MethodID = DTM_COPY;
        msg.dtg_GInfo = NULL;
        if (DoDTMethodA(dto, NULL, NULL, (Msg)&msg)) r = 0;
    }
    DisposeDTObject(dto);
    free(img);
    return r;
}

/* Paste (703, mode DTST_CLIPBOARD) and Load Image... (707, DTST_FILE) (0x34b2): the pointer's 32 x 48 area
 * cleared, the picture's pens (planes 0 and 1 kept: the writer's) at the top left; the colour table takes the
 * picture's colours (up to 32, 0x3638); the hot spot its grab point (0x3730) */
static void pt_paste(int clip, const char *path)
{
    struct gpLayout gpl;
    struct BitMapHeader *bmh = NULL;
    struct BitMap *bm = NULL;
    Point *grabp = NULL;
    ULONG *cr = NULL, ncol = 0;
    struct RastPort rp;
    Object *dto;
    u32 x, y, w, hh;
    u8 *big;
    int c;
    char t[12];
    if (!DataTypesBase) return;
    dto = NewDTObject(clip ? (APTR)0 : (APTR)path, DTA_SourceType, clip ? DTST_CLIPBOARD : DTST_FILE,
                      DTA_GroupID, GID_PICTURE, PDTA_Remap, FALSE, TAG_DONE);
    if (!dto) return;
    gpl.MethodID = DTM_PROCLAYOUT;
    gpl.gpl_GInfo = NULL;
    gpl.gpl_Initial = 1;
    if (DoDTMethodA(dto, NULL, NULL, (Msg)&gpl) &&
        GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_BitMap, (ULONG)&bm, PDTA_CRegs, (ULONG)&cr,
                   PDTA_NumColors, (ULONG)&ncol, PDTA_Grab, (ULONG)&grabp, TAG_DONE) == 5 && bm && bmh &&
        (big = calloc(1, 384)) != NULL) {
        InitRastPort(&rp);
        rp.BitMap = bm;
        w = bmh->bmh_Width < 32 ? bmh->bmh_Width : 32;
        hh = bmh->bmh_Height < 48 ? bmh->bmh_Height : 48;
        for (y = 0; y < hh; y++)
            for (x = 0; x < w; x++) pt_setpx(big, 32, 48, x, y, (int)(ReadPixel(&rp, (LONG)x, (LONG)y) & 3));
        put_img(cur_ptr, 1, big);
        low_from_high(cur_ptr);
        free(big);
        for (c = 1; c < 4 && cr && (ULONG)c < ncol; c++) {
            snprintf(t, sizeof(t), "#%02X%02X%02X", (int)(cr[3 * c] >> 24), (int)(cr[3 * c + 1] >> 24),
                     (int)(cr[3 * c + 2] >> 24));
            value_set(b_col[c - 1], t);
        }
        if (grabp) {
            snprintf(t, sizeof(t), "%ld", (long)-grabp->x);
            value_set(b_hx[cur_ptr], t);
            snprintf(t, sizeof(t), "%ld", (long)-grabp->y);
            value_set(b_hy[cur_ptr], t);
            put_hot(cur_ptr);
        }
        show_colors();
        select_color(cur_col);
    }
    DisposeDTObject(dto);
}

HOOK(copy_func) { (void)h; (void)o; (void)args; pt_copy(); return 0; }
HOOKDEF(copy_hook, copy_func);
HOOK(cut_func)                          /* Cut (701, 0x3b7c): Copy, then Erase when it worked */
{
    (void)h; (void)o; (void)args;
    if (!pt_copy()) erase();
    return 0;
}
HOOKDEF(cut_hook, cut_func);
HOOK(paste_func) { (void)h; (void)o; (void)args; pt_paste(1, NULL); return 0; }
HOOKDEF(paste_hook, paste_func);

HOOK(load_func)                         /* Load Image... (707, 0x377c): "Select Image to Open" (17025) */
{
    char dir[300], path[300];
    (void)h; (void)o; (void)args;
    snprintf(dir, sizeof(dir), "%s", pt_path);
    *PathPart((STRPTR)dir) = 0;
    if (!pt_fr && !(pt_fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (!MUI_AslRequestTags(pt_fr, ASLFR_TitleText, (ULONG)TR(17025, "Select Image to Open"),
                            ASLFR_Window, (ULONG)_window(win), ASLFR_InitialDrawer, (ULONG)dir,
                            ASLFR_InitialFile, (ULONG)FilePart((STRPTR)pt_path), ASLFR_SleepWindow, TRUE, TAG_DONE)) {
        set(app, MUIA_Application_Sleep, FALSE);
        return 0;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    snprintf(path, sizeof(path), "%s", (char *)pt_fr->fr_Drawer);
    AddPart((STRPTR)path, pt_fr->fr_File, sizeof(path));
    snprintf(pt_path, sizeof(pt_path), "%s", path);
    pt_paste(0, pt_path);
    return 0;
}
HOOKDEF(load_hook, load_func);

static Object *rgb_row(Object *cols, int j)
{
    const char *const lab[3] = { TR(17010, "Red:"), TR(17011, "Green:"), TR(17012, "Blue:") };
    rgbt[j] = text_fixed("000");
    rgbs[j] = slider(0, 255, 1);
    DoMethod(cols, OM_ADDMEMBER, (ULONG)Label1(lab[j]));
    DoMethod(cols, OM_ADDMEMBER, (ULONG)rgbt[j]);
    DoMethod(cols, OM_ADDMEMBER, (ULONG)rgbs[j]);
    DoMethod(rgbs[j], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&rgb_hook);
    return cols;
}

static Object *page(Page *p)
{
    static char key[7][2];
    /* Edit menu (D:0x5f0-0x6a0): Cut, Copy, Paste, -, Erase, -, Undo, Redo, -, Load Image... */
    static const LONG mid[7] = { 14, 15, 16, 17, 18, 19, 17021 };
    static const char *const mdef[7] = { "X\0Cut", "C\0Copy", "V\0Paste", " \0Erase", "Z\0Undo", " \0Redo",
                                         "J\0Load Image..." };
    static struct Hook *const mhook[7] = { &cut_hook, &copy_hook, &paste_hook, &erase_hook, &undo_hook, &redo_hook,
                                           &load_hook };
    static const signed char mpos[7] = { 0, 1, 2, 4, 6, 7, 9 };   /* bars at 3, 5, 8 */
    Object *bset0, *brest, *btest, *cols;
    int i, j;
    pg = p;
    p->wintitle = TR(17000, "Pointer Preferences");
    if (!tr_done) {             /* the lists in the catalog's language, once */
        TRL(which_lab, which_lab_id);
        TRL(size_lab, size_lab_id);
        tr_done = 1;
    }
    for (i = 0; i < 7; i++) {
        char k = 0;
        p->edit[mpos[i]].label = cat_menu(CATALOG, mid[i], mdef[i], &k);
        key[i][0] = k; key[i][1] = 0;
        p->edit[mpos[i]].key = k ? key[i] : NULL;
        p->edit[mpos[i]].hook = mhook[i];
    }
    p->edit[3].label = p->edit[5].label = p->edit[8].label = (const char *)NM_BARLABEL;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    if (!wheel_base) wheel_base = OpenLibrary((STRPTR)"gadgets/colorwheel.gadget", 39);
    if (!grad_base) grad_base = OpenLibrary((STRPTR)"gadgets/gradientslider.gadget", 39);
    b_res = bind(p, pt_keys[PT_KRES].name, NULL, AD_VALUE, NULL);
    for (j = 0; j < 3; j++) b_col[j] = bind(p, pt_keys[PT_KCOL + j].name, NULL, AD_VALUE, NULL);
    for (i = 0; i < PT_N; i++) {
        b_hx[i] = bind(p, pt_keys[PT_KPTR + i * PT_KPER].name, NULL, AD_VALUE, NULL);
        b_hy[i] = bind(p, pt_keys[PT_KPTR + i * PT_KPER + 1].name, NULL, AD_VALUE, NULL);
        b_img[i] = bind(p, pt_keys[PT_KPTR + i * PT_KPER + 2].name, NULL, AD_VALUE, NULL);
        for (j = 0; j < 2; j++) {
            ed[i][j] = pixels_new(PXA_Width, pt_w(j), PXA_Height, pt_h(j), PXA_Depth, 2, PXA_Transparent, TRUE,
                                  PXA_Cell, j ? 3 : 6, PXA_Pen, cur_col, TextFrame, TAG_DONE);
            prev[i][j] = pixels_new(PXA_Width, pt_w(j), PXA_Height, pt_h(j), PXA_Depth, 2, PXA_Transparent, TRUE,
                                    PXA_Preview, 2, TextFrame, TAG_DONE);
            if (ed[i][j])
                DoMethod(ed[i][j], MUIM_Notify, PXA_Changed, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                         (ULONG)&draw_hook, i, j);
        }
    }
    strip = pixels_new(PXA_Width, 4, PXA_Height, 1, PXA_Depth, 2, PXA_Transparent, TRUE, PXA_Preview, 3,
                       PXA_Pen, cur_col, TextFrame, TAG_DONE);
    if (strip)
        DoMethod(strip, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&strip_hook, MUIV_TriggerValue);
    wheel = wheel_base ? BoopsiObject,
        MUIA_Boopsi_ClassID, "colorwheel.gadget",
        MUIA_Boopsi_MinWidth, 75, MUIA_Boopsi_MinHeight, 75,
        MUIA_Boopsi_MaxWidth, 75, MUIA_Boopsi_MaxHeight, 75,
        MUIA_Boopsi_Remember, WHEEL_Saturation, MUIA_Boopsi_Remember, WHEEL_Hue,
        MUIA_Boopsi_TagScreen, WHEEL_Screen, WHEEL_Screen, NULL,
        GA_Left, 0, GA_Top, 0, GA_Width, 0, GA_Height, 0,
        ICA_TARGET, ICTARGET_IDCMP, MUIA_FillArea, TRUE, End : NULL;
    grad = grad_base ? BoopsiObject,
        MUIA_Boopsi_ClassID, "gradientslider.gadget",
        MUIA_Boopsi_MinWidth, 14, MUIA_Boopsi_MinHeight, 75,
        MUIA_Boopsi_MaxWidth, 14, MUIA_Boopsi_MaxHeight, 75,
        MUIA_Boopsi_Remember, GRAD_CurVal, MUIA_Boopsi_Remember, GRAD_PenArray,
        GA_Left, 0, GA_Top, 0, GA_Width, 0, GA_Height, 0,
        PGA_Freedom, LORIENT_VERT, GRAD_KnobPixels, 8, GRAD_MaxVal, 65535,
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
    whichcyc = CycleObject, MUIA_Cycle_Entries, which_lab, MUIA_CycleChain, 1, End;
    sizecyc = CycleObject, MUIA_Cycle_Entries, size_lab, MUIA_CycleChain, 1, End;
    tools = pixels_tools();
    btest = SimpleButton(TR(17007, "Test"));
    bset0 = bset = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_Font, MUIV_Font_Button,
        MUIA_Text_Contents, TR(17008, "Set Point"), MUIA_Text_PreParse, "\33c", MUIA_InputMode, MUIV_InputMode_Toggle,
        MUIA_CycleChain, 1, End;
    brest = SimpleButton(TR(17009, "Restore Colors"));
    DoMethod(whichcyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&which_hook, MUIV_TriggerValue);
    DoMethod(sizecyc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&size_hook, MUIV_TriggerValue);
    DoMethod(btest, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&test_hook);
    DoMethod(bset0, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&setpoint_hook, MUIV_TriggerValue);
    DoMethod(brest, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&restore_hook);
    return HGroup,
        Child, VGroup,
            Child, whichcyc,
            Child, edgrp = VGroup, MUIA_Group_PageMode, TRUE,
                Child, ed[0][0], Child, ed[0][1], Child, ed[1][0], Child, ed[1][1], End,
            Child, VSpace(0),
            End,
        Child, VGroup,
            Child, sizecyc,
            Child, prevgrp = VGroup, MUIA_Group_PageMode, TRUE,
                Child, prev[0][0], Child, prev[0][1], Child, prev[1][0], Child, prev[1][1], End,
            Child, HGroup, Child, HSpace(0), Child, tools ? tools : HSpace(0), Child, HSpace(0), End,
            Child, HGroup, Child, btest, Child, bset0, End,
            End,
        Child, VGroup,
            Child, strip,
            Child, HGroup,
                Child, HSpace(0),
                Child, wheel ? wheel : HSpace(0),
                Child, HSpace(8),
                Child, grad ? grad : HSpace(0),
                Child, HSpace(0),
                End,
            Child, cols,
            Child, brest,
            End,
        End;
}

/* the values read (start-up, Open..., the Edit menu): each pointer in the drawing size of its pp_Size; the
 * size chooser shows the Normal pointer's (0x2d22) */
static void after(Page *p)
{
    u32 n;
    u8 *d;
    int i;
    if (app && grad) DoMethod(app, MUIM_Application_PushMethod, (ULONG)grad, 2, MUIM_CallHook, (ULONG)&gradopen_hook);
    for (i = 0; i < PT_N; i++) {
        u32 sz;
        u8 *img, *big;
        d = pf_find(&p->st.pf, &pt_ch[i], &n);
        ptr_hi[i] = d && n >= PT_HDR ? pt_hi(pt_g16(d + 18)) : 0;
        sz = pt_imgsize(pt_w(ptr_hi[i]), pt_h(ptr_hi[i]));
        img = calloc(1, sz);
        big = calloc(1, 384);
        if (img && big) {
            unhex(value_get(b_img[i]), img, sz);
            pt_copyimg(img, pt_w(ptr_hi[i]), pt_h(ptr_hi[i]), big, 32, 48);
            put_img(i, 1, big);
            if (!ptr_hi[i]) put_img(i, 0, img);
            else low_from_high(i);
        }
        free(img);
        free(big);
        put_hot(i);
    }
    cur_ptr = 0;
    nnset(whichcyc, MUIA_Cycle_Active, 0);
    nnset(sizecyc, MUIA_Cycle_Active, ptr_hi[PT_NORMAL]);
    setpoint_off();
    show_page();
    show_colors();
    select_color(cur_col);
}

/* Save/Use: what the writer (0x3c08) makes of the values */
static int before(Page *p)
{
    u32 n;
    u8 col[9], *d = pf_find(&p->st.pf, &pt_ch[PT_NORMAL], &n);
    if (d && n >= PT_IMG) {
        memcpy(col, d + PT_HDR, 9);
        pt_fix(&p->st.pf, PT_NORMAL, col);
        pt_fix(&p->st.pf, PT_BUSY, col);
    }
    return 1;
}

static void ex(void)
{
    int i, j;
    grad_free();
    if (pt_fr) { MUI_FreeAslRequest(pt_fr); pt_fr = NULL; }
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    if (grad_base) CloseLibrary(grad_base);
    if (wheel_base) CloseLibrary(wheel_base);
    grad_base = wheel_base = NULL;
    for (i = 0; i < PT_N; i++)
        for (j = 0; j < 2; j++) ed[i][j] = prev[i][j] = NULL;
    whichcyc = sizecyc = edgrp = prevgrp = strip = wheel = grad = tools = bset = NULL;
    pg = NULL;
}

#endif /* AP_NO_GUI */
