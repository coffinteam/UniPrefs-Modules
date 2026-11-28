/* wbpattern_os3x - the backdrop patterns of AmigaOS 3.1 Prefs/WBPattern 39.12 and AmigaOS 3.0 Prefs/WBPattern
 * 39.11 (wbpattern.prefs), shared by the modules WBPattern_OS31 and WBPattern_OS30.
 *
 * Every fact is from the disassembly of the two load files (docs/wbpattern-os31-os30-spec-2026-11-24.md);
 * offsets T+x are in code hunk 0 of 39.12, D+x in its data hunk 2. The two editors behave the same, but for
 * the file requester's filter (bug 1 of 3.0, fixed in 3.1: the module shows drawers in both).
 *
 * The file: FORM PREF, PRHD (6 zero bytes), then one PTRN chunk per placement (wbp_Which 0 Workbench,
 * 1 Windows, 2 Screen): the 24-byte struct WBPatternPrefs, then wbp_DataLength bytes: the picture name (no
 * NUL) when bit 0 of wbp_Flags is clear, else the pattern: 16 x 16 pixels, wbp_Depth planes of 32 bytes.
 *
 * Without WBP3_OS (the host tests) only the pure code below is compiled.
 */
#ifndef WBPATTERN_OS3X_H
#define WBPATTERN_OS3X_H

#define WBP3_N      3           /* placements: Workbench, Windows, Screen (wbp_Which) */
#define WBP3_PLANE  32          /* one plane: 16 rows of 2 bytes */
#define WBP3_PAT    96          /* the editor keeps 3 planes at most (min(depth, 3), T+0x43bc) */
#define WBP3_NAME   300         /* a picture name: 300 bytes (T+0x44f4, the requester's path buffer T+0x2490) */

/* ---- pure code (host tests) ------------------------------------------------------------------------------ */

/* a pattern read from a PTRN chunk (T+0x4168): planes 0 .. min(wbp_Depth, screen depth) - 1 are read, the
 * planes from wbp_Depth up to 2 are cleared. The editor's bitmaps have 3 planes of their own; planes 3 and
 * up point at plane 2 (T+0x46ce), so a deeper file's last plane read ends in plane 2. wbp_Depth is a BYTE
 * (ext.w at T+0x41f4): a negative one reads nothing. A plane the chunk does not hold is left clear (the
 * editor drops the whole pattern then, bug 4) */
static inline void wbp3_from_file(const unsigned char *b, unsigned long len, int dfile, int dscreen,
                                  unsigned char pat[WBP3_PAT])
{
    int k, m = dfile < dscreen ? dfile : dscreen;
    memset(pat, 0, WBP3_PAT);
    for (k = 0; k < m; k++) {
        int to = k < 2 ? k : 2;
        if (to >= dscreen) break;
        if ((unsigned long)(k + 1) * WBP3_PLANE <= len) memcpy(pat + to * WBP3_PLANE, b + k * WBP3_PLANE, WBP3_PLANE);
        else memset(pat + to * WBP3_PLANE, 0, WBP3_PLANE);
    }
}

/* a pattern as the writer puts it in its PTRN chunk (T+0x437c): d planes (d = min(Workbench depth, window's
 * screen depth, 3)), wbp_DataLength d x 32; wbp_Depth d, or 0 when those planes are all clear (T+0x4460) */
static inline int wbp3_to_file(const unsigned char pat[WBP3_PAT], int d, unsigned char out[WBP3_PAT])
{
    int k, set = 0;
    if (d < 0) d = 0;
    if (d > 3) d = 3;
    memcpy(out, pat, (size_t)d * WBP3_PLANE);
    for (k = 0; k < d * WBP3_PLANE; k++) if (out[k]) set = 1;
    return set ? d : 0;
}

/* the colour (0-7) a screen pen leaves in the pattern: planes 0 and 1, and plane 2 = the screen bitmap's last
 * plane (planes 3 and up are plane 2, T+0x46ce): the palette's pens 0-3 and 2^depth-4 .. 2^depth-1
 * (colour table T+0x1620) give the colours 0-7 */
static inline int wbp3_index_of(unsigned long pen, int depth)
{
    int c;
    if (depth <= 0) return 0;
    c = (int)(pen & 3) & ((1 << (depth < 2 ? depth : 2)) - 1);
    if (depth >= 3 && ((pen >> (depth - 1)) & 1)) c |= 4;
    return c;
}

/* the screen pen that shows colour c (0-7) of the pattern */
static inline unsigned long wbp3_pen_of(int c, int depth)
{
    if (depth < 3) return (unsigned long)c & ((1ul << (depth > 0 ? depth : 0)) - 1);
    return (c & 4) ? (1ul << depth) - 8 + c : (unsigned long)(c & 3);
}

/* preset k (0-7) of the editor's chip data (hunk 1, 512 bytes): a 64 x 32 bitmap of 2 planes, 8 bytes a row,
 * planes at 0 and 256 (struct BitMap D+0x5fa); presets 0-3 on its top row, 4-7 below (T+0x22d4). out: two
 * planes of 32 bytes */
static inline void wbp3_preset(const unsigned char *h1, int k, unsigned char out[64])
{
    int p, r;
    for (p = 0; p < 2; p++)
        for (r = 0; r < 16; r++) {
            int row = (k / 4) * 16 + r;
            out[p * 32 + 2 * r] = h1[p * 256 + row * 8 + (k % 4) * 2];
            out[p * 32 + 2 * r + 1] = h1[p * 256 + row * 8 + (k % 4) * 2 + 1];
        }
}

static inline void wbp3_hex(const unsigned char *b, int n, char *out)
{
    static const char dig[] = "0123456789ABCDEF";
    int k;
    for (k = 0; k < n; k++) { out[2 * k] = dig[b[k] >> 4]; out[2 * k + 1] = dig[b[k] & 15]; }
    out[2 * n] = 0;
}

