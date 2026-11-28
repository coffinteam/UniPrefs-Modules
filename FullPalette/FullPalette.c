/* FullPalette - fullpalette.prefs of FullPalette 40.22 (9.5.99, Massimo Tantignone): the 256-colour table
 * that C:FPPrefs puts on the Workbench screen, the pens it locks there and the WBPattern remapping precision.
 * The editor also keeps the 8 colours of palette.prefs in step. Spec: docs/fullpalette-spec-2026-11-24.md;
 * the offsets are those of the editor's CODE hunk unless "FPPrefs" is named.
 */
#include "kit.h"

#define FP_N     256
#define FP_FILE  3450                    /* the writer's fixed size (0x110e: FORM 3442) */
#define FP_PREC  25                      /* the reader's offsets (0x12e4) */
#define FP_RGB   38
#define FP_LOCK  3122
#define PAL_COLORS 144                   /* PALT: ColorSpec 0 (palette.prefs offset 178 in a 434-byte file) */

typedef struct FPal {
    u32 rgb[FP_N][3];                    /* 32-bit R, G, B, as LoadRGB32 takes them */
    u8 lock[FP_N];                       /* PALL: 1 = Locked (FPPrefs sets and holds the pen), 0 = Free */
    u8 prec;                             /* PRHD byte 5: WBPattern remapping precision */
} FPal;

/* 0xe96 (FPPrefs 0x162): the table entry of screen pen i (to_screen 0), or the screen pen of entry i (1),
 * on a screen of n colours: pens below 4 and below n/2 keep their number, the upper half is the top of the
 * table (ColorMode WORKBENCH); with LINEAR only the last 4 pens are */
int fp_map(int i, int n, int to_screen, int linear)
{
    if (i < 4 || i < n / 2) return i;
    if (linear && i < n - 4) return i;
    return to_screen ? n + i - FP_N : FP_N - n + i;
}

/* 0x10e6, 0x13b2: pens 0-3 and 252-255 are always Locked */
static void fp_force(FPal *f)
{
    int i;
    for (i = 0; i < 4; i++) f->lock[i] = f->lock[FP_N - 4 + i] = 1;
}

static u32 be32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static void put32(u8 *b, u32 v) { b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }

/* 0x12e4: no IFF parse, three Seeks; what the file does not hold keeps its value (bug 1: no check at all) */
void fp_parse_into(FPal *f, const u8 *b, u32 len)
{
    u32 k;
    if (len > FP_PREC) f->prec = b[FP_PREC];
    for (k = 0; k < FP_N * 12 && FP_RGB + k < len; k++) {
        u32 *v = &f->rgb[k / 12][k % 12 / 4];
        int sh = 24 - 8 * (int)(k % 4);
        *v = (*v & ~((u32)0xFF << sh)) | (u32)b[FP_RGB + k] << sh;
    }
    for (k = 0; k < FP_N && FP_LOCK + k < len; k++) f->lock[k] = b[FP_LOCK + k];
    fp_force(f);
}

/* 0x10bc: FORM PREF, PRHD 6 (00 00 00 00 00 prec), FPAL 3080 (a zero long, 256 x R,G,B, the zero end long
 * of the LoadRGB32 table), PALL 256, PGUI 64 zero bytes */
void fp_build(const FPal *f, u8 *o)
{
    int i, c;
    memset(o, 0, FP_FILE);
    memcpy(o, "FORM", 4); put32(o + 4, FP_FILE - 8); memcpy(o + 8, "PREF", 4);
    memcpy(o + 12, "PRHD", 4); put32(o + 16, 6); o[FP_PREC] = f->prec;
    memcpy(o + 26, "FPAL", 4); put32(o + 30, 3080);
    for (i = 0; i < FP_N; i++)
        for (c = 0; c < 3; c++) put32(o + FP_RGB + 12 * i + 4 * c, f->rgb[i][c]);
    memcpy(o + 3114, "PALL", 4); put32(o + 3118, FP_N);
    for (i = 0; i < FP_N; i++) o[FP_LOCK + i] = (i < 4 || i >= FP_N - 4) ? 1 : f->lock[i];
    memcpy(o + 3378, "PGUI", 4); put32(o + 3382, 64);
}

/* the PALT colours of a palette.prefs (offset of ColorSpec 0), -1 if none: the editor uses offset 178,
 * which is this in the files the Palette editors write (bug 2) */
static long palt_colors(const u8 *p, u32 len)
{
    u32 at = 12;
    if (len < 12 || memcmp(p, "FORM", 4) || memcmp(p + 8, "PREF", 4)) return -1;
    while (at + 8 <= len) {
        u32 sz = be32(p + at + 4);
        if (!memcmp(p + at, "PALT", 4))
            return at + 8 + PAL_COLORS + 8 * 8 <= len && sz >= PAL_COLORS + 8 * 8 ? (long)(at + 8 + PAL_COLORS) : -1;
        at += 8 + sz + (sz & 1);
    }
    return -1;
}

/* 0x1450: the 8 colours of palette.prefs replace entries 0-3 and 252-255 (each 16-bit value doubled) */
void fp_merge(FPal *f, const u8 *p, u32 len)
{
    long o = palt_colors(p, len);
    int k, c;
    if (o < 0) return;
    for (k = 0; k < 8; k++)
        for (c = 0; c < 3; c++) {
            u32 w = (u32)p[o + 8 * k + 2 + 2 * c] << 8 | p[o + 8 * k + 3 + 2 * c];
            f->rgb[k < 4 ? k : FP_N - 8 + k][c] = w << 16 | w;
        }
}

