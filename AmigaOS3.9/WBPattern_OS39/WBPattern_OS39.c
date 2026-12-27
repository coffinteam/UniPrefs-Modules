/* WBPattern_OS39 - wbpattern.prefs as AmigaOS 3.9 Prefs/WBPattern 45.1 (14.11.2000) edits it: the backdrop of
 * the Workbench window, the other windows and the screen, each a picture file or a 16 x 16 pattern of up to 3
 * planes, and for a picture its dither and colour quality, for the Workbench's picture its layout.
 *
 * Every fact is from the disassembly of the 45.1 load file; offsets are in its code hunk 0, D+x in its data
 * hunk 1 (docs/wbpattern-os39-spec-2026-11-24.md). 45.1 is the 3.5 editor (44.16) with one more chooser,
 * Layout (wbp_Flags bits 12-13, gadget 51), and the pattern depth D starting at 3 (D+0xe52) instead of 0;
 * its pure code is that of WBPattern_OS35 (common/wbpattern_os35.h). Its window is a ReAction resource
 * (D+0x1350): Placement, Type, Picture Name, Dither Quality, Color Quality, Layout and Test on the left, the
 * sketch and 8 presets in the middle, the preview, the palette and 11 tool buttons on the right. Its bugs and
 * what is done instead: the spec, section 8.
 *
 * The file: FORM PREF, PRHD (6 zero bytes), then one PTRN chunk per placement (wbp_Which 0 Workbench, 1
 * Windows, 2 Screen), always all three in that order (0x346e): the 24-byte struct WBPatternPrefs, then
 * wbp_DataLength bytes: the picture name (no NUL) when bit 0 of wbp_Flags is clear, else the pattern, D
 * planes of 32 bytes (D = 3, or the Workbench's depth when the window is open on one of 1 or 2 planes).
 *
 * The page keeps the headers, patterns and names itself and puts them into the file as the writer does,
 * before Save, Use and Test.
 */
#include "kit.h"
#include "wbpattern_os35.h"
#include "wbpattern_art.h"

/* one PTRN chunk a placement, told apart by wbp_Which (offset 16) */
static const PChunkSel wbp39_ch[WBP35_N] = {
    { PF_ID('P','T','R','N'), 24, 16, 2, 0 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 1 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 2 },
};

static const char *const wbp39_type_names[] = { "Picture", "Pattern", NULL };
/* wbp_Flags bits 8-9 (dither) and 10-11 (colour): the choosers write 1-3 (tables D+0xf0a, D+0xf10) */
static const char *const wbp39_q_names[] = { "Default", "Poor", "Good", "Best", NULL };
/* wbp_Flags bits 12-13 (layout): the chooser writes 0-3 (table D+0xf16: 0, 0x1000, 0x2000, 0x3000) */
static const char *const wbp39_layout_names[] = { "Tile", "Center", "Scale", "ScaleWell", NULL };

/* the fields the editor sets; every other byte of the header is written back as read (0x35f8, 0x3218).
 * Pattern before Picture: they share the bytes after the header */
#define WBP39_PLACE(c, P) \
    { .name = P ".Type", .label = P ": type", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, .mask = 0x0001, \
      .names = wbp39_type_names, .min = NOR, .help = "wbp_Flags bit 0 (WBPF_PATTERN)" }, \
    { .name = P ".Pattern", .label = P ": pattern", .type = KT_BYTES, .chunk = c, .off = 24, .size = 0, \
      .count = 2, .min = NOR, .help = "16x16 pattern, planes in hex (Type=Pattern)" }, \
    { .name = P ".Picture", .label = P ": picture", .type = KT_VSTR, .chunk = c, .off = 24, .size = WBP35_NAME - 1, \
      .count = 2, .min = NOR, .help = "Picture file (Type=Picture)" }, \
    { .name = P ".DitherQuality", .label = P ": dither quality", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, \
      .mask = 0x0300, .names = wbp39_q_names, .min = NOR, .help = "wbp_Flags bits 8-9" }, \
    { .name = P ".ColorQuality", .label = P ": color quality", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, \
      .mask = 0x0C00, .names = wbp39_q_names, .min = NOR, .help = "wbp_Flags bits 10-11" }, \
    { .name = P ".Layout", .label = P ": layout", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, \
      .mask = 0x3000, .names = wbp39_layout_names, .min = NOR, .help = "wbp_Flags bits 12-13" }, \
    { .name = P ".Depth", .label = P ": pattern planes", .type = KT_INT, .chunk = c, .off = 21, .size = 1, \
      .flags = KF_SIGNED, .min = 0, .max = 3, .help = "wbp_Depth: planes of the pattern, 0 = all clear" }

static const Key wbp39_keys[] = {
    WBP39_PLACE(0, "Workbench"), WBP39_PLACE(1, "Windows"), WBP39_PLACE(2, "Screen"),
};

/* the planes of a pattern outside the window (the CLI, every file read): D+0xe52 starts at 3 and only the
 * window changes it (0x396c) */
#define WBP39_D0 3

/* a new file: the defaults (D+0x1f8, 0x37f6, 0x38ea: wbp_Which, wbp_Flags WBPF_PATTERN, every pattern clear)
 * as the writer puts them: 3 planes of 0, wbp_Depth 0, wbp_DataLength 96 */
static void wbp39_init(PFile *pf)
{
    int i, d = WBP39_D0;
    for (i = 0; i < WBP35_N; i++) {
        unsigned char c[24 + WBP35_NAME];
        unsigned long n = wbp35_chunk(NULL, 0, i, d, c);
        u8 *w = pf_resize(pf, &wbp39_ch[i], (u32)n);
        if (w) memcpy(w, c, n);
    }
}

/* the last PTRN chunk of the file with wbp_Which w (the reader puts each into slot wbp_Which, 0x35e6: a later
 * one replaces an earlier one) */
#define WBP39_BE4(p) ((u32)(p)[0] << 24 | (u32)(p)[1] << 16 | (u32)(p)[2] << 8 | (u32)(p)[3])
static u8 *wbp39_last(PFile *pf, int w, u32 *size)
{
    u32 o = 12, n;
    u8 *found = NULL;
    while (pf->data && o + 8 <= pf->len) {
        n = WBP39_BE4(pf->data + o + 4);
        if (o + 8 + n > pf->len) break;
        if (WBP39_BE4(pf->data + o) == PF_ID('P','T','R','N') && n >= 24 &&
            (pf->data[o + 24] << 8 | pf->data[o + 25]) == w) {
            found = pf->data + o + 8;
            *size = n;
        }
        o += 8 + n + (n & 1);
    }
    return found;
}