static inline int wbp3_hexval(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

/* hex text to bytes, at most max; the number of bytes */
static inline int wbp3_unhex(const char *s, unsigned char *b, int max)
{
    int n = 0;
    while (n < max && s[0] && s[1]) {
        int a = wbp3_hexval((unsigned char)s[0]), c = wbp3_hexval((unsigned char)s[1]);
        if (a < 0 || c < 0) break;
        b[n++] = (unsigned char)(a * 16 + c);
        s += 2;
    }
    return n;
}

/* ---- the module ------------------------------------------------------------------------------------------ */
#ifdef WBP3_OS

/* one PTRN chunk a placement, told apart by wbp_Which (offset 16); a missing one is made with its header */
static const PChunkSel wbp3_ch[WBP3_N] = {
    { PF_ID('P','T','R','N'), 24, 16, 2, 0 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 1 },
    { PF_ID('P','T','R','N'), 24, 16, 2, 2 },
};

static const char *const wbp3_type_names[] = { "Picture", "Pattern", NULL };

/* the fields the editor sets (T+0x2342 Type, T+0x437c the writer); every other byte of the header is
 * written back as read (the reader copies all 24 bytes, T+0x41d6). The order counts: Pattern before
 * Picture (they share the bytes after the header; the page sets both, see wbp3_before) */
#define WBP3_PLACE(c, P) \
    { .name = P ".Type", .label = P ": type", .type = KT_ENUM, .chunk = c, .off = 18, .size = 2, .mask = 0x0001, \
      .names = wbp3_type_names, .min = NOR, .help = "wbp_Flags bit 0 (WBPF_PATTERN)" }, \
    { .name = P ".Pattern", .label = P ": pattern", .type = KT_BYTES, .chunk = c, .off = 24, .size = 0, \
      .count = 2, .min = NOR, .help = "16x16 pattern, planes in hex (Type=Pattern)" }, \
    { .name = P ".Picture", .label = P ": picture", .type = KT_VSTR, .chunk = c, .off = 24, .size = WBP3_NAME - 1, \
      .count = 2, .min = NOR, .help = "Picture file (Type=Picture)" }, \
    { .name = P ".Depth", .label = P ": pattern planes", .type = KT_INT, .chunk = c, .off = 21, .size = 1, \
      .flags = KF_SIGNED, .min = 0, .max = 3, .help = "wbp_Depth: planes of the pattern, 0 = all clear" }, \
    { .name = P ".Revision", .label = P ": revision", .type = KT_INT, .chunk = c, .off = 20, .size = 1, \
      .flags = KF_SIGNED, .min = NOR, .help = "wbp_Revision, 0 in a pattern written by the editor" }

static const Key wbp3_keys[] = {
    WBP3_PLACE(0, "Workbench"), WBP3_PLACE(1, "Windows"), WBP3_PLACE(2, "Screen"),
};
enum { WBP3_K_TYPE, WBP3_K_PATTERN, WBP3_K_PICTURE, WBP3_K_DEPTH, WBP3_K_REV, WBP3_KPER };

/* the Workbench's depth: the editor takes it from the default public screen at start-up (T+0x1394), 3 when
 * there is none; the window's screen limits it further when one is open (T+0x4396) */
#ifndef AP_NO_GUI
static int wbp3_pub_depth(void)
{
    struct Library *ib = OpenLibrary((STRPTR)"intuition.library", 37);
    struct Screen *s;
    int d = 3;
    if (!ib) return d;
    /* LockPubScreen(NULL) / UnlockPubScreen(NULL, s) on its own base: the CLI has no IntuitionBase */
    s = LP1(0x1fe, struct Screen *, LockPubScreen, CONST_STRPTR, NULL, a0, , ib);
    if (s) {
        d = s->BitMap.Depth;
        LP2NR(0x204, UnlockPubScreen, CONST_STRPTR, NULL, a0, struct Screen *, s, a1, , ib);
    }
    CloseLibrary(ib);
    return d;
}
#else
static int wbp3_pub_depth(void) { return 3; }
#endif

/* a new file: the editor's defaults (T+0x13c4: wbp_Flags WBPF_PATTERN, everything else 0, every pattern clear)
 * as its writer puts them: d planes of 0, wbp_Depth 0, wbp_DataLength d x 32 */
static void wbp3_init(PFile *pf)
{
    int i, d = wbp3_pub_depth();
    if (d > 3) d = 3;
    if (d < 0) d = 0;
    for (i = 0; i < WBP3_N; i++) {
        u8 *c = pf_resize(pf, &wbp3_ch[i], 24 + d * WBP3_PLANE);
        if (!c) continue;
        memset(c, 0, 24 + d * WBP3_PLANE);
        c[17] = (u8)i;                    /* wbp_Which */
        c[19] = 0x01;                     /* wbp_Flags: WBPF_PATTERN */
        c[23] = (u8)(d * WBP3_PLANE);     /* wbp_DataLength */
    }
}

/* after every file read (MF_AFTERLOAD): each placement as the reader takes it (T+0x4168) and the writer puts it
 * back (T+0x437c), so the CLI writes what the editor writes (V4 25.11, 39.12 FROM USE: a pattern of wbp_Depth 0
 * comes back with its planes clear). A pattern: wbp3_from_file, then d = min(Workbench depth, 3) planes,
 * wbp_Depth d or 0, wbp_Revision 0; a picture: the name up to its first NUL (NUL put at wbp_DataLength, bug 8),
 * wbp_DataLength its length */
static void wbp3_after_load(PFile *pf)
{
    int i, d = wbp3_pub_depth(), sd = d;
    if (d > 3) d = 3;
    if (d < 0) d = 0;
    for (i = 0; i < WBP3_N; i++) {
        u32 n;
        u8 *c = pf_find(pf, &wbp3_ch[i], &n), pat[WBP3_PAT], out[WBP3_PAT];
        if (!c || n < 24) continue;
        if (c[19] & 1) {
            int dep;
            wbp3_from_file(c + 24, n - 24, (signed char)c[21], sd, pat);
            dep = wbp3_to_file(pat, d, out);
            if (!(c = pf_resize(pf, &wbp3_ch[i], 24 + d * WBP3_PLANE))) continue;
            memcpy(c + 24, out, (size_t)d * WBP3_PLANE);
            c[20] = 0;
            c[21] = (u8)dep;
            c[22] = 0;
            c[23] = (u8)(d * WBP3_PLANE);
        } else {
            u32 len = (u32)c[22] << 8 | c[23], k;
            if (len > n - 24) len = n - 24;
            if (len > WBP3_NAME - 1) len = WBP3_NAME - 1;
            for (k = 0; k < len && c[24 + k]; k++) ;
            if (!(c = pf_resize(pf, &wbp3_ch[i], 24 + k))) continue;
            c[22] = (u8)(k >> 8);
            c[23] = (u8)k;
        }
    }
}

#ifndef AP_NO_GUI
#include <datatypes/pictureclass.h>
#include <dos/dosasl.h>
#include <libraries/gadtools.h>
#include "wbpattern_art.h"

#define CATALOG "Sys/prefs.catalog"     /* the editor's, by its own numbers (table D+0x40c) */

struct Library *DataTypesBase;

static Page *wbp3_pg;
static Bind *wbp3_b[WBP3_N][WBP3_KPER];
static Object *wbp3_o_place, *wbp3_o_type, *wbp3_o_select, *wbp3_o_name, *wbp3_o_test, *wbp3_o_prev, *wbp3_o_edit,
              *wbp3_o_strip, *wbp3_o_undo, *wbp3_o_clear, *wbp3_o_preset[8];
static unsigned char wbp3_pat[WBP3_N][WBP3_PAT];   /* the patterns (EdData+1674+972: one bitmap, x = 16 x Which) */
static unsigned char wbp3_last[WBP3_N][WBP3_PAT];  /* the pattern before the stroke in progress */
static unsigned char wbp3_und[WBP3_N][WBP3_PAT];   /* Undo (EdData+4730; one for all placements: bug 2) */
static char wbp3_pic[WBP3_N][WBP3_NAME];           /* the picture names (EdData+1746 + 300 x Which) */
static int wbp3_type[WBP3_N];                      /* 1 = pattern (wbp_Flags bit 0) */
static int wbp3_cur, wbp3_pen = 1, wbp3_started, wbp3_retest, wbp3_tr_done, wbp3_cat3x = -1;
static int wbp3_dscr = 3, wbp3_pd = 3, wbp3_havecol;
static ULONG wbp3_rgb[8 * 3];
static UBYTE wbp3_sparse[8];
static u8 *wbp3_presets;
static char wbp3_imgpath[WBP3_NAME];                /* Load Image...: the last picture (EdData+5012) */
static char wbp3_hexbuf[3 * 48 * 8 * 2 + 1];        /* the preview: 64 x 48, up to 3 planes */
static char wbp3_mkey[6][2];

static const char *wbp3_place_lab[] = { "Workbench", "Windows", "Screen", NULL };
static const LONG wbp3_place_id[] = { 18010, 18011, 18016, 0 };
static const char *wbp3_type_lab[] = { "Picture", "Pattern", NULL };
static const LONG wbp3_type_id[] = { 18023, 18024, 0 };

/* a text of the editor: its numbers 18000-18027 mean the same in every prefs.catalog (the AmigaOS 3.9 editor
 * has them too); its numbers below 18000 are the AmigaOS 3.0/3.1 catalog's common texts, which the 3.5/3.9
 * catalog gives other texts (9 "Project", 13 "Edit", 22 "R\0Restore", 24 "I\0Create Icons?", 27 "_Cancel",
 * 28 "OK"); such a catalog has a number 29 ("Retry|Cancel"), no 3.0/3.1 one has: the built-in English then */
static const char *wbp3_cat(LONG id)
{
    if (wbp3_cat3x < 0) wbp3_cat3x = cat_str(CATALOG, 29, NULL) == NULL;
    return id < 18000 && !wbp3_cat3x ? "" : CATALOG;
}
#define WBP3_TR(id, s) cat_str(wbp3_cat(id), (id), (s))

/* the editor's error requester (T+0x2d74: EasyRequest "Program Error", the text, "OK"); its codes (T+0x2e1a):
 * up to 5 = catalog 23 + code, above 5 = 17995 + code */
static void wbp3_error(int code, const char *a1, const char *a2)
{
    static const char *const low[6] = { "", "Not enough memory", "Unknown IFF chunk", "Unknown prefs file version",
                                        "Error processing IFF file\n%s", "Error accessing file\n%s,\n%s" };
    static const char *const high[4] = { "Requires datatypes.library V39", "Could not open clipboard",
                                         "Clipboard does not contain graphics", "Does not contain graphics" };
    LONG id = code <= 5 ? 23 + code : 17995 + code;
    const char *t = WBP3_TR(id, code <= 5 ? low[code] : high[code - 6]);
    MUI_Request(app, win, 0, (STRPTR)WBP3_TR(1, "Program Error"), (STRPTR)WBP3_TR(22, "OK"), (STRPTR)t,
                (ULONG)(a1 ? a1 : ""), (ULONG)(a2 ? a2 : ""));
}

/* error 5: the file and the DOS fault of code (the editor shows a stale fault there: bug 6) */
static void wbp3_fault(const char *path, LONG code)
{
    char f[100];
    Fault(code, NULL, (STRPTR)f, sizeof(f));
    wbp3_error(5, path, f);
}

/* the pattern to the editor and the preview (64 x 48: the pattern 4 x 3 times, T+0x197c) */
static void wbp3_shown(void)
{
    const unsigned char *s = wbp3_pat[wbp3_cur];
    char *h = wbp3_hexbuf;
    int p, r, k;
    wbp3_hex(s, wbp3_pd * WBP3_PLANE, wbp3_hexbuf);
    set(wbp3_o_edit, PXA_Data, (ULONG)wbp3_hexbuf);
    for (p = 0; p < wbp3_pd; p++)
        for (r = 0; r < 48; r++)
            for (k = 0; k < 4; k++) {
                wbp3_hex(s + p * WBP3_PLANE + (r % 16) * 2, 2, h);
                h += 4;
            }
    *h = 0;
    set(wbp3_o_prev, PXA_Data, (ULONG)wbp3_hexbuf);
}

/* the gadgets for the placement shown (T+0x1cb8): a pattern ghosts the picture's gadgets, a picture the
 * pattern's (Undo, Clear, palette, editor, presets; preview and presets dotted over, T+0x1bcc) */
static void wbp3_show(void)
{
    int i = wbp3_cur, pat = wbp3_type[i], k;
    nnset(wbp3_o_place, MUIA_Cycle_Active, i);
    nnset(wbp3_o_type, MUIA_Cycle_Active, pat);
    set(wbp3_o_select, MUIA_Disabled, pat);
    set(wbp3_o_name, MUIA_Text_Contents, (ULONG)(pat ? "" : (char *)FilePart((STRPTR)wbp3_pic[i])));
    set(wbp3_o_name, MUIA_Disabled, pat);
    set(wbp3_o_undo, MUIA_Disabled, !pat);
    set(wbp3_o_clear, MUIA_Disabled, !pat);
    set(wbp3_o_strip, MUIA_Disabled, !pat);
    set(wbp3_o_edit, MUIA_Disabled, !pat);
    set(wbp3_o_prev, MUIA_Disabled, !pat);
    for (k = 0; k < 8; k++) if (wbp3_o_preset[k]) set(wbp3_o_preset[k], MUIA_Disabled, !pat);
    wbp3_shown();
}

/* a new pattern for the placement shown; undo: the old one into the undo buffer first (T+0x390c) */
static void wbp3_put(const unsigned char *n, int undo)
{
    int i = wbp3_cur;
    if (undo) memcpy(wbp3_und[i], wbp3_pat[i], WBP3_PAT);
    memcpy(wbp3_pat[i], n, WBP3_PAT);
    memcpy(wbp3_last[i], n, WBP3_PAT);
    wbp3_shown();
}

/* every pixel one colour (T+0x4604: RectFill of the placement's 16 x 16) */
static void wbp3_fill(int c)
{
    unsigned char n[WBP3_PAT];
    int p;
    memset(n, 0, sizeof(n));
    for (p = 0; p < wbp3_pd; p++) if (c & (1 << p)) memset(n + p * WBP3_PLANE, 0xFF, WBP3_PLANE);
    wbp3_put(n, 1);
}

HOOK(wbp3_place_func)                     /* gadget 19 Placement (T+0x23ae) */
{
    (void)h; (void)o;
    wbp3_cur = (int)args[0];
    wbp3_show();
    return 0;
}
HOOKDEF(wbp3_place_hook, wbp3_place_func);

HOOK(wbp3_type_func)                      /* gadget 23 Type (T+0x2342): wbp_Flags bit 0 */
{
    (void)h; (void)o;
    wbp3_type[wbp3_cur] = args[0] ? 1 : 0;
    wbp3_show();
    return 0;
}
HOOKDEF(wbp3_type_hook, wbp3_type_func);

/* a stroke ended (gadget 22): its start is the undo point (SELECTDOWN, T+0x356a) */
HOOK(wbp3_draw_func)
{
    char *s = NULL;
    unsigned char n[WBP3_PAT];
    int i = wbp3_cur;
    (void)h; (void)o; (void)args;
    get(wbp3_o_edit, PXA_Data, &s);
    if (!s) return 0;
    memset(n, 0, sizeof(n));
    wbp3_unhex(s, n, wbp3_pd * WBP3_PLANE);
    memcpy(wbp3_und[i], wbp3_last[i], WBP3_PAT);
    memcpy(wbp3_pat[i], n, WBP3_PAT);
    memcpy(wbp3_last[i], n, WBP3_PAT);
    wbp3_shown();
    return 0;
}
HOOKDEF(wbp3_draw_hook, wbp3_draw_func);

HOOK(wbp3_pen_func)                       /* gadget 21 the palette (T+0x244e) */
{
    (void)h; (void)o;
    wbp3_pen = (int)args[0];
    set(wbp3_o_edit, PXA_Pen, wbp3_pen);
    return 0;
}
HOOKDEF(wbp3_pen_hook, wbp3_pen_func);

/* gadget 20 a preset (T+0x22b6): the pattern cleared, the preset's 2 planes over it */
HOOK(wbp3_preset_func)
{
    unsigned char n[WBP3_PAT], t[64];
    (void)h; (void)o;
    if (!wbp3_presets) return 0;
    memset(n, 0, sizeof(n));
    wbp3_preset(wbp3_presets, (int)args[0], t);
    memcpy(n, t, wbp3_pd >= 2 ? 64 : 32);
    wbp3_put(n, 1);
    return 0;
}
HOOKDEF(wbp3_preset_hook, wbp3_preset_func);

HOOK(wbp3_undo_func)                      /* gadget 15 Undo, Edit > Undo (T+0x20a2, 0x3964): a swap */
{
    unsigned char t[WBP3_PAT];
    (void)h; (void)o; (void)args;
    memcpy(t, wbp3_und[wbp3_cur], WBP3_PAT);
    memcpy(wbp3_und[wbp3_cur], wbp3_pat[wbp3_cur], WBP3_PAT);
    wbp3_put(t, 0);
    return 0;
}
HOOKDEF(wbp3_undo_hook, wbp3_undo_func);

HOOK(wbp3_clear_func)                     /* gadget 18 Clear (T+0x20cc, 0x342c): the palette's colour */
{
    (void)h; (void)o; (void)args;
    wbp3_fill(wbp3_pen);
    return 0;
}
HOOKDEF(wbp3_clear_hook, wbp3_clear_func);

HOOK(wbp3_erase_func)                     /* Edit > Erase (T+0x3c0c, 0x343c): colour 0 */
{
    (void)h; (void)o; (void)args;
    wbp3_fill(0);
    return 0;
}
HOOKDEF(wbp3_erase_hook, wbp3_erase_func);

/* gadget 17 Test (T+0x21d6): the file written to ENV: now (the editor under the IPrefs semaphore, T+0x1250); after
 * it, Reset To Defaults, Last Saved and Restore write ENV: once more (T+0x26c0) */
HOOK(wbp3_test_func)
{
    (void)h; (void)o; (void)args;
    if (page_test(wbp3_pg)) wbp3_retest = 1;
    return 0;
}
HOOKDEF(wbp3_test_hook, wbp3_test_func);

/* the requesters' filter (3.1 T+0x20fe): drawers, and files whose datatype is a picture */
static LONG wbp3_filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *fr __asm("a2"),
                             register struct AnchorPath *ap __asm("a1"))
{
    char path[WBP3_NAME];
    BPTR l;
    struct DataType *dt;
    LONG ok = FALSE;
    (void)h;
    snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
    AddPart((STRPTR)path, ap->ap_Info.fib_FileName, sizeof(path));
    if ((l = Lock((STRPTR)path, ACCESS_READ)) != 0) {
        if (ap->ap_Info.fib_DirEntryType >= 0) ok = TRUE;      /* 3.0 drops drawers: bug 1 */
        else if ((dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL)) != NULL) {
            ok = dt->dtn_Header->dth_GroupID == GID_PICTURE;
            ReleaseDataType(dt);
        }
        UnLock(l);
    }
    return ok;
}
static struct Hook wbp3_filter_hook = { { NULL, NULL }, (APTR)wbp3_filter_func, NULL, NULL };

