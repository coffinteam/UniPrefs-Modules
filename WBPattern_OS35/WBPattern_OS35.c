/* WBPattern_OS35 - wbpattern.prefs as AmigaOS 3.5 Prefs/WBPattern 44.16 (30.9.99) edits it: the backdrop of the
 * Workbench window, the other windows and the screen, each a picture file or a 16 x 16 pattern of up to 3
 * planes, and for a picture its dither and colour quality.
 *
 * Every fact is from the disassembly of the 44.16 load file; offsets are in its code hunk 1, D+x in its data
 * hunk 2 (docs/wbpattern-os35-spec-2026-11-24.md). Its window is a ReAction resource (D+0x1348): Placement,
 * Type, Picture Name, Dither Quality, Color Quality and Test on the left, the sketch and 8 presets in the
 * middle, the preview, the palette and 11 tool buttons on the right. Its bugs and what is done instead: the
 * spec, section 8.
 *
 * The file: FORM PREF, PRHD (6 zero bytes), then one PTRN chunk per placement (wbp_Which 0 Workbench, 1
 * Windows, 2 Screen), always all three in that order (0x3b8a): the 24-byte struct WBPatternPrefs, then
 * wbp_DataLength bytes: the picture name (no NUL) when bit 0 of wbp_Flags is clear, else the pattern, D
 * planes of 32 bytes (D = 3 on a Workbench of 3 planes or more, else its depth).
 *
 * The page keeps the headers, patterns and names itself and puts them into the file as the writer does,
 * before Save, Use and Test.
 */
#include "kit.h"
#include "wbpattern_os35.h"
#include "wbpattern_art.h"

/* one PTRN chunk a placement, told apart by wbp_Which (offset 16) */
static const PChunkSel wbp35_ch[WBP35_N] = {
    { PF_ID('P','T','R','N'), 24, 16, 2, 0 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 1 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 2 },
};

static const char *const wbp35_type_names[] = { "Picture", "Pattern", NULL };
/* wbp_Flags bits 8-9 (dither) and 10-11 (colour): the choosers write 1-3 (tables D+0xf06, D+0xf0c) */
static const char *const wbp35_q_names[] = { "Default", "Poor", "Good", "Best", NULL };

/* the fields the editor sets; every other byte of the header is written back as read (0x3cf4, 0x38b8).
 * Pattern before Picture: they share the bytes after the header */
#define WBP35_PLACE(c, P) \
    { .name = P ".Type", .label = P ": type", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, .mask = 0x0001, \
      .names = wbp35_type_names, .min = NOR, .help = "wbp_Flags bit 0 (WBPF_PATTERN)" }, \
    { .name = P ".Pattern", .label = P ": pattern", .type = KT_BYTES, .chunk = c, .off = 24, .size = 0, \
      .count = 2, .min = NOR, .help = "16x16 pattern, planes in hex (Type=Pattern)" }, \
    { .name = P ".Picture", .label = P ": picture", .type = KT_VSTR, .chunk = c, .off = 24, .size = WBP35_NAME - 1, \
      .count = 2, .min = NOR, .help = "Picture file (Type=Picture)" }, \
    { .name = P ".DitherQuality", .label = P ": dither quality", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, \
      .mask = 0x0300, .names = wbp35_q_names, .min = NOR, .help = "wbp_Flags bits 8-9" }, \
    { .name = P ".ColorQuality", .label = P ": color quality", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, \
      .mask = 0x0C00, .names = wbp35_q_names, .min = NOR, .help = "wbp_Flags bits 10-11" }, \
    { .name = P ".Depth", .label = P ": pattern planes", .type = KT_INT, .chunk = c, .off = 21, .size = 1, \
      .flags = KF_SIGNED, .min = 0, .max = 3, .help = "wbp_Depth: planes of the pattern, 0 = all clear" }

static const Key wbp35_keys[] = {
    WBP35_PLACE(0, "Workbench"), WBP35_PLACE(1, "Windows"), WBP35_PLACE(2, "Screen"),
};

/* the planes of the Workbench (0x40ce: the public screen's depth, 3 from 3 up) */
#ifndef AP_NO_GUI
static int wbp35_pub_planes(void)
{
    struct Library *ib = OpenLibrary((STRPTR)"intuition.library", 39), *gb = OpenLibrary((STRPTR)"graphics.library", 39);
    struct Screen *s;
    int d = 3;
    if (ib && gb) {
        /* on their own bases: the CLI has none */
        s = LP1(0x1fe, struct Screen *, LockPubScreen, CONST_STRPTR, NULL, a0, , ib);
        if (s) {
            d = (int)LP2(0x3c0, ULONG, GetBitMapAttr, struct BitMap *, s->RastPort.BitMap, a0, ULONG, BMA_DEPTH, d1, , gb);
            LP2NR(0x204, UnlockPubScreen, CONST_STRPTR, NULL, a0, struct Screen *, s, a1, , ib);
        }
    }
    if (gb) CloseLibrary(gb);
    if (ib) CloseLibrary(ib);
    d = wbp35_planes(d);
    return d < 1 ? 1 : d;
}
#else
static int wbp35_pub_planes(void) { return 3; }
#endif

/* a new file: the defaults (D+0x1f8, 0x3fc6: wbp_Which, wbp_Flags WBPF_PATTERN, every pattern clear) as the
 * writer puts them: D planes of 0, wbp_Depth 0, wbp_DataLength 32 x D */
static void wbp35_init(PFile *pf)
{
    int i, d = wbp35_pub_planes();
    for (i = 0; i < WBP35_N; i++) {
        unsigned char c[24 + WBP35_NAME];
        unsigned long n = wbp35_chunk(NULL, 0, i, d, c);
        u8 *w = pf_resize(pf, &wbp35_ch[i], (u32)n);
        if (w) memcpy(w, c, n);
    }
}

