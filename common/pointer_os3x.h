/* pointer_os3x.h - pointer.prefs as AmigaOS 3.1 Pointer 40.2 and AmigaOS 3.0 Pointer 39.10 edit it.
 *
 * Shared by modules/Pointer_OS31 and modules/Pointer_OS30: the two load files have the same data hunks
 * (but for three unused catalog entries in 3.0) and the disassembly shows the same behaviour everywhere
 * the module can follow it (docs/pointer-os31-os30-spec-2026-11-24.md). Offsets below are in the 3.1
 * file: hunk 0 code, "D:" hunk 2 data, "C:" hunk 1 chip data.
 * Include it after kit.h; the module then gives its descriptor.
 *
 * The editor keeps ONE colour table and ONE size for both pointers (D:0x3ec cycle "Type", 0x4966 writer):
 * the keys Resolution and Color1-3 live in the Busy chunk (the last one read wins, 0x4776, 0x4910, and the
 * editor writes Normal then Busy) and their hooks copy them into the Normal chunk. */
#ifndef POINTER_OS3X_H
#define POINTER_OS3X_H

/* ---- pointer.prefs: FORM PREF, PRHD (6 zero bytes, D:0x5bc), PNTR Normal, PNTR Busy ----------------
 * A PNTR chunk as the writer 0x4966 makes it: struct PointerPrefs (32 bytes: pp_Which 0/1, pp_Size =
 * size index + 5, pp_Width/pp_Height 16 x 24 or 32 x 48, pp_Depth 2, pp_YSize, pp_X, pp_Y; pp_Reserved
 * and pp_YSize as read), 3 RGB triples (colours 1-3), then 2 planes of BytesPerRow x Height bytes,
 * BytesPerRow = ((Width + 15) >> 3) & ~1 (0x462a). 137 bytes in low res, 425 in high res (odd: a pad). */
#define P3_HDR   32
#define P3_IMG   (P3_HDR + 9)
#define P3_BPR(w) ((((w) + 15) >> 3) & ~1)
#define P3_LOW   5                              /* pp_Size written for "Low Res" (cycle index 0, 0x49ca) */
#define P3_HIGH  6                              /* "High Res" (index 1) */
enum { P3_NORMAL, P3_BUSY, P3_N };

static const PChunkSel p3_ch[P3_N] = {
    { PF_ID('P','N','T','R'), P3_IMG + 96, 16, 2, 0 },
    { PF_ID('P','N','T','R'), P3_IMG + 96, 16, 2, 1 },
};

/* the PNTR reader (3.0 0x4efe, 3.1 0x46d6, 3.1.4 0x41d8): the 32-byte header into a stack buffer first, fewer
 * bytes = error 4, nothing taken (3.0 0x4f52, 3.1 0x471e, 3.1.4 0x421a); then the (1 << depth) - 1 colour triples
 * and depth planes of ((width + 15) / 16) * 2 x height bytes: any of them short is an error (4 or 5; 3.0 0x4fd8,
 * 0x5088; 3.1.4 0x42a0, 0x4312), also when the chunk ends between two of them (V4 25.11, Pointer 40.x: a chunk of
 * 32, 35, 41, 89 or 99 of 137 bytes refused) */
static int p3_full(const u8 *d, u32 n)
{
    u32 w = (u32)d[20] << 8 | d[21], h = (u32)d[22] << 8 | d[23], dep = (u32)d[24] << 8 | d[25];
    u32 cnt = dep >= 16 ? 0xFFFF : (1UL << dep) - 1, need;
    if (dep > 16) return 0;
    need = 32 + 3 * cnt + dep * ((((w + 15) >> 4) << 1) * h);
    return n >= need;
}
/* the editor's one colour table (bug 2 of the spec): each PNTR read puts its colours 1..(1 << depth) - 1 into it,
 * the last one read wins entry by entry; both pointers are written with it. Collected here while the host reads
 * the chunks in file order, given to both chunks by p3_after_load */
static u8 p3_tab[9], p3_tabset[3], p3_seen[P3_N];

static int p3_check(u32 id, const u8 *d, u32 n)
{
    u32 dep, c, w;
    if (!id) {                                   /* a new read: the table starts empty */
        memset(p3_tabset, 0, sizeof(p3_tabset));
        memset(p3_seen, 0, sizeof(p3_seen));
        return 0;
    }
    if (n < P3_HDR || !p3_full(d, n)) return -1;
    dep = (u32)d[24] << 8 | d[25];
    for (c = 0; c < 3 && (dep >= 16 || c < (1UL << dep) - 1); c++) {
        memcpy(p3_tab + 3 * c, d + P3_HDR + 3 * c, 3);
        p3_tabset[c] = 1;
    }
    w = (u32)d[16] << 8 | d[17];
    if (w < P3_N) p3_seen[w] = 1;
    return 0;
}

/* after every file read (MF_AFTERLOAD): the colour table into both pointers; entries no chunk of the file set keep
 * the table as it was, which a pointer the file did not have still holds */
