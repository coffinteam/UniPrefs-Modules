/* WBPattern_OS314 - WBPattern.prefs as AmigaOS 3.1.4 Prefs/WBPattern 45.7 (10.8.2018) edits it: the backdrop of
 * the Workbench window, the other windows and the screen, each a picture file or a 16 x 16 pattern of up to 8
 * planes, and the picture quality (dithering, colour) of the Workbench placement.
 *
 * Every fact is from the disassembly of the 45.7 load file; offsets are in its code hunk 0, D+x in its data
 * hunk 2 (docs/wbpattern-os314-spec-2026-11-24.md). 45.7 descends from 39.12 (same file frame, reader, writer
 * and menus) but keeps each pattern in a bitmap of the Workbench's depth (at most 8 planes: screen pens, not 3
 * planes), names its file "ENV:Sys/WBPattern.prefs" (0x748, 0x796), has a new window (Background, Quality,
 * Control, Pattern Editor frames) and new catalog numbers. Its bugs and what is done instead: the spec, section 8.
 *
 * The file: FORM PREF, PRHD (6 zero bytes, D+0x424), then one PTRN chunk per placement (wbp_Which 0 Workbench,
 * 1 Windows, 2 Screen): the 24-byte struct WBPatternPrefs, then wbp_DataLength bytes: the picture name (no NUL)
 * when bit 0 of wbp_Flags is clear, else the pattern, d planes of 32 bytes.
 *
 * The page keeps the patterns, names and headers itself and puts them into the file as the writer (0x434e)
 * does, before Save, Use and Test: UniPrefs' value texts are too short for an 8-plane pattern.
 */
#include "kit.h"
#include "wbpattern_os314.h"
#include "wbpattern_art.h"

/* one PTRN chunk a placement, told apart by wbp_Which (offset 16); a missing one is made with its header */
static const PChunkSel wbp4_ch[WBP4_N] = {
    { PF_ID('P','T','R','N'), 24, 16, 2, 0 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 1 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 2 },
};

static const char *const wbp4_type_names[] = { "Picture", "Pattern", NULL };
/* wbp_Flags bits 8-9 (dithering) and 10-11 (colour): the cycles give 1-3 (0x310a, 0x30f0), 0 is the default */
static const char *const wbp4_q_names[] = { "Default", "Poor", "Good", "Best", NULL };

/* the fields the editor sets; every other byte of the header is written back as read (the reader copies all 24
 * bytes, 0x41a4). Pattern before Picture: they share the bytes after the header */
#define WBP4_PLACE(c, P) \
    { .name = P ".Type", .label = P ": type", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, .mask = 0x0001, \
      .names = wbp4_type_names, .min = NOR, .help = "wbp_Flags bit 0 (WBPF_PATTERN)" }, \
    { .name = P ".Pattern", .label = P ": pattern", .type = KT_BYTES, .chunk = c, .off = 24, .size = 0, \
      .count = 2, .min = NOR, .help = "16x16 pattern, planes in hex (Type=Pattern)" }, \
    { .name = P ".Picture", .label = P ": picture", .type = KT_VSTR, .chunk = c, .off = 24, .size = WBP4_NAME - 1, \
      .count = 2, .min = NOR, .help = "Picture file (Type=Picture)" }, \
    { .name = P ".Depth", .label = P ": pattern planes", .type = KT_INT, .chunk = c, .off = 21, .size = 1, \
      .flags = KF_SIGNED, .min = 0, .max = WBP4_MAXD, .help = "wbp_Depth: planes of the pattern, 0 = all clear" }, \
    { .name = P ".Revision", .label = P ": revision", .type = KT_INT, .chunk = c, .off = 20, .size = 1, \
      .flags = KF_SIGNED, .min = NOR, .help = "wbp_Revision, 0 in a pattern written by the editor" }

static const Key wbp4_keys[] = {
    WBP4_PLACE(0, "Workbench"),
    /* the Quality cycles edit the Workbench placement's flags whatever placement is shown (0x2c4a, 0x30fc) */
    { .name = "Workbench.Dithering", .label = "Dithering", .type = KT_ENUM, .chunk = 0, .off = 18, .size = 2,
      .mask = 0x0300, .names = wbp4_q_names, .min = NOR, .help = "wbp_Flags bits 8-9 (WBPF_DITHER)" },
    { .name = "Workbench.Color", .label = "Color", .type = KT_ENUM, .chunk = 0, .off = 18, .size = 2,
      .mask = 0x0C00, .names = wbp4_q_names, .min = NOR, .help = "wbp_Flags bits 10-11 (WBPF_PRECISION)" },
    WBP4_PLACE(1, "Windows"), WBP4_PLACE(2, "Screen"),
};

/* the Workbench's depth (0x1e98): 3, or the default public screen's (GetBitMapAttr BMA_DEPTH), at most 8 */
#ifndef AP_NO_GUI
static int wbp4_pub_depth(void)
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
static int wbp4_pub_depth(void) { return 3; }
#endif

/* a new file: the defaults (0x1ee8: wbp_Flags WBPF_PATTERN, everything else 0, the bitmaps clear) as the writer
 * puts them: d planes of 0, wbp_Depth 0, wbp_DataLength 32 x d */
static void wbp4_init(PFile *pf)
{
    int i, d = wbp4_pub_depth();
    if (d < 1) d = 1;
    for (i = 0; i < WBP4_N; i++) {
        u8 *c = pf_resize(pf, &wbp4_ch[i], 24 + d * WBP4_PLANE);
        if (!c) continue;
        memset(c, 0, 24 + d * WBP4_PLANE);
        c[17] = (u8)i;                    /* wbp_Which */
        c[19] = 0x01;                     /* wbp_Flags: WBPF_PATTERN */
        c[23] = (u8)(d * WBP4_PLANE);     /* wbp_DataLength */
        c[22] = (u8)((d * WBP4_PLANE) >> 8);
    }
}