/* the last PTRN chunk of the file with wbp_Which w (the reader puts each into slot wbp_Which, 0x3cc8: a later
 * one replaces an earlier one) */
#define WBP35_BE4(p) ((u32)(p)[0] << 24 | (u32)(p)[1] << 16 | (u32)(p)[2] << 8 | (u32)(p)[3])
static u8 *wbp35_last(PFile *pf, int w, u32 *size)
{
    u32 o = 12, n;
    u8 *found = NULL;
    while (pf->data && o + 8 <= pf->len) {
        n = WBP35_BE4(pf->data + o + 4);
        if (o + 8 + n > pf->len) break;
        if (WBP35_BE4(pf->data + o) == PF_ID('P','T','R','N') && n >= 24 &&
            (pf->data[o + 24] << 8 | pf->data[o + 25]) == w) {
            found = pf->data + o + 8;
            *size = n;
        }
        o += 8 + n + (n & 1);
    }
    return found;
}

/* every file read, page and CLI (FROM ... USE, SAVE): what 44.16's window writes after reading it on the
 * Workbench (D planes): each placement read into its slot (0x3c88), all three written back (0x3b8a); a
 * placement the file has not: the defaults */
static void wbp35_normalise(PFile *pf)
{
    int i, d = wbp35_pub_planes();
    unsigned char c[WBP35_N][24 + WBP35_NAME];
    unsigned long n[WBP35_N];
    for (i = 0; i < WBP35_N; i++) {
        u32 sz = 0;
        u8 *old = wbp35_last(pf, i, &sz);
        n[i] = wbp35_chunk(old, old ? sz : 0, i, d, c[i]);
    }
    for (i = 0; i < WBP35_N; i++) {
        u32 on = 0;
        u8 *old = pf_find(pf, &wbp35_ch[i], &on), *w;
        if (old && on == n[i] && !memcmp(old, c[i], n[i])) continue;
        if ((w = pf_resize(pf, &wbp35_ch[i], (u32)n[i])) != NULL) memcpy(w, c[i], n[i]);
    }
}

#ifndef AP_NO_GUI
#include <datatypes/pictureclass.h>
#include <dos/dosasl.h>
#include <libraries/gadtools.h>

#define CATALOG "Sys/prefs.catalog"     /* the editor's, by its own numbers (table in hunk 0) */

struct Library *DataTypesBase;

static Page *wbp35_pg;
static Object *wbp35_o_place, *wbp35_o_type, *wbp35_o_name, *wbp35_o_namebtn, *wbp35_o_dith, *wbp35_o_col,
              *wbp35_o_test, *wbp35_o_prev, *wbp35_o_edit, *wbp35_o_pal, *wbp35_o_preset[8], *wbp35_o_tool[11];
/* the settings (EdData = bss+0x556): headers as read, patterns (palette entries, 3 planes), names, types */
static unsigned char wbp35_hdr[WBP35_N][24] = { { [19] = 1 }, { [17] = 1, [19] = 1 }, { [17] = 2, [19] = 1 } };
static unsigned char wbp35_pat[WBP35_N][WBP35_PAT];
static char wbp35_pic[WBP35_N][WBP35_NAME];
static int wbp35_type[WBP35_N] = { 1, 1, 1 };
/* the same after the last read or write: what is not written yet differs */
static unsigned char wbp35_shdr[WBP35_N][24], wbp35_spat[WBP35_N][WBP35_PAT];
static char wbp35_spic[WBP35_N][WBP35_NAME];
static int wbp35_stype[WBP35_N];
/* the sketch's one undo and one redo image (0x4af4, 0x4bb4, 0x4c54), dropped whenever the window shows
 * another pattern (0x4fc2) */
static unsigned char wbp35_und[WBP35_PAT], wbp35_red[WBP35_PAT];
static int wbp35_hasund, wbp35_hasred;
static int wbp35_cur, wbp35_pen = 1, wbp35_tool = 1, wbp35_started, wbp35_tr_done, wbp35_d = 3, wbp35_havecol;
static ULONG wbp35_rgb[8 * 3];
static u8 *wbp35_h3;                                /* the editor's chip data: presets and tool images */
static struct FileRequester *wbp35_fr;              /* one requester for the session (0xe7a) */
static char wbp35_hexbuf[2 * WBP35_PAT + 1];
static char wbp35_mkey[7][2];

static const char *wbp35_place_lab[] = { "Workbench", "Windows", "Screen", NULL };
static const LONG wbp35_place_id[] = { 18010, 18011, 18016, 0 };
static const char *wbp35_type_lab[] = { "Picture", "Pattern", NULL };
static const LONG wbp35_type_id[] = { 18023, 18024, 0 };
static const char *wbp35_dith_lab[] = { "Poor", "Good", "Best", NULL };
static const LONG wbp35_dith_id[] = { 18029, 18030, 18031, 0 };
static const char *wbp35_col_lab[] = { "Poor", "Good", "Best", NULL };
static const LONG wbp35_col_id[] = { 18033, 18034, 18035, 0 };

/* the tool buttons, gadgets 33-43 (D+0x2314..0x2764): their images (hunk 3, struct Image D+0x11a8..), the
 * sketch's mode (0x2bcc) or -1 Undo, -2 Clear, -3 Redo; first row 33-38, second 39-43 */
static const struct { unsigned short off, planes; signed char mode; } wbp35_tools[11] = {
    { 0x200, 1, PXT_DOTS }, { 0x260, 1, PXT_RECT }, { 0x2c0, 1, PXT_OVAL }, { 0x320, 1, PXT_LINE },
    { 0x380, 2, -1 }, { 0x400, 2, -2 },
    { 0x220, 2, PXT_FREE }, { 0x280, 2, PXT_FRECT }, { 0x2e0, 2, PXT_FOVAL }, { 0x340, 2, PXT_FILL },
    { 0x3c0, 2, -3 },
};
static const char *const wbp35_tool_txt[11] = { ".", "[]", "()", "/", "U", "C", "~", "#", "@", "F", "R" };