static void p3_after_load(PFile *pf)
{
    u8 tab[9], *d[P3_N];
    u32 n;
    int i, c, keep = -1;
    for (i = 0; i < P3_N; i++) {
        d[i] = pf_find(pf, &p3_ch[i], &n);
        if (d[i] && n < P3_IMG) d[i] = NULL;
        if (d[i] && !p3_seen[i] && keep < 0) keep = i;
    }
    if (keep < 0) keep = d[P3_BUSY] ? P3_BUSY : P3_NORMAL;
    if (d[keep]) memcpy(tab, d[keep] + P3_HDR, 9);
    else memset(tab, 0, 9);
    for (c = 0; c < 3; c++) if (p3_tabset[c]) memcpy(tab + 3 * c, p3_tab + 3 * c, 3);
    for (i = 0; i < P3_N; i++) if (d[i]) memcpy(d[i] + P3_HDR, tab, 9);
    memset(p3_tabset, 0, sizeof(p3_tabset));
    memset(p3_seen, 0, sizeof(p3_seen));
}
static u32 p3_g16(const u8 *p) { return (u32)p[0] << 8 | p[1]; }
static void p3_p16(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static u32 p3_imgsize(u32 w, u32 h) { return (u32)P3_BPR(w) * h * 2; }

/* colour c (0-3) of pixel x,y of a 2-plane image w x h */
static int p3_px(const u8 *img, u32 w, u32 h, u32 x, u32 y)
{
    u32 bpr = P3_BPR(w);
    return ((img[y * bpr + x / 8] >> (7 - (x & 7))) & 1) | (((img[(h + y) * bpr + x / 8] >> (7 - (x & 7))) & 1) << 1);
}
static void p3_setpx(u8 *img, u32 w, u32 h, u32 x, u32 y, int c)
{
    u32 bpr = P3_BPR(w), pl;
    for (pl = 0; pl < 2; pl++) {
        u8 *b = &img[(pl * h + y) * bpr + x / 8];
        if (c & (1 << pl)) *b |= (u8)(0x80 >> (x & 7));
        else *b &= (u8)~(0x80 >> (x & 7));
    }
}

/* an image w x h into another nw x nh: kept at the top left, cut or padded with colour 0, as the editor
 * blits between its 32 x 48 drawing area and the file (0x47ca, 0x4a64) */
static void p3_copyimg(const u8 *src, u32 sn, u32 w, u32 h, u8 *dst, u32 nw, u32 nh)
{
    u32 x, y;
    memset(dst, 0, p3_imgsize(nw, nh));
    if (sn < p3_imgsize(w, h)) return;
    for (y = 0; y < h && y < nh; y++)
        for (x = 0; x < w && x < nw; x++) p3_setpx(dst, nw, nh, x, y, p3_px(src, w, h, x, y));
}

/* chunk i resized to an nw x nh image (pp_Width/pp_Height set): 0 = out of memory */
static int p3_redim(PFile *pf, int i, u32 nw, u32 nh)
{
    u32 n, w, h, sz = p3_imgsize(nw, nh);
    u8 *d = pf_find(pf, &p3_ch[i], &n), *tmp;
    if (!d) return 1;
    if (n < P3_IMG) {
        if (!(d = pf_resize(pf, &p3_ch[i], P3_IMG))) return 0;
        n = P3_IMG;
    }
    w = p3_g16(d + 20);
    h = p3_g16(d + 22);
    if (w == nw && h == nh && n == P3_IMG + sz) return 1;
    if (!(tmp = malloc(sz ? sz : 1))) return 0;
    p3_copyimg(d + P3_IMG, n - P3_IMG, w, h, tmp, nw, nh);
    if (!(d = pf_resize(pf, &p3_ch[i], P3_IMG + sz))) { free(tmp); return 0; }
    memcpy(d + P3_IMG, tmp, sz);
    free(tmp);
    p3_p16(d + 20, nw);
    p3_p16(d + 22, nh);
    return 1;
}

/* Size cycle (0x295a): pp_Size = index + 5 and pp_YSize = 0 (low) or 2 (POINTERYRESN_HIGH) in both
 * headers, the drawing area 16 x 24 or 32 x 48 (0x22d4); back to low res a hot spot of 16 or more
 * pixels (24 down) is moved to the last column (row): pp_X = -15, pp_Y = -23 (0x29c8). The editor does
 * that for the pointer shown only (bug 5); the module for both. */
static int p3_size_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n, v;
    int i;
    u8 *d = pf_find(&st->pf, &p3_ch[P3_BUSY], &n);
    (void)k;
    if (!d || n < P3_HDR) return 0;
    v = p3_g16(d + 18);
    for (i = 0; i < P3_N; i++) {
        u8 *c = pf_need(&st->pf, &p3_ch[i], &n);
        if (!c || n < P3_HDR || !p3_redim(&st->pf, i, v == P3_HIGH ? 32 : 16, v == P3_HIGH ? 48 : 24)) {
            snprintf(err, errlen, "Resolution: not enough memory");
            return 10;
        }
        c = pf_find(&st->pf, &p3_ch[i], &n);
        p3_p16(c + 18, v);
        p3_p16(c + 26, v == P3_HIGH ? 2 : 0);
        if (v != P3_HIGH) {
            u32 x = p3_g16(c + 28), y = p3_g16(c + 30);
            if (x && 65536 - x >= 16) p3_p16(c + 28, (u32)-15 & 0xFFFF);
            if (y && 65536 - y >= 24) p3_p16(c + 30, (u32)-23 & 0xFFFF);
        }
    }
    return 0;
}

/* one colour table for both pointers: the Busy chunk's colours into the Normal one */
static int p3_color_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n, m;
    u8 *b = pf_find(&st->pf, &p3_ch[P3_BUSY], &n), *d = pf_need(&st->pf, &p3_ch[P3_NORMAL], &m);
    if (!b || !d || n < (u32)k->off + 3 || m < (u32)k->off + 3) {
        snprintf(err, errlen, "%s: not enough memory", k->name);
        return 10;
    }
    memcpy(d + k->off, b + k->off, 3);
    return 0;
}

/* the planes must fill the pointer's pp_Width x pp_Height, 2 planes */
static int p3_image_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n, w, h;
    u8 *d = pf_find(&st->pf, &p3_ch[k->chunk], &n);
    if (!d || n < P3_IMG) return 0;
    w = p3_g16(d + 20);
    h = p3_g16(d + 22);
    if (n - P3_IMG != p3_imgsize(w, h)) {
        snprintf(err, errlen, "%s: %lu bytes for a %lu x %lu pointer", k->name, (unsigned long)p3_imgsize(w, h),
                 (unsigned long)w, (unsigned long)h);
        return 10;
    }
    return 0;
}

static const char *const p3_size_names[] = { "LowRes", "HighRes", NULL };
static const s32 p3_size_values[] = { P3_LOW, P3_HIGH };

/* pp_X, pp_Y: the image's offset from the hot spot, 0 to -(Width - 1) as Set Point gives them (0x388c) */
#define P3_PTR(c, P) \
    { .name = P ".HotX", .label = P ": hot spot x", .type = KT_INT, .chunk = c, .off = 28, .size = 2, \
      .flags = KF_SIGNED, .min = -31, .max = 0, .help = "Minus the hot spot's column" }, \
    { .name = P ".HotY", .label = P ": hot spot y", .type = KT_INT, .chunk = c, .off = 30, .size = 2, \
      .flags = KF_SIGNED, .min = -47, .max = 0, .help = "Minus the hot spot's row" }, \
    { .name = P ".Image", .label = P ": image", .type = KT_BYTES, .chunk = c, .off = P3_IMG, .size = 0, \
      .min = NOR, .hook = p3_image_hook, .help = "2 planes in hex: 16x24 (96 bytes) or 32x48 (384 bytes)" }