/* 0x120e: entries 0-3 and 252-255 (upper 16 bits) into the 8 colours of palette.prefs; all else kept */
int fp_patch(u8 *p, u32 len, const FPal *f)
{
    long o = palt_colors(p, len);
    int k, c;
    if (o < 0) return 0;
    for (k = 0; k < 8; k++)
        for (c = 0; c < 3; c++) {
            u32 v = f->rgb[k < 4 ? k : FP_N - 8 + k][c];
            p[o + 8 * k + 2 + 2 * c] = (u8)(v >> 24);
            p[o + 8 * k + 3 + 2 * c] = (u8)(v >> 16);
        }
    return 1;
}

/* 0xee6: the table to the order of a screen of n colours (to_screen 1), or back (0) */
void fp_screen(FPal *f, u32 (*s)[3], int n, int linear, int to_screen)
{
    int i, c;
    for (i = 0; i < n; i++) {
        int t;
        if (n <= 4) t = i;
        else if (!linear) { if (i >= (n / 2) * 2) continue; t = i < n / 2 ? i : FP_N - n / 2 + (i - n / 2); }
        else t = i < n - 4 ? i : FP_N - 4 + (i - (n - 4));
        for (c = 0; c < 3; c++) {
            if (to_screen) s[i][c] = f->rgb[t][c];
            else f->rgb[t][c] = s[i][c];
        }
    }
}

/* 0x1734: a slider level of `bits` bits as a 32-bit value: the level repeated from the top, then the level
 * shifted right by 32 mod bits ORed in */
u32 fp_level32(u32 v, int bits)
{
    u32 d = 0, k, q = 32 / (u32)bits;
    for (k = 1; k <= q; k++) d |= v << (32 - k * (u32)bits);
    return (v >> (32 % (u32)bits)) | d;
}

/* 0x2848: pens s..e-1 of the screen-ordered table get the start value plus or minus k * ((hi - lo) / (e - s))
 * per component; pen e keeps its value; nothing when e - s < 2 */
void fp_spread(u32 (*s)[3], int a, int e)
{
    int c, i;
    u32 dist = (u32)(e - a);
    if (dist < 2) return;
    for (c = 0; c < 3; c++) {
        u32 v0 = s[a][c], v1 = s[e][c], lo = v0 < v1 ? v0 : v1, hi = v0 > v1 ? v0 : v1;
        u32 step = (hi - lo) / dist, acc = 0;
        for (i = a; i < e; i++, acc += step) s[i][c] = v0 == lo ? v0 + acc : v0 - acc;
    }
}

#ifdef AP_NO_GUI
/* host tests */
int fp_roundtrip(const u8 *b, u32 len)
{
    static FPal f;
    u8 o[FP_FILE];
    memset(&f, 0, sizeof f);
    fp_parse_into(&f, b, len);
    fp_build(&f, o);
    return len == FP_FILE && !memcmp(o, b, FP_FILE) ? 0 : 1;
}
/* no file: the default table (zero here: the GUI part has the real one, fp_def), PALL 4-251
 * cleared (0x13a2), precision 0 (the context is MEMF_CLEAR, 0x4236) */
u8 *fp_defaults_file(u32 *len)
{
    static FPal f;
    u8 *o = malloc(FP_FILE);
    memset(&f, 0, sizeof f);
    fp_force(&f);
    if (o) fp_build(&f, o);
    *len = FP_FILE;
    return o;
}
/* fullpalette.prefs merged with palette.prefs, its entry e (rgb[3]) */
void fp_merged_entry(const u8 *b, u32 len, const u8 *p, u32 plen, int e, u32 *rgb)
{
    static FPal f;
    memset(&f, 0, sizeof f);
    fp_parse_into(&f, b, len);
    fp_merge(&f, p, plen);
    memcpy(rgb, f.rgb[e], 12);
}
/* palette.prefs p patched from fullpalette.prefs b, in place */
int fp_patched(const u8 *b, u32 len, u8 *p, u32 plen)
{
    static FPal f;
    memset(&f, 0, sizeof f);
    fp_parse_into(&f, b, len);
    return fp_patch(p, plen, &f);
}
#endif

#ifndef AP_NO_GUI
#include <graphics/view.h>
#include <datatypes/pictureclass.h>

#define CATALOG  "fullpalette.catalog"
#define ENV_FULL "ENV:Sys/fullpalette.prefs"
#define ENV_PAL  "ENV:Sys/palette.prefs"
#define ARC_FULL "ENVARC:Sys/fullpalette.prefs"
#define ARC_PAL  "ENVARC:Sys/palette.prefs"

struct Library *DataTypesBase;

static FPal fp, snap;                    /* now; as at start or as last written (pending) */
static u32 start_rgb[FP_N][3];           /* 0x1634: Restore and Cancel */
static u32 base_rgb[FP_N][3];            /* the colours the screen keeps when the window closes */
static u32 undo_rgb[FP_N][3];            /* 6280(a5) */
static u32 scr_rgb[FP_N][3];             /* 9360(a5): the table in screen order */
/* the editor's default table, copied from FullPalette 40.22 (SYS:Prefs/FullPalette, DATA hunk 2 + 56: a count
 * long, 256 x R,G,B longs, an end long; each long is its byte repeated 4 times, 0xaa -> 0xaaaaaaaa) */