/* the palette entry e's screen pen (table bss+0x1e0a, 0x4146): 0-3, then 252-255, i.e. the screen's last four */
static int wbp35_pen_of(int e, int sd)
{
    if (sd > 8) sd = 8;
    return e < 4 ? e : (1 << sd) - 8 + e;
}

/* the pattern shown and its gadgets (0x28be): a pattern ghosts the name and the quality choosers, a picture
 * the sketch, the palette, the presets and the tools; the preview shows the pattern, a picture an empty box
 * (0x2590); newpat: the sketch gets the placement's pattern, its undo and redo are dropped (0x4fc2) */
static void wbp35_ghost_undo(void)
{
    int pat = wbp35_type[wbp35_cur], un = pat && wbp35_hasund, re = pat && wbp35_hasred;
    if (wbp35_o_tool[4]) set(wbp35_o_tool[4], MUIA_Disabled, !un);
    if (wbp35_o_tool[10]) set(wbp35_o_tool[10], MUIA_Disabled, !re);
    if (wbp35_pg) {                       /* menu 705, 706 (0x27a4) */
        if (wbp35_pg->edit_obj[6]) set(wbp35_pg->edit_obj[6], MUIA_Menuitem_Enabled, un);
        if (wbp35_pg->edit_obj[7]) set(wbp35_pg->edit_obj[7], MUIA_Menuitem_Enabled, re);
    }
}

static void wbp35_hex(const unsigned char *b, int n, char *out)
{
    static const char dig[] = "0123456789ABCDEF";
    int k;
    for (k = 0; k < n; k++) { out[2 * k] = dig[b[k] >> 4]; out[2 * k + 1] = dig[b[k] & 15]; }
    out[2 * n] = 0;
}

static void wbp35_shown(void)
{
    wbp35_hex(wbp35_pat[wbp35_cur], wbp35_d * WBP35_PLANE, wbp35_hexbuf);
    set(wbp35_o_edit, PXA_Data, (ULONG)wbp35_hexbuf);
    set(wbp35_o_prev, PXA_Data, (ULONG)(wbp35_type[wbp35_cur] ? wbp35_hexbuf : ""));
    wbp35_ghost_undo();
}

static void wbp35_show(void)
{
    int i = wbp35_cur, pat = wbp35_type[i], k, q;
    nnset(wbp35_o_type, MUIA_Cycle_Active, pat);
    nnset(wbp35_o_name, MUIA_String_Contents, (ULONG)wbp35_pic[i]);
    set(wbp35_o_name, MUIA_Disabled, pat);
    set(wbp35_o_namebtn, MUIA_Disabled, pat);
    /* the choosers (0x26d0, 0x2724): 0x100 Poor, 0x300 Best, anything else Good */
    q = wbp35_hdr[i][18] & 3;
    nnset(wbp35_o_dith, MUIA_Cycle_Active, q == 1 ? 0 : q == 3 ? 2 : 1);
    q = (wbp35_hdr[i][18] >> 2) & 3;
    nnset(wbp35_o_col, MUIA_Cycle_Active, q == 1 ? 0 : q == 3 ? 2 : 1);
    set(wbp35_o_dith, MUIA_Disabled, pat);
    set(wbp35_o_col, MUIA_Disabled, pat);
    set(wbp35_o_edit, MUIA_Disabled, !pat);
    set(wbp35_o_pal, MUIA_Disabled, !pat);
    for (k = 0; k < 8; k++) if (wbp35_o_preset[k]) set(wbp35_o_preset[k], MUIA_Disabled, !pat);
    for (k = 0; k < 11; k++)              /* the list D+0xf14: every tool but Undo and Redo */
        if (wbp35_o_tool[k] && k != 4 && k != 10) set(wbp35_o_tool[k], MUIA_Disabled, !pat);
    if (wbp35_pg) {                       /* menus 701-704, 707 (D+0xf5c) */
        static const int it[5] = { 0, 1, 2, 4, 9 };
        for (k = 0; k < 5; k++)
            if (wbp35_pg->edit_obj[it[k]]) set(wbp35_pg->edit_obj[it[k]], MUIA_Menuitem_Enabled, pat);
    }
    wbp35_hasund = wbp35_hasred = 0;
    wbp35_shown();
}

/* a change by the sketch's own methods (0x5694): the undo image is the pattern before it, no redo */
static void wbp35_change(const unsigned char *n)
{
    memcpy(wbp35_und, wbp35_pat[wbp35_cur], WBP35_PAT);
    wbp35_hasund = 1;
    wbp35_hasred = 0;
    memcpy(wbp35_pat[wbp35_cur], n, WBP35_PAT);
    wbp35_shown();
}

static void wbp35_fill(int e)             /* method 0x580001: SetRast with the pen */
{
    unsigned char n[WBP35_PAT];
    int x, y;
    memset(n, 0, sizeof(n));
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) wbp35_set(n, x, y, e);
    wbp35_change(n);
}

/* a new pattern from outside the sketch (preset, picture): the window shows it again (0x28be) */
static void wbp35_put(const unsigned char *n)
{
    memcpy(wbp35_pat[wbp35_cur], n, WBP35_PAT);
    wbp35_clip(wbp35_pat[wbp35_cur], wbp35_d);
    wbp35_show();
}

HOOK(wbp35_place_func)                    /* gadget 8 Placement (0x33fe) */
{
    (void)h; (void)o;
    wbp35_cur = (int)args[0];
    wbp35_show();
    return 0;
}
HOOKDEF(wbp35_place_hook, wbp35_place_func);