#define P3_KRES 0                       /* Resolution, Color1..3, then 3 keys per pointer */
#define P3_KCOL 1
#define P3_KPTR 4
#define P3_KPER 3
static const Key p3_keys[] = {
    { .name = "Resolution", .label = "Size", .type = KT_ENUM, .chunk = P3_BUSY, .off = 18, .size = 2,
      .names = p3_size_names, .values = p3_size_values, .min = NOR, .hook = p3_size_hook,
      .help = "Both pointers: 16x24 low res or 32x48 high res pixels" },
    { .name = "Color1", .label = "Colour 1", .type = KT_RGB, .chunk = P3_BUSY, .off = 32, .size = 3, .min = NOR,
      .hook = p3_color_hook },
    { .name = "Color2", .label = "Colour 2", .type = KT_RGB, .chunk = P3_BUSY, .off = 35, .size = 3, .min = NOR,
      .hook = p3_color_hook },
    { .name = "Color3", .label = "Colour 3", .type = KT_RGB, .chunk = P3_BUSY, .off = 38, .size = 3, .min = NOR,
      .hook = p3_color_hook },
    P3_PTR(P3_NORMAL, "Normal"),
    P3_PTR(P3_BUSY, "Busy"),
};

/* defaults (0x4b96, written by 0x4966 after Reset To Defaults): both pointers 16 x 24, 2 planes, low res
 * (pp_Size 0 in the editor's buffer, written as 5), pp_YSize 0, hot spots 0,0 and -5,0; colours from
 * D:0x5d2 (colour 0 000000, not written) E04040, 000000, E0E0C0; with the GUI, a 16 x 16 two-plane image at
 * the top left of each, where the editor puts the two of its chip hunk (C:0x00/0x20 normal, C:0x40/0x60
 * busy): the AmigaOS default pointers copied (pointer_art.h, from tools/pointer_art.py), nothing read from
 * SYS:Prefs/Pointer */
#ifndef AP_NO_GUI
#include "pointer_art.h"
#endif
static void p3_init(PFile *pf)
{
    static const u8 col[9] = { 0xE0, 0x40, 0x40, 0x00, 0x00, 0x00, 0xE0, 0xE0, 0xC0 };
    int i;
#ifndef AP_NO_GUI
    const u8 *img = ptr_art_default;
#endif
    for (i = 0; i < P3_N; i++) {
        u32 n;
        u8 *d = pf_need(pf, &p3_ch[i], &n);
        if (!d) continue;
        if (n != P3_IMG + 96 && !(d = pf_resize(pf, &p3_ch[i], P3_IMG + 96))) continue;
        memset(d, 0, P3_IMG + 96);
        p3_p16(d + 16, (u32)i);
        p3_p16(d + 18, P3_LOW);
        p3_p16(d + 20, 16);
        p3_p16(d + 22, 24);
        p3_p16(d + 24, 2);
        if (i == P3_BUSY) p3_p16(d + 28, (u32)-5 & 0xFFFF);
        memcpy(d + P3_HDR, col, 9);
#ifndef AP_NO_GUI
        memcpy(d + P3_IMG, img + i * 0x40, 0x20);                  /* plane 0: rows 0-15 of 24 */
        memcpy(d + P3_IMG + 48, img + i * 0x40 + 0x20, 0x20);      /* plane 1 */
#endif
    }
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers (D:0x41c table) */
#include <datatypes/datatypes.h>
#include <datatypes/pictureclass.h>
#include <graphics/gfxmacros.h>
#include <libraries/gadtools.h>

struct Library *DataTypesBase;

/* ---- the page --------------------------------------------------------------
 * As the editor's window (0x17c8, 0x1cbe, gadget table D:0x2e4): top left the Type cycle (Normal, Busy),
 * top right the Size cycle (Low Res, High Res; only when the display can change the sprite resolution,
 * DIPF_IS_SPRITES_CHNG_RES, 0x245e); the drawing grid (16 x 24 cells of 6 pixels or 32 x 48 of 3,
 * 0x22d4) with the pointer at 1:1 on four backgrounds beside it (0x1e88); at the right Test, Clear, Set
 * Point (toggle), Reset Colors, the 4-colour palette and the Red, Green, Blue sliders (levels of the
 * display's bits per gun, 0x193c, 0x209e). Edit menu: Cut, Copy, Paste, Erase, Undo, Load Image... */

static Page *p3_pg;
static Object *p3_type, *p3_size, *p3_edgrp, *p3_prevgrp, *p3_strip, *p3_bset, *p3_btest;
static Object *p3_ed[P3_N][2], *p3_prev[P3_N][2], *p3_sl[3];
static Bind *p3_b_res, *p3_b_col[3], *p3_b_img[P3_N], *p3_b_hx[P3_N], *p3_b_hy[P3_N];
static int p3_cur, p3_hi, p3_pen, p3_bits[3] = { 8, 8, 8 }, p3_sizes, p3_tr;
static struct FileRequester *p3_fr;
static char p3_path[300];                  /* the last image opened (0x447a) */
static const char *p3_type_lab[] = { "Normal", "Busy", NULL };
static const LONG p3_type_id[] = { 17015, 17016, 0 };
static const char *p3_size_lab[] = { "Low Res", "High Res", NULL };
static const LONG p3_size_id[] = { 17018, 17019, 0 };
static char p3_rgb_lab[3][24];

static u32 p3_w(int hi) { return hi ? 32 : 16; }
static u32 p3_h(int hi) { return hi ? 48 : 24; }

static int p3_hexval(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
/* hex text into bytes: the number of bytes read */
static u32 p3_unhex(const char *t, u8 *out, u32 max)
{
    u32 n = 0;
    while (t && t[0] && t[1] && n < max && p3_hexval(t[0]) >= 0 && p3_hexval(t[1]) >= 0) {
        out[n++] = (u8)(p3_hexval(t[0]) * 16 + p3_hexval(t[1]));
        t += 2;
    }
    return n;
}
static char *p3_hex(const u8 *b, u32 n)
{
    static const char dig[] = "0123456789ABCDEF";
    char *t = malloc(2 * n + 1);
    u32 i;
    if (!t) return NULL;
    for (i = 0; i < n; i++) { t[2 * i] = dig[b[i] >> 4]; t[2 * i + 1] = dig[b[i] & 15]; }
    t[2 * n] = 0;
    return t;
}

static void p3_error(LONG id, const char *def)
{
    MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)TR(22, "OK"), (STRPTR)"%s", (ULONG)TR(id, def));
}

/* colour c (1-3) as 8-bit r, g, b */
static void p3_color(int c, int *rgb)
{
    const char *t = value_get(p3_b_col[c - 1]);
    u8 b[3] = { 0, 0, 0 };
    int j;
    if (t && *t == '#') t++;
    p3_unhex(t, b, 3);
    for (j = 0; j < 3; j++) rgb[j] = b[j];
}