/* a file requester as the editor's (T+0x219c, 0x3e5e): its title, the drawer and file of cur, no icons */
static int wbp3_ask(LONG title, const char *tdef, const char *cur, char *path)
{
    char dir[WBP3_NAME];
    struct FileRequester *fr;
    int ok = 0;
    snprintf(dir, sizeof(dir), "%s", cur);
    *(char *)PathPart((STRPTR)dir) = 0;
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_TitleText, (ULONG)WBP3_TR(title, tdef), ASLFR_Window, (ULONG)_window(win),
                           ASLFR_InitialDrawer, (ULONG)dir, ASLFR_InitialFile, (ULONG)FilePart((STRPTR)cur),
                           ASLFR_SleepWindow, TRUE, ASLFR_RejectIcons, TRUE,
                           ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &wbp3_filter_hook : NULL), TAG_DONE)) {
        snprintf(path, WBP3_NAME, "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)path, fr->fr_File, WBP3_NAME);
        ok = fr->fr_File[0] ? 1 : 2;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return ok;
}

/* gadget 24 Select Picture... (T+0x2476): no file = no picture; else the full name of a picture file */
HOOK(wbp3_select_func)
{
    char path[WBP3_NAME];
    BPTR l;
    LONG e;
    int r;
    (void)h; (void)o; (void)args;
    if (!(r = wbp3_ask(18025, "Select Picture", wbp3_pic[wbp3_cur], path))) return 0;
    if (r == 2) {
        wbp3_pic[wbp3_cur][0] = 0;
        wbp3_show();
        return 0;
    }
    if (!(l = Lock((STRPTR)path, ACCESS_READ))) {
        wbp3_fault(path, IoErr());
        return 0;
    }
    if (!NameFromLock(l, (STRPTR)path, sizeof(path))) {
        e = IoErr();
        UnLock(l);
        wbp3_fault(path, e);
        return 0;
    }
    if (DataTypesBase) {
        struct DataType *dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL);
        ULONG gid;
        if (!dt) {
            e = IoErr();
            UnLock(l);
            wbp3_fault(path, e);
            return 0;
        }
        gid = dt->dtn_Header->dth_GroupID;
        ReleaseDataType(dt);
        if (gid != GID_PICTURE) {
            UnLock(l);
            wbp3_error(9, NULL, NULL);
            return 0;
        }
    }
    UnLock(l);
    snprintf(wbp3_pic[wbp3_cur], WBP3_NAME, "%s", path);
    wbp3_show();
    return 0;
}
HOOKDEF(wbp3_select_hook, wbp3_select_func);

