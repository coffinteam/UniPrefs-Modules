/* WBPattern_OS323 - WBPattern.prefs as AmigaOS 3.2.3 Prefs/WBPattern 47.19 (22.3.2025) edits it: the backdrop of
 * the Workbench window, the other windows and the screen, each a picture file or a 16 x 16 pattern, and per
 * placement the picture's layout (Tiled, Centered, Scaled, Interpolated) and quality (dithering, colour).
 *
 * Every fact is from the disassembly of the 47.19 load file; offsets are in its code hunk 0, a4+n is its
 * small-data area (hunk 1, 0x1860 bytes) (docs/wbpattern-os323-spec-2026-11-24.md). 47.19 descends from 3.1.4's
 * 45.7 (same file frame, reader, writer, menus, editor and bugs) but writes at most 3 planes (0x4c76), puts a
 * 3-plane file pattern's plane 2 into the planes above it (0x4ade), has a Layout cycle (wbp_Flags bits 12-13,
 * Centered for the Workbench window only: 0x4a62, 0x4c9e), edits the Quality bits of the placement shown
 * (0x398c, 0x39be), lays its window out anew (two frames) and gives its error texts new catalog numbers.
 * Its bugs and what is done instead: the spec, section 8.
 *
 * The file: FORM PREF, PRHD (6 zero bytes, 0x49da), then one PTRN chunk per placement (wbp_Which 0 Workbench,
 * 1 Windows, 2 Screen): the 24-byte struct WBPatternPrefs, then wbp_DataLength bytes: the picture name (no NUL)
 * when bit 0 of wbp_Flags is clear, else the pattern, min(depth, 3) planes of 32 bytes.
 *
 * The page keeps the patterns (screen pens, the Workbench's depth), names and headers itself and puts them into
 * the file as the writer (0x4c2c) does, before Save, Use and Test.
 */
#include "kit.h"
#include "wbpattern_os323.h"
#include "wbpattern_art.h"

/* one PTRN chunk a placement, told apart by wbp_Which (offset 16); a missing one is made with its header */
static const PChunkSel wbp5_ch[WBP4_N] = {
    { PF_ID('P','T','R','N'), 24, 16, 2, 0 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 1 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 2 },
};

static const char *const wbp5_type_names[] = { "Picture", "Pattern", NULL };
/* wbp_Flags bits 8-9 (dithering) and 10-11 (colour): the cycles give 1-3 (0x39be, 0x398c), 0 is the default */
static const char *const wbp5_q_names[] = { "Default", "Poor", "Good", "Best", NULL };
/* wbp_Flags bits 12-13 (0x39ee): the Workbench window has all four, the others no Centered (0x3596) */
static const char *const wbp5_lay4_names[] = { "Tiled", "Centered", "Scaled", "Interpolated", NULL };
static const char *const wbp5_lay3_names[] = { "Tiled", "Scaled", "Interpolated", NULL };
static const s32 wbp5_lay3_values[] = { 0, 2, 3 };

/* the fields the editor sets; every other byte of the header is written back as read (the reader copies all 24
 * bytes, 0x4a5e). Pattern before Picture: they share the bytes after the header */
#define WBP5_PLACE(c, P, LN, LV) \
    { .name = P ".Type", .label = P ": type", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, .mask = 0x0001, \
      .names = wbp5_type_names, .min = NOR, .help = "wbp_Flags bit 0 (WBPF_PATTERN)" }, \
    { .name = P ".Pattern", .label = P ": pattern", .type = KT_BYTES, .chunk = c, .off = 24, .size = 0, \
      .count = 2, .min = NOR, .help = "16x16 pattern, planes in hex (Type=Pattern)" }, \
    { .name = P ".Picture", .label = P ": picture", .type = KT_VSTR, .chunk = c, .off = 24, .size = WBP4_NAME - 1, \
      .count = 2, .min = NOR, .help = "Picture file (Type=Picture)" }, \
    { .name = P ".Depth", .label = P ": pattern planes", .type = KT_INT, .chunk = c, .off = 21, .size = 1, \
      .flags = KF_SIGNED, .min = 0, .max = WBP5_FILED, .help = "wbp_Depth: planes of the pattern, 0 = all clear" }, \
    { .name = P ".Revision", .label = P ": revision", .type = KT_INT, .chunk = c, .off = 20, .size = 1, \
      .flags = KF_SIGNED, .min = NOR, .help = "wbp_Revision, 0 in a pattern written by the editor" }, \
    { .name = P ".Layout", .label = P ": layout", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, \
      .mask = WBP5_LAYOUT, .names = LN, .values = LV, .min = NOR, .help = "wbp_Flags bits 12-13 (picture layout)" }, \
    { .name = P ".Dithering", .label = P ": dithering", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, \
      .mask = 0x0300, .names = wbp5_q_names, .min = NOR, .help = "wbp_Flags bits 8-9 (WBPF_DITHER)" }, \
    { .name = P ".Color", .label = P ": color", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, \
      .mask = 0x0C00, .names = wbp5_q_names, .min = NOR, .help = "wbp_Flags bits 10-11 (WBPF_PRECISION)" }

static const Key wbp5_keys[] = {
    WBP5_PLACE(0, "Workbench", wbp5_lay4_names, NULL),
    WBP5_PLACE(1, "Windows", wbp5_lay3_names, wbp5_lay3_values),
    WBP5_PLACE(2, "Screen", wbp5_lay3_names, wbp5_lay3_values),
};

/* the Workbench's depth (0x292a): 3, or the default public screen's (GetBitMapAttr BMA_DEPTH), at most 8 */
#ifndef AP_NO_GUI
static int wbp5_pub_depth(void)
{
    struct Library *ib = OpenLibrary((STRPTR)"intuition.library", 39), *gb = OpenLibrary((STRPTR)"graphics.library", 39);
    struct Screen *s;
    int d = 3;
    if (ib && gb) {
        /* on their own bases: the CLI has none */
        s = LP1(0x1fe, struct Screen *, LockPubScreen, CONST_STRPTR, NULL, a0, , ib);
        if (s) {
            d = (int)LP2(0x3c0, ULONG, GetBitMapAttr, struct BitMap *, s->RastPort.BitMap, a0, ULONG, BMA_DEPTH, d1, , gb);
            if (d > WBP4_MAXD) d = WBP4_MAXD;
            LP2NR(0x204, UnlockPubScreen, CONST_STRPTR, NULL, a0, struct Screen *, s, a1, , ib);
        }
    }
    if (gb) CloseLibrary(gb);
    if (ib) CloseLibrary(ib);
    return d;
}
#else
static int wbp5_pub_depth(void) { return 3; }
#endif

/* a new file: the defaults (0x2962: wbp_Flags WBPF_PATTERN, everything else 0, the bitmaps clear) as the writer
 * puts them: min(d, 3) planes of 0, wbp_Depth 0, wbp_DataLength 32 x min(d, 3) */