/* every file read, page and CLI (FROM ... USE, SAVE): what 45.1 writes after reading it without its window
 * (D = 3, palette entries as read): each placement read into its slot (0x35a8), all three written back
 * (0x346e); a placement the file has not: the defaults. The page then applies its own D (wbp39_after) */
static void wbp39_normalise(PFile *pf)
{
    int i, d = WBP39_D0;
    unsigned char c[WBP35_N][24 + WBP35_NAME];
    unsigned long n[WBP35_N];
    for (i = 0; i < WBP35_N; i++) {
        u32 sz = 0;
        u8 *old = wbp39_last(pf, i, &sz);
        n[i] = wbp35_chunk(old, old ? sz : 0, i, d, c[i]);
    }
    for (i = 0; i < WBP35_N; i++) {
        u32 on = 0;
        u8 *old = pf_find(pf, &wbp39_ch[i], &on), *w;
        if (old && on == n[i] && !memcmp(old, c[i], n[i])) continue;
        if ((w = pf_resize(pf, &wbp39_ch[i], (u32)n[i])) != NULL) memcpy(w, c[i], n[i]);
    }
}

#ifndef AP_NO_GUI
#include <datatypes/pictureclass.h>
#include <dos/dosasl.h>
#include <libraries/gadtools.h>

#define CATALOG "Sys/prefs.catalog"     /* the editor's, by its own numbers (table 0x59a0) */

struct Library *DataTypesBase;

static Page *wbp39_pg;
static Object *wbp39_o_place, *wbp39_o_type, *wbp39_o_name, *wbp39_o_namebtn, *wbp39_o_dith, *wbp39_o_col,
              *wbp39_o_lay, *wbp39_o_test, *wbp39_o_prev, *wbp39_o_edit, *wbp39_o_pal, *wbp39_o_preset[8], *wbp39_o_tool[11];
/* the settings (EdData = bss+0x566): headers as read, patterns (palette entries, 3 planes), names, types */
static unsigned char wbp39_hdr[WBP35_N][24] = { { [19] = 1 }, { [17] = 1, [19] = 1 }, { [17] = 2, [19] = 1 } };
static unsigned char wbp39_pat[WBP35_N][WBP35_PAT];
static char wbp39_pic[WBP35_N][WBP35_NAME];
static int wbp39_type[WBP35_N] = { 1, 1, 1 };
/* the same after the last read or write: what is not written yet differs */
static unsigned char wbp39_shdr[WBP35_N][24], wbp39_spat[WBP35_N][WBP35_PAT];
static char wbp39_spic[WBP35_N][WBP35_NAME];
static int wbp39_stype[WBP35_N];
/* the sketch's one undo and one redo image (methods 0x580002, 0x580003), dropped whenever the window shows
 * another pattern (0x24a8) */
static unsigned char wbp39_und[WBP35_PAT], wbp39_red[WBP35_PAT];
static int wbp39_hasund, wbp39_hasred;
static int wbp39_cur, wbp39_pen = 1, wbp39_tool = 1, wbp39_started, wbp39_tr_done, wbp39_d = 3, wbp39_havecol;
static ULONG wbp39_rgb[8 * 3];
static u8 *wbp39_h3;                                /* the editor's chip data: presets and tool images */
static struct FileRequester *wbp39_fr;              /* one requester for the session (0xde2, 0xe46) */
static char wbp39_hexbuf[2 * WBP35_PAT + 1];
static char wbp39_mkey[7][2];

static const char *wbp39_place_lab[] = { "Workbench", "Windows", "Screen", NULL };
static const LONG wbp39_place_id[] = { 18010, 18011, 18016, 0 };
static const char *wbp39_type_lab[] = { "Picture", "Pattern", NULL };
static const LONG wbp39_type_id[] = { 18023, 18024, 0 };
static const char *wbp39_dith_lab[] = { "Poor", "Good", "Best", NULL };
static const LONG wbp39_dith_id[] = { 18029, 18030, 18031, 0 };
static const char *wbp39_col_lab[] = { "Poor", "Good", "Best", NULL };
static const LONG wbp39_col_id[] = { 18033, 18034, 18035, 0 };
static const char *wbp39_lay_lab[] = { "Tile", "Center", "Scale", "Scale well", NULL };
static const LONG wbp39_lay_id[] = { 18037, 18038, 18039, 18040, 0 };

/* the tool buttons, gadgets 33-43 (D+0x2428..0x2878): their images (chip hunk 2, struct Image D+0x11b0..0x1278,
 * set at 0x3a5a), the sketch's mode (0x27a2) or -1 Undo, -2 Clear, -3 Redo; first row 33-38, second 39-43 */
static const struct { unsigned short off, planes; signed char mode; } wbp39_tools[11] = {
    { 0x200, 1, PXT_DOTS }, { 0x260, 1, PXT_RECT }, { 0x2c0, 1, PXT_OVAL }, { 0x320, 1, PXT_LINE },
    { 0x380, 2, -1 }, { 0x400, 2, -2 },
    { 0x220, 2, PXT_FREE }, { 0x280, 2, PXT_FRECT }, { 0x2e0, 2, PXT_FOVAL }, { 0x340, 2, PXT_FILL },
    { 0x3c0, 2, -3 },
};
static const char *const wbp39_tool_txt[11] = { ".", "[]", "()", "/", "U", "C", "~", "#", "@", "F", "R" };

/* the palette entry e's screen pen (table bss+0x1e1a, 0x39a2): 0-3, then 248 + e, i.e. the screen's last four */
static int wbp39_pen_of(int e, int sd)
{
    if (sd > 8) sd = 8;
    return e < 4 ? e : (1 << sd) - 8 + e;
}

/* the pattern shown and its gadgets (0x24a8): a pattern ghosts the name and the quality choosers, a picture
 * the sketch, the palette, the presets and the tools; Layout is enabled only for the Workbench's picture
 * (0x2632); the preview shows the pattern, a picture an empty box; the sketch gets the placement's pattern,
 * its undo and redo are dropped */
static void wbp39_ghost_undo(void)
{
    int pat = wbp39_type[wbp39_cur], un = pat && wbp39_hasund, re = pat && wbp39_hasred;
    if (wbp39_o_tool[4]) set(wbp39_o_tool[4], MUIA_Disabled, !un);
    if (wbp39_o_tool[10]) set(wbp39_o_tool[10], MUIA_Disabled, !re);
    if (wbp39_pg) {                       /* menu 705, 706 */
        if (wbp39_pg->edit_obj[6]) set(wbp39_pg->edit_obj[6], MUIA_Menuitem_Enabled, un);
        if (wbp39_pg->edit_obj[7]) set(wbp39_pg->edit_obj[7], MUIA_Menuitem_Enabled, re);
    }
}