/* every file read, page and CLI (FROM ... USE, SAVE): what 45.7 writes after reading it, its window on the
 * Workbench (d = the Workbench's depth): the reader (0x4132) puts each placement into a bitmap of d planes
 * (or a name of wbp_DataLength bytes), the writer (0x434e) writes all three back: wbp_Which, d planes,
 * wbp_Depth d or 0, wbp_Revision 0, wbp_DataLength 32 x d; a picture: strlen(name). A name is kept to 299
 * characters (bug 7) */
static void wbp4_normalise(PFile *pf)
{
    int i, d = wbp4_pub_depth();
    if (d < 1) d = 1;
    for (i = 0; i < WBP4_N; i++) {
        unsigned char c[24 + WBP4_PAT + WBP4_NAME], pat[WBP4_PAT];
        u32 n = 0, len;
        u8 *old = pf_find(pf, &wbp4_ch[i], &n), *w;
        if (!old || n < 24) continue;
        memcpy(c, old, 24);
        c[16] = 0;
        c[17] = (unsigned char)i;
        if (c[19] & 1) {
            wbp4_from_file(old + 24, n - 24, (signed char)c[21], d, pat);
            c[21] = (unsigned char)wbp4_to_file(pat, d, c + 24);
            c[20] = 0;
            len = (u32)d * WBP4_PLANE;
        } else {
            u32 l = ((u32)c[22] << 8) | c[23];
            if (l > n - 24) l = n - 24;
            if (l > WBP4_NAME - 1) l = WBP4_NAME - 1;
            for (len = 0; len < l && old[24 + len]; len++) c[24 + len] = old[24 + len];
        }
        c[22] = (unsigned char)(len >> 8);
        c[23] = (unsigned char)len;
        if (n == 24 + len && !memcmp(old, c, n)) continue;
        if ((w = pf_resize(pf, &wbp4_ch[i], 24 + len)) != NULL) memcpy(w, c, 24 + len);
    }
}

#ifndef AP_NO_GUI
#include <datatypes/pictureclass.h>
#include <dos/dosasl.h>
#include <libraries/gadtools.h>

#define CATALOG "Sys/prefs.catalog"     /* the editor's, by its own numbers (table 0x1098) */
#define KD      (wbp4_d < 3 ? wbp4_d : 3)   /* planes of the page's pixel editors: the palette's 8 entries */

struct Library *DataTypesBase;

static Page *wbp4_pg;
static Object *wbp4_o_place, *wbp4_o_type, *wbp4_o_select, *wbp4_o_name, *wbp4_o_dith, *wbp4_o_col, *wbp4_o_test,
              *wbp4_o_prev, *wbp4_o_edit, *wbp4_o_strip, *wbp4_o_undo, *wbp4_o_clear, *wbp4_o_preset[8];
/* the settings (EdData+1638): headers as read, patterns (screen pens, wbp4_d planes), names, types */
static unsigned char wbp4_hdr[WBP4_N][24] = { { [19] = 1 }, { [17] = 1, [19] = 1 }, { [17] = 2, [19] = 1 } };
static unsigned char wbp4_pat[WBP4_N][WBP4_PAT];
static char wbp4_pic[WBP4_N][WBP4_NAME];
static int wbp4_type[WBP4_N] = { 1, 1, 1 };       /* the defaults (0x1eea): patterns */
/* the same after the last read or write: what is not written yet differs */
static unsigned char wbp4_shdr[WBP4_N][24], wbp4_spat[WBP4_N][WBP4_PAT];
static char wbp4_spic[WBP4_N][WBP4_NAME];
static int wbp4_stype[WBP4_N];
static unsigned char wbp4_last[WBP4_N][WBP4_PAT];   /* the pattern before the stroke in progress */
static unsigned char wbp4_und[WBP4_N][WBP4_PAT];    /* Undo (EdData+4622; one for all placements: bug 1) */
static unsigned char wbp4_shown[WBP4_N][96];        /* the palette entries the editor shows (3 planes) */
static int wbp4_cur, wbp4_pen = 1, wbp4_started, wbp4_retest, wbp4_tr_done, wbp4_cat = -1, wbp4_cat3x = -1;
static int wbp4_d = 3, wbp4_havecol;
static ULONG wbp4_rgb[8 * 3];
static UBYTE wbp4_sparse[8];
static u8 *wbp4_presets;
static char wbp4_imgpath[WBP4_NAME];                /* Load Image...: the last picture (EdData+4836) */
static char wbp4_hexbuf[3 * 48 * 8 * 2 + 1];        /* the preview: 64 x 48, up to 3 planes */
static char wbp4_mkey[6][2];

static const char *wbp4_place_lab[] = { "Workbench", "Windows", "Screen", NULL };
static const LONG wbp4_place_id[] = { 18011, 18012, 18019, 0 };
static const char *wbp4_type_lab[] = { "Picture", "Pattern", NULL };
static const LONG wbp4_type_id[] = { 18026, 18027, 0 };
static const char *wbp4_dith_lab[] = { "Poor", "Good", "Best", NULL };
static const LONG wbp4_dith_id[] = { 18033, 18034, 18035, 0 };
static const char *wbp4_col_lab[] = { "Poor", "Good", "Best", NULL };
static const LONG wbp4_col_id[] = { 18037, 18038, 18039, 0 };

/* a text of the editor. Its numbers 18000-18041 are the AmigaOS 3.1.4 catalog's (18010 "Pattern", 18011
 * "Workbench"...); the 3.0/3.1 catalogs end at 18027 and the 3.5/3.9 ones give these numbers other texts:
 * those have a number 29 ("Retry|Cancel"), the 3.0/3.1/3.1.4 ones none. The numbers below 18000 are the
 * 3.0/3.1 common texts (9-13 Cut...Undo, 22 OK). Any other catalog: the built-in English */
static const char *wbp4_catalog(LONG id)
{
    if (wbp4_cat3x < 0) wbp4_cat3x = cat_str(CATALOG, 29, NULL) == NULL;
    if (wbp4_cat < 0) wbp4_cat = wbp4_cat3x && cat_str(CATALOG, 18028, NULL) != NULL;
    return (id < 18000 ? wbp4_cat3x : wbp4_cat) ? CATALOG : "";
}
#define WBP4_TR(id, s) cat_str(wbp4_catalog(id), (id), (s))