static void wbp5_init(PFile *pf)
{
    int i, fd = wbp5_filed(wbp5_pub_depth());
    for (i = 0; i < WBP4_N; i++) {
        u8 *c = pf_resize(pf, &wbp5_ch[i], 24 + fd * WBP4_PLANE);
        if (!c) continue;
        memset(c, 0, 24 + fd * WBP4_PLANE);
        c[17] = (u8)i;                    /* wbp_Which */
        c[19] = 0x01;                     /* wbp_Flags: WBPF_PATTERN */
        c[23] = (u8)(fd * WBP4_PLANE);    /* wbp_DataLength */
    }
}

/* every file read, page and CLI (FROM ... USE, SAVE): what 47.19 writes after reading it (d = the Workbench's
 * depth): the reader (0x49f0) puts each placement into a bitmap of d planes (or a name of wbp_DataLength bytes)
 * and makes a Windows or Screen layout Centered Tiled (0x4a62); the writer (0x4c2c) writes all three back:
 * wbp_Which, min(d, 3) planes, wbp_Depth that or 0, wbp_Revision 0, wbp_DataLength 32 x planes; a picture:
 * strlen(name). A name is kept to 299 characters (bug 7) */
static void wbp5_normalise(PFile *pf)
{
    int i, d = wbp5_pub_depth(), fd = wbp5_filed(d);
    for (i = 0; i < WBP4_N; i++) {
        unsigned char c[24 + WBP4_PAT + WBP4_NAME], pat[WBP4_PAT];
        u32 n = 0, len;
        u8 *old = pf_find(pf, &wbp5_ch[i], &n), *w;
        if (!old || n < 24) continue;
        memcpy(c, old, 24);
        c[16] = 0;
        c[17] = (unsigned char)i;
        c[18] = wbp5_layout_fix(c[18], i);
        if (c[19] & 1) {
            wbp5_from_file(old + 24, n - 24, (signed char)c[21], d, pat);
            c[21] = (unsigned char)wbp4_to_file(pat, fd, c + 24);
            c[20] = 0;
            len = (u32)fd * WBP4_PLANE;
        } else {
            u32 l = ((u32)c[22] << 8) | c[23];
            if (l > n - 24) l = n - 24;
            if (l > WBP4_NAME - 1) l = WBP4_NAME - 1;
            for (len = 0; len < l && old[24 + len]; len++) c[24 + len] = old[24 + len];
        }
        c[22] = (unsigned char)(len >> 8);
        c[23] = (unsigned char)len;
        if (n == 24 + len && !memcmp(old, c, n)) continue;
        if ((w = pf_resize(pf, &wbp5_ch[i], 24 + len)) != NULL) memcpy(w, c, 24 + len);
    }
}

#ifndef AP_NO_GUI
#include <datatypes/pictureclass.h>
#include <dos/dosasl.h>
#include <libraries/gadtools.h>

#define CATALOG "Sys/prefs.catalog"     /* the editor's (0x98e), by its own numbers (table 0x142a) */
#define KD      (wbp5_d < 3 ? wbp5_d : 3)   /* planes of the page's pixel editors: the palette's 8 entries */

struct Library *DataTypesBase;

static Page *wbp5_pg;
static Object *wbp5_o_place, *wbp5_o_type, *wbp5_o_select, *wbp5_o_name, *wbp5_o_dith, *wbp5_o_col, *wbp5_o_test,
              *wbp5_o_lay, *wbp5_o_lay4, *wbp5_o_lay3, *wbp5_o_prev, *wbp5_o_edit, *wbp5_o_strip, *wbp5_o_undo,
              *wbp5_o_clear, *wbp5_o_preset[8];
/* the settings (a4+2484): headers as read, patterns (screen pens, wbp5_d planes), names, types */
static unsigned char wbp5_hdr[WBP4_N][24] = { { [19] = 1 }, { [17] = 1, [19] = 1 }, { [17] = 2, [19] = 1 } };
static unsigned char wbp5_pat[WBP4_N][WBP4_PAT];
static char wbp5_pic[WBP4_N][WBP4_NAME];
static int wbp5_type[WBP4_N] = { 1, 1, 1 };       /* the defaults (0x296c): patterns */
/* the same after the last read or write: what is not written yet differs */
static unsigned char wbp5_shdr[WBP4_N][24], wbp5_spat[WBP4_N][WBP4_PAT];
static char wbp5_spic[WBP4_N][WBP4_NAME];
static int wbp5_stype[WBP4_N];
static unsigned char wbp5_last[WBP4_N][WBP4_PAT];   /* the pattern before the stroke in progress */
static unsigned char wbp5_und[WBP4_N][WBP4_PAT];    /* Undo (a4+5468; one for all placements: bug 1) */
static unsigned char wbp5_shown[WBP4_N][96];        /* the palette entries the editor shows (3 planes) */
static int wbp5_cur, wbp5_pen = 1, wbp5_started, wbp5_retest, wbp5_tr_done, wbp5_cat = -1;
static int wbp5_d = 3, wbp5_havecol;
static ULONG wbp5_rgb[8 * 3];
static UBYTE wbp5_sparse[8];
static u8 *wbp5_presets;
static char wbp5_imgpath[WBP4_NAME];                /* Load Image...: the last picture (a4+5724) */
static char wbp5_hexbuf[3 * 48 * 8 * 2 + 1];        /* the preview: 64 x 48, up to 3 planes */
static char wbp5_mkey[6][2];

static const char *wbp5_place_lab[] = { "Workbench", "Windows", "Screen", NULL };
static const LONG wbp5_place_id[] = { 18011, 18012, 18019, 0 };
static const char *wbp5_type_lab[] = { "Picture", "Pattern", NULL };
static const LONG wbp5_type_id[] = { 18026, 18027, 0 };
static const char *wbp5_dith_lab[] = { "Poor", "Good", "Best", NULL };
static const LONG wbp5_dith_id[] = { 18033, 18034, 18035, 0 };
static const char *wbp5_col_lab[] = { "Poor", "Good", "Best", NULL };
static const LONG wbp5_col_id[] = { 18037, 18038, 18039, 0 };
static const char *wbp5_lay4_lab[] = { "Tiled", "Centered", "Scaled", "Interpolated", NULL };
static const LONG wbp5_lay4_id[] = { 18043, 18044, 18045, 18046, 0 };
static const char *wbp5_lay3_lab[] = { "Tiled", "Scaled", "Interpolated", NULL };
static const LONG wbp5_lay3_id[] = { 18043, 18045, 18046, 0 };

/* a text of the editor by its numbers (table 0x142a: 1-35 and 18000-18046). Only the AmigaOS 3.2 catalogs have
 * a number 35 ("Redo") and give 29 a "%s" ("Error accessing file", or no 29: srpski); 3.5/3.9 ones give 29
 * "Retry|Cancel", 3.0-3.1.4 ones have no 35. Any other catalog: the built-in English */