static void wbp39_hex(const unsigned char *b, int n, char *out)
{
    static const char dig[] = "0123456789ABCDEF";
    int k;
    for (k = 0; k < n; k++) { out[2 * k] = dig[b[k] >> 4]; out[2 * k + 1] = dig[b[k] & 15]; }
    out[2 * n] = 0;
}

static void wbp39_shown(void)
{
    wbp39_hex(wbp39_pat[wbp39_cur], wbp39_d * WBP35_PLANE, wbp39_hexbuf);
    set(wbp39_o_edit, PXA_Data, (ULONG)wbp39_hexbuf);
    set(wbp39_o_prev, PXA_Data, (ULONG)(wbp39_type[wbp39_cur] ? wbp39_hexbuf : ""));
    wbp39_ghost_undo();
}

static void wbp39_show(void)
{
    int i = wbp39_cur, pat = wbp39_type[i], k, q;
    nnset(wbp39_o_type, MUIA_Cycle_Active, pat);
    nnset(wbp39_o_name, MUIA_String_Contents, (ULONG)wbp39_pic[i]);
    set(wbp39_o_name, MUIA_Disabled, pat);
    set(wbp39_o_namebtn, MUIA_Disabled, pat);
    /* the choosers (0x2268, 0x22be): 0x100 Poor, 0x300 Best, anything else Good */
    q = wbp39_hdr[i][18] & 3;
    nnset(wbp39_o_dith, MUIA_Cycle_Active, q == 1 ? 0 : q == 3 ? 2 : 1);
    q = (wbp39_hdr[i][18] >> 2) & 3;
    nnset(wbp39_o_col, MUIA_Cycle_Active, q == 1 ? 0 : q == 3 ? 2 : 1);
    set(wbp39_o_dith, MUIA_Disabled, pat);
    set(wbp39_o_col, MUIA_Disabled, pat);
    /* Layout (0x2632, 0x2314): bits 12-13 for a picture, Tile shown for a pattern; ghosted unless the
     * Workbench's picture */
    nnset(wbp39_o_lay, MUIA_Cycle_Active, pat ? 0 : (wbp39_hdr[i][18] >> 4) & 3);
    set(wbp39_o_lay, MUIA_Disabled, i != 0 || pat);
    set(wbp39_o_edit, MUIA_Disabled, !pat);
    set(wbp39_o_pal, MUIA_Disabled, !pat);
    for (k = 0; k < 8; k++) if (wbp39_o_preset[k]) set(wbp39_o_preset[k], MUIA_Disabled, !pat);
    for (k = 0; k < 11; k++)              /* the list D+0xf1e: every tool but Undo and Redo */
        if (wbp39_o_tool[k] && k != 4 && k != 10) set(wbp39_o_tool[k], MUIA_Disabled, !pat);
    if (wbp39_pg) {                       /* menus 701-704, 707 (D+0xf66) */
        static const int it[5] = { 0, 1, 2, 4, 9 };
        for (k = 0; k < 5; k++)
            if (wbp39_pg->edit_obj[it[k]]) set(wbp39_pg->edit_obj[it[k]], MUIA_Menuitem_Enabled, pat);
    }
    wbp39_hasund = wbp39_hasred = 0;
    wbp39_shown();
}

/* a change by the sketch's own methods: the undo image is the pattern before it, no redo */
static void wbp39_change(const unsigned char *n)
{
    memcpy(wbp39_und, wbp39_pat[wbp39_cur], WBP35_PAT);
    wbp39_hasund = 1;
    wbp39_hasred = 0;
    memcpy(wbp39_pat[wbp39_cur], n, WBP35_PAT);
    wbp39_shown();
}

static void wbp39_fill(int e)             /* method 0x580001: SetRast with the pen */
{
    unsigned char n[WBP35_PAT];
    int x, y;
    memset(n, 0, sizeof(n));
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) wbp35_set(n, x, y, e);
    wbp39_change(n);
}

/* a new pattern from outside the sketch (preset, picture): the window shows it again (0x24a8) */
static void wbp39_put(const unsigned char *n)
{
    memcpy(wbp39_pat[wbp39_cur], n, WBP35_PAT);
    wbp35_clip(wbp39_pat[wbp39_cur], wbp39_d);
    wbp39_show();
}

HOOK(wbp39_place_func)                    /* gadget 8 Placement (0x2ee8) */
{
    (void)h; (void)o;
    wbp39_cur = (int)args[0];
    wbp39_show();
    return 0;
}
HOOKDEF(wbp39_place_hook, wbp39_place_func);

HOOK(wbp39_type_func)                     /* gadget 10 Type (0x2f12): wbp_Flags bit 0 of the placement shown */
{
    (void)h; (void)o;
    wbp39_type[wbp39_cur] = args[0] ? 1 : 0;
    wbp39_hdr[wbp39_cur][19] = (unsigned char)((wbp39_hdr[wbp39_cur][19] & ~1) | wbp39_type[wbp39_cur]);
    wbp39_show();
    return 0;
}
HOOKDEF(wbp39_type_hook, wbp39_type_func);

HOOK(wbp39_dith_func)                     /* gadget 47 Dither Quality (0x2fd4, 0x2294): bits 8-9 = choice + 1 */
{
    (void)h; (void)o;
    wbp39_hdr[wbp39_cur][18] = (unsigned char)((wbp39_hdr[wbp39_cur][18] & ~3) | ((int)args[0] + 1));
    return 0;
}
HOOKDEF(wbp39_dith_hook, wbp39_dith_func);

HOOK(wbp39_col_func)                      /* gadget 49 Color Quality (0x300e, 0x22ea): bits 10-11 = choice + 1 */
{
    (void)h; (void)o;
    wbp39_hdr[wbp39_cur][18] = (unsigned char)((wbp39_hdr[wbp39_cur][18] & ~0x0c) | (((int)args[0] + 1) << 2));
    return 0;
}
HOOKDEF(wbp39_col_hook, wbp39_col_func);

HOOK(wbp39_lay_func)                      /* gadget 51 Layout (0x3048, 0x2350): bits 12-13 = choice */
{
    (void)h; (void)o;
    wbp39_hdr[wbp39_cur][18] = (unsigned char)((wbp39_hdr[wbp39_cur][18] & ~0x30) | (((int)args[0] & 3) << 4));
    return 0;
}
HOOKDEF(wbp39_lay_hook, wbp39_lay_func);