static void wbp4_trl(const char **texts, const LONG *ids)
{
    int i;
    for (i = 0; texts[i] && ids[i]; i++) texts[i] = WBP4_TR(ids[i], texts[i]);
}

/* the error requester (0x1890: EasyRequest "Program Error", the text, "OK"); its codes (0x1930): up to 5 =
 * catalog 23 + code, above 5 = 17995 + code */
static void wbp4_error(int code, const char *a1, const char *a2)
{
    static const char *const low[6] = { "", "Not enough memory", "Unknown IFF chunk", "Unknown prefs file version",
                                        "Error processing IFF file\n%s", "Error accessing file\n%s,\n%s" };
    static const char *const high[4] = { "Requires datatypes.library V39", "Could not open clipboard",
                                         "Clipboard does not contain graphics", "Does not contain graphics" };
    LONG id = code <= 5 ? 23 + code : 17995 + code;
    const char *t = WBP4_TR(id, code <= 5 ? low[code] : high[code - 6]);
    MUI_Request(app, win, 0, (STRPTR)WBP4_TR(1, "Program Error"), (STRPTR)WBP4_TR(22, "OK"), (STRPTR)t,
                (ULONG)(a1 ? a1 : ""), (ULONG)(a2 ? a2 : ""));
}

/* error 5: the file and the DOS fault of code (the editor shows a stale fault there: bug 5) */
static void wbp4_fault(const char *path, LONG code)
{
    char f[100];
    Fault(code, NULL, (STRPTR)f, sizeof(f));
    wbp4_error(5, path, f);
}

/* the pattern of the placement shown as palette entries (a pen the palette has not: entry 0) */
static void wbp4_to_entries(const unsigned char *pat, unsigned char *out)
{
    int x, y;
    memset(out, 0, 96);
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            int e = wbp4_index_of(wbp4_get(pat, wbp4_d, x, y), wbp4_d);
            wbp4_set(out, KD, x, y, e < 0 ? 0 : e);
        }
}

/* the pattern to the editor and the preview (64 x 48: the pattern 4 x 3 times, 0x23d8) */
static void wbp4_shown_set(void)
{
    unsigned char *s = wbp4_shown[wbp4_cur];
    char *h = wbp4_hexbuf;
    int p, r, k;
    wbp4_to_entries(wbp4_pat[wbp4_cur], s);
    wbp3_hex(s, KD * WBP4_PLANE, wbp4_hexbuf);
    set(wbp4_o_edit, PXA_Data, (ULONG)wbp4_hexbuf);
    for (p = 0; p < KD; p++)
        for (r = 0; r < 48; r++)
            for (k = 0; k < 4; k++) {
                wbp3_hex(s + p * WBP4_PLANE + (r % 16) * 2, 2, h);
                h += 4;
            }
    *h = 0;
    set(wbp4_o_prev, PXA_Data, (ULONG)wbp4_hexbuf);
}

/* the gadgets for the placement shown (0x2a46): a pattern ghosts Select Picture..., the name and the Quality
 * cycles; a picture ghosts Clear, Undo, the palette, the editor and the presets (preview and presets dotted
 * over, 0x2804). The Quality cycles show the Workbench placement's flags (0x2c4a): Poor, Good, Best = 1-3;
 * the default 0 (the editor asks GTCY_Active -1 then: open point 2) shows the first */
static void wbp4_show(void)
{
    int i = wbp4_cur, pat = wbp4_type[i], k, q;
    nnset(wbp4_o_place, MUIA_Cycle_Active, i);
    nnset(wbp4_o_type, MUIA_Cycle_Active, pat);
    set(wbp4_o_select, MUIA_Disabled, pat);
    set(wbp4_o_name, MUIA_Text_Contents, (ULONG)(pat ? "" : (char *)FilePart((STRPTR)wbp4_pic[i])));
    set(wbp4_o_name, MUIA_Disabled, pat);
    q = (wbp4_hdr[0][18] & 3) - 1;
    nnset(wbp4_o_dith, MUIA_Cycle_Active, q < 0 ? 0 : q);
    q = ((wbp4_hdr[0][18] >> 2) & 3) - 1;
    nnset(wbp4_o_col, MUIA_Cycle_Active, q < 0 ? 0 : q);
    set(wbp4_o_dith, MUIA_Disabled, pat);
    set(wbp4_o_col, MUIA_Disabled, pat);
    set(wbp4_o_undo, MUIA_Disabled, !pat);
    set(wbp4_o_clear, MUIA_Disabled, !pat);
    set(wbp4_o_strip, MUIA_Disabled, !pat);
    set(wbp4_o_edit, MUIA_Disabled, !pat);
    set(wbp4_o_prev, MUIA_Disabled, !pat);
    for (k = 0; k < 8; k++) if (wbp4_o_preset[k]) set(wbp4_o_preset[k], MUIA_Disabled, !pat);
    wbp4_shown_set();
}

/* a new pattern for the placement shown; undo: the old one into the undo buffer first (0x3ae0) */
static void wbp4_put(const unsigned char *n, int undo)
{
    int i = wbp4_cur;
    if (undo) memcpy(wbp4_und[i], wbp4_pat[i], WBP4_PAT);
    memcpy(wbp4_pat[i], n, WBP4_PAT);
    memcpy(wbp4_last[i], n, WBP4_PAT);
    wbp4_shown_set();
}

/* every pixel one pen (0x45b8: RectFill of the placement's 16 x 16) */
static void wbp4_fill(int pen)
{
    unsigned char n[WBP4_PAT];
    int x, y;
    memset(n, 0, sizeof(n));
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) wbp4_set(n, wbp4_d, x, y, pen);
    wbp4_put(n, 1);
}

HOOK(wbp4_place_func)                     /* gadget 19 Placement (0x30c0) */
{
    (void)h; (void)o;
    wbp4_cur = (int)args[0];
    wbp4_show();
    return 0;
}
HOOKDEF(wbp4_place_hook, wbp4_place_func);