/* the screen's pen 0: colour 0 is transparent and shows the background */
static void p3_color0(int *rgb)
{
    ULONG c[3] = { 0, 0, 0 };
    struct Screen *s = p3_strip && muiRenderInfo(p3_strip) ? _screen(p3_strip) : NULL;
    if (s) GetRGB32(s->ViewPort.ColorMap, 0, 1, c);
    rgb[0] = (int)(c[0] >> 24); rgb[1] = (int)(c[1] >> 24); rgb[2] = (int)(c[2] >> 24);
}

static void p3_show_colors(void)
{
    ULONG rgb[12];
    int i, j, c[3];
    rgb[0] = rgb[1] = rgb[2] = 0;
    for (i = 1; i < 4; i++) {
        p3_color(i, c);
        for (j = 0; j < 3; j++) rgb[3 * i + j] = (ULONG)c[j] * 0x01010101UL;
    }
    set(p3_strip, PXA_Colors, (ULONG)rgb);
    for (i = 0; i < P3_N; i++)
        for (j = 0; j < 2; j++) { set(p3_ed[i][j], PXA_Colors, (ULONG)rgb); set(p3_prev[i][j], PXA_Colors, (ULONG)rgb); }
}

/* a gun's level <-> 8 bits (0x1262: the level repeated down to 8 bits; 0x209e: the top bits) */
static int p3_from_level(int l, int bits)
{
    int v, r = 0;
    if (bits >= 8) return l;
    for (v = l << (8 - bits); v; v >>= bits) r |= v;
    return r & 255;
}

/* the sliders show the selected colour; colour 0 is transparent: nothing to adjust (bug 3) */
static void p3_sliders(void)
{
    int c[3] = { 0, 0, 0 }, j;
    if (p3_pen > 0) p3_color(p3_pen, c);
    for (j = 0; j < 3; j++) {
        nnset(p3_sl[j], MUIA_Numeric_Value, c[j] >> (8 - p3_bits[j]));
        set(p3_sl[j], MUIA_Disabled, p3_pen == 0);
    }
}

static void p3_show_page(void)
{
    set(p3_edgrp, MUIA_Group_ActivePage, p3_cur * 2 + p3_hi);
    set(p3_prevgrp, MUIA_Group_ActivePage, p3_cur * 2 + p3_hi);
}

/* the image of pointer i in the editor shown (low or high), as bytes: malloc'd */
static u8 *p3_get_img(int i, int hi)
{
    char *t = NULL;
    u32 sz = p3_imgsize(p3_w(hi), p3_h(hi));
    u8 *b = calloc(1, sz);
    get(p3_ed[i][hi], PXA_Data, &t);
    if (b) p3_unhex(t, b, sz);
    return b;
}

/* an image into the editor (and preview) of pointer i, size hi; into the key too when it is the one used */
static void p3_put_img(int i, int hi, const u8 *b)
{
    char *t = p3_hex(b, p3_imgsize(p3_w(hi), p3_h(hi)));
    if (!t) return;
    set(p3_ed[i][hi], PXA_Data, (ULONG)t);
    set(p3_prev[i][hi], PXA_Data, (ULONG)t);
    if (hi == p3_hi) value_set(p3_b_img[i], t);
    free(t);
}

static void p3_put_hot(int i)
{
    int j;
    for (j = 0; j < 2; j++) {
        set(p3_ed[i][j], PXA_HotX, -strtol(value_get(p3_b_hx[i]), NULL, 10));
        set(p3_ed[i][j], PXA_HotY, -strtol(value_get(p3_b_hy[i]), NULL, 10));
    }
}

/* the editor keeps one 32 x 48 drawing area per pointer (0x4d3a): what low res hides stays there; the
 * high-res editor plays that part, the low-res one shows its top left */
static void p3_low_from_high(int i)
{
    u8 *h = p3_get_img(i, 1), *l = malloc(96);
    if (h && l) { p3_copyimg(h, 384, 32, 48, l, 16, 24); p3_put_img(i, 0, l); }
    free(h); free(l);
}
static void p3_high_from_low(int i)
{
    u8 *h = p3_get_img(i, 1), *l = p3_get_img(i, 0);
    u32 x, y;
    if (h && l) {
        for (y = 0; y < 24; y++)
            for (x = 0; x < 16; x++) p3_setpx(h, 32, 48, x, y, p3_px(l, 16, 24, x, y));
        p3_put_img(i, 1, h);
    }
    free(h); free(l);
}

HOOK(p3_type_func)                      /* Type (gadget 26, 0x2944) */
{
    (void)h; (void)o;
    p3_cur = (int)args[0] ? 1 : 0;
    p3_show_page();
    if (p3_bset) {
        LONG sel = 0;
        get(p3_bset, MUIA_Selected, &sel);
        set(p3_ed[p3_cur][p3_hi], PXA_SetPoint, sel ? TRUE : FALSE);
    }
    return 0;
}
HOOKDEF(p3_type_hook, p3_type_func);

HOOK(p3_size_func)                      /* Size (gadget 27, 0x295a) */
{
    int i, hi = (int)args[0] ? 1 : 0;
    char t[12];
    (void)h; (void)o;
    if (hi == p3_hi) return 0;
    for (i = 0; i < P3_N; i++) {
        if (hi) p3_high_from_low(i);
        else p3_low_from_high(i);
    }
    p3_hi = hi;
    for (i = 0; i < P3_N; i++) {
        u8 *b = p3_get_img(i, hi);
        if (b) p3_put_img(i, hi, b);
        free(b);
        if (!hi) {                      /* 0x29c8, for both pointers (bug 5) */
            long x = strtol(value_get(p3_b_hx[i]), NULL, 10), y = strtol(value_get(p3_b_hy[i]), NULL, 10);
            if (x && 65536 - (x & 0xFFFF) >= 16) { snprintf(t, sizeof(t), "%d", -15); value_set(p3_b_hx[i], t); }
            if (y && 65536 - (y & 0xFFFF) >= 24) { snprintf(t, sizeof(t), "%d", -23); value_set(p3_b_hy[i], t); }
            p3_put_hot(i);
        }
    }
    value_set(p3_b_res, hi ? "HighRes" : "LowRes");
    p3_show_page();
    return 0;
}
HOOKDEF(p3_size_hook_gui, p3_size_func);