static const char *wbp5_catalog(LONG id)
{
    if (wbp5_cat < 0) {
        const char *s29 = cat_str(CATALOG, 29, NULL);
        wbp5_cat = cat_str(CATALOG, 35, NULL) != NULL && (!s29 || strstr(s29, "%s"));
    }
    (void)id;
    return wbp5_cat ? CATALOG : "";
}
#define WBP5_TR(id, s) cat_str(wbp5_catalog(id), (id), (s))

static void wbp5_trl(const char **texts, const LONG *ids)
{
    int i;
    for (i = 0; texts[i] && ids[i]; i++) texts[i] = WBP5_TR(ids[i], texts[i]);
}

/* the error requester (0x20e8: EasyRequest, title 1 "Program Error", gadget 22 "OK"); its codes (0x2184): up to
 * 6 = catalog 23 + code, above 6 = 17994 + code */
static void wbp5_error(int code, const char *a1, const char *a2)
{
    static const char *const low[7] = { "", "Not enough memory", "Unknown IFF chunk", "Unknown prefs file version",
                                        "Error processing IFF file\n%s",
                                        "There is no AmigaGuide help\navailable for this application",
                                        "Error accessing file\n%s,\n%s" };
    static const char *const high[4] = { "Requires datatypes.library V39", "Could not open clipboard",
                                         "Clipboard does not contain graphics", "Does not contain graphics" };
    LONG id = code <= 6 ? 23 + code : 17994 + code;
    const char *t = WBP5_TR(id, code <= 6 ? low[code] : high[code - 7]);
    MUI_Request(app, win, 0, (STRPTR)WBP5_TR(1, "Program Error"), (STRPTR)WBP5_TR(22, "OK"), (STRPTR)t,
                (ULONG)(a1 ? a1 : ""), (ULONG)(a2 ? a2 : ""));
}

/* error 6: the file and the DOS fault of code (the editor shows a stale fault there: bug 5) */
static void wbp5_fault(const char *path, LONG code)
{
    char f[100];
    Fault(code, NULL, (STRPTR)f, sizeof(f));
    wbp5_error(6, path, f);
}

/* the pattern of the placement shown as palette entries (a pen the palette has not: entry 0) */
static void wbp5_to_entries(const unsigned char *pat, unsigned char *out)
{
    int x, y;
    memset(out, 0, 96);
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            int e = wbp4_index_of(wbp4_get(pat, wbp5_d, x, y), wbp5_d);
            wbp4_set(out, KD, x, y, e < 0 ? 0 : e);
        }
}

/* the pattern to the editor and the preview (64 x 48: the pattern 4 x 3 times, 0x2eae) */
static void wbp5_shown_set(void)
{
    unsigned char *s = wbp5_shown[wbp5_cur];
    char *h = wbp5_hexbuf;
    int p, r, k;
    wbp5_to_entries(wbp5_pat[wbp5_cur], s);
    wbp3_hex(s, KD * WBP4_PLANE, wbp5_hexbuf);
    set(wbp5_o_edit, PXA_Data, (ULONG)wbp5_hexbuf);
    for (p = 0; p < KD; p++)
        for (r = 0; r < 48; r++)
            for (k = 0; k < 4; k++) {
                wbp3_hex(s + p * WBP4_PLANE + (r % 16) * 2, 2, h);
                h += 4;
            }
    *h = 0;
    set(wbp5_o_prev, PXA_Data, (ULONG)wbp5_hexbuf);
}

/* the gadgets for the placement shown (0x329c): a pattern ghosts Select Picture..., the name, Layout and the
 * Quality cycles; a picture ghosts Clear, Undo, the palette, the editor and the presets (preview and presets
 * dotted over, 0x313e). Layout, Dithering and Color show the shown placement's flags (0x347a-0x35fc); the
 * Quality default 0 (the editor asks GTCY_Active -1 then: open point 2) shows the first */
static void wbp5_show(void)
{
    int i = wbp5_cur, pat = wbp5_type[i], k, q, lay = (wbp5_hdr[i][18] >> 4) & 3;
    nnset(wbp5_o_place, MUIA_Cycle_Active, i);
    nnset(wbp5_o_type, MUIA_Cycle_Active, pat);
    set(wbp5_o_select, MUIA_Disabled, pat);
    set(wbp5_o_name, MUIA_Text_Contents, (ULONG)(pat ? "" : (char *)FilePart((STRPTR)wbp5_pic[i])));
    set(wbp5_o_name, MUIA_Disabled, pat);
    set(wbp5_o_lay, MUIA_Group_ActivePage, i > 0);
    if (i == 0) nnset(wbp5_o_lay4, MUIA_Cycle_Active, lay);
    else nnset(wbp5_o_lay3, MUIA_Cycle_Active, wbp5_code_of(lay, i));
    q = (wbp5_hdr[i][18] & 3) - 1;
    nnset(wbp5_o_dith, MUIA_Cycle_Active, q < 0 ? 0 : q);
    q = ((wbp5_hdr[i][18] >> 2) & 3) - 1;
    nnset(wbp5_o_col, MUIA_Cycle_Active, q < 0 ? 0 : q);
    set(wbp5_o_lay, MUIA_Disabled, pat);
    set(wbp5_o_dith, MUIA_Disabled, pat);
    set(wbp5_o_col, MUIA_Disabled, pat);
    set(wbp5_o_undo, MUIA_Disabled, !pat);
    set(wbp5_o_clear, MUIA_Disabled, !pat);
    set(wbp5_o_strip, MUIA_Disabled, !pat);
    set(wbp5_o_edit, MUIA_Disabled, !pat);
    set(wbp5_o_prev, MUIA_Disabled, !pat);
    for (k = 0; k < 8; k++) if (wbp5_o_preset[k]) set(wbp5_o_preset[k], MUIA_Disabled, !pat);
    wbp5_shown_set();
}

/* a new pattern for the placement shown; undo: the old one into the undo buffer first (0x43bc) */
static void wbp5_put(const unsigned char *n, int undo)
{
    int i = wbp5_cur;
    if (undo) memcpy(wbp5_und[i], wbp5_pat[i], WBP4_PAT);
    memcpy(wbp5_pat[i], n, WBP4_PAT);
    memcpy(wbp5_last[i], n, WBP4_PAT);
    wbp5_shown_set();
}

/* every pixel one pen (0x4e64: RectFill of the placement's 16 x 16) */
static void wbp5_fill(int pen)
{
    unsigned char n[WBP4_PAT];
    int x, y;
    memset(n, 0, sizeof(n));
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) wbp4_set(n, wbp5_d, x, y, pen);
    wbp5_put(n, 1);
}