HOOK(wbp39_name_func)                     /* gadget 12 Picture Name, its text (0x2f96: at most 1023 bytes) */
{
    char *s = NULL;
    (void)h; (void)o; (void)args;
    get(wbp39_o_name, MUIA_String_Contents, &s);
    snprintf(wbp39_pic[wbp39_cur], WBP35_NAME, "%s", s ? s : "");
    return 0;
}
HOOKDEF(wbp39_name_hook, wbp39_name_func);

/* a stroke in the sketch ended: its pattern, the one before it the undo image */
HOOK(wbp39_draw_func)
{
    char *s = NULL;
    unsigned char n[WBP35_PAT];
    int k;
    (void)h; (void)o; (void)args;
    get(wbp39_o_edit, PXA_Data, &s);
    if (!s) return 0;
    memset(n, 0, sizeof(n));
    for (k = 0; k < wbp39_d * WBP35_PLANE && s[2 * k] && s[2 * k + 1]; k++) {
        int a = s[2 * k], b = s[2 * k + 1];
        a = a <= '9' ? a - '0' : (a | 0x20) - 'a' + 10;
        b = b <= '9' ? b - '0' : (b | 0x20) - 'a' + 10;
        n[k] = (unsigned char)(a << 4 | b);
    }
    if (memcmp(n, wbp39_pat[wbp39_cur], WBP35_PAT)) wbp39_change(n);
    return 0;
}
HOOKDEF(wbp39_draw_hook, wbp39_draw_func);

HOOK(wbp39_pen_func)                      /* gadget 22 the palette (0x30d8): the sketch's pen */
{
    (void)h; (void)o;
    wbp39_pen = (int)args[0];
    set(wbp39_o_edit, PXA_Pen, args[0]);
    return 0;
}
HOOKDEF(wbp39_pen_hook, wbp39_pen_func);

/* gadgets 19, 26-31, 44 a preset (0x3092..0x30d0, 0x2d3c): DrawImage, 2 planes over the pattern, the others cleared */
HOOK(wbp39_preset_func)
{
    unsigned char n[WBP35_PAT];
    (void)h; (void)o;
    if (!wbp39_h3) return 0;
    wbp35_preset(wbp39_h3, (int)args[0], n);
    wbp39_put(n);
    return 0;
}
HOOKDEF(wbp39_preset_hook, wbp39_preset_func);

static void wbp39_undo(void)              /* method 0x580002 (0x315e): the redo image is the pattern now */
{
    if (!wbp39_hasund) return;
    memcpy(wbp39_red, wbp39_pat[wbp39_cur], WBP35_PAT);
    memcpy(wbp39_pat[wbp39_cur], wbp39_und, WBP35_PAT);
    wbp39_hasund = 0;
    wbp39_hasred = 1;
    wbp39_shown();
}

static void wbp39_redo(void)              /* method 0x580003 (0x319a): the undo image is the pattern now */
{
    if (!wbp39_hasred) return;
    memcpy(wbp39_und, wbp39_pat[wbp39_cur], WBP35_PAT);
    memcpy(wbp39_pat[wbp39_cur], wbp39_red, WBP35_PAT);
    wbp39_hasred = 0;
    wbp39_hasund = 1;
    wbp39_shown();
}

static void wbp39_select_tool(int k)      /* 0x27a2: the mode's button selected, the others not */
{
    int i;
    for (i = 0; i < 11; i++)
        if (wbp39_o_tool[i] && wbp39_tools[i].mode >= 0) nnset(wbp39_o_tool[i], MUIA_Selected, wbp39_tools[i].mode == k);
    wbp39_tool = k;
    set(wbp39_o_edit, PXA_Tool, k);
}

HOOK(wbp39_tool_func)                     /* gadgets 33-43 (0x3130..0x3194) */
{
    int i = (int)args[0], m = wbp39_tools[i].mode;
    (void)h; (void)o;
    if (m >= 0) wbp39_select_tool(m);
    else if (m == -1) wbp39_undo();
    else if (m == -3) wbp39_redo();
    else wbp39_fill(wbp39_pen);          /* Clear: method 0x580001 (0x3168), the palette's colour */
    return 0;
}
HOOKDEF(wbp39_tool_hook, wbp39_tool_func);

HOOK(wbp39_undo_func)                     /* Edit > Undo (705) */
{
    (void)h; (void)o; (void)args;
    if (wbp39_type[wbp39_cur]) wbp39_undo();
    return 0;
}
HOOKDEF(wbp39_undo_hook, wbp39_undo_func);

HOOK(wbp39_redo_func)                     /* Edit > Redo (706) */
{
    (void)h; (void)o; (void)args;
    if (wbp39_type[wbp39_cur]) wbp39_redo();
    return 0;
}
HOOKDEF(wbp39_redo_hook, wbp39_redo_func);

HOOK(wbp39_erase_func)                    /* Edit > Erase (704, 0x2ade): Clear with colour 0 */
{
    (void)h; (void)o; (void)args;
    if (wbp39_type[wbp39_cur]) wbp39_fill(0);
    return 0;
}
HOOKDEF(wbp39_erase_hook, wbp39_erase_func);

HOOK(wbp39_test_func)                     /* gadget 14 Test (0x3082): the file written to ENV: now */
{
    (void)h; (void)o; (void)args;
    page_test(wbp39_pg);
    return 0;
}
HOOKDEF(wbp39_test_hook, wbp39_test_func);

/* the requesters' filter (hook D+0xe56, 0x1ffc): drawers, and files whose datatype is a picture */
static LONG wbp39_filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *fr __asm("a2"),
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
static struct Hook wbp39_filter_hook = { { NULL, NULL }, (APTR)wbp39_filter_func, NULL, NULL };

/* the editor's requester (0xe46): one for the session, first in SYS:Prefs/Presets/ (0xdcf), patterns, no
 * icons; its title, the drawer and file it shows last; the drawer with the file added, 256 bytes at most */