HOOK(wbp4_type_func)                      /* gadget 23 Type (0x307c): wbp_Flags bit 0 of the placement shown */
{
    (void)h; (void)o;
    wbp4_type[wbp4_cur] = args[0] ? 1 : 0;
    wbp4_show();
    return 0;
}
HOOKDEF(wbp4_type_hook, wbp4_type_func);

HOOK(wbp4_dith_func)                      /* gadget 25 Dithering (0x310a): Workbench's flags, bits 8-9 = code + 1 */
{
    (void)h; (void)o;
    wbp4_hdr[0][18] = (unsigned char)((wbp4_hdr[0][18] & ~3) | ((int)args[0] + 1));
    return 0;
}
HOOKDEF(wbp4_dith_hook, wbp4_dith_func);

HOOK(wbp4_col_func)                       /* gadget 26 Color (0x30f0): Workbench's flags, bits 10-11 = code + 1 */
{
    (void)h; (void)o;
    wbp4_hdr[0][18] = (unsigned char)((wbp4_hdr[0][18] & ~0x0c) | (((int)args[0] + 1) << 2));
    return 0;
}
HOOKDEF(wbp4_col_hook, wbp4_col_func);

/* a stroke ended (gadget 22): the cells the user changed get the palette's pens, the others keep theirs; the
 * stroke's start is the undo point (SELECTDOWN, 0x37c6) */
HOOK(wbp4_draw_func)
{
    char *s = NULL;
    unsigned char n[96];
    int i = wbp4_cur, x, y;
    (void)h; (void)o; (void)args;
    get(wbp4_o_edit, PXA_Data, &s);
    if (!s) return 0;
    memset(n, 0, sizeof(n));
    wbp3_unhex(s, n, KD * WBP4_PLANE);
    memcpy(wbp4_und[i], wbp4_last[i], WBP4_PAT);
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            int e = wbp4_get(n, KD, x, y);
            if (e != wbp4_get(wbp4_shown[i], KD, x, y)) wbp4_set(wbp4_pat[i], wbp4_d, x, y, wbp4_pen_of(e, wbp4_d));
        }
    memcpy(wbp4_last[i], wbp4_pat[i], WBP4_PAT);
    wbp4_shown_set();
    return 0;
}
HOOKDEF(wbp4_draw_hook, wbp4_draw_func);

HOOK(wbp4_pen_func)                       /* gadget 21 the palette (0x3186): its pen */
{
    (void)h; (void)o;
    wbp4_pen = wbp4_pen_of((int)args[0], wbp4_d);
    set(wbp4_o_edit, PXA_Pen, args[0]);
    return 0;
}
HOOKDEF(wbp4_pen_hook, wbp4_pen_func);

/* gadget 20 a preset (0x2ffc): undo point, the pattern cleared (pen 0), the preset's 2 planes blitted over it */
HOOK(wbp4_preset_func)
{
    unsigned char n[WBP4_PAT], t[64];
    (void)h; (void)o;
    if (!wbp4_presets) return 0;
    memset(n, 0, sizeof(n));
    wbp3_preset(wbp4_presets, (int)args[0], t);
    memcpy(n, t, wbp4_d >= 2 ? 64 : 32);
    wbp4_put(n, 1);
    return 0;
}
HOOKDEF(wbp4_preset_hook, wbp4_preset_func);

HOOK(wbp4_undo_func)                      /* gadget 15 Undo, Edit > Undo (0x2e6e, 0x3b22): a swap */
{
    unsigned char t[WBP4_PAT];
    (void)h; (void)o; (void)args;
    memcpy(t, wbp4_und[wbp4_cur], WBP4_PAT);
    memcpy(wbp4_und[wbp4_cur], wbp4_pat[wbp4_cur], WBP4_PAT);
    wbp4_put(t, 0);
    return 0;
}
HOOKDEF(wbp4_undo_hook, wbp4_undo_func);

HOOK(wbp4_clear_func)                     /* gadget 18 Clear (0x2ea6): undo point, every pixel the palette's pen */
{
    (void)h; (void)o; (void)args;
    wbp4_fill(wbp4_pen);
    return 0;
}
HOOKDEF(wbp4_clear_hook, wbp4_clear_func);

HOOK(wbp4_erase_func)                     /* Edit > Erase (0x3bcc): undo point, pen 0 */
{
    (void)h; (void)o; (void)args;
    wbp4_fill(0);
    return 0;
}
HOOKDEF(wbp4_erase_hook, wbp4_erase_func);

/* gadget 17 Test (0x2f1c): the file written to ENV: now (the editor under the IPrefs semaphore); after it,
 * Reset To Defaults, Last Saved and Restore write ENV: once more (0x33be) */
HOOK(wbp4_test_func)
{
    (void)h; (void)o; (void)args;
    if (page_test(wbp4_pg)) wbp4_retest = 1;
    return 0;
}
HOOKDEF(wbp4_test_hook, wbp4_test_func);

/* the requesters' filter (0x1dd8): drawers, and files whose datatype is a picture */
static LONG wbp4_filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *fr __asm("a2"),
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
static struct Hook wbp4_filter_hook = { { NULL, NULL }, (APTR)wbp4_filter_func, NULL, NULL };