HOOK(p3_draw_func)                      /* drawn on, or the hot spot set (0x3748) */
{
    int i = (int)args[0], hi = (int)args[1];
    char *s = NULL, t[12];
    LONG x = 0, y = 0;
    (void)h; (void)o;
    get(p3_ed[i][hi], PXA_Data, &s);
    if (s) {
        set(p3_prev[i][hi], PXA_Data, (ULONG)s);
        if (hi == p3_hi) value_set(p3_b_img[i], s);
    }
    get(p3_ed[i][hi], PXA_HotX, &x);
    get(p3_ed[i][hi], PXA_HotY, &y);
    if (-x != strtol(value_get(p3_b_hx[i]), NULL, 10) || -y != strtol(value_get(p3_b_hy[i]), NULL, 10)) {
        snprintf(t, sizeof(t), "%ld", (long)-x);
        value_set(p3_b_hx[i], t);
        snprintf(t, sizeof(t), "%ld", (long)-y);
        value_set(p3_b_hy[i], t);
        p3_put_hot(i);
        nnset(p3_bset, MUIA_Selected, FALSE);        /* the point is set: Set Point pops out (25, 0x226a) */
        set(p3_ed[i][hi], PXA_SetPoint, FALSE);
    }
    return 0;
}
HOOKDEF(p3_draw_hook, p3_draw_func);

HOOK(p3_setpoint_func)                  /* Set Point, a toggle (D:0x35c, Activation TOGGLESELECT, 0x23c4) */
{
    (void)h; (void)o;
    set(p3_ed[p3_cur][p3_hi], PXA_SetPoint, args[0] ? TRUE : FALSE);
    return 0;
}
HOOKDEF(p3_setpoint_hook, p3_setpoint_func);

HOOK(p3_test_func)                      /* Test (17, 0x2570): the values into ENV: now, Cancel puts them back */
{
    (void)h; (void)o; (void)args;
    set(p3_btest, MUIA_Disabled, TRUE);
    page_test(p3_pg);
    set(p3_btest, MUIA_Disabled, FALSE);
    return 0;
}
HOOKDEF(p3_test_hook, p3_test_func);

/* Clear (18, 0x3708): the pointer filled with the selected colour; Erase (menu, 0x40b4): with colour 0 */
static void p3_fill(int c)
{
    u32 w = p3_w(p3_hi), hh = p3_h(p3_hi), x, y, ww = p3_w(1), wh = p3_h(1);
    u8 *b;
    if (c == 0) {
        set(p3_ed[p3_cur][p3_hi], PXA_Clear, TRUE);
        p3_draw_func(NULL, NULL, (ULONG[]){ (ULONG)p3_cur, (ULONG)p3_hi });
    } else if ((b = calloc(1, p3_imgsize(w, hh))) != NULL) {
        for (y = 0; y < hh; y++)
            for (x = 0; x < w; x++) p3_setpx(b, w, hh, x, y, c);
        p3_put_img(p3_cur, p3_hi, b);
        free(b);
    }
    /* the whole 32 x 48 area of the pointer is filled (0x4ce6) */
    if (!p3_hi && (b = calloc(1, p3_imgsize(ww, wh))) != NULL) {
        for (y = 0; y < wh; y++)
            for (x = 0; x < ww; x++) p3_setpx(b, ww, wh, x, y, c);
        p3_put_img(p3_cur, 1, b);
        free(b);
    } else if (p3_hi) p3_low_from_high(p3_cur);
}
HOOK(p3_clear_func) { (void)h; (void)o; (void)args; p3_fill(p3_pen); return 0; }
HOOKDEF(p3_clear_hook, p3_clear_func);
HOOK(p3_erase_func) { (void)h; (void)o; (void)args; p3_fill(0); return 0; }
HOOKDEF(p3_erase_hook, p3_erase_func);

HOOK(p3_undo_func)                      /* Undo (15) */
{
    (void)h; (void)o; (void)args;
    set(p3_ed[p3_cur][p3_hi], PXA_Undo, TRUE);
    p3_draw_func(NULL, NULL, (ULONG[]){ (ULONG)p3_cur, (ULONG)p3_hi });
    return 0;
}
HOOKDEF(p3_undo_hook, p3_undo_func);

HOOK(p3_restore_func)                   /* Reset Colors (20, 0x26e6): the colours read at start-up */
{
    int i;
    (void)h; (void)o; (void)args;
    for (i = 0; i < 3; i++) value_set(p3_b_col[i], p3_b_col[i]->init ? p3_b_col[i]->init : "");
    p3_show_colors();
    p3_sliders();
    return 0;
}
HOOKDEF(p3_restore_hook, p3_restore_func);

HOOK(p3_pen_func)                       /* the palette (21) */
{
    int i, j;
    (void)h; (void)o;
    p3_pen = (int)args[0] & 3;
    for (i = 0; i < P3_N; i++)
        for (j = 0; j < 2; j++) set(p3_ed[i][j], PXA_Pen, p3_pen);
    p3_sliders();
    return 0;
}
HOOKDEF(p3_pen_hook, p3_pen_func);

HOOK(p3_rgb_func)                       /* Red, Green, Blue (22-24, 0x2824) */
{
    int c[3], j;
    char t[8];
    (void)h; (void)o; (void)args;
    if (p3_pen < 1) return 0;
    p3_color(p3_pen, c);
    for (j = 0; j < 3; j++) {
        LONG v = 0;
        get(p3_sl[j], MUIA_Numeric_Value, &v);
        if ((c[j] >> (8 - p3_bits[j])) != v) c[j] = p3_from_level((int)v, p3_bits[j]);
    }
    snprintf(t, sizeof(t), "#%02X%02X%02X", c[0], c[1], c[2]);
    value_set(p3_b_col[p3_pen - 1], t);
    p3_show_colors();
    return 0;
}
HOOKDEF(p3_rgb_hook, p3_rgb_func);

/* ---- clipboard and images (datatypes) ------------------------------------ */

/* Copy (12, 0x40ee): the pointer shown as a picture in the clipboard (unit 0): its size, 2 planes,
 * colour 0 the screen's background, 1-3 the pointer's colours (the editor: the screen's palette and
 * its pens, which show the same colours); 0 = done, else a catalog number */