HOOK(wbp35_type_func)                     /* gadget 10 Type (0x342c): wbp_Flags bit 0 of the placement shown */
{
    (void)h; (void)o;
    wbp35_type[wbp35_cur] = args[0] ? 1 : 0;
    wbp35_hdr[wbp35_cur][19] = (unsigned char)((wbp35_hdr[wbp35_cur][19] & ~1) | wbp35_type[wbp35_cur]);
    wbp35_show();
    return 0;
}
HOOKDEF(wbp35_type_hook, wbp35_type_func);

HOOK(wbp35_dith_func)                     /* gadget 47 Dither Quality (0x3592, 0x26fe): bits 8-9 = choice + 1 */
{
    (void)h; (void)o;
    wbp35_hdr[wbp35_cur][18] = (unsigned char)((wbp35_hdr[wbp35_cur][18] & ~3) | ((int)args[0] + 1));
    return 0;
}
HOOKDEF(wbp35_dith_hook, wbp35_dith_func);

HOOK(wbp35_col_func)                      /* gadget 49 Color Quality (0x35d6, 0x2752): bits 10-11 = choice + 1 */
{
    (void)h; (void)o;
    wbp35_hdr[wbp35_cur][18] = (unsigned char)((wbp35_hdr[wbp35_cur][18] & ~0x0c) | (((int)args[0] + 1) << 2));
    return 0;
}
HOOKDEF(wbp35_col_hook, wbp35_col_func);

HOOK(wbp35_name_func)                     /* gadget 12 Picture Name, its text (0x349c: at most 1023 bytes) */
{
    char *s = NULL;
    (void)h; (void)o; (void)args;
    get(wbp35_o_name, MUIA_String_Contents, &s);
    snprintf(wbp35_pic[wbp35_cur], WBP35_NAME, "%s", s ? s : "");
    return 0;
}
HOOKDEF(wbp35_name_hook, wbp35_name_func);

/* a stroke in the sketch ended: its pattern, the one before it the undo image */
HOOK(wbp35_draw_func)
{
    char *s = NULL;
    unsigned char n[WBP35_PAT];
    int k;
    (void)h; (void)o; (void)args;
    get(wbp35_o_edit, PXA_Data, &s);
    if (!s) return 0;
    memset(n, 0, sizeof(n));
    for (k = 0; k < wbp35_d * WBP35_PLANE && s[2 * k] && s[2 * k + 1]; k++) {
        int a = s[2 * k], b = s[2 * k + 1];
        a = a <= '9' ? a - '0' : (a | 0x20) - 'a' + 10;
        b = b <= '9' ? b - '0' : (b | 0x20) - 'a' + 10;
        n[k] = (unsigned char)(a << 4 | b);
    }
    if (memcmp(n, wbp35_pat[wbp35_cur], WBP35_PAT)) wbp35_change(n);
    return 0;
}
HOOKDEF(wbp35_draw_hook, wbp35_draw_func);

HOOK(wbp35_pen_func)                      /* gadget 22 the palette (0x36f2): the sketch's pen */
{
    (void)h; (void)o;
    wbp35_pen = (int)args[0];
    set(wbp35_o_edit, PXA_Pen, args[0]);
    return 0;
}
HOOKDEF(wbp35_pen_hook, wbp35_pen_func);

/* gadgets 19, 26-31, 44 a preset (0x3636..0x36da): DrawImage, 2 planes over the pattern, the others cleared */
HOOK(wbp35_preset_func)
{
    unsigned char n[WBP35_PAT];
    (void)h; (void)o;
    if (!wbp35_h3) return 0;
    wbp35_preset(wbp35_h3, (int)args[0], n);
    wbp35_put(n);
    return 0;
}
HOOKDEF(wbp35_preset_hook, wbp35_preset_func);

static void wbp35_undo(void)              /* method 0x580002 (0x642a): the redo image is the pattern now */
{
    if (!wbp35_hasund) return;
    memcpy(wbp35_red, wbp35_pat[wbp35_cur], WBP35_PAT);
    memcpy(wbp35_pat[wbp35_cur], wbp35_und, WBP35_PAT);
    wbp35_hasund = 0;
    wbp35_hasred = 1;
    wbp35_shown();
}

static void wbp35_redo(void)              /* method 0x580003 (0x6468): the undo image is the pattern now */
{
    if (!wbp35_hasred) return;
    memcpy(wbp35_und, wbp35_pat[wbp35_cur], WBP35_PAT);
    memcpy(wbp35_pat[wbp35_cur], wbp35_red, WBP35_PAT);
    wbp35_hasred = 0;
    wbp35_hasund = 1;
    wbp35_shown();
}

static void wbp35_select_tool(int k)      /* 0x2bcc: the mode's button selected, the others not */
{
    int i;
    for (i = 0; i < 11; i++)
        if (wbp35_o_tool[i] && wbp35_tools[i].mode >= 0) nnset(wbp35_o_tool[i], MUIA_Selected, wbp35_tools[i].mode == k);
    wbp35_tool = k;
    set(wbp35_o_edit, PXA_Tool, k);
}

HOOK(wbp35_tool_func)                     /* gadgets 33-43 (0x3750..0x3816) */
{
    int i = (int)args[0], m = wbp35_tools[i].mode;
    (void)h; (void)o;
    if (m >= 0) wbp35_select_tool(m);
    else if (m == -1) wbp35_undo();
    else if (m == -3) wbp35_redo();
    else wbp35_fill(wbp35_pen);          /* Clear: the palette's colour (0x63e6) */
    return 0;
}
HOOKDEF(wbp35_tool_hook, wbp35_tool_func);

HOOK(wbp35_undo_func)                     /* Edit > Undo (705) */
{
    (void)h; (void)o; (void)args;
    if (wbp35_type[wbp35_cur]) wbp35_undo();
    return 0;
}
HOOKDEF(wbp35_undo_hook, wbp35_undo_func);