/* a file requester as the editor's (0x31ac, 0x3e5e): its title, the drawer and file of cur, no icons */
static int wbp4_ask(LONG title, const char *tdef, const char *cur, char *path)
{
    char dir[WBP4_NAME];
    struct FileRequester *fr;
    int ok = 0;
    snprintf(dir, sizeof(dir), "%s", cur);
    *(char *)PathPart((STRPTR)dir) = 0;
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_TitleText, (ULONG)WBP4_TR(title, tdef), ASLFR_Window, (ULONG)_window(win),
                           ASLFR_InitialDrawer, (ULONG)dir, ASLFR_InitialFile, (ULONG)FilePart((STRPTR)cur),
                           ASLFR_SleepWindow, TRUE, ASLFR_RejectIcons, TRUE,
                           ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &wbp4_filter_hook : NULL), TAG_DONE)) {
        snprintf(path, WBP4_NAME, "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)path, fr->fr_File, WBP4_NAME);
        ok = fr->fr_File[0] ? 1 : 2;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return ok;
}

/* gadget 24 Select Picture... (0x31ac): no file = no picture; else the full name of a picture file */
HOOK(wbp4_select_func)
{
    char path[WBP4_NAME];
    BPTR l;
    LONG e;
    int r;
    (void)h; (void)o; (void)args;
    if (!(r = wbp4_ask(18028, "Select Picture", wbp4_pic[wbp4_cur], path))) return 0;
    if (r == 2) {
        wbp4_pic[wbp4_cur][0] = 0;
        wbp4_show();
        return 0;
    }
    if (!(l = Lock((STRPTR)path, ACCESS_READ))) {
        wbp4_fault(path, IoErr());
        return 0;
    }
    if (!NameFromLock(l, (STRPTR)path, sizeof(path))) {
        e = IoErr();
        UnLock(l);
        wbp4_fault(path, e);
        return 0;
    }
    if (DataTypesBase) {
        struct DataType *dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL);
        ULONG gid;
        if (!dt) {
            e = IoErr();
            UnLock(l);
            wbp4_fault(path, e);
            return 0;
        }
        gid = dt->dtn_Header->dth_GroupID;
        ReleaseDataType(dt);
        if (gid != GID_PICTURE) {
            UnLock(l);
            wbp4_error(9, NULL, NULL);
            return 0;
        }
    }
    UnLock(l);
    snprintf(wbp4_pic[wbp4_cur], WBP4_NAME, "%s", path);
    wbp4_show();
    return 0;
}
HOOKDEF(wbp4_select_hook, wbp4_select_func);

/* a picture into the pattern (0x3f80): NewDTObject with PDTA_NumSparse min(2^depth, 8), the palette's colour
 * table as PDTA_SparseTable, PDTA_Remap (not NOREMAP) and no PDTA_Screen (0x3faa); DTM_PROCLAYOUT; undo point,
 * the pattern cleared, the top left 16 x 16 of PDTA_BitMap (the picture's own colour numbers) blitted over it:
 * the planes the pattern has (0x4094) */
static void wbp4_take(APTR name, ULONG src)
{
    struct Screen *scr = _screen(wbp4_o_edit);
    int sd = (int)GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH), n, j;
    Object *dto;
    struct BitMapHeader *bmh = NULL;
    struct BitMap *bm = NULL;
    if (sd > WBP4_MAXD) sd = WBP4_MAXD;
    n = 1 << sd;
    for (j = 0; j < 8; j++) wbp4_sparse[j] = (UBYTE)wbp4_pen_of(j, sd);
    dto = NewDTObject(name, DTA_SourceType, src, DTA_GroupID, GID_PICTURE, PDTA_NumSparse, n < 8 ? n : 8,
                      PDTA_SparseTable, (ULONG)wbp4_sparse, PDTA_Remap, TRUE, TAG_DONE);
    if (!dto) {
        wbp4_error(src == DTST_CLIPBOARD ? 8 : 9, NULL, NULL);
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
                wbp4_set(np, wbp4_d, x, y, (int)ReadPixel(&rp, x, y) & ((1 << wbp4_d) - 1));
        wbp4_put(np, 1);
    } else
        wbp4_error(src == DTST_CLIPBOARD ? 8 : 9, NULL, NULL);      /* the editor says 7 here: bug 4 */
    DisposeDTObject(dto);
}

HOOK(wbp4_load_func)                      /* Edit > Load Image... (0x3e52, command 16) */
{
    char path[WBP4_NAME];
    BPTR l;
    (void)h; (void)o; (void)args;
    if (!DataTypesBase) { wbp4_error(6, NULL, NULL); return 0; }
    if (!wbp4_ask(18030, "Select Image to Open", wbp4_imgpath, path)) return 0;
    if (!(l = Lock((STRPTR)path, ACCESS_READ))) { wbp4_fault(path, IoErr()); return 0; }   /* bug 2 */
    if (!NameFromLock(l, (STRPTR)path, sizeof(path))) {
        LONG e = IoErr();
        UnLock(l);
        wbp4_fault(path, e);
        return 0;
    }
    UnLock(l);
    snprintf(wbp4_imgpath, sizeof(wbp4_imgpath), "%s", path);
    wbp4_take((APTR)path, DTST_FILE);
    return 0;
}
HOOKDEF(wbp4_load_hook, wbp4_load_func);

HOOK(wbp4_paste_func)                     /* Edit > Paste (command 13): clipboard unit 0 (CLIPUNIT) */
{
    (void)h; (void)o; (void)args;
    if (!DataTypesBase) { wbp4_error(6, NULL, NULL); return 0; }
    wbp4_take((APTR)0, DTST_CLIPBOARD);
    return 0;
}
HOOKDEF(wbp4_paste_hook, wbp4_paste_func);

/* Edit > Copy (0x3c1e): a 16 x 16 picture of the Workbench's depth (2^depth colours, the window screen's), the
 * pattern's pens in it, to the clipboard (DTM_COPY); 0 = done */
static int wbp4_copy(void)
{
    struct Screen *scr = _screen(wbp4_o_edit);
    int d = wbp4_d, n = 1 << d, x, y, i, rc = 7;
    struct BitMap *bm;
    Object *dto;
    struct BitMapHeader *bmh = NULL;
    struct ColorRegister *cr = NULL;
    ULONG *cregs = NULL;
    if (!DataTypesBase) { wbp4_error(6, NULL, NULL); return 6; }
    if (!(bm = AllocBitMap(16, 16, d, BMF_CLEAR, NULL))) { wbp4_error(7, NULL, NULL); return 7; }
    if (!(dto = NewDTObject((APTR)"WBPattern_Prefs", DTA_SourceType, DTST_RAM, DTA_GroupID, GID_PICTURE,
                            PDTA_NumColors, n, PDTA_BitMap, (ULONG)bm, PDTA_ModeID, 0, TAG_DONE))) {
        FreeBitMap(bm);
        wbp4_error(7, NULL, NULL);
        return 7;
    }
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_ColorRegisters, (ULONG)&cr, PDTA_CRegs, (ULONG)&cregs,
                   TAG_DONE) == 3 && bmh && cr && cregs) {
        struct RastPort rp;
        const unsigned char *s = wbp4_pat[wbp4_cur];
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
    if (rc) wbp4_error(rc, NULL, NULL);
    return rc;
}