static LONG p3_copy(void)
{
    u32 w = p3_w(p3_hi), hh = p3_h(p3_hi), x, y;
    struct BitMap *bm;
    struct BitMapHeader *bmh = NULL;
    struct ColorRegister *cm = NULL;
    ULONG *cr = NULL;
    struct RastPort rp;
    struct dtGeneral msg;
    Object *dto;
    u8 *img;
    int i, c[3];
    LONG r = 17002;
    if (!DataTypesBase) return 17001;
    if (!(img = p3_get_img(p3_cur, p3_hi))) return 24;
    if (!(bm = AllocBitMap(w, hh, 2, BMF_CLEAR, NULL))) { free(img); return 24; }
    dto = NewDTObject((APTR)"Pointer_Prefs", DTA_SourceType, DTST_RAM, DTA_GroupID, GID_PICTURE,
                      PDTA_NumColors, 4, PDTA_BitMap, (ULONG)bm, TAG_DONE);
    if (!dto) { FreeBitMap(bm); free(img); return 24; }
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_ColorRegisters, (ULONG)&cm, PDTA_CRegs, (ULONG)&cr,
                   TAG_DONE) == 3 && bmh && cm && cr) {
        bmh->bmh_Width = (UWORD)w; bmh->bmh_Height = (UWORD)hh; bmh->bmh_Depth = 2;
        bmh->bmh_PageWidth = 320; bmh->bmh_PageHeight = 200;          /* 0x41cc */
        for (i = 0; i < 4; i++) {
            if (i) p3_color(i, c);
            else p3_color0(c);
            cm[i].red = (UBYTE)c[0]; cm[i].green = (UBYTE)c[1]; cm[i].blue = (UBYTE)c[2];
            cr[3 * i] = (ULONG)c[0] * 0x01010101UL; cr[3 * i + 1] = (ULONG)c[1] * 0x01010101UL;
            cr[3 * i + 2] = (ULONG)c[2] * 0x01010101UL;
        }
        InitRastPort(&rp);
        rp.BitMap = bm;
        for (y = 0; y < hh; y++)
            for (x = 0; x < w; x++)
                if ((i = p3_px(img, w, hh, x, y)) != 0) { SetAPen(&rp, (ULONG)i); WritePixel(&rp, (LONG)x, (LONG)y); }
        msg.MethodID = DTM_COPY;
        msg.dtg_GInfo = NULL;
        if (DoDTMethodA(dto, NULL, NULL, (Msg)&msg)) r = 0;
    }
    DisposeDTObject(dto);
    free(img);
    return r;
}

/* Paste (13) and Load Image... (16) (0x436c): a picture into the pointer shown, its whole 32 x 48 area
 * cleared first, the picture at the top left; each pixel the nearest of colour 0 (the background) and the
 * pointer's colours, as the datatype maps it onto the editor's pens (PDTA_SparseTable, 0x44b8) */
static LONG p3_paste(int clip, const char *path)
{
    struct gpLayout gpl;
    struct BitMapHeader *bmh = NULL;
    struct BitMap *bm = NULL;
    ULONG *cr = NULL, ncol = 0;
    struct RastPort rp;
    Object *dto;
    int pal[4][3], i, j;
    u32 x, y, w, hh;
    u8 *big;
    LONG r = clip ? 17002 : 17004;         /* the editor says 17002 for a file too (bug 10) */
    if (!DataTypesBase) return 17001;
    dto = NewDTObject(clip ? (APTR)0 : (APTR)path, DTA_SourceType, clip ? DTST_CLIPBOARD : DTST_FILE,
                      DTA_GroupID, GID_PICTURE, PDTA_Remap, FALSE, TAG_DONE);
    if (!dto) return clip ? 17003 : 17004;
    gpl.MethodID = DTM_PROCLAYOUT;
    gpl.gpl_GInfo = NULL;
    gpl.gpl_Initial = 1;
    if (DoDTMethodA(dto, NULL, NULL, (Msg)&gpl) &&
        GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_BitMap, (ULONG)&bm, PDTA_CRegs, (ULONG)&cr,
                   PDTA_NumColors, (ULONG)&ncol, TAG_DONE) >= 2 && bmh && bm) {
        p3_color0(pal[0]);
        for (i = 1; i < 4; i++) p3_color(i, pal[i]);
        if ((big = calloc(1, 384)) != NULL) {
            InitRastPort(&rp);
            rp.BitMap = bm;
            w = bmh->bmh_Width < 32 ? bmh->bmh_Width : 32;
            hh = bmh->bmh_Height < 48 ? bmh->bmh_Height : 48;
            for (y = 0; y < hh; y++)
                for (x = 0; x < w; x++) {
                    ULONG v = (ULONG)ReadPixel(&rp, (LONG)x, (LONG)y);
                    long best = -1, d;
                    int c = 0, rgb[3] = { 0, 0, 0 };
                    if (cr && v < ncol)
                        for (j = 0; j < 3; j++) rgb[j] = (int)(cr[3 * v + j] >> 24);
                    for (i = 0; i < 4; i++) {
                        d = 0;
                        for (j = 0; j < 3; j++) d += (long)(rgb[j] - pal[i][j]) * (rgb[j] - pal[i][j]);
                        if (best < 0 || d < best) { best = d; c = i; }
                    }
                    p3_setpx(big, 32, 48, x, y, c);
                }
            p3_put_img(p3_cur, 1, big);
            p3_low_from_high(p3_cur);
            free(big);
            r = 0;
        } else r = 24;
    }
    DisposeDTObject(dto);
    return r;
}