static const u8 fp_def[FP_N][3] = {
    {0xaa,0xaa,0xaa}, {0x00,0x00,0x00}, {0xff,0xff,0xff}, {0x66,0x88,0xbb},
    {0x00,0x00,0xff}, {0xff,0x00,0xff}, {0x00,0xff,0xff}, {0xff,0xff,0xff},
    {0x66,0x22,0x00}, {0xee,0x55,0x00}, {0x99,0xff,0x11}, {0xee,0xbb,0x00},
    {0x55,0x55,0xff}, {0x99,0x22,0xff}, {0x00,0xff,0x88}, {0xcc,0xcc,0xcc},
    {0x00,0x00,0x00}, {0xdd,0x22,0x22}, {0x77,0x00,0x00}, {0xff,0x77,0x66},
    {0x44,0x44,0x44}, {0x55,0x55,0x55}, {0x66,0x66,0x66}, {0x77,0x77,0x77},
    {0x88,0x88,0x88}, {0x99,0x99,0x99}, {0xaa,0xaa,0xaa}, {0xbb,0xbb,0xbb},
    {0xcc,0xcc,0xcc}, {0xdd,0xdd,0xdd}, {0xee,0xee,0xee}, {0xff,0xff,0xff},
    {0xff,0xff,0xff}, {0x88,0x88,0x88}, {0xff,0xff,0xff}, {0xcc,0xcc,0xcc},
    {0x44,0x44,0x44}, {0xff,0xff,0xff}, {0xff,0xff,0xff}, {0x88,0xff,0xff},
    {0x44,0x88,0x88}, {0xcc,0xff,0xff}, {0x66,0xcc,0xcc}, {0x22,0x44,0x44},
    {0xaa,0xff,0xff}, {0xee,0xff,0xff}, {0xcc,0xff,0xff}, {0x66,0x88,0x88},
    {0xff,0xff,0xff}, {0x99,0xcc,0xcc}, {0x33,0x44,0x44}, {0xff,0xff,0xff},
    {0xff,0xff,0xff}, {0x44,0xff,0xff}, {0x22,0x88,0x88}, {0x66,0xff,0xff},
    {0x33,0xcc,0xcc}, {0x11,0x44,0x44}, {0x55,0xff,0xff}, {0x77,0xff,0xff},
    {0xff,0x88,0xff}, {0x88,0x44,0x88}, {0xff,0xcc,0xff}, {0xcc,0x66,0xcc},
    {0x44,0x22,0x44}, {0xff,0xaa,0xff}, {0xff,0xee,0xff}, {0x88,0x88,0xff},
    {0x44,0x44,0x88}, {0xcc,0xcc,0xff}, {0x66,0x66,0xcc}, {0x22,0x22,0x44},
    {0xaa,0xaa,0xff}, {0xee,0xee,0xff}, {0xcc,0x88,0xff}, {0x66,0x44,0x88},
    {0xff,0xcc,0xff}, {0x99,0x66,0xcc}, {0x33,0x22,0x44}, {0xff,0xaa,0xff},
    {0xff,0xee,0xff}, {0x44,0x88,0xff}, {0x22,0x44,0x88}, {0x66,0xcc,0xff},
    {0x33,0x66,0xcc}, {0x11,0x22,0x44}, {0x55,0xaa,0xff}, {0x77,0xee,0xff},
    {0xff,0xcc,0xff}, {0x88,0x66,0x88}, {0xff,0xff,0xff}, {0xcc,0x99,0xcc},
    {0x44,0x33,0x44}, {0xff,0xff,0xff}, {0xff,0xff,0xff}, {0x88,0xcc,0xff},
    {0x44,0x66,0x88}, {0xcc,0xff,0xff}, {0x66,0x99,0xcc}, {0x22,0x33,0x44},
    {0xaa,0xff,0xff}, {0xee,0xff,0xff}, {0xcc,0xcc,0xff}, {0x66,0x66,0x88},
    {0xff,0xff,0xff}, {0x99,0x99,0xcc}, {0x33,0x33,0x44}, {0xff,0xff,0xff},
    {0xff,0xff,0xff}, {0x44,0xcc,0xff}, {0x22,0x66,0x88}, {0x66,0xff,0xff},
    {0x33,0x99,0xcc}, {0x11,0x33,0x44}, {0x55,0xff,0xff}, {0x77,0xff,0xff},
    {0xff,0x44,0xff}, {0x88,0x22,0x88}, {0xff,0x66,0xff}, {0xcc,0x33,0xcc},
    {0x44,0x11,0x44}, {0xff,0x55,0xff}, {0xff,0x77,0xff}, {0x88,0x44,0xff},
    {0x44,0x22,0x88}, {0xcc,0x66,0xff}, {0x66,0x33,0xcc}, {0x22,0x11,0x44},
    {0xaa,0x55,0xff}, {0xee,0x77,0xff}, {0xcc,0x44,0xff}, {0x66,0x22,0x88},
    {0xff,0x66,0xff}, {0x99,0x33,0xcc}, {0x33,0x11,0x44}, {0xff,0x55,0xff},
    {0xff,0x77,0xff}, {0x44,0x44,0xff}, {0x22,0x22,0x88}, {0x66,0x66,0xff},
    {0x33,0x33,0xcc}, {0x11,0x11,0x44}, {0x55,0x55,0xff}, {0x77,0x77,0xff},
    {0xff,0xff,0x88}, {0x88,0x88,0x44}, {0xff,0xff,0xcc}, {0xcc,0xcc,0x66},
    {0x44,0x44,0x22}, {0xff,0xff,0xaa}, {0xff,0xff,0xee}, {0x88,0xff,0x88},
    {0x44,0x88,0x44}, {0xcc,0xff,0xcc}, {0x66,0xcc,0x66}, {0x22,0x44,0x22},
    {0xaa,0xff,0xaa}, {0xee,0xff,0xee}, {0xcc,0xff,0x88}, {0x66,0x88,0x44},
    {0xff,0xff,0xcc}, {0x99,0xcc,0x66}, {0x33,0x44,0x22}, {0xff,0xff,0xaa},
    {0xff,0xff,0xee}, {0x44,0xff,0x88}, {0x22,0x88,0x44}, {0x66,0xff,0xcc},
    {0x33,0xcc,0x66}, {0x11,0x44,0x22}, {0x55,0xff,0xaa}, {0x77,0xff,0xee},
    {0xff,0x88,0x88}, {0x88,0x44,0x44}, {0xff,0xcc,0xcc}, {0xcc,0x66,0x66},
    {0x44,0x22,0x22}, {0xff,0xaa,0xaa}, {0xff,0xee,0xee}, {0x88,0x88,0x88},
    {0x44,0x44,0x44}, {0xcc,0xcc,0xcc}, {0x66,0x66,0x66}, {0x22,0x22,0x22},
    {0xaa,0xaa,0xaa}, {0xee,0xee,0xee}, {0xcc,0x88,0x88}, {0x66,0x44,0x44},
    {0xff,0xcc,0xcc}, {0x99,0x66,0x66}, {0x33,0x22,0x22}, {0xff,0xaa,0xaa},
    {0xff,0xee,0xee}, {0x44,0x88,0x88}, {0x22,0x44,0x44}, {0x66,0xcc,0xcc},
    {0x33,0x66,0x66}, {0x11,0x22,0x22}, {0x55,0xaa,0xaa}, {0x77,0xee,0xee},
    {0xff,0xcc,0x88}, {0x88,0x66,0x44}, {0xff,0xff,0xcc}, {0xcc,0x99,0x66},
    {0x44,0x33,0x22}, {0xff,0xff,0xaa}, {0xff,0xff,0xee}, {0x88,0xcc,0x88},
    {0x44,0x66,0x44}, {0xcc,0xff,0xcc}, {0x66,0x99,0x66}, {0x22,0x33,0x22},
    {0xaa,0xff,0xaa}, {0xee,0xff,0xee}, {0xcc,0xcc,0x88}, {0x66,0x66,0x44},
    {0xff,0xff,0xcc}, {0x99,0x99,0x66}, {0x33,0x33,0x22}, {0xff,0xff,0xaa},
    {0xff,0xff,0xee}, {0x44,0xcc,0x88}, {0x22,0x66,0x44}, {0x66,0xff,0xcc},
    {0x33,0x99,0x66}, {0x11,0x33,0x22}, {0x55,0xff,0xaa}, {0x77,0xff,0xee},
    {0xff,0x44,0x88}, {0x88,0x22,0x44}, {0xff,0x66,0xcc}, {0xcc,0x33,0x66},
    {0x44,0x11,0x22}, {0xff,0x55,0xaa}, {0xff,0x77,0xee}, {0x88,0x44,0x88},
    {0x44,0x22,0x44}, {0xcc,0x66,0xcc}, {0x66,0x33,0x66}, {0x22,0x11,0x22},
    {0xaa,0x55,0xaa}, {0xee,0x77,0xee}, {0xcc,0x44,0x88}, {0x66,0x22,0x44},
    {0xff,0x66,0xcc}, {0x99,0x33,0x66}, {0x33,0x11,0x22}, {0xff,0x55,0xaa},
    {0xff,0x77,0xee}, {0x44,0x44,0x88}, {0x22,0x22,0x44}, {0x66,0x66,0xcc},
    {0xee,0x44,0x44}, {0x55,0xdd,0x55}, {0x00,0x44,0xdd}, {0xee,0x99,0x00},
};
static u32 fp_def32(int i) { return (u32)fp_def[i / 3][i % 3] * 0x01010101UL; }
static struct Screen *scr;
static int ncol, linear, bits[3], built, ci, mode, slid, visible;
static Object *grid, *sample, *t_scr, *t_pal, *cy_lock, *sl[3], *cy_prec;
static char s_scr[40], s_pal[40], pic_dir[256], pic_file[108];
static struct MUI_CustomClass *grid_mcc;
static const u8 prec_val[5] = { 0x20, 0x10, 0x00, 0xFF, 0xFE };    /* 0x37c4 */
static const char *prec_lab[6];
static const char *lock_lab[3];

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(0, "Palette Preferences"), (STRPTR)"OK", (STRPTR)"%s", (ULONG)t);
}