HOOK(wbp4_copy_func)
{
    (void)h; (void)o; (void)args;
    wbp4_copy();
    return 0;
}
HOOKDEF(wbp4_copy_hook, wbp4_copy_func);

HOOK(wbp4_cut_func)                       /* Edit > Cut (0x3e00): Copy, then Erase */
{
    (void)h; (void)o; (void)args;
    if (!wbp4_copy()) wbp4_fill(0);
    return 0;
}
HOOKDEF(wbp4_cut_hook, wbp4_cut_func);

/* a frame with its title, as the editor's (0x28ec: a bevel box, the text in its top line) */
static Object *wbp4_frame(LONG id, const char *def, Object *child)
{
    return VGroup, GroupFrameT(WBP4_TR(id, def)), Child, child, End;
}

static Object *wbp4_title(LONG id, const char *def)   /* the centred texts over the boxes (0x235a) */
{
    return TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, (ULONG)WBP4_TR(id, def), End;
}

/* the page's value of a placement differs from what was last read or written */
static int wbp4_pending(Page *p)
{
    (void)p;
    return memcmp(wbp4_hdr, wbp4_shdr, sizeof(wbp4_hdr)) || memcmp(wbp4_pat, wbp4_spat, sizeof(wbp4_pat)) ||
           memcmp(wbp4_pic, wbp4_spic, sizeof(wbp4_pic)) || memcmp(wbp4_type, wbp4_stype, sizeof(wbp4_type));
}

static void wbp4_settle(void)
{
    memcpy(wbp4_shdr, wbp4_hdr, sizeof(wbp4_hdr));
    memcpy(wbp4_spat, wbp4_pat, sizeof(wbp4_pat));
    memcpy(wbp4_spic, wbp4_pic, sizeof(wbp4_pic));
    memcpy(wbp4_stype, wbp4_type, sizeof(wbp4_type));
}

/* the window (0x2044, gadgets D+0x2ec..0x424): 632 x 191 inner. Left: Background (Placement, Type, Select
 * Picture... and the file's name), Quality (Dithering, Color), Control (Test); right: Pattern Editor (Preview,
 * Presets, Sketch = the editor, the palette, Clear and Undo); Save, Use, Cancel below */