/* a picture into the pattern (T+0x3fc2): remapped to the palette's pens on the window's screen, its top left
 * 16 x 16 over a cleared pattern, the pens' planes as the editor's bitmap keeps them */
static void wbp3_take(APTR name, ULONG src)
{
    struct Screen *scr = _screen(wbp3_o_edit);
    int sd = scr->BitMap.Depth, n = sd < 31 ? 1 << sd : 256, j;
    Object *dto;
    struct BitMapHeader *bmh = NULL;
    struct BitMap *bm = NULL;
    for (j = 0; j < 4; j++) { wbp3_sparse[j] = (UBYTE)j; wbp3_sparse[4 + j] = (UBYTE)(n - 4 + j); }
    dto = NewDTObject(name, DTA_SourceType, src, DTA_GroupID, GID_PICTURE, PDTA_Screen, (ULONG)scr,
                      PDTA_NumSparse, n < 8 ? n : 8, PDTA_SparseTable, (ULONG)wbp3_sparse, PDTA_Remap, TRUE, TAG_DONE);
    if (!dto) {
        wbp3_error(src == DTST_CLIPBOARD ? 8 : 9, NULL, NULL);
        return;
    }
    DoMethod(dto, DTM_PROCLAYOUT, NULL, TRUE);
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_BitMap, (ULONG)&bm, TAG_DONE) == 2 && bm && bmh) {
        unsigned char np[WBP3_PAT];
        struct RastPort rp;
        int w = bmh->bmh_Width < 16 ? bmh->bmh_Width : 16, ht = bmh->bmh_Height < 16 ? bmh->bmh_Height : 16, x, y;
        int bd = (int)GetBitMapAttr(bm, BMA_DEPTH), m = bd < wbp3_dscr ? bd : wbp3_dscr;
        memset(np, 0, sizeof(np));
        InitRastPort(&rp);
        rp.BitMap = bm;
        for (y = 0; y < ht; y++)
            for (x = 0; x < w; x++) {
                int c = wbp3_index_of((unsigned long)ReadPixel(&rp, x, y), m), p;
                for (p = 0; p < wbp3_pd; p++)
                    if (c & (1 << p)) np[p * WBP3_PLANE + y * 2 + x / 8] |= 0x80 >> (x & 7);
            }
        wbp3_put(np, 1);
    } else
        wbp3_error(src == DTST_CLIPBOARD ? 8 : 9, NULL, NULL);      /* the editor says 7 here: bug 5 */
    DisposeDTObject(dto);
}