/* ------------------------------------------------------------------ the screen */
static void load_all(u32 (*t)[3])        /* 0x2a2a, 1: LoadRGB32 of every pen */
{
    static ULONG l[1 + FP_N * 3 + 1];
    static FPal tmp;
    int i;
    memcpy(tmp.rgb, t, sizeof tmp.rgb);
    fp_screen(&tmp, scr_rgb, ncol, linear, 1);
    l[0] = (ULONG)ncol << 16;
    for (i = 0; i < ncol * 3; i++) l[1 + i] = scr_rgb[i / 3][i % 3];
    l[1 + ncol * 3] = 0;
    LoadRGB32(&scr->ViewPort, l);
}

static void load_locked(void)            /* 0x2a2a, 0 -> 0xfa0: SetRGB32 of the Locked pens only */
{
    int i;
    fp_screen(&fp, scr_rgb, ncol, linear, 1);
    for (i = 0; i < ncol; i++)
        if (fp.lock[fp_map(i, ncol, 0, linear)])
            SetRGB32(&scr->ViewPort, i, scr_rgb[i][0], scr_rgb[i][1], scr_rgb[i][2]);
}

static void load_one(int e)              /* 0x27bc: entry e to its screen pen */
{
    ULONG l[5];
    l[0] = (ULONG)fp_map(e, ncol, 1, linear) << 16 | 1;
    l[1] = fp.rgb[e][0]; l[2] = fp.rgb[e][1]; l[3] = fp.rgb[e][2]; l[4] = 0;
    LoadRGB32(&scr->ViewPort, l);
}

/* ------------------------------------------------------------------ showing the values */
static void show_sliders(void)           /* 0x2a9a */
{
    int c;
    for (c = 0; c < 3; c++) nnset(sl[c], MUIA_Numeric_Value, fp.rgb[ci][c] >> (32 - bits[c]));
}

static void show_numbers(void)           /* 0x2b54 */
{
    snprintf(s_scr, sizeof s_scr, TR(10, "Screen color: %ld"), (long)fp_map(ci, ncol, 1, linear));
    snprintf(s_pal, sizeof s_pal, TR(11, "Palette color: %ld"), (long)ci);
    set(t_scr, MUIA_Text_Contents, (ULONG)s_scr);
    set(t_pal, MUIA_Text_Contents, (ULONG)s_pal);
}