static int wbp39_ask(LONG title, const char *tdef, char path[256])
{
    int ok = 0;
    if (!wbp39_fr && !(wbp39_fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_InitialDrawer, (ULONG)"SYS:Prefs/Presets/",
                                                          ASLFR_InitialFile, (ULONG)"", ASLFR_SleepWindow, TRUE,
                                                          ASLFR_DoPatterns, TRUE, ASLFR_RejectIcons, TRUE, TAG_DONE)))
        return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(wbp39_fr, ASLFR_TitleText, (ULONG)TR(title, tdef), ASLFR_DoSaveMode, FALSE,
                           ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &wbp39_filter_hook : NULL),
                           ASLFR_Window, (ULONG)_window(win), TAG_DONE)) {
        snprintf(path, 256, "%s", (char *)wbp39_fr->fr_Drawer);
        AddPart((STRPTR)path, wbp39_fr->fr_File, 256);
        ok = 1;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    return ok;
}

/* the button of gadget 12 (0x2f68): the getfile gadget's own requester (GFILE_REQUEST 0x2f86), not the
 * editor's: on the name shown (GETFILE_FullFile, 0x2584), with the filter of D+0xe56 (resource D+0x17a8), no
 * title (the resource gives none, 18025 is never used), no pattern gadget; the name = drawer + file, copied
 * with strncpy 1023 (0x2fca) */
static struct FileRequester *wbp39_gfr;
HOOK(wbp39_select_func)
{
    char dir[WBP35_NAME], path[WBP35_NAME], *part;
    (void)h; (void)o; (void)args;
    snprintf(dir, sizeof(dir), "%s", wbp39_pic[wbp39_cur]);
    part = (char *)PathPart((STRPTR)dir);
    if (part) *part = 0;
    if (!wbp39_gfr && !(wbp39_gfr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(wbp39_gfr, ASLFR_InitialDrawer, (ULONG)dir,
                           ASLFR_InitialFile, (ULONG)FilePart((STRPTR)wbp39_pic[wbp39_cur]),
                           ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &wbp39_filter_hook : NULL),
                           ASLFR_Window, (ULONG)_window(win), TAG_DONE)) {
        snprintf(path, sizeof(path), "%s", (char *)wbp39_gfr->fr_Drawer);
        AddPart((STRPTR)path, wbp39_gfr->fr_File, sizeof(path));
        snprintf(wbp39_pic[wbp39_cur], WBP35_NAME, "%s", path);
        nnset(wbp39_o_name, MUIA_String_Contents, (ULONG)wbp39_pic[wbp39_cur]);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    return 0;
}
HOOKDEF(wbp39_select_hook, wbp39_select_func);

/* a picture into the pattern (0x2b6e): NewDTObject with PDTA_Remap FALSE, DTM_PROCLAYOUT, the top left
 * min(width, 16) x min(height, 16) of PDTA_BitMap, its own colour numbers; the rest of the pattern clear
 * (bug 4); a colour the palette has not becomes 0 (0x24a8). Nothing is said when it fails */
static void wbp39_take(APTR name, ULONG src)
{
    Object *dto;
    struct BitMapHeader *bmh = NULL;
    struct BitMap *bm = NULL;
    if (!DataTypesBase) return;
    dto = NewDTObject(name, DTA_SourceType, src, DTA_GroupID, GID_PICTURE, PDTA_Remap, FALSE, TAG_DONE);
    if (!dto) return;
    if (DoMethod(dto, DTM_PROCLAYOUT, NULL, TRUE) &&
        GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_BitMap, (ULONG)&bm, TAG_DONE) == 2 && bm) {
        unsigned char np[WBP35_PAT];
        struct RastPort rp;
        int w = bmh->bmh_Width < 16 ? bmh->bmh_Width : 16, ht = bmh->bmh_Height < 16 ? bmh->bmh_Height : 16, x, y;
        memset(np, 0, sizeof(np));
        InitRastPort(&rp);
        rp.BitMap = bm;
        for (y = 0; y < ht; y++)
            for (x = 0; x < w; x++) {
                int c = (int)ReadPixel(&rp, x, y) & 255;
                wbp35_set(np, x, y, c < 8 ? c : 0);
            }
        wbp39_put(np);
    }
    DisposeDTObject(dto);
}

HOOK(wbp39_load_func)                     /* Edit > Load Image... (707, 0x2ce8): the placement's title (D+0xf9e) */
{
    static const LONG tid[3] = { 18005, 18007, 18017 };
    static const char *const tdef[3] = { "Load Backdrop Pattern", "Load Windows Pattern", "Load Screen Pattern" };
    char path[256];
    (void)h; (void)o; (void)args;
    if (!wbp39_type[wbp39_cur]) return 0;
    if (wbp39_ask(tid[wbp39_cur], tdef[wbp39_cur], path)) wbp39_take((APTR)path, DTST_FILE);
    return 0;
}
HOOKDEF(wbp39_load_hook, wbp39_load_func);

HOOK(wbp39_paste_func)                    /* Edit > Paste (703, 0x2cd6): clipboard unit 0 */
{
    (void)h; (void)o; (void)args;
    if (wbp39_type[wbp39_cur]) wbp39_take((APTR)0, DTST_CLIPBOARD);
    return 0;
}
HOOKDEF(wbp39_paste_hook, wbp39_paste_func);

/* Edit > Copy (702, 0x281c): a 16 x 16 picture of D planes, 2^D colours: the screen's first ones, from the
 * fifth the screen's last four, the pattern's palette entries as its pixels, to the clipboard
 * (DTM_COPY); 1 = done */
static int wbp39_copy(void)
{
    struct Screen *scr = _screen(wbp39_o_edit);
    int d = wbp39_d, n = 1 << d, sd, x, y, i, rc = 0;
    struct BitMap *bm;
    Object *dto;
    struct BitMapHeader *bmh = NULL;
    struct ColorRegister *cr = NULL;
    ULONG *cregs = NULL;
    if (!DataTypesBase || !scr) return 0;
    sd = (int)GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH);
    if (!(bm = AllocBitMap(16, 16, d, BMF_CLEAR, NULL))) return 0;
    if (!(dto = NewDTObject((APTR)NULL, DTA_SourceType, DTST_RAM, DTA_GroupID, GID_PICTURE, PDTA_NumColors, n,
                            PDTA_BitMap, (ULONG)bm, PDTA_ModeID, 0, TAG_DONE))) {
        FreeBitMap(bm);
        return 0;
    }
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_ColorRegisters, (ULONG)&cr, PDTA_CRegs, (ULONG)&cregs,
                   TAG_DONE) == 3 && bmh && cr && cregs) {
        struct RastPort rp;
        bmh->bmh_Width = 16;
        bmh->bmh_Height = 16;
        bmh->bmh_Depth = (UBYTE)d;
        bmh->bmh_PageWidth = 320;
        bmh->bmh_PageHeight = 200;
        GetRGB32(scr->ViewPort.ColorMap, 0, n > 4 ? 4 : n, cregs);
        if (n > 4) GetRGB32(scr->ViewPort.ColorMap, (1 << sd) - 4, 4, cregs + 12);
        for (i = 0; i < n; i++) {
            cr[i].red = (UBYTE)(cregs[3 * i] >> 24);
            cr[i].green = (UBYTE)(cregs[3 * i + 1] >> 24);
            cr[i].blue = (UBYTE)(cregs[3 * i + 2] >> 24);
        }
        InitRastPort(&rp);
        rp.BitMap = bm;
        for (y = 0; y < 16; y++)
            for (x = 0; x < 16; x++) {
                SetAPen(&rp, (ULONG)wbp35_get(wbp39_pat[wbp39_cur], x, y));
                WritePixel(&rp, x, y);
            }
        rc = DoMethod(dto, DTM_COPY, NULL) != 0;
    }
    SetDTAttrs(dto, NULL, NULL, PDTA_BitMap, 0, TAG_DONE);   /* the bitmap is freed here */
    DisposeDTObject(dto);
    FreeBitMap(bm);
    return rc;
}