HOOK(wbp3_load_func)                      /* Edit > Load Image... (T+0x3e98, command 16) */
{
    char path[WBP3_NAME];
    BPTR l;
    (void)h; (void)o; (void)args;
    if (!DataTypesBase) { wbp3_error(6, NULL, NULL); return 0; }
    if (!wbp3_ask(18027, "Select Image to Open", wbp3_imgpath, path)) return 0;
    if (!(l = Lock((STRPTR)path, ACCESS_READ))) { wbp3_fault(path, IoErr()); return 0; }   /* bug 3 */
    if (NameFromLock(l, (STRPTR)path, sizeof(path))) snprintf(wbp3_imgpath, sizeof(wbp3_imgpath), "%s", path);
    UnLock(l);
    wbp3_take((APTR)path, DTST_FILE);
    return 0;
}
HOOKDEF(wbp3_load_hook, wbp3_load_func);

HOOK(wbp3_paste_func)                     /* Edit > Paste (command 13): clipboard unit 0 (CLIPUNIT) */
{
    (void)h; (void)o; (void)args;
    if (!DataTypesBase) { wbp3_error(6, NULL, NULL); return 0; }
    wbp3_take((APTR)0, DTST_CLIPBOARD);
    return 0;
}
HOOKDEF(wbp3_paste_hook, wbp3_paste_func);