static void show_lock(void)              /* 0x2c0e: ghosted for 0-3 and 252-255 */
{
    nnset(cy_lock, MUIA_Cycle_Active, fp.lock[ci] ? 1 : 0);
    set(cy_lock, MUIA_Disabled, ci < 4 || ci > FP_N - 5);
}

static void show_prec(void)
{
    int i;
    for (i = 0; i < 5 && prec_val[i] != fp.prec; i++) ;
    nnset(cy_prec, MUIA_Cycle_Active, i);   /* 5 = "Other": a value the menu does not offer */
}

static void show_pens(void)              /* 0x2434: the sample; the grid frames the pen */
{
    if (grid) MUI_Redraw(grid, MADF_DRAWOBJECT);
    if (sample) MUI_Redraw(sample, MADF_DRAWOBJECT);
}

static void show_all(void)
{
    show_pens(); show_sliders(); show_numbers(); show_lock(); show_prec();
}

/* ------------------------------------------------------------------ the editor's actions */
static void toggle_locks(void)           /* 0x2d36: Space sets 4-251 to the opposite of the current state */
{
    int i, e = ci > 3 && ci < FP_N - 4 ? ci : 4;
    u8 v = fp.lock[e] == 0;
    for (i = 4; i < FP_N - 4; i++) fp.lock[i] = v;
    show_lock();
}

static int pen_free(int pen)             /* 0x2e64: Shift-click: is the pen in the colour map's free list? */
{
    struct PaletteExtra *pe = scr->ViewPort.ColorMap ? scr->ViewPort.ColorMap->PalExtra : NULL;
    int p;
    if (!pe) return 1;
    if (!pe->pe_NFree) return 0;
    for (p = pe->pe_FirstFree; p != 0xFF; p = pe->pe_AllocList[p])
        if (p == pen) return 1;
    return 0;
}

static void pen_clicked(int pen, UWORD qual)   /* 0x2e46 */
{
    int e, a, z, i;
    memcpy(undo_rgb, fp.rgb, sizeof undo_rgb);
    if ((qual & 3) && !pen_free(pen)) DisplayBeep(NULL);
    e = fp_map(pen, ncol, 0, linear);
    if (mode) {
        if (mode == 2) { memcpy(fp.rgb[e], fp.rgb[ci], 12); load_one(e); }          /* Copy */
        else if (mode == 3) {                                                       /* Swap */
            u32 t[3];
            memcpy(t, fp.rgb[e], 12); memcpy(fp.rgb[e], fp.rgb[ci], 12); memcpy(fp.rgb[ci], t, 12);
            load_one(e); load_one(ci);
        } else {                                                                    /* Spread */
            int lo = e < ci ? e : ci, hi = e < ci ? ci : e;
            fp_screen(&fp, scr_rgb, ncol, linear, 1);
            a = fp_map(lo, ncol, 1, linear);
            z = fp_map(hi, ncol, 1, linear);
            if (z - a >= 2) { fp_spread(scr_rgb, a, z); fp_screen(&fp, scr_rgb, ncol, linear, 0); }
            for (i = a; i <= z; i++) load_one(fp_map(i, ncol, 0, linear));
        }
        slid = 0;
        mode = 0;
    }
    ci = e;
    show_pens(); show_sliders(); show_numbers(); show_lock();
}

static void do_undo(void)                /* 0x2dd0: Undo swaps, so a second Undo redoes */
{
    static u32 t[FP_N][3];
    load_all(undo_rgb);
    memcpy(t, undo_rgb, sizeof t); memcpy(undo_rgb, fp.rgb, sizeof t); memcpy(fp.rgb, t, sizeof t);
    show_sliders();
    slid = 0;
}

static void do_restore(void)             /* 0x2e02, 0x3724: the colours as at start (states kept) */
{
    load_all(start_rgb);
    memcpy(undo_rgb, fp.rgb, sizeof undo_rgb);
    memcpy(fp.rgb, start_rgb, sizeof start_rgb);
    show_sliders();
    slid = 0;
}

static void slider_moved(int c, ULONG v) /* 0x3162 */
{
    if (!slid) { memcpy(undo_rgb, fp.rgb, sizeof undo_rgb); slid = 1; }
    fp.rgb[ci][c] = fp_level32(v, bits[c]);
    load_one(ci);
    show_pens();
}

/* 0x12e4 with d0 = 0: no file = the defaults (PALL 4-251 cleared), not an error */
static void read_defaults(void)
{
    int i;
    for (i = 0; i < FP_N * 3; i++) fp.rgb[i / 3][i % 3] = fp_def32(i);
    for (i = 4; i < FP_N - 4; i++) fp.lock[i] = 0;
    fp_force(&fp);
}

/* 0x12e4: one file (pal: palette.prefs merged after it, else NULL); 0 = the file could not be read */
static int read_file(const char *path, const char *pal, int complain)
{
    u8 *b = NULL;
    u32 l = 0;
    int ok = io_load(path, &b, &l);
    if (ok) fp_parse_into(&fp, b, l);
    else if (complain) {
        char m[300];
        snprintf(m, sizeof m, TR(36, "Unable to open file\n\"%s\"."), path);
        say(m);
        fp_force(&fp);
    } else read_defaults();
    free(b);
    if (pal && (b = NULL, io_load(pal, &b, &l))) fp_merge(&fp, b, l);
    free(b);
    return ok;
}