HOOK(wbp5_place_func)                     /* gadget 21 Placement (0x395c) */
{
    (void)h; (void)o;
    wbp5_cur = (int)args[0];
    wbp5_show();
    return 0;
}
HOOKDEF(wbp5_place_hook, wbp5_place_func);

HOOK(wbp5_type_func)                      /* gadget 25 Type (0x392c): wbp_Flags bit 0 of the placement shown */
{
    (void)h; (void)o;
    wbp5_type[wbp5_cur] = args[0] ? 1 : 0;
    wbp5_show();
    return 0;
}
HOOKDEF(wbp5_type_hook, wbp5_type_func);

HOOK(wbp5_dith_func)                      /* gadget 27 Dithering (0x39be): bits 8-9 of the shown one = code + 1 */
{
    unsigned char *f = &wbp5_hdr[wbp5_cur][18];
    (void)h; (void)o;
    *f = (unsigned char)((*f & ~3) | ((int)args[0] + 1));
    return 0;
}
HOOKDEF(wbp5_dith_hook, wbp5_dith_func);

HOOK(wbp5_col_func)                       /* gadget 28 Color (0x398c): bits 10-11 of the shown one = code + 1 */
{
    unsigned char *f = &wbp5_hdr[wbp5_cur][18];
    (void)h; (void)o;
    *f = (unsigned char)((*f & ~0x0c) | (((int)args[0] + 1) << 2));
    return 0;
}
HOOKDEF(wbp5_col_hook, wbp5_col_func);

HOOK(wbp5_lay_func)                       /* gadget 29 Layout (0x39ee): bits 12-13, Windows/Screen skip Centered */
{
    unsigned char *f = &wbp5_hdr[wbp5_cur][18];
    (void)h; (void)o;
    *f = (unsigned char)((*f & ~0x30) | (wbp5_layout_of((int)args[0], wbp5_cur) << 4));
    return 0;
}
HOOKDEF(wbp5_lay_hook, wbp5_lay_func);

/* a stroke ended (gadget 24): the cells the user changed get the palette's pens, the others keep theirs; the
 * stroke's start is the undo point (SELECTDOWN, 0x40b8) */
HOOK(wbp5_draw_func)
{
    char *s = NULL;
    unsigned char n[96];
    int i = wbp5_cur, x, y;
    (void)h; (void)o; (void)args;
    get(wbp5_o_edit, PXA_Data, &s);
    if (!s) return 0;
    memset(n, 0, sizeof(n));
    wbp3_unhex(s, n, KD * WBP4_PLANE);
    memcpy(wbp5_und[i], wbp5_last[i], WBP4_PAT);
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            int e = wbp4_get(n, KD, x, y);
            if (e != wbp4_get(wbp5_shown[i], KD, x, y)) wbp4_set(wbp5_pat[i], wbp5_d, x, y, wbp4_pen_of(e, wbp5_d));
        }
    memcpy(wbp5_last[i], wbp5_pat[i], WBP4_PAT);
    wbp5_shown_set();
    return 0;
}
HOOKDEF(wbp5_draw_hook, wbp5_draw_func);

HOOK(wbp5_pen_func)                       /* gadget 23 the palette (0x3a8c): its pen */
{
    (void)h; (void)o;
    wbp5_pen = wbp4_pen_of((int)args[0], wbp5_d);
    set(wbp5_o_edit, PXA_Pen, args[0]);
    return 0;
}
HOOKDEF(wbp5_pen_hook, wbp5_pen_func);

/* gadget 22 a preset (0x38b8): undo point, the pattern filled with pen 0, the preset's 2 planes blitted over it */
HOOK(wbp5_preset_func)
{
    unsigned char n[WBP4_PAT], t[64];
    (void)h; (void)o;
    if (!wbp5_presets) return 0;
    memset(n, 0, sizeof(n));
    wbp3_preset(wbp5_presets, (int)args[0], t);
    memcpy(n, t, wbp5_d >= 2 ? 64 : 32);
    wbp5_put(n, 1);
    return 0;
}
HOOKDEF(wbp5_preset_hook, wbp5_preset_func);

HOOK(wbp5_undo_func)                      /* gadget 17 Undo, Edit > Undo (0x374a -> 0x43fc): a swap */
{
    unsigned char t[WBP4_PAT];
    (void)h; (void)o; (void)args;
    memcpy(t, wbp5_und[wbp5_cur], WBP4_PAT);
    memcpy(wbp5_und[wbp5_cur], wbp5_pat[wbp5_cur], WBP4_PAT);
    wbp5_put(t, 0);
    return 0;
}
HOOKDEF(wbp5_undo_hook, wbp5_undo_func);

HOOK(wbp5_clear_func)                     /* gadget 20 Clear (0x377e): undo point, every pixel the palette's pen */
{
    (void)h; (void)o; (void)args;
    wbp5_fill(wbp5_pen);
    return 0;
}
HOOKDEF(wbp5_clear_hook, wbp5_clear_func);

HOOK(wbp5_erase_func)                     /* Edit > Erase (0x44a4): undo point, pen 0 */
{
    (void)h; (void)o; (void)args;
    wbp5_fill(0);
    return 0;
}
HOOKDEF(wbp5_erase_hook, wbp5_erase_func);

/* gadget 19 Test (0x37e8): the file written to ENV: now (the editor under the IPrefs semaphore); after it,
 * Reset To Defaults, Last Saved and Restore write ENV: once more (0x3cce) */
HOOK(wbp5_test_func)
{
    (void)h; (void)o; (void)args;
    if (page_test(wbp5_pg)) wbp5_retest = 1;
    return 0;
}
HOOKDEF(wbp5_test_hook, wbp5_test_func);