/* Edit > Copy (T+0x3c4e): a 16 x 16 picture of the Workbench's depth, the window screen's colours, to the
 * clipboard (DTM_COPY); 0 = done */
static int wbp3_copy(void)
{
    struct Screen *scr = _screen(wbp3_o_edit);
    int d = wbp3_dscr, n = d < 31 ? 1 << d : 256, x, y, i, rc = 7;
    struct BitMap *bm;
    Object *dto;
    struct BitMapHeader *bmh = NULL;
    struct ColorRegister *cr = NULL;
    ULONG *cregs = NULL;
    if (!DataTypesBase) { wbp3_error(6, NULL, NULL); return 6; }
    if (!(bm = AllocBitMap(16, 16, d, BMF_CLEAR, NULL))) { wbp3_error(7, NULL, NULL); return 7; }
    if (!(dto = NewDTObject((APTR)"WBPattern_Prefs", DTA_SourceType, DTST_RAM, DTA_GroupID, GID_PICTURE,
                            PDTA_NumColors, n, PDTA_BitMap, (ULONG)bm, PDTA_ModeID, 0, TAG_DONE))) {
        FreeBitMap(bm);
        wbp3_error(7, NULL, NULL);
        return 7;
    }
    if (GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_ColorRegisters, (ULONG)&cr, PDTA_CRegs, (ULONG)&cregs,
                   TAG_DONE) == 3 && bmh && cr && cregs) {
        struct RastPort rp;
        const unsigned char *s = wbp3_pat[wbp3_cur];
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
                int c = 0, p;
                for (p = 0; p < 3; p++)
                    if (s[p * WBP3_PLANE + y * 2 + x / 8] & (0x80 >> (x & 7))) c |= 1 << p;
                SetAPen(&rp, wbp3_pen_of(c, d));
                WritePixel(&rp, x, y);
            }
        DoMethod(dto, DTM_COPY, NULL);
        rc = 0;
    }
    DisposeDTObject(dto);
    if (rc) wbp3_error(rc, NULL, NULL);
    return rc;
}

HOOK(wbp3_copy_func)
{
    (void)h; (void)o; (void)args;
    wbp3_copy();
    return 0;
}
HOOKDEF(wbp3_copy_hook, wbp3_copy_func);

HOOK(wbp3_cut_func)                       /* Edit > Cut (T+0x3e3c): Copy, then Erase */
{
    (void)h; (void)o; (void)args;
    if (!wbp3_copy()) wbp3_fill(0);
    return 0;
}
HOOKDEF(wbp3_cut_hook, wbp3_cut_func);

static Object *wbp3_label(LONG id, const char *def)
{
    return Label1(WBP3_TR(id, def));
}

/* the window (T+0x15f0, gadgets D+0x2ec..0x3f4): 634 x 126 inner. Left: Placement, Type, Select Picture...,
 * Picture Name, Test; middle: the preview (4 x 3 tiles) and the 8 presets; the editor (6-pixel cells);
 * right: the palette, Undo, Clear; Save, Use, Cancel below */