static const char *write_pair(const char *full, const char *pal)   /* 0x10bc */
{
    static char m[300];
    u8 o[FP_FILE], *b = NULL;
    u32 l = 0;
    BPTR f;
    LONG w = -1;
    fp_build(&fp, o);
    if ((f = Open((STRPTR)full, MODE_NEWFILE)) != 0) { w = Write(f, o, FP_FILE); Close(f); }
    if (w != FP_FILE) { snprintf(m, sizeof m, "%s could not be written.", full); return m; }   /* bug 5 */
    if (pal && io_load(pal, &b, &l) && fp_patch(b, l, &fp)) {
        w = -1;
        if ((f = Open((STRPTR)pal, MODE_NEWFILE)) != 0) { w = Write(f, b, (LONG)l); Close(f); }
        if (w != (LONG)l) { free(b); snprintf(m, sizeof m, "%s could not be written.", pal); return m; }
    }
    free(b);
    return NULL;
}

/* ------------------------------------------------------------------ the pen grid (GTPA palette) */
#define FPA_Single (TAG_USER | 0x46500001)   /* I: the sample box: the current pen only */
struct GridData { int single; };

static void cells(Object *o, int *cols, int *rows)
{
    int c, best = 1, bs = -1;
    for (c = 1; c <= ncol; c <<= 1) {
        int r = ncol / c, cw = _mwidth(o) / c, chh = _mheight(o) / r, s = cw < chh ? cw : chh;
        if (s > bs) { bs = s; best = c; }
    }
    *cols = best;
    *rows = ncol / best;
}

static void grid_draw(Object *o, struct GridData *d)
{
    struct RastPort *rp = _rp(o);
    int cols, rows, i, sel = fp_map(ci, ncol, 1, linear);
    UWORD *pens = _dri(o)->dri_Pens;
    if (d->single) {
        SetAPen(rp, sel);
        RectFill(rp, _mleft(o), _mtop(o), _mright(o), _mbottom(o));
        return;
    }
    cells(o, &cols, &rows);
    for (i = 0; i < ncol; i++) {
        int x0 = _mleft(o) + _mwidth(o) * (i % cols) / cols, x1 = _mleft(o) + _mwidth(o) * (i % cols + 1) / cols - 1;
        int y0 = _mtop(o) + _mheight(o) * (i / cols) / rows, y1 = _mtop(o) + _mheight(o) * (i / cols + 1) / rows - 1;
        SetAPen(rp, i);
        RectFill(rp, x0, y0, x1, y1);
        if (i == sel && x1 - x0 >= 4 && y1 - y0 >= 4) {
            SetAPen(rp, pens[SHADOWPEN]);
            Move(rp, x0, y0); Draw(rp, x1, y0); Draw(rp, x1, y1); Draw(rp, x0, y1); Draw(rp, x0, y0);
            SetAPen(rp, pens[SHINEPEN]);
            Move(rp, x0 + 1, y0 + 1); Draw(rp, x1 - 1, y0 + 1); Draw(rp, x1 - 1, y1 - 1); Draw(rp, x0 + 1, y1 - 1);
            Draw(rp, x0 + 1, y0 + 1);
        }
    }
}

static ULONG grid_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                           register Msg msg __asm("a1"))
{
    struct GridData *d;
    switch (msg->MethodID) {
    case OM_NEW:
        if (!(obj = (Object *)DoSuperMethodA(cl, obj, msg))) return 0;
        d = INST_DATA(cl, obj);
        d->single = (int)GetTagData(FPA_Single, 0, ((struct opSet *)msg)->ops_AttrList);
        return (ULONG)obj;
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        d = INST_DATA(cl, obj);
        DoSuperMethodA(cl, obj, msg);
        m->MinMaxInfo->MinWidth += d->single ? 24 : 64;
        m->MinMaxInfo->DefWidth += d->single ? 40 : 256;
        m->MinMaxInfo->MaxWidth += MUI_MAXMAX;
        m->MinMaxInfo->MinHeight += d->single ? 12 : 32;
        m->MinMaxInfo->DefHeight += d->single ? 20 : 128;
        m->MinMaxInfo->MaxHeight += MUI_MAXMAX;
        return 0;
    }
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        if (!((struct GridData *)INST_DATA(cl, obj))->single) MUI_RequestIDCMP(obj, IDCMP_MOUSEBUTTONS | IDCMP_RAWKEY);
        return TRUE;
    case MUIM_Cleanup:
        if (!((struct GridData *)INST_DATA(cl, obj))->single) MUI_RejectIDCMP(obj, IDCMP_MOUSEBUTTONS | IDCMP_RAWKEY);
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_Show:
        if (!((struct GridData *)INST_DATA(cl, obj))->single) visible = 1;
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_Hide:
        if (!((struct GridData *)INST_DATA(cl, obj))->single) visible = 0;
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_HandleInput: {
        struct IntuiMessage *im = ((struct MUIP_HandleInput *)msg)->imsg;
        if (!im || !visible) return 0;
        if (im->Class == IDCMP_MOUSEBUTTONS && im->Code == SELECTDOWN && im->MouseX >= _mleft(obj) &&
            im->MouseX <= _mright(obj) && im->MouseY >= _mtop(obj) && im->MouseY <= _mbottom(obj)) {
            int cols, rows, cx, cy;
            cells(obj, &cols, &rows);
            cx = (im->MouseX - _mleft(obj)) * cols / _mwidth(obj);
            cy = (im->MouseY - _mtop(obj)) * rows / _mheight(obj);
            if (cx < cols && cy < rows) pen_clicked(cy * cols + cx, im->Qualifier);
        } else if (im->Class == IDCMP_RAWKEY && im->Code == 0x40)   /* Space (VANILLAKEY 32 at 0x2d36) */
            toggle_locks();
        return 0;
    }
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) grid_draw(obj, INST_DATA(cl, obj));
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* ------------------------------------------------------------------ hooks */
HOOK(button_func)                        /* 2-4 Copy/Swap/Spread arm the next click; 5 Undo; 6 Restore */
{
    int id = (int)args[0];
    (void)h; (void)o;
    if (id >= 2 && id <= 4) mode = id;
    else if (id == 5) do_undo();
    else if (id == 6) do_restore();
    return 0;
}
HOOKDEF(button_hook, button_func);