/* the requesters' filter (0x2862): drawers, and files whose datatype is a picture */
static LONG wbp5_filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *fr __asm("a2"),
                             register struct AnchorPath *ap __asm("a1"))
{
    char path[WBP4_NAME];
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
static struct Hook wbp5_filter_hook = { { NULL, NULL }, (APTR)wbp5_filter_func, NULL, NULL };

/* a file requester as the editor's (0x3aba, 0x4714): its title, the drawer and file of cur, no icons */
static int wbp5_ask(LONG title, const char *tdef, const char *cur, char *path)
{
    char dir[WBP4_NAME];
    struct FileRequester *fr;
    int ok = 0;
    snprintf(dir, sizeof(dir), "%s", cur);
    *(char *)PathPart((STRPTR)dir) = 0;
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_TitleText, (ULONG)WBP5_TR(title, tdef), ASLFR_Window, (ULONG)_window(win),
                           ASLFR_InitialDrawer, (ULONG)dir, ASLFR_InitialFile, (ULONG)FilePart((STRPTR)cur),
                           ASLFR_SleepWindow, TRUE, ASLFR_RejectIcons, TRUE,
                           ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &wbp5_filter_hook : NULL), TAG_DONE)) {
        snprintf(path, WBP4_NAME, "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)path, fr->fr_File, WBP4_NAME);
        ok = fr->fr_File[0] ? 1 : 2;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return ok;
}

/* gadget 26 Select Picture... (0x3aba): no file = no picture; else the full name of a picture file; not a
 * picture: error 10 (0x3c82) */
HOOK(wbp5_select_func)
{
    char path[WBP4_NAME];
    BPTR l;
    LONG e;
    int r;
    (void)h; (void)o; (void)args;
    if (!(r = wbp5_ask(18028, "Select Picture", wbp5_pic[wbp5_cur], path))) return 0;
    if (r == 2) {
        wbp5_pic[wbp5_cur][0] = 0;
        wbp5_show();
        return 0;
    }
    if (!(l = Lock((STRPTR)path, ACCESS_READ))) {
        wbp5_fault(path, IoErr());
        return 0;
    }
    if (!NameFromLock(l, (STRPTR)path, sizeof(path))) {
        e = IoErr();
        UnLock(l);
        wbp5_fault(path, e);
        return 0;
    }
    if (DataTypesBase) {
        struct DataType *dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL);
        ULONG gid;
        if (!dt) {
            e = IoErr();
            UnLock(l);
            wbp5_fault(path, e);
            return 0;
        }
        gid = dt->dtn_Header->dth_GroupID;
        ReleaseDataType(dt);
        if (gid != GID_PICTURE) {
            UnLock(l);
            wbp5_error(10, NULL, NULL);
            return 0;
        }
    }
    UnLock(l);
    snprintf(wbp5_pic[wbp5_cur], WBP4_NAME, "%s", path);
    wbp5_show();
    return 0;
}
HOOKDEF(wbp5_select_hook, wbp5_select_func);

/* a picture into the pattern (0x4834): NewDTObject with PDTA_NumSparse min(2^depth, 8), the palette's colour
 * table as PDTA_SparseTable, PDTA_Remap (not NOREMAP) and no PDTA_Screen; DTM_PROCLAYOUT; undo point, the pattern
 * filled with pen 0, the top left 16 x 16 of PDTA_BitMap (the picture's own colour numbers) blitted over it */
static void wbp5_take(APTR name, ULONG src)
{
    struct Screen *scr = _screen(wbp5_o_edit);
    int sd = (int)GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH), n, j, ecode = src == DTST_CLIPBOARD ? 9 : 10;
    Object *dto;
    struct BitMapHeader *bmh = NULL;
    struct BitMap *bm = NULL;
    if (sd > WBP4_MAXD) sd = WBP4_MAXD;
    n = 1 << sd;
    for (j = 0; j < 8; j++) wbp5_sparse[j] = (UBYTE)wbp4_pen_of(j, sd);
    dto = NewDTObject(name, DTA_SourceType, src, DTA_GroupID, GID_PICTURE, PDTA_NumSparse, n < 8 ? n : 8,
                      PDTA_SparseTable, (ULONG)wbp5_sparse, PDTA_Remap, TRUE, TAG_DONE);
    if (!dto) {
        wbp5_error(ecode, NULL, NULL);          /* 0x498c: Paste 9, Load Image... 10 */
        return;
    }
    DoMethod(dto, DTM_PROCLAYOUT, NULL, TRUE);
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_BitMap, (ULONG)&bm, TAG_DONE) == 2 && bm && bmh) {
        unsigned char np[WBP4_PAT];
        struct RastPort rp;
        int w = bmh->bmh_Width < 16 ? bmh->bmh_Width : 16, ht = bmh->bmh_Height < 16 ? bmh->bmh_Height : 16, x, y;
        memset(np, 0, sizeof(np));
        InitRastPort(&rp);
        rp.BitMap = bm;
        for (y = 0; y < ht; y++)
            for (x = 0; x < w; x++)
                wbp4_set(np, wbp5_d, x, y, (int)ReadPixel(&rp, x, y) & ((1 << wbp5_d) - 1));
        wbp5_put(np, 1);
    } else
        wbp5_error(ecode, NULL, NULL);          /* the editor says 8 here: bug 4 */
    DisposeDTObject(dto);
}

HOOK(wbp5_load_func)                      /* Edit > Load Image... (0x46f0, command 18) */
{
    char path[WBP4_NAME];
    BPTR l;
    (void)h; (void)o; (void)args;
    if (!DataTypesBase) { wbp5_error(7, NULL, NULL); return 0; }
    if (!wbp5_ask(18030, "Select Image to Open", wbp5_imgpath, path)) return 0;
    if (!(l = Lock((STRPTR)path, ACCESS_READ))) { wbp5_fault(path, IoErr()); return 0; }   /* bug 2 */
    if (!NameFromLock(l, (STRPTR)path, sizeof(path))) {
        LONG e = IoErr();
        UnLock(l);
        wbp5_fault(path, e);
        return 0;
    }
    UnLock(l);
    snprintf(wbp5_imgpath, sizeof(wbp5_imgpath), "%s", path);
    wbp5_take((APTR)path, DTST_FILE);
    return 0;
}
HOOKDEF(wbp5_load_hook, wbp5_load_func);

HOOK(wbp5_paste_func)                     /* Edit > Paste (command 15): clipboard unit 0 (CLIPUNIT) */
{
    (void)h; (void)o; (void)args;
    if (!DataTypesBase) { wbp5_error(7, NULL, NULL); return 0; }
    wbp5_take((APTR)0, DTST_CLIPBOARD);
    return 0;
}
HOOKDEF(wbp5_paste_hook, wbp5_paste_func);

/* Edit > Copy (0x44f2): a 16 x 16 picture of the Workbench's depth (2^depth colours, the window screen's), the
 * pattern's pens in it, to the clipboard (DTM_COPY); 0 = done, else error 8 (d7 = 8, 0x44fa) */