static Object *wbp3_page(Page *p)
{
    static const LONG mid[6] = { 9, 10, 11, 12, 13, 18026 };
    static const char *const mdef[6] = { "X\0Cut", "C\0Copy", "V\0Paste", " \0Erase", "Z\0Undo", "J\0Load Image..." };
    static struct Hook *const mhook[6] = { &wbp3_cut_hook, &wbp3_copy_hook, &wbp3_paste_hook, &wbp3_erase_hook,
                                           &wbp3_undo_hook, &wbp3_load_hook };
    static const int mpos[6] = { 0, 1, 2, 3, 5, 7 };
    struct Screen *s;
    Object *g, *pre = NULL, *mid_col;
    int i, k;
    wbp3_pg = p;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    p->wintitle = WBP3_TR(18000, "WBPattern Preferences");
    if (!wbp3_tr_done) {
        TRL(wbp3_place_lab, wbp3_place_id);
        TRL(wbp3_type_lab, wbp3_type_id);
        wbp3_tr_done = 1;
    }
    /* the Workbench screen: its depth (T+0x1394), and colours 4-7 = its last four pens (T+0x1620) */
    wbp3_dscr = 3;
    wbp3_havecol = 0;
    if ((s = LockPubScreen(NULL)) != NULL) {
        wbp3_dscr = s->BitMap.Depth;
        if (wbp3_dscr > 3 && wbp3_dscr <= 8) {
            for (i = 0; i < 8; i++)
                GetRGB32(s->ViewPort.ColorMap, wbp3_pen_of(i, wbp3_dscr), 1, &wbp3_rgb[3 * i]);
            wbp3_havecol = 1;
        }
        UnlockPubScreen(NULL, s);
    }
    wbp3_pd = wbp3_dscr < 3 ? wbp3_dscr : 3;
    if (wbp3_pd < 1) wbp3_pd = 1;
    wbp3_presets = (u8 *)wbp_art_h1;          /* UniPrefs' own presets (wbpattern_art.h), nothing read from the editor */
    for (i = 0; i < WBP3_N; i++)
        for (k = 0; k < WBP3_KPER; k++)
            wbp3_b[i][k] = bind(p, wbp3_keys[i * WBP3_KPER + k].name, NULL, AD_VALUE, NULL);

    /* Edit menu (D+0x1e4): Cut, Copy, Paste, Erase, -, Undo, -, Load Image..., then UniPrefs' own three */
    for (i = 0; i < 6; i++) {
        p->edit[mpos[i]].label = cat_menu(wbp3_cat(mid[i]), mid[i], mdef[i], &wbp3_mkey[i][0]);
        p->edit[mpos[i]].key = wbp3_mkey[i][0] ? wbp3_mkey[i] : NULL;
        p->edit[mpos[i]].hook = mhook[i];
    }
    p->edit[4].label = p->edit[6].label = (const char *)NM_BARLABEL;
    p->edit[4].key = p->edit[6].key = NULL;
    p->edit[4].hook = p->edit[6].hook = NULL;

    wbp3_o_place = CycleObject, MUIA_Cycle_Entries, wbp3_place_lab, MUIA_CycleChain, 1, End;
    wbp3_o_type = CycleObject, MUIA_Cycle_Entries, wbp3_type_lab, MUIA_CycleChain, 1, End;
    wbp3_o_select = SimpleButton(WBP3_TR(18019, "Select Picture..."));
    wbp3_o_name = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    wbp3_o_test = SimpleButton(WBP3_TR(18012, "Test"));
    wbp3_o_undo = SimpleButton(WBP3_TR(18014, "Undo"));
    wbp3_o_clear = SimpleButton(WBP3_TR(18013, "Clear"));
    wbp3_o_edit = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, wbp3_pd, PXA_Cell, 6, PXA_Tool, PXT_DOTS,
                             PXA_Pen, wbp3_pen, PXA_Colors, (ULONG)(wbp3_havecol ? wbp3_rgb : NULL),
                             MUIA_Frame, MUIV_Frame_Button, TAG_DONE);
    wbp3_o_prev = pixels_new(PXA_Width, 64, PXA_Height, 48, PXA_Depth, wbp3_pd, PXA_Preview, 1, PXA_Cell, 1,
                             PXA_Colors, (ULONG)(wbp3_havecol ? wbp3_rgb : NULL), TextFrame, TAG_DONE);
    wbp3_o_strip = pixels_new(PXA_Width, 8, PXA_Height, 1, PXA_Depth, wbp3_pd, PXA_Preview, 3, PXA_Pen, wbp3_pen,
                              PXA_Colors, (ULONG)(wbp3_havecol ? wbp3_rgb : NULL), TextFrame, TAG_DONE);
    if (wbp3_presets) {
        pre = ColGroup(4), MUIA_Group_Spacing, 0, GroupFrame, End;
        for (i = 0; i < 8; i++) {
            unsigned char t[64];
            char hex[129];
            wbp3_preset(wbp3_presets, i, t);
            wbp3_hex(t, 64, hex);
            wbp3_o_preset[i] = pixels_new(PXA_Width, 16, PXA_Height, 16, PXA_Depth, 2, PXA_Preview, 1, PXA_Cell, 1,
                                          PXA_Data, (ULONG)hex, MUIA_InputMode, MUIV_InputMode_RelVerify, TAG_DONE);
            if (pre && wbp3_o_preset[i]) {
                DoMethod(wbp3_o_preset[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                         (ULONG)&wbp3_preset_hook, i);
                DoMethod(pre, OM_ADDMEMBER, (ULONG)wbp3_o_preset[i]);
            }
        }
    }
    mid_col = pre ? VGroup,
            Child, HGroup, Child, HSpace(0), Child, wbp3_o_prev, Child, HSpace(0), End,
            Child, TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, (ULONG)WBP3_TR(18015, "Presets"), End,
            Child, HGroup, Child, HSpace(0), Child, pre, Child, HSpace(0), End,
            Child, VSpace(0),
            End
        : VGroup,
            Child, HGroup, Child, HSpace(0), Child, wbp3_o_prev, Child, HSpace(0), End,
            Child, VSpace(0),
            End;
    g = HGroup,
        Child, VGroup,
            Child, ColGroup(2),
                Child, wbp3_label(18021, "Placement:"), Child, wbp3_o_place,
                Child, wbp3_label(18022, "Type:"), Child, wbp3_o_type,
                Child, HSpace(0), Child, wbp3_o_select,
                Child, wbp3_label(18020, "Picture Name:"), Child, wbp3_o_name,
                Child, HSpace(0), Child, VSpace(0),
                Child, HSpace(0), Child, wbp3_o_test,
                End,
            End,
        Child, mid_col,
        Child, VGroup, Child, wbp3_o_edit, Child, VSpace(0), End,
        Child, VGroup,
            Child, wbp3_o_strip,
            Child, VSpace(0),
            Child, wbp3_o_undo,
            Child, wbp3_o_clear,
            End,
        End;
    if (!g) return NULL;
    DoMethod(wbp3_o_place, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp3_place_hook, MUIV_TriggerValue);
    DoMethod(wbp3_o_type, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp3_type_hook, MUIV_TriggerValue);
    DoMethod(wbp3_o_select, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp3_select_hook);
    DoMethod(wbp3_o_test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&wbp3_test_hook);
    DoMethod(wbp3_o_undo, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&wbp3_undo_hook);
    DoMethod(wbp3_o_clear, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp3_clear_hook);
    DoMethod(wbp3_o_edit, MUIM_Notify, PXA_Changed, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&wbp3_draw_hook);
    DoMethod(wbp3_o_strip, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&wbp3_pen_hook, MUIV_TriggerValue);
    return g;
}