HOOK(slider_func)
{
    (void)h; (void)o;
    slider_moved((int)args[0], args[1]);
    return 0;
}
HOOKDEF(slider_hook, slider_func);

HOOK(lock_func)                          /* 0x305a */
{
    (void)h; (void)o;
    fp.lock[ci] = (u8)args[0];
    return 0;
}
HOOKDEF(lock_hook, lock_func);

HOOK(prec_func)                          /* 0x37c4 */
{
    (void)h; (void)o;
    if (args[0] < 5) fp.prec = prec_val[args[0]];
    return 0;
}
HOOKDEF(prec_hook, prec_func);

/* Edit > Load Palette... (0x3518): the colours of a picture, taken as a screen of that many colours */
HOOK(pic_func)
{
    struct FileRequester *fr;
    (void)h; (void)o; (void)args;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    if (!DataTypesBase) return 0;
    fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)TR(45, "Select a picture file"),
                                 ASLFR_InitialDrawer, (ULONG)pic_dir, ASLFR_InitialFile, (ULONG)pic_file, TAG_DONE);
    if (!fr) return 0;
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE)) {
        char path[400];
        Object *dt;
        snprintf(pic_dir, sizeof pic_dir, "%s", (char *)fr->fr_Drawer);
        snprintf(pic_file, sizeof pic_file, "%s", (char *)fr->fr_File);
        snprintf(path, sizeof path, "%s", pic_dir);
        AddPart((STRPTR)path, (STRPTR)pic_file, sizeof path);
        /* 0xffc: DTA_GroupID GID_PICTURE, tag 0x800010D5 FALSE, PDTA_DestMode PMODE_V42 */
        if ((dt = NewDTObject((APTR)path, DTA_GroupID, GID_PICTURE, DTA_Dummy + 213, FALSE, PDTA_DestMode, PMODE_V42,
                              TAG_DONE)) != NULL) {
            ULONG n = 0, *cregs = NULL;
            if (GetDTAttrs(dt, PDTA_NumColors, (ULONG)&n, PDTA_CRegs, (ULONG)&cregs, TAG_DONE) == 2 && n && cregs) {
                if (n > FP_N) n = FP_N;
                memcpy(scr_rgb, cregs, n * 12);
                memcpy(undo_rgb, fp.rgb, sizeof undo_rgb);
                fp_screen(&fp, scr_rgb, (int)n, linear, 0);
                load_all(fp.rgb);
                show_sliders();
                slid = 0;
            }
            DisposeDTObject(dt);
        }
    }
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(pic_hook, pic_func);

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0:                              /* Open (0x3232): that file only, the Locked pens shown */
        memcpy(undo_rgb, fp.rgb, sizeof undo_rgb);
        read_file(path, NULL, 1);
        load_locked();
        show_sliders(); show_lock(); show_prec(); show_pens();
        slid = 0;
        return 0;
    case 1: {                            /* Save As (0x3348): that file only, no palette.prefs, no signal */
        const char *m = write_pair(path, NULL);
        if (m) { say(m); return 1; }
        return 0;
    }
    case 2:                              /* Reset To Defaults (0x366c): the colours only */
        {
            int i;
            static u32 t[FP_N][3];
            for (i = 0; i < FP_N * 3; i++) t[i / 3][i % 3] = fp_def32(i);
            load_all(t);
            memcpy(undo_rgb, fp.rgb, sizeof undo_rgb);
            memcpy(fp.rgb, t, sizeof t);
        }
        show_sliders(); show_lock(); show_pens();
        slid = 0;
        return 0;
    case 3:                              /* Last Saved (0x36b6) */
        memcpy(undo_rgb, fp.rgb, sizeof undo_rgb);
        read_file(ARC_FULL, ARC_PAL, 1);
        load_locked();
        show_sliders(); show_lock(); show_prec(); show_pens();
        slid = 0;
        return 0;
    case 4:                              /* Restore (0x3724) */
        do_restore();
        show_pens();
        return 0;
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p) { (void)p; return built && memcmp(&fp, &snap, sizeof fp); }

/* Save (0x30f4): ENVARC pair, ENV pair; Use (0x3104): ENV pair; both then CTRL-F to FPPrefs */
static const char *write_fp(Page *p, int archive)
{
    const char *m;
    struct MsgPort *port;
    if (!built || (!p->shown && !pending(p))) return NULL;
    if (archive && (m = write_pair(ARC_FULL, ARC_PAL)) != NULL) return m;
    if ((m = write_pair(ENV_FULL, ENV_PAL)) != NULL) return m;
    Forbid();
    if ((port = FindPort((STRPTR)"FPPrefs Port")) != NULL) Signal(port->mp_SigTask, SIGBREAKF_CTRL_F);
    Permit();
    snap = fp;
    memcpy(base_rgb, fp.rgb, sizeof base_rgb);
    return NULL;
}

/* the window goes without the changes written: the colours as at start or as last written (Cancel, 0x3146) */
static void closing(Page *p)
{
    (void)p;
    if (built && scr && memcmp(fp.rgb, base_rgb, sizeof base_rgb)) load_all(base_rgb);
}

static Object *button(const char *t, int id)
{
    Object *b = SimpleButton((STRPTR)t);
    if (b) DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&button_hook, id);
    return b;
}