static int wbp5_copy(void)
{
    struct Screen *scr = _screen(wbp5_o_edit);
    int d = wbp5_d, n = 1 << d, x, y, i, rc = 8;
    struct BitMap *bm;
    Object *dto;
    struct BitMapHeader *bmh = NULL;
    struct ColorRegister *cr = NULL;
    ULONG *cregs = NULL;
    if (!DataTypesBase) { wbp5_error(7, NULL, NULL); return 7; }
    if (!(bm = AllocBitMap(16, 16, d, BMF_CLEAR, NULL))) { wbp5_error(8, NULL, NULL); return 8; }
    if (!(dto = NewDTObject((APTR)"WBPattern_Prefs", DTA_SourceType, DTST_RAM, DTA_GroupID, GID_PICTURE,
                            PDTA_NumColors, n, PDTA_BitMap, (ULONG)bm, PDTA_ModeID, 0, TAG_DONE))) {
        FreeBitMap(bm);
        wbp5_error(8, NULL, NULL);
        return 8;
    }
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_ColorRegisters, (ULONG)&cr, PDTA_CRegs, (ULONG)&cregs,
                   TAG_DONE) == 3 && bmh && cr && cregs) {
        struct RastPort rp;
        const unsigned char *s = wbp5_pat[wbp5_cur];
        bmh->bmh_Width = 16;
        bmh->bmh_Height = 16;
        bmh->bmh_Depth = (UBYTE)d;
        bmh->bmh_PageWidth = 320;
        bmh->bmh_PageHeight = 200;
        GetRGB32(scr->ViewPort.ColorMap, 0, n, cregs);
        for (i = 0; i < n; i++) {
            cr[i].red = (UBYTE)(cregs[3 * i] >> 24);
            cr[i].green = (UBYTE)(cregs[3 * i + 1] >> 24);
            cr[i].blue = (UBYTE)(cregs[3 * i + 2] >> 24);
        }
        InitRastPort(&rp);
        rp.BitMap = bm;
        for (y = 0; y < 16; y++)
            for (x = 0; x < 16; x++) {
                SetAPen(&rp, (ULONG)wbp4_get(s, d, x, y));
                WritePixel(&rp, x, y);
            }
        DoMethod(dto, DTM_COPY, NULL);
        rc = 0;
    }
    DisposeDTObject(dto);
    if (rc) wbp5_error(rc, NULL, NULL);
    return rc;
}

HOOK(wbp5_copy_func)
{
    (void)h; (void)o; (void)args;
    wbp5_copy();
    return 0;
}
HOOKDEF(wbp5_copy_hook, wbp5_copy_func);

HOOK(wbp5_cut_func)                       /* Edit > Cut (0x46ae): Copy, then Erase */
{
    (void)h; (void)o; (void)args;
    if (!wbp5_copy()) wbp5_fill(0);
    return 0;
}
HOOKDEF(wbp5_cut_hook, wbp5_cut_func);

/* a frame with its title, as the editor's (0x2f80: DrawBevelBoxA with its text) */
static Object *wbp5_frame(LONG id, const char *def, Object *child)
{
    return VGroup, GroupFrameT(WBP5_TR(id, def)), Child, child, End;
}

static Object *wbp5_title(LONG id, const char *def)   /* the centred texts over the boxes (0x2e28) */
{
    return TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, (ULONG)WBP5_TR(id, def), End;
}

/* the page's value of a placement differs from what was last read or written */
static int wbp5_pending(Page *p)
{
    (void)p;
    return memcmp(wbp5_hdr, wbp5_shdr, sizeof(wbp5_hdr)) || memcmp(wbp5_pat, wbp5_spat, sizeof(wbp5_pat)) ||
           memcmp(wbp5_pic, wbp5_spic, sizeof(wbp5_pic)) || memcmp(wbp5_type, wbp5_stype, sizeof(wbp5_type));
}

static void wbp5_settle(void)
{
    memcpy(wbp5_shdr, wbp5_hdr, sizeof(wbp5_hdr));
    memcpy(wbp5_spat, wbp5_pat, sizeof(wbp5_pat));
    memcpy(wbp5_spic, wbp5_pic, sizeof(wbp5_pic));
    memcpy(wbp5_stype, wbp5_type, sizeof(wbp5_type));
}

/* the window (0x2a98, gadget templates 0x2628-0x2730, frames 0x2fd6). Left frame Background: Placement, Type,
 * Select Picture... and the file's name, Layout, Dithering, Color, Test; right frame Pattern Editor: Preview,
 * Presets, Sketch = the editor, the palette, Clear and Undo; Save, Use, Cancel below */