HOOK(wbp35_redo_func)                     /* Edit > Redo (706) */
{
    (void)h; (void)o; (void)args;
    if (wbp35_type[wbp35_cur]) wbp35_redo();
    return 0;
}
HOOKDEF(wbp35_redo_hook, wbp35_redo_func);

HOOK(wbp35_erase_func)                    /* Edit > Erase (704, 0x2f92): Clear with colour 0 */
{
    (void)h; (void)o; (void)args;
    if (wbp35_type[wbp35_cur]) wbp35_fill(0);
    return 0;
}
HOOKDEF(wbp35_erase_hook, wbp35_erase_func);

HOOK(wbp35_test_func)                     /* gadget 14 Test (0x361a): the file written to ENV: now */
{
    (void)h; (void)o; (void)args;
    page_test(wbp35_pg);
    return 0;
}
HOOKDEF(wbp35_test_hook, wbp35_test_func);

/* the requesters' filter (hook D+0xe52, 0x2380): drawers, and files whose datatype is a picture */
static LONG wbp35_filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *fr __asm("a2"),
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
static struct Hook wbp35_filter_hook = { { NULL, NULL }, (APTR)wbp35_filter_func, NULL, NULL };

/* the editor's requester (0xeec): one for the session, first in SYS:Prefs/Presets/ (0xe7a), patterns, no
 * icons; its title, the drawer and file it shows last; the drawer with the file added, 256 bytes at most */
static int wbp35_ask(LONG title, const char *tdef, char path[256])
{
    int ok = 0;
    if (!wbp35_fr && !(wbp35_fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_InitialDrawer, (ULONG)"SYS:Prefs/Presets/",
                                                          ASLFR_InitialFile, (ULONG)"", ASLFR_SleepWindow, TRUE,
                                                          ASLFR_DoPatterns, TRUE, ASLFR_RejectIcons, TRUE, TAG_DONE)))
        return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(wbp35_fr, ASLFR_TitleText, (ULONG)TR(title, tdef), ASLFR_DoSaveMode, FALSE,
                           ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &wbp35_filter_hook : NULL),
                           ASLFR_Window, (ULONG)_window(win), TAG_DONE)) {
        snprintf(path, 256, "%s", (char *)wbp35_fr->fr_Drawer);
        AddPart((STRPTR)path, wbp35_fr->fr_File, 256);
        ok = 1;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    return ok;
}

HOOK(wbp35_select_func)                   /* the button of gadget 12 (0x34f2): "Select Picture" */
{
    char path[256];
    (void)h; (void)o; (void)args;
    if (!wbp35_ask(18025, "Select Picture", path)) return 0;
    snprintf(wbp35_pic[wbp35_cur], WBP35_NAME, "%s", path);
    nnset(wbp35_o_name, MUIA_String_Contents, (ULONG)wbp35_pic[wbp35_cur]);
    return 0;
}
HOOKDEF(wbp35_select_hook, wbp35_select_func);

/* a picture into the pattern (0x3034): NewDTObject with PDTA_Remap FALSE, DTM_PROCLAYOUT, the top left
 * min(width, 16) x min(height, 16) of PDTA_BitMap, its own colour numbers; the rest of the pattern clear
 * (bug 4); a colour the palette has not becomes 0 (0x28be). Nothing is said when it fails */
static void wbp35_take(APTR name, ULONG src)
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
        wbp35_put(np);
    }
    DisposeDTObject(dto);
}

HOOK(wbp35_load_func)                     /* Edit > Load Image... (707, 0x3218): the placement's title */
{
    static const LONG tid[3] = { 18005, 18007, 18017 };
    static const char *const tdef[3] = { "Load Backdrop Pattern", "Load Windows Pattern", "Load Screen Pattern" };
    char path[256];
    (void)h; (void)o; (void)args;
    if (!wbp35_type[wbp35_cur]) return 0;
    if (wbp35_ask(tid[wbp35_cur], tdef[wbp35_cur], path)) wbp35_take((APTR)path, DTST_FILE);
    return 0;
}
HOOKDEF(wbp35_load_hook, wbp35_load_func);

HOOK(wbp35_paste_func)                    /* Edit > Paste (703, 0x320a): clipboard unit 0 */
{
    (void)h; (void)o; (void)args;
    if (wbp35_type[wbp35_cur]) wbp35_take((APTR)0, DTST_CLIPBOARD);
    return 0;
}
HOOKDEF(wbp35_paste_hook, wbp35_paste_func);

/* Edit > Copy (702, 0x2c4a): a 16 x 16 picture of D planes, 2^D colours: the screen's first ones, from the
 * fifth the screen's last four (0x2e3c), the pattern's palette entries as its pixels, to the clipboard
 * (DTM_COPY); 1 = done */
static int wbp35_copy(void)
{
    struct Screen *scr = _screen(wbp35_o_edit);
    int d = wbp35_d, n = 1 << d, sd, x, y, i, rc = 0;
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
                SetAPen(&rp, (ULONG)wbp35_get(wbp35_pat[wbp35_cur], x, y));
                WritePixel(&rp, x, y);
            }
        rc = DoMethod(dto, DTM_COPY, NULL) != 0;
    }
    SetDTAttrs(dto, NULL, NULL, PDTA_BitMap, 0, TAG_DONE);   /* the bitmap is freed here (0x2f3e) */
    DisposeDTObject(dto);
    FreeBitMap(bm);
    return rc;
}

HOOK(wbp35_copy_func)
{
    (void)h; (void)o; (void)args;
    if (wbp35_type[wbp35_cur]) wbp35_copy();
    return 0;
}
HOOKDEF(wbp35_copy_hook, wbp35_copy_func);