static Object *page(Page *p)
{
    static const LONG lock_id[] = { 12, 13, 0 };
    static char k[5];
    struct DisplayInfo di;
    char var[16];
    int i, depth;
    Object *g, *cols;
    p->wintitle = TR(0, "Palette Preferences");
    if (!(scr = LockPubScreen(NULL))) return NULL;
    depth = scr->RastPort.BitMap->Depth;
    if (depth > 8) depth = 8;                          /* OPEN 2: 1 << Depth as the editor, at most 256 */
    ncol = 1 << depth;
    bits[0] = bits[1] = bits[2] = 4;                   /* 0x1542 */
    if (GetDisplayInfoData(NULL, (UBYTE *)&di, sizeof di, DTAG_DISP, GetVPModeID(&scr->ViewPort))) {
        bits[0] = di.RedBits; bits[1] = di.GreenBits; bits[2] = di.BlueBits;
    }
    for (i = 0; i < 3; i++) if (bits[i] < 1 || bits[i] > 32) bits[i] = 8;   /* bug 6 */
    linear = GetVar((STRPTR)"FullPalette/ColorMode", (STRPTR)var, sizeof var, 0) >= 0 && str_ieq(var, "LINEAR");
    /* start (0x15dc): ENV files, then the screen's own colours for the pens it has */
    memset(&fp, 0, sizeof fp);
    read_file(ENV_FULL, ENV_PAL, 0);
    GetRGB32(scr->ViewPort.ColorMap, 0, (ULONG)ncol, (ULONG *)scr_rgb);
    fp_screen(&fp, scr_rgb, ncol, linear, 0);
    memcpy(start_rgb, fp.rgb, sizeof start_rgb);
    memcpy(undo_rgb, fp.rgb, sizeof undo_rgb);
    memcpy(base_rgb, fp.rgb, sizeof base_rgb);
    snap = fp;
    ci = mode = 0;
    slid = 1;                                          /* 0x2c82 */
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->closing = closing;
    p->edit[0].label = cat_menu(CATALOG, 44, "J\0Load Palette...", k);
    p->edit[0].key = k[0] ? k : NULL;
    p->edit[0].hook = &pic_hook;
    lock_lab[0] = "Free"; lock_lab[1] = "Locked"; lock_lab[2] = NULL;
    TRL(lock_lab, lock_id);
    for (i = 0; i < 5; i++) {
        static const char *const def[5] = { "1\0  GUI precision", "2\0  Icon precision", "3\0  Image precision",
                                            "4\0  Exact precision", "5\0  Ignore" };
        const char *s = cat_menu(CATALOG, 31 + i, def[i], NULL);
        while (*s == ' ') s++;
        prec_lab[i] = s;
    }
    prec_lab[5] = NULL;
    if (!grid_mcc) grid_mcc = MUI_CreateCustomClass(NULL, MUIC_Area, NULL, sizeof(struct GridData), (APTR)grid_dispatch);
    if (!grid_mcc) return NULL;
    grid = NewObject(grid_mcc->mcc_Class, NULL, TextFrame, TAG_DONE);
    sample = NewObject(grid_mcc->mcc_Class, NULL, TextFrame, FPA_Single, TRUE, TAG_DONE);
    cols = ColGroup(2), End;
    for (i = 0; i < 3; i++) {
        static const char *const rgb[3] = { "R", "G", "B" };
        sl[i] = slider(0, (1L << (bits[i] > 16 ? 16 : bits[i])) - 1, 0);
        if (sl[i]) {
            set(sl[i], MUIA_CycleChain, 1);
            DoMethod(sl[i], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                     (ULONG)&slider_hook, i, MUIV_TriggerValue);
            DoMethod(cols, OM_ADDMEMBER, (ULONG)Label2((STRPTR)TR(15 + i, rgb[i])));
            DoMethod(cols, OM_ADDMEMBER, (ULONG)sl[i]);
        }
    }
    cy_lock = CycleObject, MUIA_Cycle_Entries, lock_lab, MUIA_CycleChain, 1, End;
    cy_prec = CycleObject, MUIA_Cycle_Entries, prec_lab, MUIA_CycleChain, 1, End;
    t_scr = TextObject, End;
    t_pal = TextObject, End;
    if (cy_lock) DoMethod(cy_lock, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                          (ULONG)&lock_hook, MUIV_TriggerValue);
    if (cy_prec) DoMethod(cy_prec, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                          (ULONG)&prec_hook, MUIV_TriggerValue);
    g = VGroup,
        Child, HGroup,
            Child, grid,
            Child, VGroup, MUIA_HorizWeight, 0,
                Child, sample,
                Child, t_scr,
                Child, t_pal,
                Child, cy_lock,
                Child, button(TR(5, "Copy"), 2),
                Child, button(TR(6, "Swap"), 3),
                Child, button(TR(7, "Spread"), 4),
                Child, button(TR(8, "Undo"), 5),
                Child, button(TR(9, "Restore"), 6),
                Child, VSpace(0),
                End,
            End,
        Child, cols,
        Child, HGroup,
            Child, Label1((STRPTR)TR(30, "WBPattern remapping")),
            Child, cy_prec,
            End,
        End;
    built = g != NULL;
    if (built) show_all();
    return g;
}

static void ex(void)
{
    built = 0;
    grid = sample = NULL;
    if (grid_mcc) { MUI_DeleteCustomClass(grid_mcc); grid_mcc = NULL; }
    if (scr) { UnlockPubScreen(NULL, scr); scr = NULL; }
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
}

#endif

static const Module mod = {
    .name = "FullPalette", .title = "FullPalette", .version = "0.5", .kind = MK_ACTION, .editor = "SYS:Prefs/FullPalette",
    .categories = AP_CATEGORY_LOOK,
    .catalog = "fullpalette.catalog", .cat_load = 41, .cat_save = 42,
    .txt_load = "Load Palette Preferences", .txt_save = "Save Palette Preferences",
    .page = PAGE(page), .wintitle = "Palette Preferences", .exit = EXIT(ex),
    .write = WRITE(write_fp),
};

AP_INFO("Renaud Schweingruber",
        "FullPalette 40.22 (Massimo Tantignone)",
        "The 256-colour Workbench palette set by C:FPPrefs at boot, the pens it locks and the backdrop remapping precision (fullpalette.prefs).")
AP_MODULE(mod, FullPalette, "0.5 (28.11.2026)")