static Object *wbp4_page(Page *p)
{
    static const LONG mid[6] = { 9, 10, 11, 12, 13, 18029 };
    static const char *const mdef[6] = { "X\0Cut", "C\0Copy", "V\0Paste", " \0Erase", "Z\0Undo", "J\0Load Image..." };
    static struct Hook *const mhook[6] = { &wbp4_cut_hook, &wbp4_copy_hook, &wbp4_paste_hook, &wbp4_erase_hook,
                                           &wbp4_undo_hook, &wbp4_load_hook };
    static const int mpos[6] = { 0, 1, 2, 4, 6, 8 };
    struct Screen *s;
    Object *g, *pre = NULL, *left, *edgrp;
    int i;
    wbp4_pg = p;
    p->pending = wbp4_pending;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 38);   /* (0x1cc: 38) */
    p->wintitle = WBP4_TR(18000, "WBPattern Preferences");
    if (!wbp4_tr_done) {
        wbp4_trl(wbp4_place_lab, wbp4_place_id);
        wbp4_trl(wbp4_type_lab, wbp4_type_id);
        wbp4_trl(wbp4_dith_lab, wbp4_dith_id);
        wbp4_trl(wbp4_col_lab, wbp4_col_id);
        wbp4_tr_done = 1;
    }
    /* the Workbench screen: its depth (0x1eac, at most 8), the palette's colours 4-7 = its last four pens */
    wbp4_d = 3;
    wbp4_havecol = 0;
    if ((s = LockPubScreen(NULL)) != NULL) {
        wbp4_d = (int)GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH);
        if (wbp4_d > WBP4_MAXD) wbp4_d = WBP4_MAXD;
        if (wbp4_d > 3) {
            for (i = 0; i < 8; i++)
                GetRGB32(s->ViewPort.ColorMap, (ULONG)wbp4_pen_of(i, wbp4_d), 1, &wbp4_rgb[3 * i]);
            wbp4_havecol = 1;
        }
        UnlockPubScreen(NULL, s);
    }
    if (wbp4_d < 1) wbp4_d = 1;
    wbp4_presets = (u8 *)wbp_art_h1;          /* UniPrefs' own presets (wbpattern_art.h), nothing read from the editor */

    /* Edit menu (D+0x1e4): Cut, Copy, Paste, -, Erase, -, Undo, -, Load Image..., then UniPrefs' own three */
    for (i = 0; i < 9; i++) { p->edit[i].label = (const char *)NM_BARLABEL; p->edit[i].key = NULL; p->edit[i].hook = NULL; }
    for (i = 0; i < 6; i++) {
        p->edit[mpos[i]].label = cat_menu(wbp4_catalog(mid[i]), mid[i], mdef[i], &wbp4_mkey[i][0]);
        p->edit[mpos[i]].key = wbp4_mkey[i][0] && wbp4_mkey[i][0] != ' ' ? wbp4_mkey[i] : NULL;
        p->edit[mpos[i]].hook = mhook[i];
    }

    wbp4_o_place = CycleObject, MUIA_Cycle_Entries, wbp4_place_lab, MUIA_CycleChain, 1, End;
    wbp4_o_type = CycleObject, MUIA_Cycle_Entries, wbp4_type_lab, MUIA_CycleChain, 1, End;
    wbp4_o_dith = CycleObject, MUIA_Cycle_Entries, wbp4_dith_lab, MUIA_CycleChain, 1, End;
    wbp4_o_col = CycleObject, MUIA_Cycle_Entries, wbp4_col_lab, MUIA_CycleChain, 1, End;
    wbp4_o_select = SimpleButton(WBP4_TR(18022, "Select Picture..."));
    wbp4_o_name = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    wbp4_o_test = SimpleButton(WBP4_TR(18013, "Test"));
    wbp4_o_clear = SimpleButton(WBP4_TR(18014, "Clear"));
    wbp4_o_undo = SimpleButton(WBP4_TR(18015, "Undo"));
    wbp4_o_edit = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, KD, PXA_Cell, 6, PXA_Tool, PXT_DOTS,
                             PXA_Pen, wbp4_index_of(wbp4_pen, wbp4_d), PXA_Colors, (ULONG)(wbp4_havecol ? wbp4_rgb : NULL),
                             MUIA_Frame, MUIV_Frame_Button, TAG_DONE);
    wbp4_o_prev = pixels_new(PXA_Width, 64, PXA_Height, 48, PXA_Depth, KD, PXA_Preview, 1, PXA_Cell, 1,
                             PXA_Colors, (ULONG)(wbp4_havecol ? wbp4_rgb : NULL), TextFrame, TAG_DONE);
    wbp4_o_strip = pixels_new(PXA_Width, 8, PXA_Height, 1, PXA_Depth, KD, PXA_Preview, 3,
                              PXA_Pen, wbp4_index_of(wbp4_pen, wbp4_d),
                              PXA_Colors, (ULONG)(wbp4_havecol ? wbp4_rgb : NULL), TextFrame, TAG_DONE);
    if (wbp4_presets) {
        pre = ColGroup(4), MUIA_Group_Spacing, 0, GroupFrame, End;
        for (i = 0; i < 8; i++) {
            unsigned char t[64];
            char hex[129];
            wbp3_preset(wbp4_presets, i, t);
            wbp3_hex(t, 64, hex);
            wbp4_o_preset[i] = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, 2, PXA_Preview, 1, PXA_Cell, 1,
                                          PXA_Data, (ULONG)hex, MUIA_InputMode, MUIV_InputMode_RelVerify, TAG_DONE);
            if (pre && wbp4_o_preset[i]) {
                DoMethod(wbp4_o_preset[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                         (ULONG)&wbp4_preset_hook, i);
                DoMethod(pre, OM_ADDMEMBER, (ULONG)wbp4_o_preset[i]);
            }
        }
    }
    left = VGroup,
        Child, wbp4_frame(18009, "Background", ColGroup(2),
            Child, Label1(WBP4_TR(18024, "Placement:")), Child, wbp4_o_place,
            Child, Label1(WBP4_TR(18025, "Type:")), Child, wbp4_o_type,
            Child, HSpace(0), Child, HGroup, Child, wbp4_o_select, Child, wbp4_o_name, End,
            End),
        Child, wbp4_frame(18031, "Quality", ColGroup(2),
            Child, Label1(WBP4_TR(18032, "Dithering:")), Child, wbp4_o_dith,
            Child, Label1(WBP4_TR(18036, "Color:")), Child, wbp4_o_col,
            End),
        Child, wbp4_frame(18041, "Control", HGroup, Child, HSpace(0), Child, wbp4_o_test, Child, HSpace(0), End),
        Child, VSpace(0),
        End;
    edgrp = HGroup,
        Child, VGroup,
            Child, wbp4_title(18016, "Preview"),
            Child, HGroup, Child, HSpace(0), Child, wbp4_o_prev, Child, HSpace(0), End,
            Child, wbp4_title(18017, "Presets"),
            Child, pre ? (Object *)HGroup, Child, HSpace(0), Child, pre, Child, HSpace(0), End : HVSpace,
            Child, VSpace(0),
            End,
        Child, VGroup, Child, wbp4_title(18018, "Sketch"), Child, wbp4_o_edit, Child, VSpace(0), End,
        Child, VGroup, Child, VSpace(0), Child, wbp4_o_strip, Child, VSpace(0), End,
        End;
    g = HGroup,
        Child, left,
        Child, wbp4_frame(18040, "Pattern Editor", VGroup,
            Child, edgrp,
            Child, HGroup, Child, HSpace(0), Child, wbp4_o_clear, Child, wbp4_o_undo, End,
            End),
        End;
    if (!g) return NULL;
    DoMethod(wbp4_o_place, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp4_place_hook, MUIV_TriggerValue);
    DoMethod(wbp4_o_type, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp4_type_hook, MUIV_TriggerValue);
    DoMethod(wbp4_o_dith, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp4_dith_hook, MUIV_TriggerValue);
    DoMethod(wbp4_o_col, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp4_col_hook, MUIV_TriggerValue);
    DoMethod(wbp4_o_select, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp4_select_hook);
    DoMethod(wbp4_o_test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&wbp4_test_hook);
    DoMethod(wbp4_o_undo, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&wbp4_undo_hook);
    DoMethod(wbp4_o_clear, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp4_clear_hook);
    DoMethod(wbp4_o_edit, MUIM_Notify, PXA_Changed, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp4_draw_hook);
    DoMethod(wbp4_o_strip, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp4_pen_hook, MUIV_TriggerValue);
    return g;
}

/* a file read (start-up, Open..., Reset To Defaults, Last Saved, Restore): each PTRN chunk into its placement
 * (0x4132): the header as read, then the pattern (planes as the chunk holds them, whatever wbp_DataLength says)
 * or the name (wbp_DataLength bytes, at most 299). A placement the file has not keeps what it had (the editor
 * reads into its current settings). The placement shown and the palette's pen stay */