HOOK(wbp35_cut_func)                      /* Edit > Cut (701, 0x3844): Copy, then Erase when it was done */
{
    (void)h; (void)o; (void)args;
    if (wbp35_type[wbp35_cur] && wbp35_copy()) wbp35_fill(0);
    return 0;
}
HOOKDEF(wbp35_cut_hook, wbp35_cut_func);

/* the page's value of a placement differs from what was last read or written */
static int wbp35_pending(Page *p)
{
    (void)p;
    return memcmp(wbp35_hdr, wbp35_shdr, sizeof(wbp35_hdr)) || memcmp(wbp35_pat, wbp35_spat, sizeof(wbp35_pat)) ||
           memcmp(wbp35_pic, wbp35_spic, sizeof(wbp35_pic)) || memcmp(wbp35_type, wbp35_stype, sizeof(wbp35_type));
}

static void wbp35_settle(void)
{
    memcpy(wbp35_shdr, wbp35_hdr, sizeof(wbp35_hdr));
    memcpy(wbp35_spat, wbp35_pat, sizeof(wbp35_pat));
    memcpy(wbp35_spic, wbp35_pic, sizeof(wbp35_pic));
    memcpy(wbp35_stype, wbp35_type, sizeof(wbp35_type));
}

/* a label as the resource's label.image, right-aligned */
static Object *wbp35_lab(LONG id, const char *def)
{
    return Label1(TR(id, def));
}

/* a 16 x 16 image of the editor's chip data as a button (planes of 32 bytes at off) */
static Object *wbp35_imgbutton(int off, int planes, int toggle)
{
    char hex[2 * 64 + 1];
    if (!wbp35_h3) return NULL;
    wbp35_hex(wbp35_h3 + off, planes * 32, hex);
    return pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, planes, PXA_Preview, 1, PXA_Cell, 1, PXA_Data, (ULONG)hex,
                      MUIA_Frame, MUIV_Frame_ImageButton,
                      MUIA_InputMode, toggle ? MUIV_InputMode_Immediate : MUIV_InputMode_RelVerify, TAG_DONE);
}

/* the window (resource D+0x1348): left the settings (layout 7), middle the sketch and the presets (layout 15),
 * right the preview, the palette and the tools (layout 21); Save, Use, Cancel below (layout 3) */