HOOK(wbp39_copy_func)
{
    (void)h; (void)o; (void)args;
    if (wbp39_type[wbp39_cur]) wbp39_copy();
    return 0;
}
HOOKDEF(wbp39_copy_hook, wbp39_copy_func);

HOOK(wbp39_cut_func)                      /* Edit > Cut (701, 0x31c0): Copy, then Erase when it was done */
{
    (void)h; (void)o; (void)args;
    if (wbp39_type[wbp39_cur] && wbp39_copy()) wbp39_fill(0);
    return 0;
}
HOOKDEF(wbp39_cut_hook, wbp39_cut_func);

/* the page's value of a placement differs from what was last read or written */
static int wbp39_pending(Page *p)
{
    (void)p;
    return memcmp(wbp39_hdr, wbp39_shdr, sizeof(wbp39_hdr)) || memcmp(wbp39_pat, wbp39_spat, sizeof(wbp39_pat)) ||
           memcmp(wbp39_pic, wbp39_spic, sizeof(wbp39_pic)) || memcmp(wbp39_type, wbp39_stype, sizeof(wbp39_type));
}

static void wbp39_settle(void)
{
    memcpy(wbp39_shdr, wbp39_hdr, sizeof(wbp39_hdr));
    memcpy(wbp39_spat, wbp39_pat, sizeof(wbp39_pat));
    memcpy(wbp39_spic, wbp39_pic, sizeof(wbp39_pic));
    memcpy(wbp39_stype, wbp39_type, sizeof(wbp39_type));
}

/* a label as the resource's label.image, right-aligned */
static Object *wbp39_lab(LONG id, const char *def)
{
    return Label1(TR(id, def));
}

/* a 16 x 16 image of the editor's chip data as a button (planes of 32 bytes at off) */
static Object *wbp39_imgbutton(int off, int planes, int toggle)
{
    char hex[2 * 64 + 1];
    if (!wbp39_h3) return NULL;
    wbp39_hex(wbp39_h3 + off, planes * 32, hex);
    return pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, planes, PXA_Preview, 1, PXA_Cell, 1, PXA_Data, (ULONG)hex,
                      MUIA_Frame, MUIV_Frame_ImageButton,
                      MUIA_InputMode, toggle ? MUIV_InputMode_Immediate : MUIV_InputMode_RelVerify, TAG_DONE);
}

/* the window (resource D+0x1350): left the settings (layout 7: 8, 10, 12, 47, 49, 51, 14), middle the sketch and the presets (layout 15),
 * right the preview, the palette and the tools (layout 21); Save, Use, Cancel below (layout 3) */