static Object *wbp5_page(Page *p)
{
    static const LONG mid[6] = { 9, 10, 11, 12, 13, 18029 };
    static const char *const mdef[6] = { "X\0Cut", "C\0Copy", "V\0Paste", " \0Erase", "Z\0Undo", "J\0Load Image..." };
    static struct Hook *const mhook[6] = { &wbp5_cut_hook, &wbp5_copy_hook, &wbp5_paste_hook, &wbp5_erase_hook,
                                           &wbp5_undo_hook, &wbp5_load_hook };
    static const int mpos[6] = { 0, 1, 2, 4, 6, 8 };
    struct Screen *s;
    Object *g, *pre = NULL, *left, *edgrp;
    int i;
    wbp5_pg = p;
    p->pending = wbp5_pending;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 38);   /* (0x196: 38) */
    p->wintitle = WBP5_TR(18000, "WBPattern Preferences");
    if (!wbp5_tr_done) {
        wbp5_trl(wbp5_place_lab, wbp5_place_id);
        wbp5_trl(wbp5_type_lab, wbp5_type_id);
        wbp5_trl(wbp5_dith_lab, wbp5_dith_id);
        wbp5_trl(wbp5_col_lab, wbp5_col_id);
        wbp5_trl(wbp5_lay4_lab, wbp5_lay4_id);
        wbp5_trl(wbp5_lay3_lab, wbp5_lay3_id);
        wbp5_tr_done = 1;
    }
    /* the Workbench screen: its depth (0x2944, at most 8), the palette's colours 4-7 = its last four pens (0x2aec) */
    wbp5_d = 3;
    wbp5_havecol = 0;
    if ((s = LockPubScreen(NULL)) != NULL) {
        wbp5_d = (int)GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH);
        if (wbp5_d > WBP4_MAXD) wbp5_d = WBP4_MAXD;
        if (wbp5_d > 3) {
            for (i = 0; i < 8; i++)
                GetRGB32(s->ViewPort.ColorMap, (ULONG)wbp4_pen_of(i, wbp5_d), 1, &wbp5_rgb[3 * i]);
            wbp5_havecol = 1;
        }
        UnlockPubScreen(NULL, s);
    }
    if (wbp5_d < 1) wbp5_d = 1;
    /* the presets: the chip hunk's 64 x 32 two-plane bitmap (BitMap 0x24b0, planes h2+0 and h2+0x100) */
    wbp5_presets = (u8 *)wbp_art_h1;          /* UniPrefs' own presets (wbpattern_art.h), nothing read from the editor */

    /* Edit menu (0x2514): Cut, Copy, Paste, -, Erase, -, Undo, -, Load Image..., then UniPrefs' own three */
    for (i = 0; i < 9; i++) { p->edit[i].label = (const char *)NM_BARLABEL; p->edit[i].key = NULL; p->edit[i].hook = NULL; }
    for (i = 0; i < 6; i++) {
        p->edit[mpos[i]].label = cat_menu(wbp5_catalog(mid[i]), mid[i], mdef[i], &wbp5_mkey[i][0]);
        p->edit[mpos[i]].key = wbp5_mkey[i][0] && wbp5_mkey[i][0] != ' ' ? wbp5_mkey[i] : NULL;
        p->edit[mpos[i]].hook = mhook[i];
    }

    wbp5_o_place = CycleObject, MUIA_Cycle_Entries, wbp5_place_lab, MUIA_CycleChain, 1, End;
    wbp5_o_type = CycleObject, MUIA_Cycle_Entries, wbp5_type_lab, MUIA_CycleChain, 1, End;
    wbp5_o_lay4 = CycleObject, MUIA_Cycle_Entries, wbp5_lay4_lab, MUIA_CycleChain, 1, End;
    wbp5_o_lay3 = CycleObject, MUIA_Cycle_Entries, wbp5_lay3_lab, MUIA_CycleChain, 1, End;
    wbp5_o_lay = VGroup, MUIA_Group_PageMode, TRUE, Child, wbp5_o_lay4, Child, wbp5_o_lay3, End;
    wbp5_o_dith = CycleObject, MUIA_Cycle_Entries, wbp5_dith_lab, MUIA_CycleChain, 1, End;
    wbp5_o_col = CycleObject, MUIA_Cycle_Entries, wbp5_col_lab, MUIA_CycleChain, 1, End;
    wbp5_o_select = SimpleButton(WBP5_TR(18022, "Select Picture..."));
    wbp5_o_name = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    wbp5_o_test = SimpleButton(WBP5_TR(18013, "Test"));
    wbp5_o_clear = SimpleButton(WBP5_TR(18014, "Clear"));
    wbp5_o_undo = SimpleButton(WBP5_TR(18015, "Undo"));
    wbp5_o_edit = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, KD, PXA_Cell, 6, PXA_Tool, PXT_DOTS,
                             PXA_Pen, wbp4_index_of(wbp5_pen, wbp5_d), PXA_Colors, (ULONG)(wbp5_havecol ? wbp5_rgb : NULL),
                             MUIA_Frame, MUIV_Frame_Button, TAG_DONE);
    wbp5_o_prev = pixels_new(PXA_Width, 64, PXA_Height, 48, PXA_Depth, KD, PXA_Preview, 1, PXA_Cell, 1,
                             PXA_Colors, (ULONG)(wbp5_havecol ? wbp5_rgb : NULL), TextFrame, TAG_DONE);
    wbp5_o_strip = pixels_new(PXA_Width, 8, PXA_Height, 1, PXA_Depth, KD, PXA_Preview, 3,
                              PXA_Pen, wbp4_index_of(wbp5_pen, wbp5_d),
                              PXA_Colors, (ULONG)(wbp5_havecol ? wbp5_rgb : NULL), TextFrame, TAG_DONE);
    if (wbp5_presets) {
        pre = ColGroup(4), MUIA_Group_Spacing, 0, GroupFrame, End;
        for (i = 0; i < 8; i++) {
            unsigned char t[64];
            char hex[129];
            wbp3_preset(wbp5_presets, i, t);
            wbp3_hex(t, 64, hex);
            wbp5_o_preset[i] = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, 2, PXA_Preview, 1, PXA_Cell, 1,
                                          PXA_Data, (ULONG)hex, MUIA_InputMode, MUIV_InputMode_RelVerify, TAG_DONE);
            if (pre && wbp5_o_preset[i]) {
                DoMethod(wbp5_o_preset[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                         (ULONG)&wbp5_preset_hook, i);
                DoMethod(pre, OM_ADDMEMBER, (ULONG)wbp5_o_preset[i]);
            }
        }
    }
    /* Background (0x2fe8): rows at 16, 32, 48, 80, 96, 112 and Test at 140 (design units, 0x2628-0x2718) */
    left = wbp5_frame(18009, "Background", VGroup,
        Child, ColGroup(2),
            Child, Label1(WBP5_TR(18024, "Placement:")), Child, wbp5_o_place,
            Child, Label1(WBP5_TR(18025, "Type:")), Child, wbp5_o_type,
            Child, HSpace(0), Child, HGroup, Child, wbp5_o_select, Child, wbp5_o_name, End,
            Child, HSpace(0), Child, VSpace(4),
            Child, Label1(WBP5_TR(18042, "Layout:")), Child, wbp5_o_lay,
            Child, Label1(WBP5_TR(18032, "Dithering:")), Child, wbp5_o_dith,
            Child, Label1(WBP5_TR(18036, "Color:")), Child, wbp5_o_col,
            End,
        Child, VSpace(0),
        Child, HGroup, Child, HSpace(0), Child, wbp5_o_test, Child, HSpace(0), End,
        End);
    edgrp = HGroup,
        Child, VGroup,
            Child, wbp5_title(18016, "Preview"),
            Child, HGroup, Child, HSpace(0), Child, wbp5_o_prev, Child, HSpace(0), End,
            Child, wbp5_title(18017, "Presets"),
            Child, pre ? (Object *)HGroup, Child, HSpace(0), Child, pre, Child, HSpace(0), End : HVSpace,
            Child, VSpace(0),
            End,
        Child, VGroup, Child, wbp5_title(18018, "Sketch"), Child, wbp5_o_edit, Child, VSpace(0), End,
        Child, VGroup, Child, VSpace(0), Child, wbp5_o_strip, Child, VSpace(0), End,
        End;
    g = HGroup,
        Child, left,
        Child, wbp5_frame(18040, "Pattern Editor", VGroup,
            Child, edgrp,
            Child, HGroup, Child, HSpace(0), Child, wbp5_o_clear, Child, wbp5_o_undo, End,
            End),
        End;
    if (!g) return NULL;
    DoMethod(wbp5_o_place, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp5_place_hook, MUIV_TriggerValue);
    DoMethod(wbp5_o_type, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp5_type_hook, MUIV_TriggerValue);
    DoMethod(wbp5_o_lay4, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp5_lay_hook, MUIV_TriggerValue);
    DoMethod(wbp5_o_lay3, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp5_lay_hook, MUIV_TriggerValue);
    DoMethod(wbp5_o_dith, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp5_dith_hook, MUIV_TriggerValue);
    DoMethod(wbp5_o_col, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp5_col_hook, MUIV_TriggerValue);
    DoMethod(wbp5_o_select, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp5_select_hook);
    DoMethod(wbp5_o_test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&wbp5_test_hook);
    DoMethod(wbp5_o_undo, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&wbp5_undo_hook);
    DoMethod(wbp5_o_clear, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp5_clear_hook);
    DoMethod(wbp5_o_edit, MUIM_Notify, PXA_Changed, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp5_draw_hook);
    DoMethod(wbp5_o_strip, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp5_pen_hook, MUIV_TriggerValue);
    return g;
}

/* a file read (start-up, Open..., Reset To Defaults, Last Saved, Restore): each PTRN chunk into its placement
 * (0x49f0): the header as read (a Windows/Screen Centered made Tiled), then the pattern (planes as the chunk
 * holds them; wbp_Depth 3 fills the planes above with plane 2) or the name (wbp_DataLength bytes, at most 299).
 * A placement the file has not keeps what it had. The placement shown and the palette's pen stay */