static Object *wbp35_page(Page *p)
{
    static const LONG mid[7] = { 14, 15, 16, 17, 18, 19, 18026 };
    static const char *const mdef[7] = { "X\0Cut", "C\0Copy", "V\0Paste", " \0Erase", "Z\0Undo", " \0Redo",
                                         "J\0Load Image..." };
    static struct Hook *const mhook[7] = { &wbp35_cut_hook, &wbp35_copy_hook, &wbp35_paste_hook, &wbp35_erase_hook,
                                           &wbp35_undo_hook, &wbp35_redo_hook, &wbp35_load_hook };
    static const int mpos[7] = { 0, 1, 2, 4, 6, 7, 9 };
    struct Screen *s;
    Object *g, *pre, *row1, *row2, *left, *mid_g, *right;
    int i, sd = 3;
    wbp35_pg = p;
    p->pending = wbp35_pending;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);   /* (h0+0x77c: 39) */
    p->wintitle = TR(18000, "WBPattern Preferences");
    if (!wbp35_tr_done) {
        TRL(wbp35_place_lab, wbp35_place_id);
        TRL(wbp35_type_lab, wbp35_type_id);
        TRL(wbp35_dith_lab, wbp35_dith_id);
        TRL(wbp35_col_lab, wbp35_col_id);
        wbp35_tr_done = 1;
    }
    /* the Workbench (0x40ce): its planes, the palette's colours 4-7 = its last four pens */
    wbp35_havecol = 0;
    if ((s = LockPubScreen(NULL)) != NULL) {
        sd = (int)GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH);
        if (sd > 3) {
            for (i = 0; i < 8; i++) GetRGB32(s->ViewPort.ColorMap, (ULONG)wbp35_pen_of(i, sd), 1, &wbp35_rgb[3 * i]);
            wbp35_havecol = 1;
        }
        UnlockPubScreen(NULL, s);
    }
    wbp35_d = wbp35_planes(sd);
    if (wbp35_d < 1) wbp35_d = 1;
    /* presets and tool images: hunk 3 of 44.16, hunk 2 of the AmigaOS 3.9 editor (the same bytes) */
    wbp35_h3 = (u8 *)wbp_art_h3;              /* UniPrefs' own presets and tool images (wbpattern_art.h) */

    /* Edit menu (D+0x1000): Cut, Copy, Paste, -, Erase, -, Undo, Redo, -, Load Image..., then UniPrefs' three */
    for (i = 0; i < 10; i++) { p->edit[i].label = (const char *)NM_BARLABEL; p->edit[i].key = NULL; p->edit[i].hook = NULL; }
    for (i = 0; i < 7; i++) {
        p->edit[mpos[i]].label = cat_menu(CATALOG, mid[i], mdef[i], &wbp35_mkey[i][0]);
        p->edit[mpos[i]].key = wbp35_mkey[i][0] && wbp35_mkey[i][0] != ' ' ? wbp35_mkey[i] : NULL;
        p->edit[mpos[i]].hook = mhook[i];
    }

    wbp35_o_place = CycleObject, MUIA_Cycle_Entries, wbp35_place_lab, MUIA_CycleChain, 1, End;
    wbp35_o_type = CycleObject, MUIA_Cycle_Entries, wbp35_type_lab, MUIA_CycleChain, 1, End;
    wbp35_o_dith = CycleObject, MUIA_Cycle_Entries, wbp35_dith_lab, MUIA_CycleChain, 1, End;
    wbp35_o_col = CycleObject, MUIA_Cycle_Entries, wbp35_col_lab, MUIA_CycleChain, 1, End;
    wbp35_o_name = StringObject, StringFrame, MUIA_String_MaxLen, WBP35_NAME, MUIA_CycleChain, 1, End;
    wbp35_o_namebtn = PopButton(MUII_PopFile);
    wbp35_o_test = SimpleButton(TR(18012, "Test"));
    wbp35_o_edit = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, wbp35_d, PXA_Cell, 6, PXA_Tool, PXT_FREE,
                              PXA_Pen, wbp35_pen, PXA_Colors, (ULONG)(wbp35_havecol ? wbp35_rgb : NULL),
                              TextFrame, TAG_DONE);
    wbp35_o_prev = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, wbp35_d, PXA_Preview, 1,
                              PXA_Colors, (ULONG)(wbp35_havecol ? wbp35_rgb : NULL), TextFrame, TAG_DONE);
    wbp35_o_pal = pixels_new(PXA_Width, 1 << wbp35_d, PXA_Height, 1, PXA_Depth, wbp35_d, PXA_Preview, 3,
                             PXA_Pen, wbp35_pen, PXA_Colors, (ULONG)(wbp35_havecol ? wbp35_rgb : NULL), TextFrame, TAG_DONE);
    pre = ColGroup(4), MUIA_Group_Spacing, 2, End;
    {
        int added = 0;
        for (i = 0; i < 8; i++) {
            wbp35_o_preset[i] = wbp35_imgbutton(64 * i, 2, 0);
            if (pre && wbp35_o_preset[i]) {
                DoMethod(wbp35_o_preset[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                         (ULONG)&wbp35_preset_hook, i);
                DoMethod(pre, OM_ADDMEMBER, (ULONG)wbp35_o_preset[i]);
                added++;
            }
        }
        /* no image data: an empty group stops MUI 3.8 drawing the window (WBPattern_OS39, WinUAE 28.11.2026) */
        if (pre && !added) DoMethod(pre, OM_ADDMEMBER, (ULONG)(RectangleObject, MUIA_FixHeight, 0, End));
    }
    row1 = HGroup, MUIA_Group_SameSize, TRUE, MUIA_Group_Spacing, 2, End;
    row2 = HGroup, MUIA_Group_SameSize, TRUE, MUIA_Group_Spacing, 2, End;
    for (i = 0; i < 11; i++) {
        int mode = wbp35_tools[i].mode;
        wbp35_o_tool[i] = wbp35_imgbutton(wbp35_tools[i].off, wbp35_tools[i].planes, mode >= 0);
        if (!wbp35_o_tool[i])                /* no image data: a text button */
            wbp35_o_tool[i] = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_Text_PreParse, "\33c",
                MUIA_Text_Contents, wbp35_tool_txt[i],
                MUIA_InputMode, mode >= 0 ? MUIV_InputMode_Immediate : MUIV_InputMode_RelVerify, End;
        if (!wbp35_o_tool[i]) continue;
        if (mode >= 0)
            DoMethod(wbp35_o_tool[i], MUIM_Notify, MUIA_Selected, TRUE, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&wbp35_tool_hook, i);
        else
            DoMethod(wbp35_o_tool[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                     (ULONG)&wbp35_tool_hook, i);
        if (i < 6 && row1) DoMethod(row1, OM_ADDMEMBER, (ULONG)wbp35_o_tool[i]);
        if (i >= 6 && row2) DoMethod(row2, OM_ADDMEMBER, (ULONG)wbp35_o_tool[i]);
    }
    left = VGroup,
        Child, ColGroup(2),
            Child, wbp35_lab(18021, "Placement:"), Child, wbp35_o_place,
            Child, wbp35_lab(18022, "Type:"), Child, wbp35_o_type,
            Child, wbp35_lab(18020, "Picture Name:"),
            Child, HGroup, MUIA_Group_Spacing, 0, Child, wbp35_o_name, Child, wbp35_o_namebtn, End,
            Child, wbp35_lab(18028, "Dither Quality:"), Child, wbp35_o_dith,
            Child, wbp35_lab(18032, "Color Quality:"), Child, wbp35_o_col,
            Child, HSpace(0), Child, wbp35_o_test,
            End,
        Child, VSpace(0),
        End;
    mid_g = VGroup,
        Child, HGroup, Child, HSpace(0), Child, wbp35_o_edit, Child, HSpace(0), End,
        Child, HGroup, Child, HSpace(0), Child, pre, Child, HSpace(0), End,
        Child, VSpace(0),
        End;
    right = VGroup,
        Child, wbp35_o_prev,
        Child, wbp35_o_pal,
        Child, row1,
        Child, row2,
        Child, VSpace(0),
        End;
    g = HGroup, Child, left, Child, mid_g, Child, right, End;
    if (!g) return NULL;
    DoMethod(wbp35_o_place, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp35_place_hook, MUIV_TriggerValue);
    DoMethod(wbp35_o_type, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp35_type_hook, MUIV_TriggerValue);
    DoMethod(wbp35_o_dith, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp35_dith_hook, MUIV_TriggerValue);
    DoMethod(wbp35_o_col, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp35_col_hook, MUIV_TriggerValue);
    DoMethod(wbp35_o_name, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp35_name_hook);
    DoMethod(wbp35_o_namebtn, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp35_select_hook);
    DoMethod(wbp35_o_test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&wbp35_test_hook);
    DoMethod(wbp35_o_edit, MUIM_Notify, PXA_Changed, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp35_draw_hook);
    DoMethod(wbp35_o_pal, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp35_pen_hook, MUIV_TriggerValue);
    return g;
}

/* a file read (start-up, Open..., Reset To Defaults, Last Saved, Restore): each placement from its chunk
 * (0x3c88); the placement shown, the palette's colour and the tool stay; at start-up: Workbench, colour 1,
 * freehand (0x4290, 0x4296) */
static void wbp35_after(Page *p)
{
    int i;
    for (i = 0; i < WBP35_N; i++) {
        u32 n = 0;
        u8 *d = pf_find(&p->st.pf, &wbp35_ch[i], &n);
        if (!d || n < 24) continue;
        memcpy(wbp35_hdr[i], d, 24);
        wbp35_type[i] = d[19] & 1;
        memset(wbp35_pat[i], 0, WBP35_PAT);
        memset(wbp35_pic[i], 0, WBP35_NAME);
        if (wbp35_type[i]) {
            wbp35_from_file(d + 24, n - 24, (signed char)d[21], wbp35_pat[i]);
            wbp35_clip(wbp35_pat[i], wbp35_d);
        } else {
            u32 l = ((u32)d[22] << 8) | d[23];
            if (l > n - 24) l = n - 24;
            if (l > WBP35_NAME - 1) l = WBP35_NAME - 1;
            memcpy(wbp35_pic[i], d + 24, l);
        }
    }
    wbp35_settle();
    if (!wbp35_started) {
        wbp35_started = 1;
        wbp35_cur = 0;
        wbp35_pen = 1;
        wbp35_select_tool(PXT_FREE);
    }
    nnset(wbp35_o_place, MUIA_Cycle_Active, wbp35_cur);
    set(wbp35_o_pal, PXA_Pen, wbp35_pen);
    set(wbp35_o_edit, PXA_Pen, wbp35_pen);
    wbp35_show();
}

/* Save, Use, Test: every placement as the writer puts it (0x387a) */
static int wbp35_before(Page *p)
{
    int i;
    for (i = 0; i < WBP35_N; i++) {
        unsigned char c[24 + WBP35_NAME];
        u32 len, on = 0;
        u8 *old;
        memcpy(c, wbp35_hdr[i], 24);
        if (wbp35_type[i]) {
            c[21] = (unsigned char)wbp35_to_file(wbp35_pat[i], wbp35_d, c + 24);
            len = (u32)wbp35_d * WBP35_PLANE;
        } else {
            len = (u32)strlen(wbp35_pic[i]);
            memcpy(c + 24, wbp35_pic[i], len);
            c[21] = 0;
        }
        c[22] = (unsigned char)(len >> 8);
        c[23] = (unsigned char)len;
        old = pf_find(&p->st.pf, &wbp35_ch[i], &on);
        if (!old || on != 24 + len || memcmp(old, c, 24 + len)) {
            u8 *w = pf_resize(&p->st.pf, &wbp35_ch[i], 24 + len);
            if (!w) return 0;
            memcpy(w, c, 24 + len);
            p->st.changed = 1;
        }
    }
    wbp35_settle();
    return 1;
}

static void wbp35_exit(void)
{
    int i;
    wbp35_h3 = NULL;
    if (wbp35_fr) { MUI_FreeAslRequest(wbp35_fr); wbp35_fr = NULL; }
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    wbp35_o_place = wbp35_o_type = wbp35_o_name = wbp35_o_namebtn = wbp35_o_dith = wbp35_o_col = NULL;
    wbp35_o_test = wbp35_o_prev = wbp35_o_edit = wbp35_o_pal = NULL;
    for (i = 0; i < 8; i++) wbp35_o_preset[i] = NULL;
    for (i = 0; i < 11; i++) wbp35_o_tool[i] = NULL;
    memset(wbp35_hdr, 0, sizeof(wbp35_hdr));
    memset(wbp35_pat, 0, sizeof(wbp35_pat));
    memset(wbp35_pic, 0, sizeof(wbp35_pic));
    for (i = 0; i < WBP35_N; i++) { wbp35_type[i] = 1; wbp35_hdr[i][17] = (unsigned char)i; wbp35_hdr[i][19] = 1; }
    wbp35_settle();
    wbp35_hasund = wbp35_hasred = wbp35_started = 0;
    wbp35_pg = NULL;
}
#endif /* AP_NO_GUI */

/* the PTRN handler: the 24-byte header first, 1-23 bytes = an IFF error (the count returned); 0 bytes are not read
 * (the shared reader, reader table 3.5/3.9) */
AP_CHUNK_MIN(wbp9_check, 24, 1)

static const Module mod = {
    .name = "WBPattern_OS35", .title = "WBPattern", .version = "0.5", .kind = MK_IFF,
    /* every file read is made what 44.16's window writes back (wbp35_normalise); PRHD version 0 only (0xc04);
     * e cleared on the ENVARC: and Save As files (0xdb2), not on ENV: */
    .mflags = MF_VARCHUNKS | MF_AFTERLOAD | MF_EXT, .xflags = XF_F35_READER, .check_chunk = wbp9_check, .after_load = wbp35_normalise,
    .cat_load = 18005, .cat_save = 18006, .txt_load = "Load Backdrop Pattern", .txt_save = "Save Backdrop Pattern",
    .file = "wbpattern.prefs",                                              /* 44.16's name (0x44a6, 0x44be) */
    .editor = "SYS:Prefs/WBPattern",
    .chunks = wbp35_ch, .nchunks = SIZEOF(wbp35_ch), .keys = wbp35_keys, .nkeys = SIZEOF(wbp35_keys),
    .init = wbp35_init,
    .categories = AP_CATEGORY_OS35,       /* an editor of AmigaOS 3.5: that category only */
    .page = PAGE(wbp35_page), .wintitle = "WBPattern Preferences", .after = AFTER(wbp35_after),
    .before_write = BEFORE(wbp35_before), .exit = EXIT(wbp35_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 WBPattern 44.16",
           "Backdrops of the Workbench window, the other windows and the screen: a picture with its quality or a 16x16 pattern of up to 3 planes (wbpattern.prefs).",
           "AmigaOS 3.5")
AP_MODULE(mod, WBPattern_OS35, "0.5 (28.11.2026)")