static Object *wbp39_page(Page *p)
{
    static const LONG mid[7] = { 14, 15, 16, 17, 18, 19, 18026 };
    static const char *const mdef[7] = { "X\0Cut", "C\0Copy", "V\0Paste", " \0Erase", "Z\0Undo", " \0Redo",
                                         "J\0Load Image..." };
    static struct Hook *const mhook[7] = { &wbp39_cut_hook, &wbp39_copy_hook, &wbp39_paste_hook, &wbp39_erase_hook,
                                           &wbp39_undo_hook, &wbp39_redo_hook, &wbp39_load_hook };
    static const int mpos[7] = { 0, 1, 2, 4, 6, 7, 9 };
    struct Screen *s;
    Object *g, *pre, *row1, *row2, *left, *mid_g, *right;
    int i, sd = 3;
    wbp39_pg = p;
    p->pending = wbp39_pending;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);   /* (0x750a: 39) */
    p->wintitle = TR(18000, "WBPattern Preferences");
    if (!wbp39_tr_done) {
        TRL(wbp39_place_lab, wbp39_place_id);
        TRL(wbp39_type_lab, wbp39_type_id);
        TRL(wbp39_dith_lab, wbp39_dith_id);
        TRL(wbp39_col_lab, wbp39_col_id);
        TRL(wbp39_lay_lab, wbp39_lay_id);
        wbp39_tr_done = 1;
    }
    /* the Workbench (0x3932): its planes, the palette's colours 4-7 = its last four pens */
    wbp39_havecol = 0;
    if ((s = LockPubScreen(NULL)) != NULL) {
        sd = (int)GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH);
        if (sd > 3) {
            for (i = 0; i < 8; i++) GetRGB32(s->ViewPort.ColorMap, (ULONG)wbp39_pen_of(i, sd), 1, &wbp39_rgb[3 * i]);
            wbp39_havecol = 1;
        }
        UnlockPubScreen(NULL, s);
    }
    wbp39_d = wbp35_planes(sd);
    if (wbp39_d < 1) wbp39_d = 1;
    /* presets and tool images: the chip hunk 2 of 45.1 (hunk 3 of the 3.5 editor 44.16 has the same bytes) */
    wbp39_h3 = (u8 *)wbp_art_h3;              /* UniPrefs' own presets and tool images (wbpattern_art.h) */

    /* Edit menu (D+0x1006): Cut, Copy, Paste, -, Erase, -, Undo, Redo, -, Load Image..., then UniPrefs' three */
    for (i = 0; i < 10; i++) { p->edit[i].label = (const char *)NM_BARLABEL; p->edit[i].key = NULL; p->edit[i].hook = NULL; }
    for (i = 0; i < 7; i++) {
        p->edit[mpos[i]].label = cat_menu(CATALOG, mid[i], mdef[i], &wbp39_mkey[i][0]);
        p->edit[mpos[i]].key = wbp39_mkey[i][0] && wbp39_mkey[i][0] != ' ' ? wbp39_mkey[i] : NULL;
        p->edit[mpos[i]].hook = mhook[i];
    }

    wbp39_o_place = CycleObject, MUIA_Cycle_Entries, wbp39_place_lab, MUIA_CycleChain, 1, End;
    wbp39_o_type = CycleObject, MUIA_Cycle_Entries, wbp39_type_lab, MUIA_CycleChain, 1, End;
    wbp39_o_dith = CycleObject, MUIA_Cycle_Entries, wbp39_dith_lab, MUIA_CycleChain, 1, End;
    wbp39_o_col = CycleObject, MUIA_Cycle_Entries, wbp39_col_lab, MUIA_CycleChain, 1, End;
    wbp39_o_lay = CycleObject, MUIA_Cycle_Entries, wbp39_lay_lab, MUIA_CycleChain, 1, End;
    wbp39_o_name = StringObject, StringFrame, MUIA_String_MaxLen, WBP35_NAME, MUIA_CycleChain, 1, End;
    wbp39_o_namebtn = PopButton(MUII_PopFile);
    wbp39_o_test = SimpleButton(TR(18012, "Test"));
    wbp39_o_edit = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, wbp39_d, PXA_Cell, 6, PXA_Tool, PXT_FREE,
                              PXA_Pen, wbp39_pen, PXA_Colors, (ULONG)(wbp39_havecol ? wbp39_rgb : NULL),
                              TextFrame, TAG_DONE);
    wbp39_o_prev = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, wbp39_d, PXA_Preview, 1,
                              PXA_Colors, (ULONG)(wbp39_havecol ? wbp39_rgb : NULL), TextFrame, TAG_DONE);
    wbp39_o_pal = pixels_new(PXA_Width, 1 << wbp39_d, PXA_Height, 1, PXA_Depth, wbp39_d, PXA_Preview, 3,
                             PXA_Pen, wbp39_pen, PXA_Colors, (ULONG)(wbp39_havecol ? wbp39_rgb : NULL), TextFrame, TAG_DONE);
    pre = ColGroup(4), MUIA_Group_Spacing, 2, End;
    {
        int added = 0;
        for (i = 0; i < 8; i++) {
            wbp39_o_preset[i] = wbp39_imgbutton(64 * i, 2, 0);
            if (pre && wbp39_o_preset[i]) {
                DoMethod(wbp39_o_preset[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                         (ULONG)&wbp39_preset_hook, i);
                DoMethod(pre, OM_ADDMEMBER, (ULONG)wbp39_o_preset[i]);
                added++;
            }
        }
        /* no image data (SYS:Prefs/WBPattern missing, another version or replaced): an empty group stops MUI 3.8
         * in the middle of drawing the window (seen in WinUAE, 28.11.2026): a 0-high child instead */
        if (pre && !added) DoMethod(pre, OM_ADDMEMBER, (ULONG)(RectangleObject, MUIA_FixHeight, 0, End));
    }
    row1 = HGroup, MUIA_Group_SameSize, TRUE, MUIA_Group_Spacing, 2, End;
    row2 = HGroup, MUIA_Group_SameSize, TRUE, MUIA_Group_Spacing, 2, End;
    for (i = 0; i < 11; i++) {
        int mode = wbp39_tools[i].mode;
        wbp39_o_tool[i] = wbp39_imgbutton(wbp39_tools[i].off, wbp39_tools[i].planes, mode >= 0);
        if (!wbp39_o_tool[i])                /* no image data: a text button */
            wbp39_o_tool[i] = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_Text_PreParse, "\33c",
                MUIA_Text_Contents, wbp39_tool_txt[i],
                MUIA_InputMode, mode >= 0 ? MUIV_InputMode_Immediate : MUIV_InputMode_RelVerify, End;
        if (!wbp39_o_tool[i]) continue;
        if (mode >= 0)
            DoMethod(wbp39_o_tool[i], MUIM_Notify, MUIA_Selected, TRUE, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&wbp39_tool_hook, i);
        else
            DoMethod(wbp39_o_tool[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&wbp39_tool_hook, i);
        if (i < 6 && row1) DoMethod(row1, OM_ADDMEMBER, (ULONG)wbp39_o_tool[i]);
        if (i >= 6 && row2) DoMethod(row2, OM_ADDMEMBER, (ULONG)wbp39_o_tool[i]);
    }
    left = VGroup,
        Child, ColGroup(2),
            Child, wbp39_lab(18021, "Placement:"), Child, wbp39_o_place,
            Child, wbp39_lab(18022, "Type:"), Child, wbp39_o_type,
            Child, wbp39_lab(18020, "Picture Name:"),
            Child, HGroup, MUIA_Group_Spacing, 0, Child, wbp39_o_name, Child, wbp39_o_namebtn, End,
            Child, wbp39_lab(18028, "Dither Quality:"), Child, wbp39_o_dith,
            Child, wbp39_lab(18032, "Color Quality:"), Child, wbp39_o_col,
            Child, wbp39_lab(18036, "Layout:"), Child, wbp39_o_lay,
            Child, HSpace(0), Child, wbp39_o_test,
            End,
        Child, VSpace(0),                 /* layout 7 is not stretched (CHILD_WeightedHeight 0, D+0x1490) */
        End;
    mid_g = VGroup,
        Child, HGroup, Child, HSpace(0), Child, wbp39_o_edit, Child, HSpace(0), End,
        Child, HGroup, Child, HSpace(0), Child, pre, Child, HSpace(0), End,
        Child, VSpace(0),
        End;
    right = VGroup,
        Child, wbp39_o_prev,
        Child, wbp39_o_pal,
        Child, row1,
        Child, row2,
        Child, VSpace(0),
        End;
    g = HGroup, Child, left, Child, mid_g, Child, right, End;
    if (!g) return NULL;
    DoMethod(wbp39_o_place, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp39_place_hook, MUIV_TriggerValue);
    DoMethod(wbp39_o_type, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp39_type_hook, MUIV_TriggerValue);
    DoMethod(wbp39_o_dith, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp39_dith_hook, MUIV_TriggerValue);
    DoMethod(wbp39_o_col, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp39_col_hook, MUIV_TriggerValue);
    DoMethod(wbp39_o_lay, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp39_lay_hook, MUIV_TriggerValue);
    DoMethod(wbp39_o_name, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp39_name_hook);
    DoMethod(wbp39_o_namebtn, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp39_select_hook);
    DoMethod(wbp39_o_test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&wbp39_test_hook);
    DoMethod(wbp39_o_edit, MUIM_Notify, PXA_Changed, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp39_draw_hook);
    DoMethod(wbp39_o_pal, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp39_pen_hook, MUIV_TriggerValue);
    return g;
}

/* a file read (start-up, Open..., Reset To Defaults, Last Saved, Restore): each placement from its chunk
 * (0x35a8); the placement shown, the palette's colour and the tool stay; at start-up: Workbench, colour 1,
 * freehand (0x3ab8, 0x3ac2) */
static void wbp39_after(Page *p)
{
    int i;
    for (i = 0; i < WBP35_N; i++) {
        u32 n = 0;
        u8 *d = pf_find(&p->st.pf, &wbp39_ch[i], &n);
        if (!d || n < 24) continue;
        memcpy(wbp39_hdr[i], d, 24);
        wbp39_type[i] = d[19] & 1;
        memset(wbp39_pat[i], 0, WBP35_PAT);
        memset(wbp39_pic[i], 0, WBP35_NAME);
        if (wbp39_type[i]) {
            wbp35_from_file(d + 24, n - 24, (signed char)d[21], wbp39_pat[i]);
            wbp35_clip(wbp39_pat[i], wbp39_d);
        } else {
            u32 l = ((u32)d[22] << 8) | d[23];
            if (l > n - 24) l = n - 24;
            if (l > WBP35_NAME - 1) l = WBP35_NAME - 1;
            memcpy(wbp39_pic[i], d + 24, l);
        }
    }
    wbp39_settle();
    if (!wbp39_started) {
        wbp39_started = 1;
        wbp39_cur = 0;
        wbp39_pen = 1;
        wbp39_select_tool(PXT_FREE);
    }
    nnset(wbp39_o_place, MUIA_Cycle_Active, wbp39_cur);
    set(wbp39_o_pal, PXA_Pen, wbp39_pen);
    set(wbp39_o_edit, PXA_Pen, wbp39_pen);
    wbp39_show();
}

/* Save, Use, Test: every placement as the writer puts it (0x31f0) */
static int wbp39_before(Page *p)
{
    int i;
    for (i = 0; i < WBP35_N; i++) {
        unsigned char c[24 + WBP35_NAME];
        u32 len, on = 0;
        u8 *old;
        memcpy(c, wbp39_hdr[i], 24);
        if (wbp39_type[i]) {
            c[21] = (unsigned char)wbp35_to_file(wbp39_pat[i], wbp39_d, c + 24);
            len = (u32)wbp39_d * WBP35_PLANE;
        } else {
            len = (u32)strlen(wbp39_pic[i]);
            memcpy(c + 24, wbp39_pic[i], len);
            c[21] = 0;
        }
        c[22] = (unsigned char)(len >> 8);
        c[23] = (unsigned char)len;
        old = pf_find(&p->st.pf, &wbp39_ch[i], &on);
        if (!old || on != 24 + len || memcmp(old, c, 24 + len)) {
            u8 *w = pf_resize(&p->st.pf, &wbp39_ch[i], 24 + len);
            if (!w) return 0;
            memcpy(w, c, 24 + len);
            p->st.changed = 1;
        }
    }
    wbp39_settle();
    return 1;
}

static void wbp39_exit(void)
{
    int i;
    wbp39_h3 = NULL;
    if (wbp39_fr) { MUI_FreeAslRequest(wbp39_fr); wbp39_fr = NULL; }
    if (wbp39_gfr) { MUI_FreeAslRequest(wbp39_gfr); wbp39_gfr = NULL; }
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    wbp39_o_place = wbp39_o_type = wbp39_o_name = wbp39_o_namebtn = wbp39_o_dith = wbp39_o_col = wbp39_o_lay = NULL;
    wbp39_o_test = wbp39_o_prev = wbp39_o_edit = wbp39_o_pal = NULL;
    for (i = 0; i < 8; i++) wbp39_o_preset[i] = NULL;
    for (i = 0; i < 11; i++) wbp39_o_tool[i] = NULL;
    memset(wbp39_hdr, 0, sizeof(wbp39_hdr));
    memset(wbp39_pat, 0, sizeof(wbp39_pat));
    memset(wbp39_pic, 0, sizeof(wbp39_pic));
    for (i = 0; i < WBP35_N; i++) { wbp39_type[i] = 1; wbp39_hdr[i][17] = (unsigned char)i; wbp39_hdr[i][19] = 1; }
    wbp39_settle();
    wbp39_hasund = wbp39_hasred = wbp39_started = 0;
    wbp39_pg = NULL;
}
#endif /* AP_NO_GUI */

/* the PTRN handler: the 24-byte header first, 1-23 bytes = an IFF error (the count returned); 0 bytes are not read
 * (the shared reader, reader table 3.5/3.9) */
AP_CHUNK_MIN(wbp9_check, 24, 1)

static const Module mod = {
    .name = "WBPattern_OS39", .title = "WBPattern", .version = "0.10", .kind = MK_IFF,
    /* every file read is made what 45.1 writes back without its window (wbp39_normalise); PRHD version 0 only
     * (0xb3c-0xb5c); e cleared on the ENVARC: and Save As files (0xce4: SetProtection 2 when not ENV:) */
    .mflags = MF_VARCHUNKS | MF_AFTERLOAD | MF_EXT, .xflags = XF_F35_READER, .check_chunk = wbp9_check, .after_load = wbp39_normalise,
    .cat_load = 18005, .cat_save = 18006, .txt_load = "Load Backdrop Pattern", .txt_save = "Save Backdrop Pattern",
    .file = "wbpattern.prefs",                                              /* 45.1's name (0x34a0, 0x34b8) */
    .editor = "SYS:Prefs/WBPattern",
    .chunks = wbp39_ch, .nchunks = SIZEOF(wbp39_ch), .keys = wbp39_keys, .nkeys = SIZEOF(wbp39_keys),
    .init = wbp39_init,
    .categories = AP_CATEGORY_OS39,       /* a base AmigaOS editor: that category only */
    .page = PAGE(wbp39_page), .wintitle = "WBPattern Preferences", .after = AFTER(wbp39_after),
    .before_write = BEFORE(wbp39_before), .exit = EXIT(wbp39_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.9 WBPattern 45.1",
           "Backdrops of the Workbench window, the other windows and the screen: a picture with its quality (and layout for the Workbench) or a 16x16 pattern of up to 3 planes (wbpattern.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, WBPattern_OS39, "0.10 (27.12.2026)")