/* the requester's filter (0x1412): drawers, and files whose datatype is a picture */
static LONG p3_filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *fr __asm("a2"),
                           register struct AnchorPath *ap __asm("a1"))
{
    char path[300];
    BPTR l;
    struct DataType *dt;
    LONG ok = FALSE;
    (void)h;
    snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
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
static struct Hook p3_filter_hook = { { NULL, NULL }, (APTR)p3_filter_func, NULL, NULL };

static void p3_report(LONG e)
{
    if (!e) return;
    if (e == 24) p3_error(24, "Not enough memory");
    else if (e == 17001) p3_error(17001, "Requires datatypes.library V39");
    else if (e == 17002) p3_error(17002, "Could not open clipboard");
    else if (e == 17003) p3_error(17003, "Clipboard does not contain graphics");
    else p3_error(17004, "Does not contain graphics");
}

HOOK(p3_copy_func) { (void)h; (void)o; (void)args; p3_report(p3_copy()); return 0; }
HOOKDEF(p3_copy_hook, p3_copy_func);
HOOK(p3_cut_func)                       /* Cut (11, 0x4310): Copy, then Erase when it worked */
{
    LONG e = p3_copy();
    (void)h; (void)o; (void)args;
    if (!e) p3_fill(0);
    p3_report(e);
    return 0;
}
HOOKDEF(p3_cut_hook, p3_cut_func);
HOOK(p3_paste_func) { (void)h; (void)o; (void)args; p3_report(p3_paste(1, NULL)); return 0; }
HOOKDEF(p3_paste_hook, p3_paste_func);

HOOK(p3_load_func)                      /* Load Image... (16) */
{
    char dir[300], path[300];
    BPTR l;
    (void)h; (void)o; (void)args;
    snprintf(dir, sizeof(dir), "%s", p3_path);
    *PathPart((STRPTR)dir) = 0;
    if (!p3_fr && !(p3_fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) { p3_report(24); return 0; }
    set(app, MUIA_Application_Sleep, TRUE);
    if (!MUI_AslRequestTags(p3_fr, ASLFR_TitleText, (ULONG)TR(17022, "Select Image to Open"),
                            ASLFR_Window, (ULONG)_window(win), ASLFR_InitialDrawer, (ULONG)dir,
                            ASLFR_InitialFile, (ULONG)FilePart((STRPTR)p3_path), ASLFR_SleepWindow, TRUE,
                            ASLFR_RejectIcons, TRUE,
                            ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &p3_filter_hook : NULL), TAG_DONE)) {
        set(app, MUIA_Application_Sleep, FALSE);
        return 0;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    snprintf(path, sizeof(path), "%s", (char *)p3_fr->fr_Drawer);
    AddPart((STRPTR)path, p3_fr->fr_File, sizeof(path));
    /* the full name kept for the next time (0x445e); a name that cannot be locked: bug 9 */
    if (!(l = Lock((STRPTR)path, ACCESS_READ))) { p3_report(17004); return 0; }
    if (NameFromLock(l, (STRPTR)dir, sizeof(dir))) snprintf(p3_path, sizeof(p3_path), "%s", dir);
    UnLock(l);
    p3_report(p3_paste(0, p3_path[0] ? p3_path : path));
    return 0;
}
HOOKDEF(p3_load_hook, p3_load_func);

static Object *p3_button(LONG id, const char *def)
{
    return SimpleButton(TR(id, def));
}

/* "Red:    " (17011-17013): the label without the room the GadTools level text needed */
static const char *p3_rgb_label(int j)
{
    static const char *const def[3] = { "Red:    ", "Green:    ", "Blue:    " };
    char *s = p3_rgb_lab[j];
    int n;
    snprintf(s, sizeof(p3_rgb_lab[j]), "%s", TR(17011 + j, def[j]));
    for (n = (int)strlen(s); n > 0 && s[n - 1] == ' '; n--) s[n - 1] = 0;
    return s;
}

static Object *p3_page(Page *p)
{
    struct Screen *scr;
    Object *cols, *brest, *bclear;
    static char key[6][2];
    static const LONG mid[6] = { 9, 10, 11, 12, 13, 17021 };
    static const char *const mdef[6] = { "X\0Cut", "C\0Copy", "V\0Paste", " \0Erase", "Z\0Undo", "J\0Load Image..." };
    static struct Hook *const mhook[6] = { &p3_cut_hook, &p3_copy_hook, &p3_paste_hook, &p3_erase_hook, &p3_undo_hook,
                                           &p3_load_hook };
    static const signed char mpos[6] = { 0, 1, 2, 4, 6, 8 };   /* bars at 3, 5, 7 (D:0x248, 0x260, 0x278) */
    int i, j;
    p3_pg = p;
    p->wintitle = TR(17000, "Pointer Preferences");
    if (!p3_tr) {
        TRL(p3_type_lab, p3_type_id);
        TRL(p3_size_lab, p3_size_id);
        p3_tr = 1;
    }
    for (i = 0; i < 6; i++) {
        char k = 0;
        p->edit[mpos[i]].label = cat_menu(CATALOG, mid[i], mdef[i], &k);
        key[i][0] = k; key[i][1] = 0;
        p->edit[mpos[i]].key = k ? key[i] : NULL;
        p->edit[mpos[i]].hook = mhook[i];
    }
    p->edit[3].label = p->edit[5].label = p->edit[7].label = (const char *)NM_BARLABEL;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    /* the display's bits per gun and its sprite resolution (0x153a: GetDisplayInfoData of the Workbench) */
    p3_sizes = 1;
    if ((scr = LockPubScreen(NULL)) != NULL) {
        struct DisplayInfo di;
        ULONG id = GetVPModeID(&scr->ViewPort);
        if (id != INVALID_ID && GetDisplayInfoData(NULL, (UBYTE *)&di, sizeof(di), DTAG_DISP, id)) {
            int b[3] = { di.RedBits, di.GreenBits, di.BlueBits };
            for (j = 0; j < 3; j++) p3_bits[j] = b[j] > 8 ? 8 : b[j] < 2 ? 2 : b[j];      /* 0x123c */
            p3_sizes = (di.PropertyFlags & DIPF_IS_SPRITES_CHNG_RES) != 0;
        }
        UnlockPubScreen(NULL, scr);
    }
    p3_b_res = bind(p, p3_keys[P3_KRES].name, NULL, AD_VALUE, NULL);
    for (j = 0; j < 3; j++) p3_b_col[j] = bind(p, p3_keys[P3_KCOL + j].name, NULL, AD_VALUE, NULL);
    for (i = 0; i < P3_N; i++) {
        p3_b_hx[i] = bind(p, p3_keys[P3_KPTR + i * P3_KPER].name, NULL, AD_VALUE, NULL);
        p3_b_hy[i] = bind(p, p3_keys[P3_KPTR + i * P3_KPER + 1].name, NULL, AD_VALUE, NULL);
        p3_b_img[i] = bind(p, p3_keys[P3_KPTR + i * P3_KPER + 2].name, NULL, AD_VALUE, NULL);
        for (j = 0; j < 2; j++) {
            p3_ed[i][j] = pixels_new(PXA_Width, p3_w(j), PXA_Height, p3_h(j), PXA_Depth, 2, PXA_Transparent, TRUE,
                                     PXA_Cell, j ? 3 : 6, PXA_Pen, p3_pen, TextFrame, TAG_DONE);
            p3_prev[i][j] = pixels_new(PXA_Width, p3_w(j), PXA_Height, p3_h(j), PXA_Depth, 2, PXA_Transparent, TRUE,
                                       PXA_Preview, 2, TextFrame, TAG_DONE);
            if (p3_ed[i][j])
                DoMethod(p3_ed[i][j], MUIM_Notify, PXA_Changed, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                         (ULONG)&p3_draw_hook, i, j);
        }
    }
    p3_strip = pixels_new(PXA_Width, 4, PXA_Height, 1, PXA_Depth, 2, PXA_Transparent, TRUE, PXA_Preview, 3,
                          PXA_Pen, p3_pen, TextFrame, TAG_DONE);
    if (p3_strip)
        DoMethod(p3_strip, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&p3_pen_hook, MUIV_TriggerValue);
    cols = ColGroup(2), End;
    for (j = 0; j < 3; j++) {
        p3_sl[j] = slider(0, (1 << p3_bits[j]) - 1, 0);
        DoMethod(cols, OM_ADDMEMBER, (ULONG)Label1(p3_rgb_label(j)));
        DoMethod(cols, OM_ADDMEMBER, (ULONG)p3_sl[j]);
        DoMethod(p3_sl[j], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                 (ULONG)&p3_rgb_hook);
    }
    p3_type = CycleObject, MUIA_Cycle_Entries, p3_type_lab, MUIA_CycleChain, 1, End;
    p3_size = CycleObject, MUIA_Cycle_Entries, p3_size_lab, MUIA_CycleChain, 1, MUIA_ShowMe, p3_sizes, End;
    p3_btest = p3_button(17007, "Test");
    bclear = p3_button(17008, "Clear");
    p3_bset = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_Font, MUIV_Font_Button,
        MUIA_Text_Contents, TR(17009, "Set Point"), MUIA_Text_PreParse, "\33c", MUIA_InputMode, MUIV_InputMode_Toggle,
        MUIA_CycleChain, 1, End;
    brest = p3_button(17010, "Reset Colors");
    DoMethod(p3_type, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&p3_type_hook, MUIV_TriggerValue);
    DoMethod(p3_size, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&p3_size_hook_gui, MUIV_TriggerValue);
    DoMethod(p3_btest, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&p3_test_hook);
    DoMethod(bclear, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&p3_clear_hook);
    DoMethod(p3_bset, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&p3_setpoint_hook, MUIV_TriggerValue);
    DoMethod(brest, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&p3_restore_hook);
    return HGroup,
        Child, VGroup,
            Child, HGroup, Child, p3_type, Child, HSpace(0), End,
            Child, HGroup,
                Child, p3_edgrp = VGroup, MUIA_Group_PageMode, TRUE,
                    Child, p3_ed[0][0], Child, p3_ed[0][1], Child, p3_ed[1][0], Child, p3_ed[1][1], End,
                Child, VGroup,
                    Child, p3_prevgrp = VGroup, MUIA_Group_PageMode, TRUE,
                        Child, p3_prev[0][0], Child, p3_prev[0][1], Child, p3_prev[1][0], Child, p3_prev[1][1], End,
                    Child, VSpace(0),
                    End,
                End,
            Child, VSpace(0),
            End,
        Child, VGroup,
            Child, p3_size,
            Child, p3_btest,
            Child, bclear,
            Child, p3_bset,
            Child, brest,
            Child, p3_strip,
            Child, cols,
            Child, VSpace(0),
            End,
        End;
}

/* the values read (start-up, Open..., the Edit menu): both pointers in the drawing size of the file */
static void p3_after(Page *p)
{
    s32 size = 0;
    u32 n, w = 16, hh = 24;
    u8 *d;
    int i;
    if ((d = pf_find(&p->st.pf, &p3_ch[P3_BUSY], &n)) != NULL && n >= P3_HDR) {
        size = (s32)p3_g16(d + 18);
        w = p3_g16(d + 20);
        hh = p3_g16(d + 22);
    }
    /* index = pp_Size - 5 (0 for 0, 0x4900); 0 is 16 x 24, 1 is 32 x 48 (0x22d4); another size keeps the
     * drawing size: the file's when it is 32 x 48 (bug 6) */
    p3_hi = size == P3_HIGH || (size != 0 && size != P3_LOW && w == 32 && hh == 48);
    for (i = 0; i < P3_N; i++) {
        u32 sz = p3_imgsize(p3_w(p3_hi), p3_h(p3_hi));
        u8 *img = calloc(1, sz), *big = calloc(1, 384);
        if ((d = pf_find(&p->st.pf, &p3_ch[i], &n)) != NULL && n >= P3_IMG &&
            (p3_g16(d + 20) != p3_w(p3_hi) || p3_g16(d + 22) != p3_h(p3_hi)))
            p3_redim(&p->st.pf, i, p3_w(p3_hi), p3_h(p3_hi));      /* the drawing size of the editor */
        d = pf_find(&p->st.pf, &p3_ch[i], &n);
        if (img && big) {
            if (d && n >= P3_IMG + sz) memcpy(img, d + P3_IMG, sz);
            p3_copyimg(img, sz, p3_w(p3_hi), p3_h(p3_hi), big, 32, 48);
            p3_put_img(i, 1, big);
            if (!p3_hi) p3_put_img(i, 0, img);
            if (d && n >= P3_IMG + sz) {
                char *t = p3_hex(d + P3_IMG, sz);
                if (t) { value_set(p3_b_img[i], t); free(t); }
            }
        }
        free(img);
        free(big);
        p3_put_hot(i);
    }
    nnset(p3_size, MUIA_Cycle_Active, p3_hi);
    nnset(p3_bset, MUIA_Selected, FALSE);
    for (i = 0; i < P3_N; i++) { set(p3_ed[i][0], PXA_SetPoint, FALSE); set(p3_ed[i][1], PXA_SetPoint, FALSE); }
    p3_show_page();
    p3_show_colors();
    p3_sliders();
    /* after a Test, the values just read are tested too (0x2a04); Cancel still puts back the ENV: file of
     * before the first Test (bug 4) */
    if (p->tested) page_test(p);
}

/* the editor's writer (0x4966) on what UniPrefs keeps: pp_Which 0/1, one pp_Size (from the Busy chunk;
 * 0 is written as 5: index 0, 0x1b92), pp_Depth 2, the Busy colours in both */
static void p3_normalise(PFile *pf)
{
    u32 n, size = P3_LOW;
    u8 *b = pf_find(pf, &p3_ch[P3_BUSY], &n), *d;
    int i;
    if (b && n >= P3_HDR && p3_g16(b + 18)) size = p3_g16(b + 18);
    for (i = 0; i < P3_N; i++) {
        if (!(d = pf_find(pf, &p3_ch[i], &n)) || n < P3_IMG) continue;
        p3_p16(d + 16, (u32)i);
        p3_p16(d + 18, size);
        p3_p16(d + 24, 2);
        if (b && i != P3_BUSY) memcpy(d + P3_HDR, b + P3_HDR, 9);
    }
}

static int p3_before(Page *p)
{
    p3_normalise(&p->st.pf);
    return 1;
}

static void p3_exit(void)
{
    int i, j;
    if (p3_fr) { MUI_FreeAslRequest(p3_fr); p3_fr = NULL; }
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    for (i = 0; i < P3_N; i++)
        for (j = 0; j < 2; j++) p3_ed[i][j] = p3_prev[i][j] = NULL;
    p3_strip = p3_type = p3_size = p3_edgrp = p3_prevgrp = p3_bset = p3_btest = NULL;
    p3_pg = NULL;
}
#endif /* AP_NO_GUI */

#endif