static void wbp5_after(Page *p)
{
    int i;
    for (i = 0; i < WBP4_N; i++) {
        u32 n = 0;
        u8 *d = pf_find(&p->st.pf, &wbp5_ch[i], &n);
        if (!d || n < 24) continue;
        memcpy(wbp5_hdr[i], d, 24);
        wbp5_hdr[i][18] = wbp5_layout_fix(wbp5_hdr[i][18], i);
        wbp5_type[i] = d[19] & 1;
        if (wbp5_type[i]) {
            wbp5_from_file(d + 24, n - 24, (signed char)d[21], wbp5_d, wbp5_pat[i]);
            memcpy(wbp5_last[i], wbp5_pat[i], WBP4_PAT);
        } else {
            u32 l = ((u32)d[22] << 8) | d[23];
            if (l > n - 24) l = n - 24;
            if (l > WBP4_NAME - 1) l = WBP4_NAME - 1;
            memcpy(wbp5_pic[i], d + 24, l);
            wbp5_pic[i][l] = 0;
        }
    }
    wbp5_settle();
    if (!wbp5_started) {                  /* 0x2916, 0x395c: placement Workbench, pen 1 */
        wbp5_started = 1;
        wbp5_cur = 0;
        wbp5_pen = 1;
    }
    set(wbp5_o_strip, PXA_Pen, wbp4_index_of(wbp5_pen, wbp5_d));
    set(wbp5_o_edit, PXA_Pen, wbp4_index_of(wbp5_pen, wbp5_d));
    wbp5_show();
    if (wbp5_retest && p->tested) {       /* after a Test: written to ENV: again, once (0x3cce) */
        wbp5_retest = 0;
        page_test(p);
    }
}

/* Save, Use, Test: every placement as the writer puts it (0x4c2c): wbp_Which, a Windows/Screen Centered made
 * Tiled; a pattern: min(d, 3) planes (d = the Workbench's depth, at most the window screen's, 0x4c46), wbp_Depth
 * that or 0, wbp_Revision 0; a picture: its name, the rest of the header as it is */
static int wbp5_before(Page *p)
{
    int i, d = wbp5_d, fd;
    if (wbp5_o_edit && muiRenderInfo(wbp5_o_edit)) {
        int sd = (int)GetBitMapAttr(_screen(wbp5_o_edit)->RastPort.BitMap, BMA_DEPTH);
        if (sd < d) d = sd;
    }
    fd = wbp5_filed(d);
    for (i = 0; i < WBP4_N; i++) {
        unsigned char c[24 + WBP4_PAT + WBP4_NAME];
        u32 len, on = 0;
        u8 *old;
        memcpy(c, wbp5_hdr[i], 24);
        c[16] = 0;
        c[17] = (unsigned char)i;
        c[18] = wbp5_layout_fix(c[18], i);
        c[19] = (unsigned char)((c[19] & ~1) | wbp5_type[i]);
        if (wbp5_type[i]) {
            c[21] = (unsigned char)wbp4_to_file(wbp5_pat[i], fd, c + 24);
            c[20] = 0;
            len = (u32)fd * WBP4_PLANE;
        } else {
            len = (u32)strlen(wbp5_pic[i]);
            memcpy(c + 24, wbp5_pic[i], len);
        }
        c[22] = (unsigned char)(len >> 8);
        c[23] = (unsigned char)len;
        memcpy(wbp5_hdr[i], c, 24);
        old = pf_find(&p->st.pf, &wbp5_ch[i], &on);
        if (!old || on != 24 + len || memcmp(old, c, 24 + len)) {
            u8 *w = pf_resize(&p->st.pf, &wbp5_ch[i], 24 + len);
            if (!w) return 0;
            memcpy(w, c, 24 + len);
            p->st.changed = 1;
        }
    }
    wbp5_settle();
    return 1;
}

static void wbp5_exit(void)
{
    int i;
    wbp5_presets = NULL;
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    wbp5_o_place = wbp5_o_type = wbp5_o_select = wbp5_o_name = wbp5_o_test = wbp5_o_prev = wbp5_o_edit = NULL;
    wbp5_o_dith = wbp5_o_col = wbp5_o_lay = wbp5_o_lay4 = wbp5_o_lay3 = wbp5_o_strip = wbp5_o_undo = NULL;
    wbp5_o_clear = NULL;
    for (i = 0; i < 8; i++) wbp5_o_preset[i] = NULL;
    memset(wbp5_hdr, 0, sizeof(wbp5_hdr));
    memset(wbp5_pat, 0, sizeof(wbp5_pat));
    memset(wbp5_last, 0, sizeof(wbp5_last));
    memset(wbp5_und, 0, sizeof(wbp5_und));
    memset(wbp5_pic, 0, sizeof(wbp5_pic));
    for (i = 0; i < WBP4_N; i++) { wbp5_type[i] = 1; wbp5_hdr[i][17] = (unsigned char)i; wbp5_hdr[i][19] = 1; }
    wbp5_settle();
    wbp5_started = wbp5_retest = 0;
    wbp5_cat = -1;
    wbp5_pg = NULL;
}
#endif /* AP_NO_GUI */

/* the PTRN reader: the 24-byte header into a stack buffer first, fewer bytes = error 4, nothing taken
 * (3.0 0x41c6, 3.1 0x41b2, 3.1.4 0x4172, 3.2.3 0x4a2c) */
AP_CHUNK_MIN(wbp_check, 24, -1)

static const Module mod = {
    .name = "WBPattern_OS323", .title = "WBPattern", .version = "0.4", .kind = MK_IFF,
    /* every file read is made what 47.19 writes back (wbp5_normalise); PRHD's content is not checked (0x2340),
     * SetProtection on every file written (0x241c) */
    .mflags = MF_VARCHUNKS | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD, .xflags = XF_OS3X_READER, .check_chunk = wbp_check, .after_load = wbp5_normalise,
    .cat_load = 18005, .cat_save = 18006, .txt_load = "Load Backdrop Pattern", .txt_save = "Save Backdrop Pattern",
    .file = "WBPattern.prefs",                                              /* 47.19's name (0x9a0, 0x9ee) */
    .editor = "SYS:Prefs/WBPattern",
    .chunks = wbp5_ch, .nchunks = SIZEOF(wbp5_ch), .keys = wbp5_keys, .nkeys = SIZEOF(wbp5_keys), .init = wbp5_init,
    .categories = AP_CATEGORY_OS323,      /* an editor of AmigaOS 3.2.3: that category only */
    .page = PAGE(wbp5_page), .wintitle = "WBPattern Preferences", .after = AFTER(wbp5_after),
    .before_write = BEFORE(wbp5_before), .exit = EXIT(wbp5_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 WBPattern 47.19",
           "Backdrops of the Workbench window, the other windows and the screen: a picture with its layout and quality, or a 16x16 pattern (WBPattern.prefs), as the AmigaOS 3.2.3 editor.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, WBPattern_OS323, "0.4 (28.11.2026)")