/* the binds hold the values read: the type, and the picture name or the pattern of each placement. The
 * other one stays as the page had it (a file read sets only the one it holds, T+0x41e4); Placement and the
 * palette's colour stay as they were */
static void wbp3_after(Page *p)
{
    int i;
    for (i = 0; i < WBP3_N; i++) {
        Bind **b = wbp3_b[i];
        wbp3_type[i] = !strcmp(value_get(b[WBP3_K_TYPE]), "Pattern");
        if (wbp3_type[i]) {
            unsigned char raw[200];
            int n = wbp3_unhex(value_get(b[WBP3_K_PATTERN]), raw, sizeof(raw));
            wbp3_from_file(raw, (unsigned long)n, atoi(value_get(b[WBP3_K_DEPTH])), wbp3_dscr, wbp3_pat[i]);
            memcpy(wbp3_last[i], wbp3_pat[i], WBP3_PAT);
        } else
            snprintf(wbp3_pic[i], WBP3_NAME, "%s", value_get(b[WBP3_K_PICTURE]));
    }
    if (!wbp3_started) {                  /* T+0x137e: placement Workbench, colour 1 */
        wbp3_started = 1;
        wbp3_cur = 0;
        wbp3_pen = 1;
    }
    set(wbp3_o_strip, PXA_Pen, wbp3_pen);
    set(wbp3_o_edit, PXA_Pen, wbp3_pen);
    wbp3_show();
    if (wbp3_retest && p->tested) {       /* after a Test: written to ENV: again, once (T+0x26c0) */
        wbp3_retest = 0;
        page_test(p);
    }
}

/* Save, Use, Test: every placement as the writer puts it (T+0x437c). A pattern: d planes, wbp_Depth d or 0,
 * wbp_Revision 0; a picture: its name, the header as it is. Pattern and Picture share the bytes after the
 * header and are set in that order: Pattern gives the bytes, Picture then finds them unchanged */
static int wbp3_before(Page *p)
{
    int i, j;
    char hex[2 * WBP3_PAT + 1], txt[WBP3_PAT + 1], num[8];
    unsigned char out[WBP3_PAT];
    (void)p;
    for (i = 0; i < WBP3_N; i++) {
        Bind **b = wbp3_b[i];
        if (wbp3_type[i]) {
            int dep = wbp3_to_file(wbp3_pat[i], wbp3_pd, out), n = wbp3_pd * WBP3_PLANE;
            value_set(b[WBP3_K_TYPE], "Pattern");
            wbp3_hex(out, n, hex);
            value_set(b[WBP3_K_PATTERN], hex);
            for (j = 0; j < n && out[j]; j++) txt[j] = (char)out[j];
            txt[j] = 0;
            value_set(b[WBP3_K_PICTURE], txt);
            snprintf(num, sizeof(num), "%d", dep);
            value_set(b[WBP3_K_DEPTH], num);
            value_set(b[WBP3_K_REV], "0");
        } else {
            /* the bind texts hold 400 characters: the name's first 198 bytes as Pattern, all of it as Picture */
            int n = (int)strlen(wbp3_pic[i]);
            char *h = malloc(2 * 198 + 1);
            if (n > 198) n = 198;
            value_set(b[WBP3_K_TYPE], "Picture");
            if (h) {
                wbp3_hex((const unsigned char *)wbp3_pic[i], n, h);
                value_set(b[WBP3_K_PATTERN], h);
                free(h);
            }
            value_set(b[WBP3_K_PICTURE], wbp3_pic[i]);
        }
    }
    return 1;
}

static void wbp3_exit(void)
{
    int i;
    wbp3_presets = NULL;
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    wbp3_o_place = wbp3_o_type = wbp3_o_select = wbp3_o_name = wbp3_o_test = wbp3_o_prev = wbp3_o_edit = NULL;
    wbp3_o_strip = wbp3_o_undo = wbp3_o_clear = NULL;
    for (i = 0; i < 8; i++) wbp3_o_preset[i] = NULL;
    memset(wbp3_pat, 0, sizeof(wbp3_pat));
    memset(wbp3_last, 0, sizeof(wbp3_last));
    memset(wbp3_und, 0, sizeof(wbp3_und));
    memset(wbp3_pic, 0, sizeof(wbp3_pic));
    wbp3_started = wbp3_retest = 0;
    wbp3_cat3x = -1;
}
#endif /* AP_NO_GUI */

/* the PTRN reader: the 24-byte header into a stack buffer first, fewer bytes = error 4, nothing taken
 * (3.0 0x41c6, 3.1 0x41b2, 3.1.4 0x4172, 3.2.3 0x4a2c) */
AP_CHUNK_MIN(wbp_check, 24, -1)

#define WBP3_MODULE(NAME, CATEGORY) { \
    .name = NAME, .title = "WBPattern", .version = "0.4", .kind = MK_IFF, .mflags = MF_VARCHUNKS | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD, .xflags = XF_OS3X_READER, .check_chunk = wbp_check, \
    .after_load = wbp3_after_load, \
    .cat_load = 18005, .cat_save = 18006, .txt_load = "Load Backdrop Pattern", .txt_save = "Save Backdrop Pattern", \
    .file = "wbpattern.prefs", .editor = "SYS:Prefs/WBPattern", \
    .chunks = wbp3_ch, .nchunks = SIZEOF(wbp3_ch), .keys = wbp3_keys, .nkeys = SIZEOF(wbp3_keys), .init = wbp3_init, \
    .categories = CATEGORY, \
    .page = PAGE(wbp3_page), .wintitle = "WBPattern Preferences", .after = AFTER(wbp3_after), \
    .before_write = BEFORE(wbp3_before), .exit = EXIT(wbp3_exit) }

#endif /* WBP3_OS */
#endif