static void wbp4_after(Page *p)
{
    int i;
    for (i = 0; i < WBP4_N; i++) {
        u32 n = 0;
        u8 *d = pf_find(&p->st.pf, &wbp4_ch[i], &n);
        if (!d || n < 24) continue;
        memcpy(wbp4_hdr[i], d, 24);
        wbp4_type[i] = d[19] & 1;
        if (wbp4_type[i]) {
            wbp4_from_file(d + 24, n - 24, (signed char)d[21], wbp4_d, wbp4_pat[i]);
            memcpy(wbp4_last[i], wbp4_pat[i], WBP4_PAT);
        } else {
            u32 l = ((u32)d[22] << 8) | d[23];
            if (l > n - 24) l = n - 24;
            if (l > WBP4_NAME - 1) l = WBP4_NAME - 1;
            memcpy(wbp4_pic[i], d + 24, l);
            wbp4_pic[i][l] = 0;
        }
    }
    wbp4_settle();
    if (!wbp4_started) {                  /* 0x1e92, 0x1ed2: placement Workbench, pen 1 */
        wbp4_started = 1;
        wbp4_cur = 0;
        wbp4_pen = 1;
    }
    set(wbp4_o_strip, PXA_Pen, wbp4_index_of(wbp4_pen, wbp4_d));
    set(wbp4_o_edit, PXA_Pen, wbp4_index_of(wbp4_pen, wbp4_d));
    wbp4_show();
    if (wbp4_retest && p->tested) {       /* after a Test: written to ENV: again, once (0x33be) */
        wbp4_retest = 0;
        page_test(p);
    }
}

/* Save, Use, Test: every placement as the writer puts it (0x434e): wbp_Which; a pattern: d planes (d = the
 * Workbench's depth, at most the window screen's, at most 8: 0x435e), wbp_Depth d or 0, wbp_Revision 0; a
 * picture: its name, the rest of the header as it is */
static int wbp4_before(Page *p)
{
    int i, d = wbp4_d;
    if (wbp4_o_edit && muiRenderInfo(wbp4_o_edit)) {
        int sd = (int)GetBitMapAttr(_screen(wbp4_o_edit)->RastPort.BitMap, BMA_DEPTH);
        if (sd < d) d = sd;
    }
    if (d > WBP4_MAXD) d = WBP4_MAXD;
    for (i = 0; i < WBP4_N; i++) {
        unsigned char c[24 + WBP4_PAT + WBP4_NAME];
        u32 len, on = 0;
        u8 *old;
        memcpy(c, wbp4_hdr[i], 24);
        c[16] = 0;
        c[17] = (unsigned char)i;
        c[19] = (unsigned char)((c[19] & ~1) | wbp4_type[i]);
        if (wbp4_type[i]) {
            c[21] = (unsigned char)wbp4_to_file(wbp4_pat[i], d, c + 24);
            c[20] = 0;
            len = (u32)d * WBP4_PLANE;
        } else {
            len = (u32)strlen(wbp4_pic[i]);
            memcpy(c + 24, wbp4_pic[i], len);
        }
        c[22] = (unsigned char)(len >> 8);
        c[23] = (unsigned char)len;
        memcpy(wbp4_hdr[i], c, 24);
        old = pf_find(&p->st.pf, &wbp4_ch[i], &on);
        if (!old || on != 24 + len || memcmp(old, c, 24 + len)) {
            u8 *w = pf_resize(&p->st.pf, &wbp4_ch[i], 24 + len);
            if (!w) return 0;
            memcpy(w, c, 24 + len);
            p->st.changed = 1;
        }
    }
    wbp4_settle();
    return 1;
}

static void wbp4_exit(void)
{
    int i;
    wbp4_presets = NULL;
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    wbp4_o_place = wbp4_o_type = wbp4_o_select = wbp4_o_name = wbp4_o_test = wbp4_o_prev = wbp4_o_edit = NULL;
    wbp4_o_dith = wbp4_o_col = wbp4_o_strip = wbp4_o_undo = wbp4_o_clear = NULL;
    for (i = 0; i < 8; i++) wbp4_o_preset[i] = NULL;
    memset(wbp4_hdr, 0, sizeof(wbp4_hdr));
    memset(wbp4_pat, 0, sizeof(wbp4_pat));
    memset(wbp4_last, 0, sizeof(wbp4_last));
    memset(wbp4_und, 0, sizeof(wbp4_und));
    memset(wbp4_pic, 0, sizeof(wbp4_pic));
    for (i = 0; i < WBP4_N; i++) { wbp4_type[i] = 1; wbp4_hdr[i][17] = (unsigned char)i; wbp4_hdr[i][19] = 1; }
    wbp4_settle();
    wbp4_started = wbp4_retest = 0;
    wbp4_cat = wbp4_cat3x = -1;
    wbp4_pg = NULL;
}
#endif /* AP_NO_GUI */

/* the PTRN reader: the 24-byte header into a stack buffer first, fewer bytes = error 4, nothing taken
 * (3.0 0x41c6, 3.1 0x41b2, 3.1.4 0x4172, 3.2.3 0x4a2c) */
AP_CHUNK_MIN(wbp_check, 24, -1)

static const Module mod = {
    .name = "WBPattern_OS314", .title = "WBPattern", .version = "0.4", .kind = MK_IFF,
    /* every file read is made what 45.7 writes back (wbp4_normalise); PRHD's content is not checked (0x1afc), SetProtection on every file
     * written (0x1bee) */
    .mflags = MF_VARCHUNKS | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD, .xflags = XF_OS3X_READER, .check_chunk = wbp_check, .after_load = wbp4_normalise,
    .cat_load = 18005, .cat_save = 18006, .txt_load = "Load Backdrop Pattern", .txt_save = "Save Backdrop Pattern",
    .file = "WBPattern.prefs",                                              /* 45.7's name (0x748, 0x796) */
    .editor = "SYS:Prefs/WBPattern",
    .chunks = wbp4_ch, .nchunks = SIZEOF(wbp4_ch), .keys = wbp4_keys, .nkeys = SIZEOF(wbp4_keys), .init = wbp4_init,
    .categories = AP_CATEGORY_OS314,      /* an editor of AmigaOS 3.1.4: that category only */
    .page = PAGE(wbp4_page), .wintitle = "WBPattern Preferences", .after = AFTER(wbp4_after),
    .before_write = BEFORE(wbp4_before), .exit = EXIT(wbp4_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 WBPattern 45.7",
           "Backdrops of the Workbench window, the other windows and the screen: a picture or a 16x16 pattern of up to 8 planes, and the picture quality (WBPattern.prefs), as the AmigaOS 3.1.4 editor.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, WBPattern_OS314, "0.4 (28.11.2026)")
