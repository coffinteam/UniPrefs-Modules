/* GUI - ENV:Sys/gui.prefs of VisualPrefs (GUI Prefs Editor 41.33, Massimo Tantignone) and the Workbench pens it keeps
 * in palette.prefs; message to the running C:VisualPrefs. Spec: docs/gui-spec-2026-11-24.md (bugs: section 5).
 */
#include "kit.h"

/* GUI module, file core: ENV:Sys/gui.prefs of the GUI prefs editor 41.33 (30.5.2021, Massimo Tantignone)
 * for VisualPrefs, and the pens it keeps in step in palette.prefs. Pure code (also built under AP_NO_GUI).
 * Offsets in comments are those of the editor's CODE hunk (docs/gui-spec-2026-11-24.md).
 *
 * The file: FORM PREF, PRHD (6: flags long, zero word), GVER (4: 41, 52 = the VisualPrefs version the editor
 * writes), GDEF (532: the template, only when the editor writes palette.prefs too, PRHD bit 0), "GUI " (one
 * 1672-byte record per screen, written raw from the editor's memory).
 * A record ("rec"): +0 struct Node (memory pointers), +14 the settings ("D": D+N = rec+14+N), +278 depth,
 * +280 ModeID, +284 title pattern (256), +540 public name pattern (80), +620 bitmap drawer (80), +700 style
 * name (20), +728 pens as given to a 4-colour screen (44 words), +856 locked colours (256 bits), +888 the
 * screen's colours (8-bit R,G,B each). The GDEF chunk is D+0..D+431, the bitmap drawer (80) and style (20).
 */

#define GUI_REC   1672
#define GUI_GDEF  532
#define GUI_NPEN  44                      /* pen slots, word i at D+8+2i (rec+22+2i) */
#define GUI_VMAJ  41                      /* GVER the writer puts (D3314, D3318) */
#define GUI_VMIN  52
#define GUI_MAXREC 64

#define R_D       14                      /* the settings */
#define R_PENS    22
#define R_DEPTH   278
#define R_MODEID  280
#define R_TITLE   284
#define R_PUB     540
#define R_BMDIR   620
#define R_STYLE   700
#define R_PENS4   728
#define R_LOCKS   856
#define R_RGB     888
#define G_BMDIR   432                     /* in the GDEF chunk */
#define G_STYLE   512

typedef struct GuiPrefs {
    u32 flags;                            /* PRHD long as read: kept bits 0x702e and 0x10, bit 0 = GDEF */
    u16 vmaj, vmin;                       /* GVER as read (40.0 without one) */
    int gdef_read;
    u8 gdef[GUI_GDEF];
    int n;
    u8 rec[GUI_MAXREC][GUI_REC];
} GuiPrefs;

static u32 g32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static u16 g16(const u8 *b) { return (u16)(b[0] << 8 | b[1]); }
static void p32(u8 *b, u32 v) { b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }
static void p16(u8 *b, u16 v) { b[0] = (u8)(v >> 8); b[1] = (u8)v; }

/* 0x112fe: the standard pen a VisualPrefs pen slot falls back to (21..43); below 21 the slot itself while it
 * is a DrawInfo pen (npens: 12, 13 with intuition V47), else 0 */
int gui_fallback(int slot, int npens)
{
    static const signed char fb[23] = { 3, 7, 4, 3, 3, 5, 4, 4, 7, 4, 3, 4, 2, 2, 5, 6, 3, 4, 7, 3, 4, -1, 4 };
    if (slot >= 21 && slot <= 43) {
        if (fb[slot - 21] >= 0) return fb[slot - 21];
        return npens > 12 ? 12 : 10;              /* slot 42 Bar Contour: BARCONTOURPEN, else BARBLOCKPEN */
    }
    return slot < npens ? slot : 0;
}

/* 0x7d6: the settings defaults the editor gives the template and Reset To Defaults (D = settings; the
 * extended pen slots take their fallback pens, which the caller has set first) */
static void gui_dflt(u8 *d, char *style, char *bmdir, int npens)
{
    static const u8 opt1[32] = { 0,0,0,0, 0,0,0,1, 0,0,1,1, 0,0,4,0 };          /* D20f8 -> D+168 */
    static const u8 opt2[16] = { 0,0,0,0, 0,0,0,0x33, 1,0,0,0 };                 /* D2118 -> D+200 */
    int i;
    p32(d, 0); p32(d + 4, 0);
    for (i = 21; i <= 43; i++) p16(d + 8 + 2 * i, g16(d + 8 + 2 * gui_fallback(i, npens)));
    p16(d + 144, 18); p16(d + 146, 10); p16(d + 148, 16); p16(d + 150, 11);
    d[152] = 0; d[153] = 0;
    d[154] = 4; d[155] = 4; d[156] = 2; d[157] = 2; d[158] = 2; d[159] = 0xff;
    memcpy(d + 168, opt1, 32);
    memcpy(d + 200, opt2, 16);
    d[217] = 2;
    bmdir[0] = 0;
    strcpy(style, "Standard");
}

/* the standard pens (hunk 3 0x1ca, npens words): the 4-colour DrawInfo pens */
static void gui_stdpens(u8 *pens, int npens)
{
    static const u16 std[13] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1, 2 };
    int i;
    for (i = 0; i < npens && i < 13; i++) p16(pens + 2 * i, std[i]);
}

/* 0xe75e + 0x7d6: the template of a new file (the context is MEMF_CLEAR) */
void gui_gdef_defaults(u8 *g, int npens)
{
    memset(g, 0, GUI_GDEF);
    gui_stdpens(g + 8, npens);
    gui_dflt(g, (char *)g + G_STYLE, (char *)g + G_BMDIR, npens);
}

/* 0xcd8c, Reset To Defaults of the record shown: standard pens, 0x7d6; the Workbench record also gets the
 * standard 4-colour pens (extended slots: their fallbacks) and "All pens" (rec+167 bit 2) */
void gui_reset_rec(u8 *r, int npens, int is_wb)
{
    int i;
    gui_stdpens(r + R_PENS, npens);
    gui_dflt(r + R_D, (char *)r + R_STYLE, (char *)r + R_BMDIR, npens);
    if (is_wb) {
        gui_stdpens(r + R_PENS4, npens);
        for (i = 21; i <= 43; i++) p16(r + R_PENS4 + 2 * i, g16(r + R_PENS4 + 2 * gui_fallback(i, npens)));
        r[167] |= 4;
    }
}

/* 0x18c14: a record or template written by an older version (vmaj.vmin) brought up to date. D = settings,
 * style/bmdir = its style name and bitmap drawer. The runtime pointers it also sets (D+160, D+164) are not
 * file data and are left as read. */
void gui_convert(u8 *d, char *style, char *bmdir, int vmaj, int vmin)
{
    if (!d[154]) d[154] = 4;
    if (!d[155]) d[155] = 4;
    if (!d[156]) d[156] = 2;
    if (!d[157]) d[157] = 2;
    if (!d[158]) d[158] = 2;
    if (!d[208]) d[208] = 1;
    if (vmaj < 41) {                                     /* 0x18c72 */
        memcpy(d + 78, d + 18, 2); memcpy(d + 80, d + 20, 2); memcpy(d + 82, d + 56, 2); memcpy(d + 84, d + 64, 2);
        memcpy(d + 86, d + 8 + 2 * 7, 2);                /* pen slot 22's fallback (0x112fe(22) = 7) */
        memcpy(d + 88, d + 50, 2); memcpy(d + 90, d + 54, 2); memcpy(d + 76, d + 12, 2); memcpy(d + 92, d + 28, 2);
        d[207] = 51;
        d[0] &= (u8)~8;
    }
    if (vmaj < 41 || (vmaj == 41 && vmin < 13)) {        /* 0x18cd6: the style number becomes a name */
        u32 s = g32(d + 4);
        strcpy(style, s == 1 ? "XEN" : s == 2 ? "Future" : s == 3 ? "Flat" : "Standard");
        bmdir[0] = 0;
        d[159] = 0xff;
        memcpy(d + 94, d + 16, 2);
    }
    if (vmaj < 41 || (vmaj == 41 && vmin < 27)) d[217] = d[158];
    if (vmaj < 41 || (vmaj == 41 && vmin < 42)) p32(d + 4, 0);
}

/* 0x14b6, the reader: no FORM check; PREF, PRHD of size 6 (else "corrupted"), the chunks in the writer's
 * order only (GVER, GDEF when PRHD bit 0, "GUI "). 0 ok, 263 corrupted, 262 out of memory (texts of the
 * editor's catalog). A short record drops every record (0x1a10). Records are converted (0x1890), the
 * first one named Workbench marked as such (rec+167 bit 2, 0x18b2). */
int gui_parse(GuiPrefs *g, const u8 *b, u32 len, int *has_records)
{
    u32 p, sz, n, i;
    *has_records = 0;
    g->n = 0;
    g->gdef_read = 0;
    if (len < 26 || memcmp(b + 8, "PREF", 4) || memcmp(b + 12, "PRHD", 4) || g32(b + 16) != 6) return 263;
    g->flags = g32(b + 20);
    g->vmaj = 40; g->vmin = 0;
    p = 26;
    if (p + 8 <= len && !memcmp(b + p, "GVER", 4)) {
        sz = g32(b + p + 4);
        if (sz == 4 && p + 12 <= len) { g->vmaj = g16(b + p + 8); g->vmin = g16(b + p + 10); }
        p += 8 + sz + (sz & 1);
    }
    if ((g->flags & 1) && p + 8 <= len && !memcmp(b + p, "GDEF", 4)) {
        sz = g32(b + p + 4);
        n = sz < GUI_GDEF ? sz : GUI_GDEF;                /* 0x1476: what is missing keeps its value */
        if (p + 8 + n > len) n = len > p + 8 ? len - p - 8 : 0;
        memcpy(g->gdef, b + p + 8, n);
        gui_convert(g->gdef, (char *)g->gdef + G_STYLE, (char *)g->gdef + G_BMDIR, g->vmaj, g->vmin);
        g->gdef[153] &= (u8)~1;                           /* 0x168a */
        g->gdef_read = 1;
        p += 8 + sz;
    }
    if (p + 8 > len || memcmp(b + p, "GUI ", 4)) return 0;
    n = g32(b + p + 4) / GUI_REC;
    p += 8;
    *has_records = n > 0;
    for (i = 0; i < n; i++) {
        u8 *r;
        if (p + GUI_REC > len) { g->n = 0; return 263; }
        if (g->n >= GUI_MAXREC) { g->n = 0; return 262; }
        r = g->rec[g->n++];
        memcpy(r, b + p, GUI_REC);
        p += GUI_REC;
        gui_convert(r + R_D, (char *)r + R_STYLE, (char *)r + R_BMDIR, g->vmaj, g->vmin);
        if (i == 0 && !strcmp((char *)r + R_PUB, "Workbench")) r[167] |= 4;
    }
    return 0;
}

/* 0xfc0, before a record or the template is written: with 13 pens (V47) pen 12 is slot 42 (Bar Contour);
 * on the Workbench record a relative pen 12 becomes absolute when below 128. The 4-colour copy likewise. */
void gui_presave(u8 *d, u8 *pens4, int npens, int is_wb)
{
    if (npens <= 12) return;
    memcpy(d + 32, d + 92, 2);
    if (is_wb && (g16(d + 32) & 0xff00)) {
        u16 v = g16(d + 32) & 0xff;
        if (v < 128) p16(d + 32, v);
    }
    if (pens4) memcpy(pens4 + 24, pens4 + 84, 2);
}

/* 0x1024, the writer. with_gdef: the editor writes the template (and PRHD bit 0) only when it also
 * writes palette.prefs (Save, Use), not with Save As. only >= 0: that record alone (Save As, "Current"). */
u8 *gui_build(const GuiPrefs *g, int with_gdef, int only, int npens, u32 *len)
{
    u32 n = 0, sz, o;
    int i;
    u8 *b;
    if (only >= 0) n = 1;
    else for (i = 0; i < g->n; i++) if (!(g->rec[i][14] & 0x10)) n++;
    sz = 38 + (with_gdef ? 540 : 0) + 8 + n * GUI_REC;
    if (!(b = malloc(sz))) return NULL;
    memcpy(b, "FORM", 4); p32(b + 4, sz - 8); memcpy(b + 8, "PREF", 4);
    memcpy(b + 12, "PRHD", 4); p32(b + 16, 6);
    p32(b + 20, (with_gdef ? 1 : 0) | (g->flags & 0x702e) | (g->flags & 0x10)); p16(b + 24, 0);
    memcpy(b + 26, "GVER", 4); p32(b + 30, 4); p16(b + 34, GUI_VMAJ); p16(b + 36, GUI_VMIN);
    o = 38;
    if (with_gdef) {
        memcpy(b + o, "GDEF", 4); p32(b + o + 4, GUI_GDEF);
        memcpy(b + o + 8, g->gdef, GUI_GDEF);
        b[o + 8 + 153] &= (u8)~1;                         /* 0x1042 */
        gui_presave(b + o + 8, NULL, npens, 0);
        o += 8 + GUI_GDEF;
    }
    memcpy(b + o, "GUI ", 4); p32(b + o + 4, n * GUI_REC);
    o += 8;
    for (i = 0; i < g->n; i++) {
        if (only >= 0 ? i != only : (g->rec[i][14] & 0x10) != 0) continue;
        memcpy(b + o, g->rec[i], GUI_REC);
        gui_presave(b + o + R_D, b + o + R_PENS4, npens, i == 0);
        o += GUI_REC;
    }
    *len = o;
    return b;
}

/* 0x1ba6-0x1cd0, after a load: the Workbench pens are read from palette.prefs (8-colour pens at file offset
 * 114, 4-colour at 50, npens words each, no IFF check: bug 2) unless the file is missing; with 13 pens pen 12
 * then comes from slot 42 again. Then the first record's pens in the top four colours of its depth become
 * relative (0xFE00 | 256 - colours + pen), the form VisualPrefs uses for "n from the end". */
void gui_after_load(GuiPrefs *g, const u8 *pal, u32 plen, int npens)
{
    u8 *r;
    int i;
    u32 cols;
    if (!g->n) return;
    r = g->rec[0];
    if (pal) {
        for (i = 0; i < npens; i++) {
            if ((u32)(50 + 2 * i + 2) <= plen) memcpy(r + R_PENS4 + 2 * i, pal + 50 + 2 * i, 2);
            if ((u32)(114 + 2 * i + 2) <= plen) memcpy(r + R_PENS + 2 * i, pal + 114 + 2 * i, 2);
        }
        if (npens > 12) { memcpy(r + R_PENS4 + 24, r + R_PENS4 + 84, 2); memcpy(r + R_PENS + 24, r + R_PENS + 84, 2); }
    }
    cols = 1UL << (g16(r + R_DEPTH) & 31);
    for (i = 0; i < GUI_NPEN; i++) {
        u16 v = g16(r + R_PENS + 2 * i);
        if ((v & 0xff) < 4) p16(r + R_PENS + 2 * i, v & 0xff);
        else if (!(v & 0xff00) && cols >= 4 && v >= cols - 4 && v < cols)
            p16(r + R_PENS + 2 * i, (u16)(0xfe00 | (256 - cols + v)));
    }
}

/* 0x1252-0x143a: palette.prefs patched for Save/Use (the Workbench record's pens, npens words, then -1);
 * returns 1 when its 8- or 4-colour pens differed (or the file was missing: the editor's built-in file,
 * hunk 2 0x1d8a, is used then), which turns the message to VisualPrefs from 2 into 6 */
int gui_pal_patch(const u8 *wb, u8 *pal, int missing, int npens)
{
    int i, diff = missing;
    for (i = 0; i < npens && !diff; i++)
        if (memcmp(wb + R_PENS + 2 * i, pal + 114 + 2 * i, 2) || memcmp(wb + R_PENS4 + 2 * i, pal + 50 + 2 * i, 2)) diff = 1;
    memcpy(pal + 114, wb + R_PENS, 2 * npens); p16(pal + 114 + 2 * npens, 0xffff);
    memcpy(pal + 50, wb + R_PENS4, 2 * npens); p16(pal + 50 + 2 * npens, 0xffff);
    return diff;
}

/* 0x8ae: the template given to a record (D+0..D+223, style, bitmap drawer; D+153 bit 1 cleared and bit 0
 * kept from the record) */
void gui_apply_template(u8 *r, const u8 *gdef)
{
    u8 keep = r[R_D + 153] & 1;
    memcpy(r + R_D, gdef, 224);
    r[R_D + 153] = (u8)((r[R_D + 153] & ~2) | keep);
    memcpy(r + R_STYLE, gdef + G_STYLE, 20);
    memcpy(r + R_BMDIR, gdef + G_BMDIR, 80);
}

/* 0x1ce0, Save/Use As Template: the template put into an existing file (b, len; NULL = none: a header of
 * 38 bytes, PRHD flags 0, GVER 41.52), the rest of the file kept. Without a GDEF chunk one is inserted after
 * PRHD/GVER and PRHD bit 0 set; with one, its data replaced (resized to 532). */
u8 *gui_put_template(const u8 *b, u32 len, const u8 *gdef, u32 *olen)
{
    u8 hdr[38], *o;
    u32 h, tail, gsz = 0;
    int had = 0;
    if (!b || len < 30) {
        memset(hdr, 0, sizeof hdr);
        memcpy(hdr, "FORM", 4); p32(hdr + 4, 30); memcpy(hdr + 8, "PREFPRHD", 8); p32(hdr + 16, 6);
        memcpy(hdr + 26, "GVER", 4); p32(hdr + 30, 4); p16(hdr + 34, GUI_VMAJ); p16(hdr + 36, GUI_VMIN);
        b = hdr; len = 38;
    }
    h = len >= 38 && !memcmp(b + 26, "GVER", 4) ? 38 : 26;     /* 0x1d52: a GVER chunk is taken as 12 bytes */
    if ((b[23] & 1) && h + 8 <= len && !memcmp(b + h, "GDEF", 4)) { had = 1; gsz = g32(b + h + 4); }
    tail = had ? h + 8 + gsz : h;
    if (tail > len) tail = len;
    *olen = h + 8 + GUI_GDEF + (len - tail);
    if (!(o = malloc(*olen))) return NULL;
    memcpy(o, b, h);
    p32(o + 4, *olen - 8);
    if (!had) o[23] |= 1;
    memcpy(o + h, "GDEF", 4); p32(o + h + 4, GUI_GDEF);
    memcpy(o + h + 8, gdef, GUI_GDEF);
    memcpy(o + h + 8 + GUI_GDEF, b + tail, len - tail);
    return o;
}

/* 0xcc3c: the record shown made the template (0x8ae from rec to GDEF), the template's own Bitplane
 * threshold (D+216) and "All pens" (D+153 bit 2) kept, D+153 bit 0 cleared; rgb: the 8-bit colours of the
 * record's 44 pens (G+224 + 3 i, filled by the caller from the screen) */
void gui_template_from(u8 *g, const u8 *r, const u8 *rgb)
{
    u8 thr = g[216], all = g[153] & 4, keep = g[153] & 1;
    memcpy(g, r + R_D, 224);
    g[153] = (u8)((g[153] & ~2) | keep);
    memcpy(g + G_STYLE, r + R_STYLE, 20);
    memcpy(g + G_BMDIR, r + R_BMDIR, 80);
    g[216] = thr;
    g[153] = (u8)((g[153] & ~4) | all);
    g[153] &= (u8)~1;
    if (rgb) memcpy(g + 224, rgb, 3 * GUI_NPEN);
}

/* 0x912: the template given to a screen record. The record's DrawInfo pens are kept, the 4-colour pens
 * become the standard ones, the Workbench record gets "All pens". With "Choose pens automatically" (G+420
 * bit 0 clear) or a screen shallower than the Bitplane threshold, the pens become the screen's DrawInfo
 * pens (dri, npens words) and the extended slots their fallbacks; with "Use current pen settings" the
 * template's pens from slot 0 ("All pens") or 21 on (the editor then matches their colours on the screen,
 * 0x113a0: not done here, OPEN 3). */
void gui_record_from_template(u8 *r, const u8 *g, const u16 *dri, int depth, int npens, int is_wb)
{
    u8 keep[26];
    int i, from;
    memcpy(keep, r + R_PENS, 2 * npens);
    gui_apply_template(r, g);
    memcpy(r + R_PENS, keep, 2 * npens);
    if (is_wb) r[167] |= 4;
    for (i = 0; i < GUI_NPEN; i++) {
        static const u16 std[13] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1, 2 };
        int f = gui_fallback(i, npens);
        p16(r + R_PENS4 + 2 * i, f < 13 ? std[f] : 0);
    }
    from = (r[167] & 4) ? 0 : 21;
    if ((g[423] & 1) && depth >= g[216]) {
        for (i = from; i < GUI_NPEN; i++) memcpy(r + R_PENS + 2 * i, g + 8 + 2 * i, 2);
        return;
    }
    if (dri) for (i = 0; i < npens; i++) p16(r + R_PENS + 2 * i, dri[i]);
    for (i = 21; i <= 43; i++) memcpy(r + R_PENS + 2 * i, r + R_PENS + 2 * gui_fallback(i, npens), 2);
}

/* a pen word as a screen pen (0xFE00|x: x from the start below 128, else from the end), 0x113a0 without
 * its pen allocation */
int gui_pen_of(u16 v, int ncolors)
{
    int lo = v & 0xff;
    if ((v & 0xfe00) != 0xfe00) return lo;
    return lo < 128 ? lo : ncolors + lo - 256;
}

/* 0x3f6: a palette click stored, the pen keeping its kind (relative pens: from the end for DrawInfo pens
 * of the Workbench and for the upper half of the colours) */
u16 gui_pen_click(u16 old, int slot, int value, int ncolors, int npens, int is_wb)
{
    if (!(old & 0xfe00)) return (u16)value;
    if ((slot < npens && is_wb) || value >= ncolors / 2) return (u16)(0xfe00 | ((value - ncolors) & 0xff));
    return (u16)(0xfe00 | value);
}

/* 0x452: a pen made absolute (mode 0) or relative (1), ncolors = 1 << the record's depth */
u16 gui_pen_mode(u16 v, int mode, int slot, int ncolors, int npens, int is_wb)
{
    int lo = v & 0xff;
    if ((u16)(v & 0xff00) == (mode ? 0xfe00 : 0)) return v;
    if (mode) {
        if ((slot < npens && is_wb) || v >= ncolors / 2) return (u16)(0xfe00 | ((v - ncolors) & 0xff));
        return (u16)(0xfe00 | v);
    }
    return (u16)(lo < 128 ? lo : ncolors + lo - 256);
}

/* The live preview's layout (0x1ffe, the part of the editor's window layout that places the preview).
 * cw = the editor's context words by offset (cw[N >> 1] = ctx+N); on entry cw holds the system image sizes
 * (ctx+2012 + 8 * SYSIA_Which: width, +2 height; 2012/2020/2036 the title bar gadgets, 2140 MENUCHECK, 2148
 * AMIGAKEY); wfy/bfy = the window/screen font heights, bar = bit 5 of ctx+4241 (the screen bar font for the
 * sample bars); tw[] = text widths: [0..12] catalog 211..223 and [13] 308, [14] 139 in the window font,
 * [15] the wider of "E" and "N", [16] the widest digit, [17..19] 217, 208, 209 in the screen font.
 * Rects (x, y, w, h) at ctx+2152 + 8i (i = 0..11), their x0, y0, x1, y1 at ctx+2248 + 8i (0x1fe2). */
#define PVW(o) cw[(o) >> 1]
static int pv_max(int a, int b) { return a > b ? a : b; }
static void pv_rect4(short *cw, int o, int x, int y, int w, int h)
{
    PVW(o) = (short)x; PVW(o + 2) = (short)y; PVW(o + 4) = (short)w; PVW(o + 6) = (short)h;
}
void gui_pv_geom(short *cw, int wfy, int bfy, int bar, const int *tw)
{
    int d7 = wfy, d6 = (bar ? bfy : wfy) + 11, d5, d4, i;
    PVW(4028) = (short)(pv_max(pv_max(tw[2], tw[3]), pv_max(tw[4], tw[5])) + 16);
    PVW(4030) = (short)pv_max(tw[0], tw[1]);
    for (i = 0; i < 4; i++) PVW(4034 + 2 * i) = (short)tw[2 + i];
    PVW(4042) = (short)tw[17];
    PVW(4044) = (short)tw[0]; PVW(4046) = (short)tw[1];
    PVW(4048) = (short)tw[7]; PVW(4050) = (short)tw[8]; PVW(4052) = (short)tw[9];
    PVW(4054) = (short)tw[15]; PVW(4056) = (short)tw[14]; PVW(4058) = (short)tw[16]; PVW(4060) = (short)tw[10];
    PVW(4068) = (short)tw[19]; PVW(4070) = (short)tw[18]; PVW(4072) = (short)tw[13];
    d5 = pv_max(PVW(4028), PVW(4030));
    pv_rect4(cw, 2184, 0, 0, d5, 6 * d7 + 44);
    pv_rect4(cw, 2192, 0, 0, d5, 6 * d7 + 44);
    d5 += 44;
    d4 = PVW(2012) > d6 + 1 ? PVW(2020) + PVW(2036) + PVW(2012) : 3 * d6 + 3;
    d5 = pv_max(d5, d4 + pv_max(PVW(4068), PVW(4070)) + 16);
    pv_rect4(cw, 2160, 6, d6 + 6, d5, d6 + PVW(2190) + 40);
    PVW(4026) = (short)d5;
    pv_rect4(cw, 2168, PVW(4026) + 10, PVW(2162), PVW(2164), PVW(2166));
    d5 = PVW(4042) + 4;
    d5 = pv_max(d5, PVW(2148) + PVW(4048) + PVW(4054) + 9);
    d5 = pv_max(d5, PVW(2140) + PVW(4050) + 2);
    d5 = pv_max(d5, PVW(2148) + PVW(4052) + PVW(4054) + 9);
    d5 = pv_max(d5, pv_max(tw[11], tw[12]) + d7 + 7);
    d5 = pv_max(d5, PVW(4072) + 29);
    PVW(4032) = (short)d5;
    pv_rect4(cw, 2208, 2 * PVW(4026) + 14, 0, d5 + 6, 3 * (d7 + 1) + 4);
    pv_rect4(cw, 2200, 2 * PVW(4026) + 14, d6 + 6, PVW(4042) + 8, 0);
    pv_rect4(cw, 2216, 2 * PVW(4026) + 14, PVW(2162) + PVW(2166) - 2 * (d7 + 6) - 2, d7 + 6, 3 * (d7 + 6) + 4);
    pv_rect4(cw, 2176, 2 * PVW(4026) + 14, 0, PVW(4032) + 6, 0);
    pv_rect4(cw, 2224, 6, PVW(2162) + PVW(2166) + 4, PVW(2164), d7 + 6);
    pv_rect4(cw, 2232, PVW(2168), PVW(2226), PVW(2228), PVW(2230));
    pv_rect4(cw, 2240, PVW(2208), PVW(2226), PVW(2212), PVW(2230));
    pv_rect4(cw, 2152, 6, 4, 2 * PVW(4026) + PVW(2212) + 8, 0);
    for (i = 0; i < 12; i++) {
        int o = 2152 + 8 * i, q = 2248 + 8 * i;
        PVW(q) = PVW(o); PVW(q + 2) = PVW(o + 2);
        PVW(q + 4) = (short)(PVW(o + 4) + PVW(o) - 1);
        PVW(q + 6) = (short)(PVW(o + 6) + PVW(o + 2) - 1);
    }
    PVW(4022) = (short)(PVW(2156) + 12);
    PVW(4024) = (short)(PVW(2166) + d6 + d7 + 20);
}

#ifdef AP_NO_GUI
/* host tests: the file read and built again (Save writes the template), the template's defaults */
static GuiPrefs gui_t;
int gui_roundtrip(const u8 *b, u32 len, int *nrec)
{
    u8 *o;
    u32 ol = 0;
    int has, r;
    if (gui_parse(&gui_t, b, len, &has)) return 2;
    *nrec = gui_t.n;
    if (!(o = gui_build(&gui_t, 1, -1, 12, &ol))) return 3;
    r = ol == len && !memcmp(o, b, len) ? 0 : 1;
    free(o);
    return r;
}
void gui_test_gdef(u8 *g, int npens) { gui_gdef_defaults(g, npens); }
int gui_test_palpatch(const u8 *b, u32 len, u8 *pal, int *diff)
{
    int has;
    if (gui_parse(&gui_t, b, len, &has) || !gui_t.n) return 1;
    *diff = gui_pal_patch(gui_t.rec[0], pal, 0, 12);
    return 0;
}
int gui_test_afterload(const u8 *b, u32 len, const u8 *pal, u32 plen, u8 *rec)
{
    int has;
    if (gui_parse(&gui_t, b, len, &has) || !gui_t.n) return 1;
    gui_after_load(&gui_t, pal, plen, 12);
    memcpy(rec, gui_t.rec[0], GUI_REC);
    return 0;
}
/* Use with no change as the editor does it: the file read, palette.prefs merged, built with the template */
u8 *gui_test_use(const u8 *b, u32 len, const u8 *pal, u32 plen, int npens, u8 *palout, u32 *olen)
{
    int has;
    if (gui_parse(&gui_t, b, len, &has) || !gui_t.n) return NULL;
    gui_after_load(&gui_t, pal, plen, npens);
    memcpy(palout, pal, plen);
    gui_pal_patch(gui_t.rec[0], palout, 0, npens);
    return gui_build(&gui_t, 1, -1, npens, olen);
}
u8 *gui_test_template(const u8 *b, u32 len, u32 *olen)
{
    static u8 g[GUI_GDEF];
    gui_gdef_defaults(g, 12);
    return gui_put_template(b, len, b ? b + 0x2e : g, olen);
}
#endif

#ifndef AP_NO_GUI
#include <intuition/imageclass.h>
#include <graphics/gfxmacros.h>
#include <datatypes/pictureclass.h>
/* ===================================================================================================
 * The page. Layout of the editor's main window (0x6150 + 0x3acc): the screen being edited and "<" (the
 * screen selector, a mode of the window: here a page of its own), the page cycle Pens / System / GadTools /
 * Color locking, and the options list "Options for frames and windows". Its menus: Project Save As
 * Template..., Use As Template..., Extras Color Palette... (Project menu here), Edit Recall Template, Global
 * (a group of checkmarks here, the host has no such menu). The editor's live preview (0x7bf6, gadget 6) is
 * drawn under the pages by the pv_ class from the record shown, redrawn on every change; Settings/Show
 * Preview? turns it off ("Preview turned off").
 * =================================================================================================== */
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <dos/dostags.h>
#include <dos/dosextens.h>
#include <libraries/gadtools.h>

#define CATALOG "gui.catalog"
#define F_ENV    "ENV:Sys/gui.prefs"
#define F_ARC    "ENVARC:Sys/gui.prefs"
#define P_ENV    "ENV:Sys/palette.prefs"
#define P_ARC    "ENVARC:Sys/palette.prefs"

static GuiPrefs gp, gp_snap;              /* the list being edited; as written last (pending) */
static u8 backup[GUI_REC];                /* the record shown as it was when chosen (0x2cda: Restore) */
static int built, quiet, cur, npens = 12, fourcol, pen_item, scr_depth = 8;
static Object *o_name, *o_main, *o_pages, *o_pgcy;
static Object *o_mode[2], *o_modepg, *o_pens, *o_pdesc, *o_pal, *o_absrel;
static Object *o_style, *o_bmtxt, *o_sub1, *o_sub1pg;
static Object *o_part, *o_part_pg, *o_c2[48], *o_delay, *o_zmin, *o_zmax;
static Object *o_lock_pal, *o_lock_num, *o_lock_cy, *o_lock_auto, *o_lock_grp;
static Object *o_opt[33], *o_glob[7];
static Object *o_sel_list, *o_sel_lab, *o_sel_str, *o_sel_cy;
static Object *tw, *o_tw[7];                /* Template options window */
static int sel_idx, sub1, sub2;
static u8 tw_save[224 + 8];
static u8 lock_tab[64];
static int lock_n, lock_sel;
static char style_names[64][32];
static int nstyles;

static u8 *R(void) { return gp.rec[cur]; }
static int is_wb(void) { return cur == 0; }
static int ncol_rec(void) { return 1 << (g16(R() + R_DEPTH) & 15); }
static int ncol_scr(void) { return 1 << scr_depth; }

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(0, "GUI Preferences"), (STRPTR)TR(205, "OK"), (STRPTR)"%s", (ULONG)t);
}

/* ---- the pen lists (0xe2f0): the full list (30 pens, "All pens") and the custom pens (20) ------------ */
static const u8 pl_slot[30] = { 7, 2, 8, 22, 3, 4, 21, 23, 5, 6, 24, 28, 29, 34, 31, 32, 30, 43, 10, 9, 42, 11,
                                33, 35, 36, 37, 38, 39, 40, 41 };                         /* D2080 */
static const u16 pl_name[30] = { 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 280, 21, 22, 23, 24,
                                 25, 26, 27, 28, 29, 30, 31, 32 };                        /* D29b4 */
static const u16 pl_desc[30] = { 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 281, 55, 56, 57,
                                 58, 59, 60, 61, 62, 63, 64, 65, 66 };                    /* D29f0 */
static const char *const pl_def[30] = { "Background", "Text", "Highlight Text", "Foreground", "Shine", "Shadow",
    "Halfshine", "Halfshadow", "Fill", "Fill Text", "Fill Shine", "Fill Shadow", "Inactive Fill", "Inactive Fill Text",
    "Inactive Fill Shine", "Inactive Fill Shadow", "Glyph", "Inactive Glyph", "Bar Block", "Bar Detail", "Bar Contour",
    "Bar Trim", "GadTools", "Select", "Select Text", "Select Shine", "Select Shadow", "Disabled", "Disabled Shine",
    "Disabled Shadow" };
static const char *const pl_ddef[30] = { "Background areas", "Text on background", "Important text",
    "Inside of unselected gadgets", "Bright edges", "Dark edges", "Half-bright edges", "Half-dark edges", "Colored areas",
    "Text on colored areas", "Bright edges of colored areas", "Dark edges of colored areas", "Inactive window borders",
    "Inactive window titles", "Bright edges of inactive borders", "Dark edges of inactive borders", "System glyphs",
    "System glyphs on inactive windows", "Menu background", "Menu text and borders", "Bright line above screen bar",
    "Trim line under screen bar", "GadTools symbols", "Background of selected items", "Text of selected items",
    "Bright edges of selected items", "Dark edges of selected items", "Background of disabled gadgets",
    "Bright edges of disabled gadgets", "Dark edges of disabled gadgets" };
static int pl_n, pl_map[30];              /* the list shown: entries of the tables above */

static int all_pens(void) { return (R()[167] & 4) != 0; }

static void pens_list(void)
{
    int i;
    pl_n = 0;
    for (i = 0; i < 30; i++)
        if (all_pens() || pl_slot[i] > 20) pl_map[pl_n++] = i;   /* D2030: the slots above the DrawInfo pens */
    DoMethod(o_pens, MUIM_List_Clear);
    for (i = 0; i < pl_n; i++)
        DoMethod(o_pens, MUIM_List_InsertSingle, (ULONG)TR(pl_name[pl_map[i]], pl_def[pl_map[i]]), MUIV_List_Insert_Bottom);
}
static int slot_now(void) { return pen_item < pl_n ? pl_slot[pl_map[pen_item]] : 0; }
static u8 *pens_edit(void) { return is_wb() && fourcol ? R() + R_PENS4 : R() + R_PENS; }
static int shown_pen(int slot) { return gui_pen_of(g16(pens_edit() + 2 * slot), ncol_rec()); }

/* ---- a palette of the record's colours (the editor's GadTools palette, on the edited screen) -------- */
#define PGA_Count  (TAG_USER | 0x47550001)
#define PGA_Sel    (TAG_USER | 0x47550002)
#define PGA_Table  (TAG_USER | 0x47550003)
#define PGA_Update (TAG_USER | 0x47550004)
struct PalData { int n, sel; const u8 *tab; LONG pen[256]; int got; };
static struct MUI_CustomClass *pal_mcc, *delay_mcc;

static int pal_color(struct PalData *d, int i) { return d->tab ? d->tab[i] : i; }
static void pal_pens(Object *obj, struct PalData *d, int get)
{
    struct ColorMap *cm = _screen(obj)->ViewPort.ColorMap;
    int i;
    if (d->got) for (i = 0; i < 256; i++) if (d->pen[i] >= 0) ReleasePen(cm, d->pen[i]);
    d->got = 0;
    for (i = 0; i < 256; i++) d->pen[i] = -1;
    if (!get) return;
    for (i = 0; i < d->n; i++) {
        int c = pal_color(d, i);
        const u8 *rgb = R() + R_RGB + 3 * c;
        if (R_RGB + 3 * c + 3 > GUI_REC) continue;
        d->pen[i] = ObtainBestPen(cm, (ULONG)rgb[0] * 0x01010101UL, (ULONG)rgb[1] * 0x01010101UL,
                                  (ULONG)rgb[2] * 0x01010101UL, OBP_Precision, PRECISION_IMAGE, TAG_DONE);
    }
    d->got = 1;
}

static ULONG pal_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                          register Msg msg __asm("a1"))
{
    struct PalData *d;
    switch (msg->MethodID) {
    case OM_NEW: {
        struct TagItem *t = ((struct opSet *)msg)->ops_AttrList;
        if (!(obj = (Object *)DoSuperMethodA(cl, obj, msg))) return 0;
        d = INST_DATA(cl, obj);
        d->n = (int)GetTagData(PGA_Count, 4, t);
        d->sel = 0; d->tab = NULL; d->got = 0;
        return (ULONG)obj;
    }
    case OM_SET: case OM_UPDATE: {
        struct TagItem *t, *ts = ((struct opSet *)msg)->ops_AttrList;
        int redraw = 0, repen = 0;
        d = INST_DATA(cl, obj);
        while ((t = NextTagItem(&ts)) != NULL)
            switch (t->ti_Tag) {
            case PGA_Count: d->n = (int)t->ti_Data; repen = redraw = 1; break;
            case PGA_Table: d->tab = (const u8 *)t->ti_Data; repen = redraw = 1; break;
            case PGA_Sel: d->sel = (int)t->ti_Data; redraw = 1; break;
            case PGA_Update: repen = redraw = 1; break;
            }
        if (repen && d->got && muiRenderInfo(obj)) pal_pens(obj, d, 1);
        if (redraw && muiRenderInfo(obj) && _win(obj)) MUI_Redraw(obj, MADF_DRAWOBJECT);
        return DoSuperMethodA(cl, obj, msg);
    }
    case OM_GET:
        d = INST_DATA(cl, obj);
        if (((struct opGet *)msg)->opg_AttrID == PGA_Sel) { *((struct opGet *)msg)->opg_Storage = (ULONG)d->sel; return TRUE; }
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        DoSuperMethodA(cl, obj, msg);
        m->MinMaxInfo->MinWidth += 64; m->MinMaxInfo->DefWidth += 160; m->MinMaxInfo->MaxWidth += MUI_MAXMAX;
        m->MinMaxInfo->MinHeight += 16; m->MinMaxInfo->DefHeight += 48; m->MinMaxInfo->MaxHeight += 160;
        return 0;
    }
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        pal_pens(obj, INST_DATA(cl, obj), 1);
        MUI_RequestIDCMP(obj, IDCMP_MOUSEBUTTONS);
        return TRUE;
    case MUIM_Cleanup:
        MUI_RejectIDCMP(obj, IDCMP_MOUSEBUTTONS);
        pal_pens(obj, INST_DATA(cl, obj), 0);
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_Draw: {
        struct RastPort *rp;
        int i, cols, rows, L, T, W, H;
        DoSuperMethodA(cl, obj, msg);
        if (!(((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT)) return 0;
        d = INST_DATA(cl, obj);
        rp = _rp(obj); L = _mleft(obj); T = _mtop(obj); W = _mwidth(obj); H = _mheight(obj);
        SetAPen(rp, _dri(obj)->dri_Pens[BACKGROUNDPEN]);
        RectFill(rp, L, T, L + W - 1, T + H - 1);
        if (d->n <= 0) return 0;
        cols = d->n <= 16 ? d->n : d->n <= 64 ? 16 : 32;
        rows = (d->n + cols - 1) / cols;
        for (i = 0; i < d->n; i++) {
            int x0 = L + W * (i % cols) / cols, x1 = L + W * (i % cols + 1) / cols - 1;
            int y0 = T + H * (i / cols) / rows, y1 = T + H * (i / cols + 1) / rows - 1;
            if (i == d->sel) { SetAPen(rp, _dri(obj)->dri_Pens[TEXTPEN]); RectFill(rp, x0, y0, x1, y1); }
            SetAPen(rp, d->pen[i] >= 0 ? d->pen[i] : 0);
            if (x1 - x0 > 3 && y1 - y0 > 3) RectFill(rp, x0 + 2, y0 + 2, x1 - 2, y1 - 2);
        }
        return 0;
    }
    case MUIM_HandleInput: {
        struct IntuiMessage *im = ((struct MUIP_HandleInput *)msg)->imsg;
        d = INST_DATA(cl, obj);
        if (im && im->Class == IDCMP_MOUSEBUTTONS && im->Code == SELECTDOWN && d->n > 0 &&
            im->MouseX >= _mleft(obj) && im->MouseX <= _mright(obj) && im->MouseY >= _mtop(obj) && im->MouseY <= _mbottom(obj)) {
            int cols = d->n <= 16 ? d->n : d->n <= 64 ? 16 : 32, rows = (d->n + cols - 1) / cols;
            int i = (im->MouseX - _mleft(obj)) * cols / _mwidth(obj) + (im->MouseY - _mtop(obj)) * rows / _mheight(obj) * cols;
            ULONG off = 0;
            get(obj, MUIA_Disabled, &off);
            if (!off && i >= 0 && i < d->n) set(obj, PGA_Sel, i);
        }
        return 0;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* ---- the preview: context, set-up and the MUI class --------------------------------------------- */
static WORD pv_cw[2200];                     /* the editor's context words: CW(N) = ctx+N */
#define CW(o) pv_cw[(o) >> 1]
static const u8 *pv_rec;                     /* ctx+244: the record shown */
static struct RastPort *pv_rp;               /* ctx+140: the off-screen RastPort, its BitMap ctx+144 */
static struct Screen *pv_scr;                /* ctx+8 */
static struct DrawInfo *pv_dri;
static struct TextFont *pv_wfont, *pv_bfont; /* ctx+136 (the window font) and the screen font */
static UBYTE pv_fl4239, pv_fl4241 = 0;       /* ctx+4239 (numeric argument, 0), ctx+4241 (bit 6 NOPREVIEW) */
static UWORD pv_pens[64];                    /* ctx+2884: the pen slots as screen pens */
static ULONG pv_penfail[2];                  /* ctx+3012/3016: the slots whose pen could not be had */
static int pv_show = 1;                      /* Settings/Show Preview? (bit 6 of ctx+4241 clear) */

static const char *pv_str(int id)
{
    static const char *const def[] = { "Inactive", "Active", "Screen title bar", "Button frames", "Default frames",
        "Filled", "EdgesOnly", "Ridge", "IconDropBox", "Menu", "New...", "Option", "Exit", "Disabled", "MX", "CheckBox" };
    if (id >= 208 && id <= 223) return TR(id, def[id - 208]);
    if (id == 308) return TR(308, "Cycle");
    if (id == 139) return TR(139, "Off");
    if (id == 313) return TR(313, "Preview turned off");
    return "";
}

static struct BitMap *pv_bm;
static struct RastPort pv_rport;
static LONG pv_obp[GUI_NPEN];
static int pv_got, pv_dirty = 1, pv_ok;
static struct MUI_CustomClass *pv_mcc;
static Object *o_prev;

/* the pen slots of the record shown as pens of the screen the preview is on: the record's colour of each
 * slot (rec+888) through ObtainBestPen, as the palettes of this page (the editor's 0x113a0 allocates on
 * the edited screen itself) */
static void pv_pens_free(void)
{
    int i;
    if (pv_got && pv_scr) for (i = 0; i < GUI_NPEN; i++) if (pv_obp[i] >= 0) ReleasePen(pv_scr->ViewPort.ColorMap, pv_obp[i]);
    pv_got = 0;
}
static void pv_pens_get(void)
{
    const u8 *pens = pens_edit();
    int i, nc = ncol_rec();
    pv_pens_free();
    for (i = 0; i < GUI_NPEN; i++) {
        int c = gui_pen_of(g16(pens + 2 * i), nc) & 0xff;
        const u8 *rgb = R() + R_RGB + 3 * c;
        pv_obp[i] = ObtainBestPen(pv_scr->ViewPort.ColorMap, (ULONG)rgb[0] * 0x01010101UL, (ULONG)rgb[1] * 0x01010101UL,
                                  (ULONG)rgb[2] * 0x01010101UL, OBP_Precision, PRECISION_IMAGE, TAG_DONE);
        pv_pens[i] = (UWORD)(pv_obp[i] >= 0 ? pv_obp[i] : 0);
    }
    for (i = GUI_NPEN; i < 64; i++) pv_pens[i] = 0;
    pv_penfail[0] = pv_penfail[1] = 0;
    pv_got = 1;
}

/* 0x0e: the sizes of the system images the preview uses (ctx+2012 + 8 * which: width, height) */
static void pv_sysizes(void)
{
    static const UBYTE wh[11] = { 0, 1, 2, 3, 5, 10, 12, 11, 13, 16, 17 };
    static const UBYTE dw[11] = { 24, 24, 18, 20, 23, 16, 16, 18, 18, 15, 23 }, dh[11] = { 0, 0, 10, 0, 0, 10, 10, 11, 11, 8, 8 };
    ULONG size = (pv_scr->Flags & SCREENHIRES) ? SYSISIZE_MEDRES : SYSISIZE_LOWRES, titleh;
    int i;
    titleh = (ULONG)pv_scr->WBorTop + pv_scr->Font->ta_YSize + 1;
    CW(4006) = (WORD)titleh;
    for (i = 0; i < 11; i++) {
        int w = wh[i];
        struct Image *im;
        CW(2012 + 8 * w) = dw[i]; CW(2014 + 8 * w) = dh[i];
        im = (struct Image *)NewObject(NULL, (STRPTR)"sysiclass", SYSIA_DrawInfo, (ULONG)pv_dri, SYSIA_Which, (ULONG)w,
                                       SYSIA_Size, size,
                                       (w == 0 || w == 1 || w == 3 || w == 5) ? IA_Height : TAG_IGNORE, titleh,
                                       (w == 16 || w == 17) ? SYSIA_ReferenceFont : TAG_IGNORE, (ULONG)pv_wfont, TAG_DONE);
        if (im) { CW(2012 + 8 * w) = im->Width; CW(2014 + 8 * w) = im->Height; DisposeObject(im); }
    }
    CW(2012) = CW(2020) = CW(2036) = (WORD)(size == SYSISIZE_LOWRES ? 18 : 24);
    CW(2052) = (WORD)(CW(2012) - 1);
    CW(2014) = CW(2022) = CW(2038) = CW(2054) = (WORD)titleh;
}

static int pv_tlen(struct TextFont *f, const char *s)
{
    struct RastPort rp;
    InitRastPort(&rp);
    SetFont(&rp, f);
    return TextLength(&rp, (STRPTR)s, strlen(s));
}

static void pv_layout(void)
{
    int tw[20], i, m = 0;
    char dg[2] = "0";
    for (i = 0; i < 13; i++) tw[i] = pv_tlen(pv_wfont, pv_str(211 + i));
    tw[13] = pv_tlen(pv_wfont, pv_str(308));
    tw[14] = pv_tlen(pv_wfont, pv_str(139));
    tw[15] = pv_max(pv_tlen(pv_wfont, "E"), pv_tlen(pv_wfont, "N"));
    for (i = 0; i < 10; i++) { dg[0] = (char)('0' + i); m = pv_max(m, pv_tlen(pv_wfont, dg)); }
    tw[16] = m;
    tw[17] = pv_tlen(pv_bfont, pv_str(217));
    tw[18] = pv_tlen(pv_bfont, pv_str(208));
    tw[19] = pv_tlen(pv_bfont, pv_str(209));
    pv_sysizes();
    gui_pv_geom(pv_cw, pv_wfont->tf_YSize, pv_bfont->tf_YSize, (pv_fl4241 & 0x20) != 0, tw);
}

/* The bar logo of the record's bitmap drawer (rec+620): image 1 "SBarLogo" of the editor's 21 (D2d94),
 * loaded by 0xffa0/0xfdce as <drawer>/SBarLogo/Default through datatypes (requesters off), its mask
 * <drawer>/SBarLogo/Default.mask copied into a one-plane BitMap; the editor's D+164 set. The editor then
 * lays it out for its screen with its own colour handling (0x103f4-0x106d0); here datatypes remaps it to
 * the module's screen. The other 20 images (drawn by 0x13764 in place of the vector glyphs) are not
 * loaded: the preview draws those glyphs as with an empty drawer. */
struct Library *DataTypesBase;
static Object *pv_logo_o;
static struct BitMapHeader *pv_logo_bh;
static struct BitMap *pv_logo_bm, *pv_logo_mask;
static char pv_logo_dir[80];
static int pv_logo_tried;

static void pv_logo_free(void)
{
    if (pv_logo_mask) { WaitBlit(); FreeBitMap(pv_logo_mask); pv_logo_mask = NULL; }
    if (pv_logo_o) { DisposeDTObject(pv_logo_o); pv_logo_o = NULL; }
    pv_logo_bh = NULL; pv_logo_bm = NULL;
    pv_logo_tried = 0;
}

static void pv_logo_load(const char *dir)
{
    struct Process *pr = (struct Process *)FindTask(NULL);
    APTR wptr = pr->pr_WindowPtr;
    BPTR l, old;
    char name[64];
    if (pv_logo_tried && !strcmp(dir, pv_logo_dir)) return;
    pv_logo_free();
    snprintf(pv_logo_dir, sizeof pv_logo_dir, "%s", dir);
    pv_logo_tried = 1;
    if (!dir[0] || !pv_scr) return;
    if (!DataTypesBase && !(DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39))) return;
    pr->pr_WindowPtr = (APTR)-1;
    if ((l = Lock((STRPTR)dir, SHARED_LOCK)) != 0) {
        old = CurrentDir(l);
        snprintf(name, sizeof name, "SBarLogo");
        AddPart((STRPTR)name, (STRPTR)"Default", 60);
        pv_logo_o = NewDTObject((APTR)name, DTA_GroupID, GID_PICTURE, PDTA_DestMode, PMODE_V43, PDTA_Remap, TRUE,
                                PDTA_Screen, (ULONG)pv_scr, TAG_DONE);
        if (pv_logo_o) {
            Object *m;
            DoDTMethod(pv_logo_o, NULL, NULL, DTM_PROCLAYOUT, 0, TRUE);
            GetDTAttrs(pv_logo_o, PDTA_BitMapHeader, (ULONG)&pv_logo_bh, PDTA_DestBitMap, (ULONG)&pv_logo_bm, TAG_DONE);
            strcat(name, ".mask");
            m = NewDTObject((APTR)name, DTA_GroupID, GID_PICTURE, PDTA_Remap, FALSE, PDTA_FreeSourceBitMap, FALSE, TAG_DONE);
            if (m) {
                struct BitMap *mb = NULL;
                DoDTMethod(m, NULL, NULL, DTM_PROCLAYOUT, 0, TRUE);
                GetDTAttrs(m, PDTA_DestBitMap, (ULONG)&mb, TAG_DONE);
                if (pv_logo_bh && (pv_logo_mask = AllocBitMap(pv_logo_bh->bmh_Width, pv_logo_bh->bmh_Height, 1, 0, NULL)) != NULL && mb) {
                    BltBitMap(mb, 0, 0, pv_logo_mask, 0, 0, pv_logo_bh->bmh_Width, pv_logo_bh->bmh_Height, 0xC0, 1, NULL);
                    WaitBlit();
                }
                DisposeDTObject(m);
            }
        }
        CurrentDir(old);
        UnLock(l);
    }
    pr->pr_WindowPtr = wptr;
}

static void pv_close(void)
{
    pv_logo_free();
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    pv_pens_free();
    if (pv_bm) { WaitBlit(); FreeBitMap(pv_bm); pv_bm = NULL; }
    if (pv_wfont) { CloseFont(pv_wfont); pv_wfont = NULL; }
    if (pv_bfont) { CloseFont(pv_bfont); pv_bfont = NULL; }
    pv_rp = NULL;
    pv_ok = 0;
}

/* MUIM_Setup: the editor opens the window font (ctx+136: the screen's font unless FONTNAME) and measures */
static void pv_open(Object *obj)
{
    pv_scr = _screen(obj);
    pv_dri = _dri(obj);
    pv_wfont = OpenFont(pv_scr->Font);
    pv_bfont = OpenFont(pv_scr->Font);
    if (!pv_wfont || !pv_bfont) { pv_close(); return; }
    pv_layout();
    pv_bm = AllocBitMap((ULONG)CW(4022), (ULONG)CW(4024), GetBitMapAttr(pv_scr->RastPort.BitMap, BMA_DEPTH), BMF_CLEAR,
                        pv_scr->RastPort.BitMap);
    if (!pv_bm) { pv_close(); return; }
    InitRastPort(&pv_rport);
    pv_rport.BitMap = pv_bm;
    pv_rport.Flags |= 0x800;              /* 0xdee6: the editor marks its off-screen RastPort for the imagery */
    pv_rport.RP_User = (APTR)0x44070498UL; /* code (0x130ca, 0x13ea6): half pens kept, no image backfill */
    SetFont(&pv_rport, pv_wfont);
    pv_rp = &pv_rport;
    pv_pens_get();
    pv_dirty = 1;
    pv_ok = 1;
}
static UBYTE pv_ctx3035;                     /* ctx+3035: the frame of the record (rec+173, Auto = the style's) */
static ULONG pv_ctx7340;                     /* ctx+7340: the number of DrawInfo pens (12, 13 with V47) */

/* ---- the preview: low-level rendering (the editor's copy of VisualPrefs' imagery, 0x1281e-0x13764) ---- */
/* D: the 224-byte settings block of the record shown (rec+14..), its pens (D+8 + 2 slot) replaced by the
 * screen pens they resolve to (ctx+2876 of the editor); D+136/140 the pens that could not be resolved */
#define DW(d, o) ((ULONG)g16((d) + (o)))
#define DP(d, s) ((ULONG)g16((d) + 8 + 2 * (s)))          /* the screen pen of pen slot s */
#define DB(d, o) ((ULONG)(d)[o])

/* struct impDraw as the editor passes it to its image code: RPort, State, DrInfo */
typedef struct PvDraw { ULONG method; struct RastPort *rp; LONG offset; ULONG state; struct DrawInfo *dri; } PvDraw;

static const UWORD pv_pat1[] = { 0xaaaa, 0x5555 };           /* D32fe: the dither of 0x12ba4 */
static const UWORD pv_pat2[] = { 0xaaaa, 0x0000 };           /* D3302: the ghosting pattern */
static ULONG pv_vpflags;                                      /* (13070) = ctx+4242: bit 0 Old XEN look, bit 1 file 0x2000 */

/* 0x1281e: a bevel, lines of pen a (top, left) and b (bottom, right); flags 1|2|4 choose which line gets
 * the corners (the editor calls RectFill directly with 0x800, else through its RectFill pointer: the same) */
static void pv_bevel(struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1, ULONG pa, ULONG pb, ULONG fl)
{
    LONG d;
    SetAPen(rp, pa);
    d = (fl & 5) ? (x1 > x0) : 0;
    RectFill(rp, x0, y0, x1 - d, y0);
    d = (fl & 6) ? (y1 > y0) : 0;
    RectFill(rp, x0, y0, x0, y1 - d);
    SetAPen(rp, pb);
    d = (fl & 6) == 2 ? 0 : (x1 > x0);
    RectFill(rp, x0 + d, y1, x1, y1);
    d = (fl & 5) == 1 ? 0 : (y1 > y0);
    RectFill(rp, x1, y0 + d, x1, y1);
}

/* 0x1290c: the rounded bevel (corners left out, the inner corner pixels set); round = cut one more pixel */
static void pv_rbevel(struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1, ULONG pa, ULONG pb, LONG round)
{
    ULONG dx = (ULONG)(x1 - x0), dy = (ULONG)(y1 - y0);
    LONG ex = dx >= 2, ey = dy >= 2, rx = round && dx >= 4, ry = round && dy >= 4, px = dx > 0, py = dy > 0;
    SetAPen(rp, pa);
    RectFill(rp, x0 + ex + rx, y0, x1 - ex - rx, y0);
    RectFill(rp, x0, y0 + ey + ry, x0, y1 - ey - ry);
    WritePixel(rp, x0 + px, y0 + py);
    SetAPen(rp, pb);
    RectFill(rp, x0 + ex + rx, y1, x1 - ex - rx, y1);
    RectFill(rp, x1, y0 + ey + ry, x1, y1 - ey - ry);
    WritePixel(rp, x0 + px, y1 - py);
    WritePixel(rp, x1 - px, y0 + py);
    WritePixel(rp, x1 - px, y1 - py);
}

/* 0x12af0: pv_bevel clipped (x and y limits packed min << 16 | max; x0/y0 only without a layer) */
static void pv_cbevel(struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1, ULONG pa, ULONG pb, ULONG cx, ULONG cy, ULONG fl)
{
    LONG xmin = (LONG)(cx >> 16), xmax = (LONG)(cx & 0xffff), ymin = (LONG)(cy >> 16), ymax = (LONG)(cy & 0xffff);
    if (!rp->Layer) {
        if (x0 < xmin) x0 = xmin;
        if (x0 > xmax) x0 = xmax;
        if (y0 < ymin) y0 = ymin;
        if (y0 > ymax) y0 = ymax;
    }
    if (x1 < x0) x1 = x0; else if (x1 > xmax) x1 = xmax;
    if (y1 < y0) y1 = y0; else if (y1 > ymax) y1 = ymax;
    pv_bevel(rp, x0, y0, x1, y1, pa, pb, fl);
}

/* 0x12ba4: a frame of n lines; pens p[0..1] the first line (and with 0x10 the outer half), p[2..3] the
 * others (0xffff = p[4]), p[4..6] corner and fill pens; flags 8 round, 4 corner pixels, 0x20/0x40 fill
 * the inside (0x100 dithered with p[5]) */
static void pv_frame(struct RastPort *rp, const UWORD *p, LONG x0, LONG y0, LONG x1, LONG y1, ULONG n, ULONG cx, ULONG cy, ULONG fl)
{
    LONG xmin = (LONG)(cx >> 16), xmax = (LONG)(cx & 0xffff), ymin = (LONG)(cy >> 16), ymax = (LONG)(cy & 0xffff);
    ULONG m, round, i, pA, pB, pC, pD;
    ULONG m0;                                                 /* (56,A7): min side before halving, tested at 0x12d8e */
    LONG big, in;
    BYTE fa, ba, dm;
    if (!rp->Layer) {
        if (x0 < xmin) x0 = xmin;
        if (x0 > xmax) x0 = xmax;
        if (y0 < ymin) y0 = ymin;
        if (y0 > ymax) y0 = ymax;
    }
    if (x1 < x0) x1 = x0; else if (x1 > xmax) x1 = xmax;
    if (y1 < y0) y1 = y0; else if (y1 > ymax) y1 = ymax;
    m = (ULONG)(x1 - x0) + 1;
    if ((ULONG)(y1 - y0) + 1 < m) m = (ULONG)(y1 - y0) + 1;
    round = (fl & 8) ? 1 : 0;
    m0 = m;
    if (m < 2 * round + 2) return;
    m = (m - 2 * round) >> 1;
    if (m < n) n = m;
    pA = p[0] == 0xffff ? p[4] : p[0];
    pC = p[2] == 0xffff ? p[4] : p[2];
    pB = p[1] == 0xffff ? p[4] : p[1];
    pD = p[3] == 0xffff ? p[4] : p[3];
    if (round) fl |= 4;
    fa = rp->FgPen; ba = rp->BgPen; dm = rp->DrawMode;
    SetDrMd(rp, JAM2);
    for (i = 0; i < n; i++) {
        LONG first = i == 0 || ((fl & 0x10) && i < n >> 1);
        ULONG a = first ? pA : pC, b = first ? pB : pD;
        if (round) pv_rbevel(rp, x0, y0, x1, y1, a, b, m0 > 5 && i == 0);
        else pv_bevel(rp, x0, y0, x1, y1, a, b, fl);
        if (!round && (fl & 4)) {
            ULONG c = b == a ? a : p[(fl & 0x200) && !first ? 6 : 4];
            SetAPen(rp, c);
            WritePixel(rp, x1, y0);
            WritePixel(rp, x0, y1);
        }
        x0++; y0++; x1--; y1--;
    }
    big = x1 >= x0 + 2 && y1 >= y0 + 2;
    in = x1 >= x0 && y1 >= y0;
    if ((fl & 0x60) && in && (big || !round)) {
        if (fl & 0x100) {
            SetBPen(rp, p[5]);
            rp->AreaPtrn = (UWORD *)pv_pat1;
            rp->AreaPtSz = 1;
        }
        SetAPen(rp, p[(fl & 0x40) ? ((fl & 0x80) && big ? 5 : 6) : 4]);
        RectFill(rp, x0, y0 + round, x0, y1 - round);
        RectFill(rp, x0 + round, y0, x1 - round, y0);
        RectFill(rp, x0 + round, y1, x1 - round, y1);
        RectFill(rp, x1, y0 + round, x1, y1 - round);
        if (big) {
            SetAPen(rp, p[(fl & 0x40) ? 6 : 4]);
            RectFill(rp, x0 + 1, y0 + 1, x1 - 1, y1 - 1);
        }
        if (fl & 0x100) { rp->AreaPtrn = NULL; rp->AreaPtSz = 0; }
    }
    SetAPen(rp, (ULONG)(LONG)fa);
    SetBPen(rp, (ULONG)(LONG)ba);
    SetDrMd(rp, (ULONG)(LONG)dm);
}

/* 0x12fec: a frame as VisualPrefs draws it (frameiclass): type 0 standard/default, 1 button, 5/6 the
 * same with special edges, 2/4 ridge (a double line), 3 icon drop box; recessed; ab = the frame's "other
 * half" (the inner of a ridge, the selected look); flags: 1 thick, 2 not selected, 4 corner pixels, 8|0x10
 * the fill pens of selected frames (0x20 the bar pens), 0x40 ignore the half pens, 0x80 the GadTools pens,
 * 0x100 fill (the "Fill" option) */
static void pv_drawframe(PvDraw *dr, const u8 *d, LONG x0, LONG y0, LONG x1, LONG y1, ULONG type, LONG recessed, LONG ab, ULONG fl)
{
    struct RastPort *rp = dr->rp;
    ULONG st = dr->state, i, f2;
    LONG sel = (st == 1 || st == 6) && !(fl & 2), nohalf = 0, dbl1 = 0, dbl2 = 0, thick = 0, fillsel, xen;
    UBYTE fa = rp->FgPen, ba = rp->BgPen, dm = rp->DrawMode, psz = rp->AreaPtSz, mask = rp->Mask;
    UWORD *ptr = rp->AreaPtrn, p[7];
    UBYTE hs, sh, sd, hd;                                    /* halfshine, shine, shadow, halfshadow */
    LONG v4, v7;
    rp->AreaPtrn = NULL; rp->AreaPtSz = 0;
    SetWriteMask(rp, 0xff);
    hs = (UBYTE)DP(d, 21); sh = (UBYTE)DP(d, 3); sd = (UBYTE)DP(d, 4); hd = (UBYTE)DP(d, 23);
    v4 = !rp->Layer && (rp->Flags & 0x800) && (ULONG)rp->RP_User == 0x44250571UL;
    v7 = !rp->Layer && (rp->Flags & 0x800) && (ULONG)rp->RP_User == 0x44070498UL;
    if (((DB(d, 137) & 0x20) || (DB(d, 137) & 0x80) || (!rp->Layer && !v4 && !v7)) && !(fl & 0x20)) {
        nohalf = 1; hs = sh; hd = sd;
    }
    if (!ab && !sel && !recessed) i = (st == 2 || st == 7) ? 39 : 22;
    else if (!(fl & 8) || !(fl & 0x10) || !(DB(d, 1) & 2) || !sel) i = 7;
    else i = (fl & 0x20) ? 10 : 5;
    p[4] = (UWORD)DP(d, i);
    if (!(fl & 8) || !(fl & 0x10) || !(g32(d) & 0x22000)) i = 7;
    else i = (fl & 0x20) ? 10 : 5;
    p[5] = (UWORD)DP(d, i);
    p[6] = (UWORD)DP(d, (DB(d, 1) & 8) ? 7 : 5);
    if (!type && (DB(d, 2) & 0x10) && !ab) type = 1;
    if (sel) ab = !ab;
    if ((type != 1 && type != 5 && type != 6) || (recessed && ((!ab && (DB(d, 2) & 1)) || (ab && (DB(d, 2) & 2)))) || (fl & 1))
        thick = 1;
    fillsel = !(((!(DB(d, 2) & 0x80) && (!(fl & 0x100) || !(DB(d, 202) & 1))) || type != 1) ||
                (recessed || st > 8 || (fl & 8) || (v4 && !(fl & 0x40))));
    xen = (DB(d, 1) & 2) && (type == 1 || type == 0) && ab == sel && !recessed && sel && !fillsel;
    if ((DB(d, 2) & 4) && sel && !recessed && !xen && !fillsel && !(DB(d, 1) & 8)) {
        hs = sh = (UBYTE)DP(d, 24); hd = sd = (UBYTE)DP(d, 28);
    }
    if (fillsel) {
        p[0] = sd;
        if (!(DB(d, 1) & 8)) p[5] = p[6] = (UWORD)DP(d, 22);
        p[1] = p[0];
        if (fl & 0x80) { hs = sh = (UBYTE)DP(d, 40); hd = (UBYTE)DP(d, 41); }
    } else {
        if (fl & 0x80) { hs = sh = (UBYTE)DP(d, 40); hd = sd = (UBYTE)DP(d, 41); }
        if (!(fl & 8) || !(fl & 0x10) || !(DB(d, 1) & 2) || !sel) {
            if (!ab) p[0] = (g32(d) & (thick ? 0x40 : 0x10)) ? hs : sh;
            else p[0] = (g32(d) & (thick ? 0x80 : 0x20)) ? hd : sd;
        } else p[0] = (UWORD)DP(d, (fl & 0x20) ? 11 : 28);
        if (!(fl & 8) || !(fl & 0x10) || !(DB(d, 1) & 2) || !sel) {
            if (!ab) p[1] = (g32(d) & (thick ? 0x80 : 0x20)) ? hd : sd;
            else p[1] = (g32(d) & (thick ? 0x40 : 0x10)) ? hs : sh;
        } else p[1] = (UWORD)DP(d, !(fl & 0x20) ? 24 : DW(d, 92) == DW(d, 28) ? 21 : 42);
    }
    f2 = 4;
    if (!recessed) f2 = (sel ? 0x40 : 0x20) | 4;
    if ((sel && (DB(d, 1) & 4)) || (!sel && (DB(d, 1) & 1))) f2 |= 0x100;
    switch (type) {
    case 0: case 1: case 5: case 6:
        if (!thick) {
            if ((nohalf && (DB(d, 1) & 0x10)) || fillsel || xen) dbl1 = dbl2 = 1;
            else {
                if ((!ab && (DB(d, 3) & 1)) || (ab && (DB(d, 3) & 8))) dbl1 = 1;
                if ((!ab && (DB(d, 3) & 2)) || (ab && (DB(d, 3) & 4))) dbl2 = 1;
            }
        }
        if (xen) {
            p[2] = (DB(d, 1) & 8) ? hs : (UWORD)DW(d, 56);
            p[3] = (DB(d, 1) & 8) ? hd : (UWORD)DW(d, 64);
            f2 |= 0x200;
        } else {
            p[2] = !dbl1 ? 0xffff : ab ? hd : (fillsel && (pv_vpflags & 0x80)) ? sh : hs;
            p[3] = !dbl2 ? 0xffff : !ab ? hd : fillsel ? p[(DB(d, 1) & 8) ? 5 : 6] : hs;
        }
        if ((fl & 4) || (!recessed && type < 2 && (g32(d) & (type == 1 ? 0x2000 : 0x4000))))
            f2 |= (xen ? 0 : 0x80) | 8;
        if (fillsel && ab) f2 &= ~4UL;
        pv_frame(rp, p, x0, y0, x1, y1, ((!thick && (dbl1 || dbl2)) || xen) ? ((fillsel && (pv_vpflags & 8)) ? 3 : 2) : 1,
                 0x7fff, 0x7fff, f2);
        break;
    case 2: case 4:
        p[2] = p[1]; p[3] = p[0];
        if (fl & 0x100) {
            f2 |= 0x20;
            p[4] = (UWORD)DP(d, (st == 2 || st == 7) ? 39 : !(DB(d, 203) & 4) ? 7 : 22);
        }
        pv_frame(rp, p, x0, y0, x1, y1, 2, 0x7fff, 0x7fff, f2);
        break;
    case 3: {
        UWORD t;
        pv_frame(rp, p, x0, y0, x1, y1, 1, 0x7fff, 0x7fff, f2);
        t = p[0]; p[0] = p[1]; p[1] = t;
        pv_frame(rp, p, x0 + 2, y0 + 2, x1 - 2, y1 - 2, 1, 0x7fff, 0x7fff, f2);
        break;
    }
    }
    SetAPen(rp, (ULONG)(LONG)(BYTE)fa);
    SetBPen(rp, (ULONG)(LONG)(BYTE)ba);
    SetDrMd(rp, (ULONG)(LONG)(BYTE)dm);
    rp->AreaPtrn = ptr; rp->AreaPtSz = psz;
    SetWriteMask(rp, (ULONG)(LONG)(BYTE)mask);
}

/* 0x12298: the check mark glyph (VisualPrefs' own, not the topaz one) in w x h at x,y */
static void pv_checkglyph(struct RastPort *rp, LONG x, LONG y, ULONG w, ULONG h, ULONG pen)
{
    ULONG q, n1, a, lim, s, n2, i, w0, w1, c;
    LONG xa, xb, xc, xd, lo, ylo;
    BYTE fa = rp->FgPen;
    if (w < 5) w = 5;
    if (h < 4) h = 4;
    q = w >> 2;
    if (q && ((w >= 12 && w <= 14) || w == 16 || w == 18 || w == 20)) q--;
    n1 = w / (w >= 26 ? 12 : 9);
    SetAPen(rp, pen);
    a = 7 * h / 12 + 1;
    lim = (a >> 1) + (h >> 1);
    if (lim > h - 3) lim = h - 3;
    xa = x + (LONG)q + 1;
    xb = xa + (LONG)(w >> 3);
    for (i = 0; (LONG)i <= (LONG)n1; i++) {
        Move(rp, xa + i, y + (LONG)(h >> 1));
        Draw(rp, xb + i, y + (LONG)lim);
    }
    lo = y + (LONG)lim - (LONG)(h / 40);
    RectFill(rp, xb, lo - (h > 19) - 1, xb + (LONG)(w / 13) + (LONG)(w / 78), lo);
    w0 = q + 1 + w / 6;                                   /* D6 */
    w1 = w - (n1 + q + 1);                                /* D4 */
    s = (h - a) >> 1;
    if ((LONG)s < 2) s = 2;
    c = (w - 1) / (w < 26 ? 14 : 26) + w1;                /* D3 */
    n2 = c + ((w0 + c - w1 < q + (w >> 3) + n1 + 1 && w >= 12) ? 1 : 0) - w1;
    xd = (LONG)(w1 + (w < 12));
    if ((ULONG)xd + 4 > w) xd = (LONG)w - 4;
    xc = x + (LONG)(w0 + (w < 12));
    xd += x;
    ylo = y + (LONG)s;
    for (i = 0; (LONG)i <= (LONG)n2; i++) {
        Move(rp, xc + i, y + (LONG)lim);
        Draw(rp, xd + i, ylo);
    }
    {
        LONG e = xd + 2 * (LONG)n2;
        if ((ULONG)e >= (ULONG)(x + (LONG)w - 3)) e = x + (LONG)w - 4;
        RectFill(rp, xd, ylo, e, ylo + (LONG)(h / 18));
    }
    SetAPen(rp, (ULONG)(LONG)fa);
}
/* 0x32dec: the frame table, 17 entries of 58 bytes (VisualPrefs' frame styles, the editor's copy) */
static const UBYTE pv_ftab[17 * 58] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x05, 0x00, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x0c, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x0c, 0x00, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x0c, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0d, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x0c, 0x00, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x0c, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x0c, 0x00, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x0c, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0xff, 0xff, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
/* 0x331c6: pen slot quadruples (fill, shine, shadow, glyph) */
static const UBYTE pv_quad_tab[32 * 4] = {
    29, 31, 32, 43, 5, 24, 28, 30, 10, 21, 11, 30, 10, 42, 11, 30,
    7, 3, 4, 30, 7, 21, 4, 30, 7, 3, 23, 30, 7, 21, 23, 30,
    22, 3, 4, 30, 22, 21, 4, 30, 22, 3, 23, 30, 22, 21, 23, 30,
    22, 3, 4, 43, 22, 21, 4, 43, 22, 3, 23, 43, 22, 21, 23, 43,
    22, 3, 4, 33, 22, 21, 4, 33, 22, 3, 23, 33, 22, 21, 23, 33,
    22, 3, 4, 6, 22, 21, 4, 6, 22, 3, 23, 6, 22, 21, 23, 6,
    7, 3, 4, 6, 7, 21, 4, 6, 7, 3, 23, 6, 7, 21, 23, 6,
    5, 24, 28, 33, 5, 24, 28, 6, 35, 37, 38, 36, 39, 40, 41, 41,
};
/* 0x327e: the pens of disabled imagery (copied over the D pen words, flag 2 of 0x13a18) */
static const UBYTE pv_dis_tab[128] = {
    0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

#define FT_W(e, o) ((ULONG)(((UWORD)(e)[o] << 8) | (e)[(o) + 1]))   /* a frame table word */

/* 0x10cca: the pen slots (4: fill, shine, shadow, glyph) of image kind k in state st over frame entry e;
 * sel = the image belongs to a selected/active gadget (flag 8 of the style call) */
static const UBYTE *pv_quad(ULONG k, ULONG st, const UBYTE *e, const u8 *d, ULONG sel)
{
    ULONG fk = e ? FT_W(e, 34) : 0, q, v, r;
    LONG act = st == 1 || st == 6 || st == 8, dis;
    if (k == 0x68) st = 1;
    if (!d) {
        if (!sel) q = k == 0x68 ? 4 : (st < 2);
        else q = act ? 0x1d : 0x10;
        return pv_quad_tab + 4 * q;
    }
    v = (DB(d, 3) & 0x40) ? 1 : 0;
    if (DB(d, 3) & 0x80) v |= 2;
    if (!sel) {
        r = (st == 5 || st == 6 || st == 7) ? 0 : 1;
        switch (fk) {
        case 0: q = k == 0x68 ? (DW(d, 92) != DW(d, 28)) + 2 : r; break;
        case 1: case 3: case 4: case 5: q = k == 0x68 ? v + 4 : r; break;
        case 2: case 6: q = k == 0x69 ? r : !r ? v + 12 : act ? 1 : v + 8; break;
        case 7: case 8:
            q = k == 0x68 ? v + 4 : !r ? 0 : (k == 0x69 || (act && k != 0x195)) ? 1 : v + 8; break;
        default: q = 4;
        }
    } else {
        dis = st == 2 || st == 7 || st == 8;
        if (k == 0xca && DB(d, 206) == 5) v |= 2;
        if (!act) q = (!dis || !(DB(d, 203) & 1)) ? v + 16 : 31;
        else if (dis && (DB(d, 203) & 1)) q = 31;
        else if (k == 0xc9) q = v + 16;
        else if (k == 0x12d || k == 0x12e) q = v + (DB(d, 176) == 1 ? 29 - v : DB(d, 176) == 2 ? 24 : 20);
        else if (k < 2 || k > 5) q = (DB(d, 1) & 8) ? v + 24 : ((DB(d, 2) & 0x80) || (DB(d, 202) & 1)) ? v + 20 : 29;
        else q = (DB(d, 1) & 8) ? v + 24 : 29;
    }
    if (q > 3 && q < 28) {
        const UBYTE *t = pv_quad_tab + 4 * q;
        r = q & 3;
        if (DP(d, t[1]) == DP(d, t[0])) r = q & 2;
        if (DP(d, t[0]) == DP(d, t[2])) r &= ~2UL;
        q = r + (q - (q & 3));
    }
    return pv_quad_tab + 4 * q;
}

/* 0x14194: rotates a glyph coordinate: o = orientation (0 as is, 1 mirrored, 2/3 transposed), n = size */
static void pv_rot(LONG x, LONG y, LONG *ox, LONG *oy, LONG n, ULONG o)
{
    if (o & 1) y = n - y - 1;
    *ox = o < 2 ? x : y;
    *oy = o < 2 ? y : x;
}

/* 0x10b94 / 0x10ad4 through 0x141dc / 0x1420e: the style functions' line drawers, plain or clipped to
 * the image box (clip = packed limits as pv_cbevel) */
static void pv_rect(struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1, LONG clip, ULONG cx, ULONG cy)
{
    if (clip) {
        LONG xmin = (LONG)(cx >> 16), xmax = (LONG)(cx & 0xffff), ymin = (LONG)(cy >> 16), ymax = (LONG)(cy & 0xffff);
        if (x0 < xmin) x0 = xmin;
        if (x0 > xmax) x0 = xmax;
        if (y0 < ymin) y0 = ymin;
        if (y0 > ymax) y0 = ymax;
        if (x1 < x0) x1 = x0; else if (x1 > xmax) x1 = xmax;
        if (y1 < y0) y1 = y0; else if (y1 > ymax) y1 = ymax;
    }
    RectFill(rp, x0, y0, x1, y1);
}
#define pv_hline(rp, x0, y, x1, clip, cx, cy) pv_rect(rp, x0, y, x1, y, clip, cx, cy)   /* 0x141dc */
#define pv_vline(rp, x, y0, y1, clip, cx, cy) pv_rect(rp, x, y0, x, y1, clip, cx, cy)   /* 0x1420e */

/* 0x1255c: a triangle as two area-filled halves, point at dir (0 up, 1 down, 2 left, 3 right)
 * (needs the rp's TmpRas/AreaInfo, set up by pv_image) */
static void pv_tri(struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1, ULONG pen, ULONG dir)
{
    LONG m;
    SetAPen(rp, pen);
    if (dir < 2) {
        AreaMove(rp, x0, dir ? y0 : y1);
        m = (LONG)((ULONG)(x1 - x0) >> 1) + x0;
        AreaDraw(rp, m, dir ? y0 : y1);
        AreaDraw(rp, m, dir ? y1 : y0);
        AreaEnd(rp);
        AreaMove(rp, x1, dir ? y0 : y1);
        x0 = (LONG)((ULONG)(x1 - x0 + 1) >> 1) + x0;
        AreaDraw(rp, x0, dir ? y0 : y1);
        AreaDraw(rp, x0, dir ? y1 : y0);
    } else {
        AreaMove(rp, dir == 2 ? x1 : x0, y0);
        m = (LONG)((ULONG)(y1 - y0) >> 1) + y0;
        AreaDraw(rp, dir == 2 ? x1 : x0, m);
        AreaDraw(rp, dir == 2 ? x0 : x1, m);
        AreaEnd(rp);
        AreaMove(rp, dir == 2 ? x1 : x0, y1);
        y0 = (LONG)((ULONG)(y1 - y0 + 1) >> 1) + y0;
        AreaDraw(rp, dir == 2 ? x1 : x0, y0);
        AreaDraw(rp, dir == 2 ? x0 : x1, y0);
    }
    AreaEnd(rp);
}

/* 0x126bc: an arrow (triangle plus stem) in x0..x1 x y0..y1, pointing dir as pv_tri */
static void pv_arrow(struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1, ULONG pen, ULONG dir)
{
    ULONG w = (ULONG)(x1 - x0) + 1, h = (ULONG)(y1 - y0) + 1;
    LONG a, b, c, e;
    pv_tri(rp, x0 + (LONG)(dir == 3 ? w >> 1 : 0), y0 + (LONG)(dir == 1 ? h >> 1 : 0),
           dir == 2 ? x0 + (LONG)((w - 1) >> 1) : x1, dir == 0 ? y0 + (LONG)((h - 1) >> 1) : y1, pen, dir);
    a = (LONG)(dir < 2 ? w / 3 : dir == 2 ? w >> 1 : 0);
    b = (LONG)(dir > 1 ? h / 3 : dir == 0 ? h >> 1 : 0);
    c = dir < 2 ? x1 - (LONG)(w / 3) : dir == 2 ? x1 : x0 + (LONG)((w - 1) >> 1);
    e = dir > 1 ? y1 - (LONG)(h / 3) : dir == 0 ? y1 : y0 + (LONG)((h - 1) >> 1);
    RectFill(rp, x0 + a, y0 + b, c, e);
}

/* 0x1180c: a size class (0, 1, 2, 3, 4, 6 for sizes below 6, 10, 14, 18, 22, above) clamped to max */
static ULONG pv_sizeclass(ULONG n, ULONG max)
{
    ULONG c = n < 6 ? 0 : n < 10 ? 1 : n < 14 ? 2 : n < 18 ? 3 : n < 22 ? 4 : 6;
    return max <= c ? max : c;
}

/* a style function (0x13d7e calls it): kind (mapped), state, rp, frame entry, box, flags, DrawInfo, D */
typedef void (*PvStyleFn)(ULONG, ULONG, struct RastPort *, const UBYTE *, LONG, LONG, LONG, LONG, ULONG, struct DrawInfo *, const u8 *);
static PvStyleFn pv_stylefn;                 /* the record's style: D+160 +0x124 of the editor */
static ULONG pv_styleframe;                  /* its default frame: D+160 +0x11a */

/* 0x11860: the glyph box of image kind k (unmapped: 0..13, 100..106) inside x0..x1 x y0..y1, frame entry e */
static void pv_insets(ULONG k, LONG x0, LONG y0, LONG x1, LONG y1, const UBYTE *e, WORD *b)
{
    LONG dx = x1 - x0, dy = y1 - y0;
    ULONG m;
    b[0] = 0; b[1] = 0; b[2] = (WORD)(dx + 1); b[3] = (WORD)(dy + 1);
    switch (k) {
    case 0: case 1: case 3: case 5: case 100: case 101: case 102: case 103: case 104: case 105: case 106:
        b[0] = (WORD)(k == 3 ? FT_W(e, 18) : 0);
        b[1] = (WORD)pv_sizeclass((ULONG)(dy + 1), FT_W(e, 20));
        b[2] = (WORD)(dx - (LONG)FT_W(e, 18) + 1);
        b[3] = (WORD)(dy - 2 * b[1] + 1);
        break;
    case 2:
        b[0] = FT_W(e, 18) != 0; b[1] = FT_W(e, 20) != 0;
        b[2] = (WORD)(dx - 2 * b[0] + 1); b[3] = (WORD)(dy - 2 * b[1] + 1);
        break;
    case 10: case 12:
        b[0] = (WORD)(k == 10 ? (e[17] & 1) != 0 : FT_W(e, 30) >> 1);
        b[1] = (WORD)pv_sizeclass((ULONG)(dy + 1), FT_W(e, 20));
        m = k == 10 ? FT_W(e, 30) >> 1 : (e[17] & 1) != 0;
        b[2] = (WORD)(dx - b[0] - (LONG)(FT_W(e, 30) & 1) - (LONG)m + 1);
        b[3] = (WORD)(dy - 2 * b[1] + 1);
        break;
    case 11: case 13:
        b[1] = (WORD)(k == 11 ? (e[17] & 1) != 0 : FT_W(e, 32) >> 1);
        b[0] = (WORD)pv_sizeclass((ULONG)(dx + 1), FT_W(e, 18));
        m = k == 11 ? FT_W(e, 32) >> 1 : (e[17] & 1) != 0;
        b[3] = (WORD)(dy - b[1] - (LONG)(FT_W(e, 32) & 1) - (LONG)m + 1);
        b[2] = (WORD)(dx - 2 * b[0] + 1);
        break;
    }
    b[0] = (WORD)(b[0] + x0);
    b[1] = (WORD)(b[1] + y0);
}

/* 0x11b92: the image background (fill and frame) by the frame entry's kind (+34), in box b; k unmapped,
 * 0x15b3 = the close gadget of a selected window (flag 8), 0x68 = the screen bar depth gadget (flag 0x20) */
static void pv_imgbg(ULONG k, PvDraw *dr, const UBYTE *e, const WORD *b, const u8 *d)
{
    struct RastPort *rp = dr->rp;
    LONG x0 = b[0], y0 = b[1], x1 = b[2] + b[0] - 1, y1 = b[3] + b[1] - 1;
    ULONG fk = FT_W(e, 34), st, pA, pB, f, sv;
    if ((ULONG)x1 >= (ULONG)x0 && (ULONG)y1 >= (ULONG)y0) {
        SetAPen(rp, DP(d, (dr->state == 5 || dr->state == 6) ? 29 : k == 5 ? (fk != 1 ? 10 : 7) : 5));
        RectFill(rp, x0, y0, x1, y1);
    }
    st = dr->state;
    if (st == 5 || st == 6 || k == 5) {
        pA = DP(d, k == 5 ? ((DB(d, 3) & 0x40) ? 21 : 3) : 31);
        pB = DP(d, k == 5 ? ((DB(d, 3) & 0x80) ? 23 : 4) : 32);
    } else { pA = DP(d, 24); pB = DP(d, 28); }
    switch (fk) {
    case 1:
        if (!FT_W(e, 18)) {
            if (k == 3 || k == 0x15b3) {
                SetAPen(rp, k == 0x15b3 ? DP(d, ((e[17] & 2) && DW(d, 92) != DW(d, 28)) ? 42 : 10) : pA);
                RectFill(rp, x1, y0, x1, y1 - 1);
                SetAPen(rp, pB);
                WritePixel(rp, x1, y1);
                x1--;
            } else if ((k < 10 || k > 13) && k != 2) {
                LONG k5 = k == 5 && !(e[17] & 2);
                SetAPen(rp, k == 5 ? DW(d, 30) : pB);
                RectFill(rp, x0, k5 ? y1 : y0 + 1, x0, y1);
                SetAPen(rp, k == 5 ? DW(d, 28) : pA);
                RectFill(rp, x0, y0, x0, k5 ? y1 - 1 : y0);
                if (k == 5) {
                    SetAPen(rp, DW(d, 92));
                    RectFill(rp, x0, y0, x0, y0);
                }
                x0++;
            }
        }
        if ((st == 1 || st == 6) && k != 105) { ULONG t = pA; pA = pB; pB = t; }
        f = (k == 3 || k == 0x15b3) ? (st == 1 ? 2 : 0) : (k == 11 || k == 13) ? (st == 1 ? 2 : 1) : 2;
        if (k == 2) f |= 1;
        pv_bevel(rp, x0, y0, x1, y1, pA, pB, f);
        if (rp->BitMap->Depth != 1 || st >= 2) return;
        f = (k == 11 || k == 13) ? 2 : (k <= 12 || k >= 101) ? 1 : 0;
        if (k == 5) f = 0;
        if (k == 2) f |= 2;
        SetAPen(rp, DP(d, 0));
        if (f & 1) RectFill(rp, k == 3 ? x1 : x0, y0 + 1, k == 3 ? x1 : x0, y1 - 1);
        if (f & 2) RectFill(rp, x0 + 1, y0, x1 - 1, y0);
        return;
    case 4: case 5: case 6: case 8:
        if (k != 2 && k != 106) {
            ULONG a = DP(d, k == 5 ? 11 : (st == 5 || st == 6) ? 32 : 28);
            ULONG c = DP(d, k == 5 ? (DW(d, 92) == DW(d, 28) ? 21 : 42) : (st == 5 || st == 6) ? 31 : 24);
            if (fk == 6 && (DB(d, 2) & 0x20)) pv_rbevel(rp, x0, y0, x1, y1, a, c, 1);
            else pv_bevel(rp, x0, y0, x1, y1, a, c, 4);
        }
        y0++; x0++; x1--; y1--;
        if (fk == 5) {
            if (k == 5) {
                SetAPen(rp, DW(d, 22));
                RectFill(rp, x0, y0, x1, y1);
            }
            return;
        }
        if (fk != 6) goto plain;
        /* fall through */
    case 2:
        sv = 0;
        if (k == 105) {
            if (dr->state == 6) { sv = 6; dr->state = 5; }
            else if (dr->state == 1) { sv = 1; dr->state = 0; }
        }
        if (k != 2 && k != 106)
            pv_drawframe(dr, d, x0, y0, x1, y1, 1, 0, 0, (dr->state == 5 ? 0 : 0x10) | 8 | (k == 5 ? 0x20 : 0));
        if (sv) dr->state = sv;
        return;
    case 3: case 7:
    plain:
        if (k == 5 || ((fk == 7 || fk == 8) && (st == 0 || (st == 1 && k == 105)) && k != 2)) {
            SetAPen(rp, DP(d, k == 5 ? 7 : 22));
            RectFill(rp, x0, y0, x1, y1);
            if (k != 5) {
                pA = DP(d, ((DB(d, 3) & 0x40) && DW(d, 52) != DW(d, 50)) ? 21 : 3);
                pB = DP(d, ((DB(d, 3) & 0x80) && DW(d, 54) != DW(d, 52)) ? 23 : 4);
            } else if (st == 1) {
                pA = DP(d, DW(d, 92) != DW(d, 28) ? 42 : 21);
                pB = DW(d, 30);
            }
        }
        if ((st == 1 || st == 6) && k != 105) { ULONG t = pA; pA = pB; pB = t; }
        if (k != 2 && k != 106) pv_bevel(rp, x0, y0, x1, y1, pA, pB, 4);
        return;
    }
}

static void pv_style_0903(ULONG, ULONG, struct RastPort *, const UBYTE *, LONG, LONG, LONG, LONG, ULONG, struct DrawInfo *, const u8 *);

/* 0x11a98 / 0x11b50: the TmpRas (w x 2h) and a 10-vertex AreaInfo the glyphs' Area* calls need */
typedef struct PvArea { struct TmpRas tr; struct AreaInfo ai; PLANEPTR ras; UWORD w, h; WORD vec[25]; } PvArea;

static PvArea *pv_area_on(struct RastPort *rp, ULONG w, ULONG h)
{
    PvArea *a;
    ULONG size;
    if (!rp || !(a = AllocVec(sizeof(PvArea), MEMF_CLEAR))) return NULL;
    a->w = (UWORD)w; a->h = (UWORD)h;
    size = ((w + 15) >> 3 & 0xfffe) * (h * 2);
    if (w && h) a->ras = (pv_vpflags & 0x10) ? AllocRaster(w, h * 2) : AllocVec(size, MEMF_CHIP | MEMF_CLEAR);
    if (!a->ras) { FreeVec(a); return NULL; }
    InitTmpRas(&a->tr, a->ras, size);
    InitArea(&a->ai, a->vec, 10);
    rp->TmpRas = &a->tr;
    rp->AreaInfo = &a->ai;
    return a;
}

static void pv_area_off(struct RastPort *rp, PvArea *a)
{
    if (!rp || !a) return;
    rp->TmpRas = NULL;
    rp->AreaInfo = NULL;
    if (pv_vpflags & 0x10) FreeRaster(a->ras, a->w, a->h * 2);
    else FreeVec(a->ras);
    FreeVec(a);
}

/* 0x1109e: image kind -> the style functions' kind */
static ULONG pv_mapkind(ULONG k)
{
    switch (k) {
    case 1: return 0x66;  case 2: return 0x69;  case 3: return 0x65;  case 5: return 0x68;
    case 10: return 4;    case 11: return 2;    case 12: return 5;    case 13: return 3;
    case 100: return 0;
    case 101: case 102: case 103: case 104: case 105: case 106: return k - 101 + 0x191;
    }
    return 0x67;
}

/* 0x13a18: a VisualPrefs system image (kind 0..13 as sysiclass SYSIA_Which, 100..106 the editor's own) in
 * x0..x1 x y0..y1; flags 1 Standard look and frame 0, 2 disabled pens, 4 own D copy, 8 close gadget of the
 * active window, 0x20 screen bar depth gadget */
static void pv_image(ULONG k, ULONG st, struct RastPort *rp, struct DrawInfo *dri, LONG x0, LONG y0, LONG x1, LONG y1, ULONG fl, const u8 *d)
{
    PvDraw dr;
    u8 dc[224];
    ULONG fi, mk;
    const UBYTE *e;
    WORD b[4];
    PvArea *ar;
    PvStyleFn fn;
    if (!rp || !dri || !d) return;
    dr.method = 0; dr.rp = rp; dr.offset = 0; dr.state = st; dr.dri = dri;
    fi = (fl & 1) ? 0 : DB(d, 159) == 0xff ? pv_styleframe : DB(d, 159);
    e = pv_ftab + 58 * fi;
    if (fl & 6) {
        memcpy(dc, d, 224);
        d = dc;
        if (!(fl & 2)) {
            p16(dc + 70, g16(dc + 14)); p16(dc + 56, g16(dc + 14));
            p16(dc + 72, g16(dc + 16)); p16(dc + 64, g16(dc + 16));
            if (g16(dc + 68) != g16(dc + 14)) p16(dc + 68, g16(dc + 16));
            if (g16(dc + 94) != g16(dc + 14)) p16(dc + 94, g16(dc + 16));
        } else memcpy(dc + 8, pv_dis_tab, 128);
    }
    pv_insets(k, x0, y0, x1, y1, e, b);
    if (fl & 8) k = 0x15b3;
    if (fl & 0x20) k = 0x68;
    pv_imgbg(k, &dr, e, b, d);
    if (fl & 0x20) k = 0x6a;
    if (fl & 8) k = 3;
    ar = pv_area_on(rp, (ULONG)(x1 - x0 + 1), (ULONG)(y1 - y0 + 1));
    mk = pv_mapkind(k);
    if (FT_W(e, 34) == 1 && FT_W(e, 18) == 0) {
        if (mk == 0x65) b[2]--;
        else if (mk == 0x66 || mk == 0x67 || mk == 0x68 || (mk >= 0x191 && mk <= 0x195)) { b[0]++; b[2]--; }
    }
    /* D+164 (the bitmap images, 0x13764) is NULL here: the editor's path when the drawer gives none */
    if (mk != 0x69) { x0 = b[0]; y0 = b[1]; x1 = x0 + b[2] - 1; y1 = y0 + b[3] - 1; }
    if (mk > 1 && mk < 6 && (e[17] & 8)) {
        ULONG dx = (ULONG)(x1 - x0), dy = (ULONG)(y1 - y0);
        if (dx > dy) { if (dx - dy == 2) { x0++; x1--; } }
        else if (dy > dx && dy - dx == 2) { y0++; y1--; }
    }
    fn = (fl & 1) ? pv_style_0903 : pv_stylefn;
    if (fn && ar) {
        fn(mk, st, rp, e, x0, y0, x1, y1, ((st == 1 && (e[17] & 4)) ? 2 : 0) | 1 | ((fl & 2) ? 0x10 : 0), dri, d);
        if (mk == 0x196 && st == 1 && !(fl & 0x20) && FT_W(e, 34) != 1) {
            LONG a = (((ULONG)FT_W(e, 22) << 16 | FT_W(e, 24)) > 1), c = FT_W(e, 18) < 2, f = FT_W(e, 20) < 2;
            SetAPen(rp, DW(d, 66));
            RectFill(rp, x0 + c + 2 * a, y0 + f, x1 - c, y1 - f);
        }
    }
    pv_area_off(rp, ar);
}

/* 0x13e30: images with the frame drawn here: 14 the check box, 15 the MX knob, else pv_image */
static void pv_sysimg(ULONG k, PvDraw *dr, const u8 *d, LONG x0, LONG y0, LONG x1, LONG y1, ULONG fl)
{
    struct RastPort *rp = dr->rp;
    BYTE fa = rp->FgPen, ba = rp->BgPen, dm = rp->DrawMode;
    ULONG st = dr->state;
    LONG v7 = (rp->Flags & 0x800) && (ULONG)rp->RP_User == 0x44070498UL;
    if (k == 14) {
        ULONG f = ((st == 2 || st == 8) && (DB(d, 2) & 8)) ? 0x80 : 0;
        if (!v7 && (ULONG)x1 >= (ULONG)x0 && (ULONG)y1 >= (ULONG)y0) {
            SetAPen(rp, DW(d, 22));
            RectFill(rp, x0, y0, x1, y1);
        }
        pv_drawframe(dr, d, x0, y0, x1, y1, 1, 0, 0, f | 0x142);
        /* the bitmap check mark (D+164, 0x13764) is not loaded: the vector one follows */
        if (st == 1 || st == 8) {
            if ((DB(d, 0) & 2) || st == 8)
                pv_checkglyph(rp, x0 + 1, y0 + ((y1 - y0) > 15), (ULONG)(x1 - x0 + 1), (ULONG)(y1 - y0 + 1), DP(d, st == 8 ? 40 : 21));
            pv_checkglyph(rp, x0, y0, (ULONG)(x1 - x0 + 1), (ULONG)(y1 - y0 + 1), DP(d, st == 8 ? 41 : (DB(d, 0) & 2) ? 23 : 33));
        }
        if ((st == 2 || st == 8) && (ULONG)(x0 + 5) <= (ULONG)x1 && (ULONG)(y0 + 5) <= (ULONG)y1) {
            UWORD *ptr = rp->AreaPtrn;
            BYTE sz = rp->AreaPtSz;
            rp->AreaPtrn = (UWORD *)pv_pat2;
            rp->AreaPtSz = 1;
            SetABPenDrMd(rp, DW(d, 54), 0, JAM1);
            RectFill(rp, x0 + 2, y0 + 2, x1 - 2, y1 - 2);
            rp->AreaPtrn = ptr;
            rp->AreaPtSz = sz;
        }
    } else if (k == 15) {
        if (!(fl & 0x40) && !v7 && (ULONG)x1 >= (ULONG)x0 && (ULONG)y1 >= (ULONG)y0) {
            SetAPen(rp, DW(d, 22));
            RectFill(rp, x0, y0, x1, y1);
        }
        pv_drawframe(dr, d, x0, y0, x1, y1, 1, 0, 0, 12);
    } else pv_image(k, st, rp, dr->dri, x0, y0, x1, y1, fl, d);
    SetAPen(rp, (ULONG)(LONG)fa);
    SetBPen(rp, (ULONG)(LONG)ba);
    SetDrMd(rp, (ULONG)(LONG)dm);
}


/* 0x17990: the "Standard" image style: close, zoom, depth/screen depth, size, arrows (2..5) and the 0xca
 * check glyph; k 0x194 only sets up the gadget box, k 0 and the others draw nothing */
static void pv_style_0903(ULONG k, ULONG st, struct RastPort *rp, const UBYTE *fe, LONG x0, LONG y0,
                          LONG x1, LONG y1, ULONG fl, struct DrawInfo *dri, const u8 *d)
{
    LONG inact = st == 5 || st == 6;                         /* (54) */
    LONG sel = st == 1 || st == 6;                           /* (52) */
    ULONG gl = (inact || k == 0x68) ? 1 : 0;                 /* (132) glyph pen (1 bitplane: 0/1) */
    ULONG sh = !inact ? 1 : 0;                               /* (128) shine pen */
    ULONG fi = 0;                                            /* (124) fill pen */
    UWORD w, h;                                              /* (114) (112) */
    LONG clip, mn;
    ULONG cx, cy;
    const UBYTE *q;
    WORD gx0 = 0, gx1 = 0;                                   /* (104) (102) */
    UWORD gy0 = 0, gy1 = 0;                                  /* (110) (108) */

    if (!rp || !dri || !d) return;
    w = (UWORD)(x1 - x0 + 1);
    h = (UWORD)(y1 - y0 + 1);
    /* 0x17a44: the clipped RectFill for small boxes */
    clip = (ULONG)(x1 - x0) < 4 || (ULONG)(y1 - y0) < 6;
    cx = (ULONG)(UWORD)x0 << 16 | (ULONG)x1;
    cy = (ULONG)(UWORD)y0 << 16 | (ULONG)y1;
    q = pv_quad(k, st, fe, d, (fl & 8) ? 1 : 0);
    if (rp->BitMap->Depth > 1 || (fl & 0x18)) {
        gl = DP(d, q[3]);
        sh = DP(d, 3);
        fi = DP(d, inact ? q[0] : 7);
    }
    if (!k) return;
    mn = (fl & 1) ? 7 : 9;
    if ((LONG)w < mn || (LONG)h < mn) return;

    if (k == 0x67 || k == 0x68 || k == 0x66 || k == 0x194) {
        /* 0x17b4c: the glyph box, centred */
        LONG sx, sy, ox, oy;
        if (w >= 11) sx = (LONG)(w >> 1) + (((w & 3) == 0 || (w & 3) == 3) ? 0 : 1) + 2;
        else sx = (LONG)w - 2 * (w > 7) - 2;
        if (h >= 11) sy = (LONG)(h >> 1) + (((h & 3) == 0 || (h & 3) == 3) ? 0 : 1) + 2;
        else sy = (LONG)h - 2 * (h > 7) - 2;
        ox = (WORD)(((LONG)w - sx) >> 1);
        oy = (((LONG)h - sy) >> 1) + (h == 13 || h == 14 || h == 18);
        oy = (WORD)oy;
        gx0 = (WORD)(x0 + ox);
        gx1 = (WORD)(x1 - ox);
        gy0 = (UWORD)(y0 + oy);
        gy1 = (UWORD)(y1 - oy);
    }

    if (k == 0xca) {
        /* 0x17c48: the check glyph, drawn twice (offset, shine pen) when disabled with the 203 bit 0 look */
        LONG n, t, ta, tb, ya, yb;
        if (w < 17 || h < 9) return;
        n = (st == 2 && (DB(d, 203) & 1)) ? 2 : 1;
        if (n == 2) {
            x0++;
            if (h > 13) { y0++; y1++; }
            gl = DP(d, q[1]);
        }
        t = h >= 15 ? 6 : (LONG)h - 9;
        ta = t >> 1;                                         /* (48) */
        tb = (t + 1) >> 1;                                   /* (50) */
        for (; n; n--) {
            SetAPen(rp, gl);
            ya = y0 + ta;
            yb = y1 - tb;
            RectFill(rp, x0 + 6, ya + 1, x0 + 7, yb - 1);
            RectFill(rp, x0 + 7, ya, x0 + 13, ya);
            RectFill(rp, x0 + 13, ya + 1, x0 + 14, ya + 5);
            RectFill(rp, x0 + 7, yb, x0 + 13, yb);
            RectFill(rp, x0 + 13, yb - 1, x0 + 14, yb - 1);
            RectFill(rp, x0 + 11, ya + 3, x0 + 16, ya + 3);
            RectFill(rp, x0 + 12, ya + 4, x0 + 15, ya + 4);
            if (n == 2) {
                x0--;
                if (h > 13) { y0--; y1--; }
                gl = DP(d, q[3]);
            }
        }
        return;
    }

    if (k >= 2 && k <= 5) {
        ULONG o = k - 2;
        if (fl & 8) {
            /* 0x17e06: the arrow of a selected/active gadget as four lines (pv_rot turns them) */
            UWORD L = o < 2 ? w : h;                         /* (40) */
            UWORD S = L == w ? h : w;                        /* (42) */
            ULONG c0 = gl, c1 = DP(d, q[1]), tq;
            LONG big, a, b, ox, oy, i;
            UWORD r0, r1, p, pq, ut, half;
            if ((st == 2 || st == 8) && (DB(d, 203) & 1)) {
                fl |= 4;
                if (w > 9) x0++;
                if (h > 9) y0++;
                tq = c0; c0 = c1; c1 = tq;
            }
            big = S > 12;                                    /* (60) */
            half = (UWORD)((L >> 1) - 1);                    /* (46) */
            for (;;) {
                SetAPen(rp, c0);
                a = !(fl & 1);
                b = (fl & 2) ? 1 : 0;
                r0 = (UWORD)((LONG)S - big - a - b - 3);     /* (106) */
                r1 = (UWORD)(big + a - b + 2);               /* (96) */
                if (rp->Layer) { ut = r0; r0 = r1; r1 = ut; }
                for (i = 0; i < 4; i++) {
                    p = 0; pq = 0;
                    switch (i) {
                    case 0: pq = half; p = (UWORD)(a + 3); break;
                    case 1: p = (UWORD)(a + 4); pq = (UWORD)(L >> 1); break;
                    case 2: p = (UWORD)((LONG)L - a - 5); pq = (UWORD)(((LONG)L - 1) / 2); break;
                    case 3: p = (UWORD)((LONG)L - a - 4); pq = (UWORD)(((LONG)L + 1) / 2); break;
                    }
                    if (rp->Layer) { ut = pq; pq = p; p = ut; }  /* 0x17fa4: (98)/(100) swapped */
                    pv_rot((LONG)p, (LONG)r0, &ox, &oy, (LONG)S, o);
                    Move(rp, ox + x0, oy + y0);
                    pv_rot((LONG)pq, (LONG)r1, &ox, &oy, (LONG)S, o);
                    Draw(rp, ox + x0, oy + y0);
                }
                if (!(fl & 4) || w < 10 || h < 10) return;
                x0--;
                fl &= ~4UL;
                y0--;
                c0 = c1;
            }
        } else {
            /* 0x1809c: the arrow as two area-filled halves of a triangle (thick with flag 4) */
            WORD dxo = 0, dyo = 0;                           /* (136) (106) */
            UWORD pa, pb, qa, qb, ax, ay, bx, by, cx2, cy2, dx2, dy2;
            ULONG odd = o & 1, t;
            LONG xa, ya;
            if (!rp->AreaInfo || !rp->TmpRas) return;
            if (w > 20) t = w >> 2;
            else t = (!(fl & 1) && w > 8) + (w > 13) + (w > 10) + (w > 6);
            pa = (UWORD)(t + 1);                             /* (100) */
            if (o > 1 && w > 14 && w < 18 && h < 14) pa++;
            qa = (UWORD)(w - pa - 1);                        /* (96) */
            if (h > 20) t = h >> 2;
            else t = (!(fl & 1) && h > 8) + (h > 13) + (h > 10) + (h > 6);
            pb = (UWORD)(t + 1);                             /* (98) */
            if (o < 2 && h > 14 && h < 18 && w < 14) pb++;
            qb = (UWORD)(h - pb - 1);                        /* (94) */
            if (fl & 2) {
                dxo = o == 2 ? -1 : o == 3 ? 1 : 0;
                dyo = o == 0 ? -1 : o == 1 ? 1 : 0;
            }
            for (;;) {
                ax = (UWORD)((LONG)(o < 2 ? ((ULONG)w - odd) >> 1 : o == 2 ? pa : qa) + dxo);
                ay = (UWORD)((LONG)(o > 1 ? ((ULONG)h - odd) >> 1 : o == 0 ? pb : qb) + dyo);
                bx = (UWORD)((LONG)(odd ? pa : qa) + dxo);
                by = (UWORD)((LONG)(odd ? pb : qb) + dyo);
                SetAPen(rp, gl);
                AreaMove(rp, x0 + ax, y0 + ay);
                AreaDraw(rp, x0 + bx, y0 + by);
                xa = x0 + bx + (o < 2 ? (o == 0 ? -1 : 1) : 0);
                AreaDraw(rp, xa, y0 + by + (o > 1 ? (o == 2 ? -1 : 1) : 0));
                xa = x0 + (o < 2 ? (LONG)ax : ((LONG)w - !odd) / 2);
                ya = y0 + (o > 1 ? (LONG)ay : ((LONG)h - !odd) / 2);
                AreaDraw(rp, xa, ya);
                AreaEnd(rp);
                /* 0x183f0: the mirrored half */
                cx2 = o < 2 ? (UWORD)(w - ax - 1) : ax;      /* (46) */
                cy2 = o < 2 ? ay : (UWORD)(h - ay - 1);      /* (44) */
                dx2 = o < 2 ? (UWORD)(w - bx - 1) : bx;      /* (42) */
                dy2 = o < 2 ? by : (UWORD)(h - by - 1);
                AreaMove(rp, x0 + cx2, y0 + cy2);
                AreaDraw(rp, x0 + dx2, y0 + dy2);
                xa = x0 + dx2 + (o < 2 ? (o == 0 ? 1 : -1) : 0);
                AreaDraw(rp, xa, y0 + dy2 + (o > 1 ? (o == 2 ? 1 : -1) : 0));
                xa = x0 + (o < 2 ? (LONG)cx2 : ((LONG)w - !odd) / 2);
                ya = y0 + (o < 2 ? ((LONG)h - !odd) / 2 : (LONG)cy2);
                AreaDraw(rp, xa, ya);
                AreaEnd(rp);
                if (!(fl & 4) || w < 10 || h < 10) return;
                fl &= ~4UL;
                pa = (UWORD)(pa + (o != 3));
                qa = (UWORD)(qa - (o != 2));
                pb = (UWORD)(pb + (o != 1));
                qb = (UWORD)(qb - (o != 0));
            }
        }
    }

    if (k == 0x65) {
        /* 0x185aa: close: a filled square in a one-line box */
        LONG mx, my;
        mx = (LONG)(w / 3) - ((w % 3) == 0 && w > 9) + (w > 9 || w == 8);
        mx = (WORD)mx;
        my = (WORD)((LONG)(h / 3) - ((h % 3) == 0 && h > 9));
        SetAPen(rp, (inact || sel) ? fi : sh);
        pv_rect(rp, x0 + mx, y0 + my, x1 - mx, y1 - my, clip, cx, cy);
        pv_cbevel(rp, x0 + mx, y0 + my, x1 - mx, y1 - my, gl, gl, cx, cy, 0);
        return;
    }

    if (k == 0x66) {
        /* 0x186c2: zoom: the glyph box, a small box in its top left quarter, and a 2-pixel stem */
        LONG xm, ym;
        if (sel) {
            SetAPen(rp, sh);
            pv_rect(rp, gx0, gy0, gx1, gy1, clip, cx, cy);
        }
        pv_cbevel(rp, gx0, gy0, gx1, gy1, gl, gl, cx, cy, 0);
        if (w <= 5 || h <= 5) return;
        SetAPen(rp, sel ? DP(d, q[0]) : inact ? fi : sh);
        xm = x0 + w / 2;
        ym = y0 + h / 2;
        pv_rect(rp, gx0 + 1, (LONG)gy0 + 1, xm, ym, clip, cx, cy);
        pv_cbevel(rp, gx0 + 1, gy0, xm, ym, gl, gl, cx, cy, 0);   /* 0x18802: y0 = gy0, not gy0 + 1 */
        SetAPen(rp, gl);
        pv_rect(rp, xm - 1, (LONG)gy0 + 1, xm, ym, clip, cx, cy);
        return;
    }

    if (k == 0x67 || k == 0x68) {
        /* 0x1883c: depth: the back box (top left), the front box (bottom right) over it */
        LONG q3, q5, xb1;
        WORD xa, xf1;                                        /* (40) (42) */
        UWORD yb1, yf0;                                      /* (44) (48) */
        q3 = SDivMod32((LONG)gy1 - (LONG)gy0 + 1, 3);
        yf0 = (UWORD)(gy0 + q3);
        yb1 = (UWORD)(gy1 - q3);
        q5 = (WORD)SDivMod32((LONG)w - 6, 5);                /* (46) */
        xa = (WORD)(x0 + q5 + 1);
        xf1 = (WORD)(x1 - q5 - 1);
        xb1 = x1 - q5 - 1 - q5 - 1;                          /* D7 */
        SetAPen(rp, fi);
        pv_rect(rp, xa, gy0, xb1, yb1, clip, cx, cy);
        if (!sel) pv_cbevel(rp, xa, gy0, xb1, yb1, gl, gl, cx, cy, 0);
        SetAPen(rp, (inact && k == 0x67) ? fi : sh);
        pv_rect(rp, (LONG)xa + q5 + 1, yf0, xf1, gy1, clip, cx, cy);
        pv_cbevel(rp, (LONG)xa + q5 + 1, yf0, xf1, gy1, gl, gl, cx, cy, 0);
        if (sel) pv_cbevel(rp, xa, gy0, xb1, yb1, gl, gl, cx, cy, 0);
        return;
    }

    if (k == 0x69) {
        /* 0x189de: size: a filled triangle (active only) with a right angle outline and its diagonal */
        WORD sx1, sy1, sx2, sy2;
        LONG diag, xl, yb, xr, yt;
        if (w > h && (LONG)w - (LONG)h <= 2) {
            x0 = x0 + w - h;
            w = h;
        } else if (h > w && (LONG)h - (LONG)w <= 2) {
            y0 = y0 + h - w;
            h = w;
        }
        sx1 = w >= 12; sy1 = h >= 12;                        /* (42) (40) */
        sx2 = w >= 18; sy2 = h >= 18;                        /* (44) (48) */
        diag = w == 18 && h == 10;                           /* (50) */
        if (!inact) {
            SetAPen(rp, sh);
            yb = y1 - sy1 - 2;
            AreaMove(rp, x0 + sx1 + sx2 + 2, yb);
            xr = x1 - sx1 - 2;
            AreaDraw(rp, xr, y0 + sy1 + sy2 + 2);
            AreaDraw(rp, xr, yb);
            AreaEnd(rp);
            WaitBlit();
        }
        SetAPen(rp, gl);
        xl = x0 + sx1 + sx2 + 2;
        yb = y1 - sy1 - 2;
        xr = x1 - sx1 - 2;
        yt = y0 + sy1 + sy2 + 2;
        pv_hline(rp, xl, yb, xr, clip, cx, cy);
        pv_vline(rp, xr, yt, yb, clip, cx, cy);
        Move(rp, xl, y1 - sy1 - 3);
        Draw(rp, x1 - sx1 - diag - 3, yt);
        if (diag) WritePixel(rp, x1 - sx1 - 3, yt);
    }
}


/* ---- image style functions 0x1685a ("XEN") and 0x14240 (cycle / check / arrow glyphs) ---- */

/* 0x1685a: the "XEN" image style: close, zoom, depth/screen depth, size, arrows (2..5), the 0xca check
 * glyph and the 0x12d/0x12e mark; k 0x194 only sets up the gadget box, k 0 and the others draw nothing */
static void pv_style_089B(ULONG k, ULONG st, struct RastPort *rp, const UBYTE *fe, LONG x0, LONG y0,
                          LONG x1, LONG y1, ULONG fl, struct DrawInfo *dri, const u8 *d)
{
    LONG inact = st == 5 || st == 6;                         /* (52) */
    LONG sel = st == 1 || st == 6;                           /* (50) */
    UWORD w, h;                                              /* (126) (124) */
    UWORD plain;                                             /* (122) before the title-bar box */
    UWORD gx0 = 0, gx1 = 0, gy0 = 0, gy1 = 0;                /* (122) (120) (118) (116) */
    LONG clip;
    ULONG cx, cy, shine, shadow, glyph, m;                   /* (62) (58) (54) (132) (128) */
    const UBYTE *q;                                          /* (66) */

    if (!rp || !dri || !d) return;
    w = (UWORD)(x1 - x0 + 1);
    h = (UWORD)(y1 - y0 + 1);
    /* 0x168e8: the clipped RectFill for small boxes */
    clip = (ULONG)(x1 - x0) < 4 || (ULONG)(y1 - y0) < 6;
    cx = (ULONG)(UWORD)x0 << 16 | (ULONG)x1;
    cy = (ULONG)(UWORD)y0 << 16 | (ULONG)y1;
    plain = !(fl & 8) && (!fe || !FT_W(fe, 34));
    q = pv_quad(k, st, fe, d, (fl & 8) ? 1 : 0);
    if (rp->BitMap->Depth > 1 || (fl & 0x10)) {
        glyph = DP(d, q[3]);
        shine = DP(d, q[1]);
        shadow = DP(d, q[2]);
    } else
        glyph = shine = shadow = DP(d, q[0]) == 0;
    if (!k) return;
    m = (fl & 1) ? 7 : 9;
    if (w < m || h < m) return;

    /* 0x16a32: the title-bar gadget box */
    if (k == 0x67 || k == 0x68 || k == 0x66 || k == 0x194) {
        WORD sw, sh, ox, oy;
        if (w >= 11) sw = (WORD)((w >> 1) + (((w & 3) == 0 || (w & 3) == 3) ? 0 : 1) + 2);
        else sw = (WORD)(w - 2 * (w > 7) - 2);
        if (h >= 11) sh = (WORD)((h >> 1) + (((h & 3) == 0 || (h & 3) == 3) ? 0 : 1) + 2);
        else sh = (WORD)(h - 2 * (h > 7) - 2);
        ox = (WORD)(((LONG)w - sw) >> 1);
        oy = (WORD)((((LONG)h - sh) >> 1) + (h == 13 || h == 14 || h == 18));
        gx0 = (UWORD)(x0 + ox);
        gx1 = (UWORD)(x1 - ox);
        gy0 = (UWORD)(y0 + oy);
        gy1 = (UWORD)(y1 - oy);
    }

    if (k == 0x12d || k == 0x12e) {
        /* 0x16b3c: a small square bevel at the centre, raised with flag 4 */
        LONG b = (fl & 2) ? 1 : 0;
        pv_bevel(rp, x0 + (w >> 1) + b - 2, y0 + (h >> 1) + b - 2,
                 x0 + (w >> 1) + (w & 1) + b + 1, y0 + (h >> 1) + (h & 1) + b + 1,
                 (fl & 4) ? shine : shadow, (fl & 4) ? shadow : shine, 4);
    } else if (k == 0xca) {
        /* 0x16c1c: the check glyph, a 5x5 bevel at the left (and a 3x3 inside with flag 4) */
        LONG yy;
        if (w < 14 || h < 6) return;
        yy = y0 + ((LONG)h - 5) / 2;
        pv_bevel(rp, x0 + 8, yy, x0 + 12, yy + 4, shine, shadow, 4);
        if (fl & 4) pv_bevel(rp, x0 + 9, yy + 1, x0 + 11, yy + 3, shine, shadow, 4);
    } else if (k >= 2 && k <= 5) {
        /* 0x16cb6: an arrow outline of three lines (shadow/shine by direction), drawn twice with flag 4 */
        ULONG dir = k - 2, f = fl;
        WORD dx = 0, dy = 0;                                 /* (114) (112) */
        UWORD lim = (UWORD)(13 + plain);                     /* (40) */
        UWORD a, aw, b, bh;                                  /* (110) (108) (106) (104) */
        a = (UWORD)(w > 20 ? (w >> 2) + 1 : (!(f & 1) && w > 8) + (w > lim) + (w > 10) + (w > 6) + 1);
        aw = (UWORD)(w - a - 1);
        b = (UWORD)(h > 20 ? (h >> 2) + 1 : (!(f & 1) && h > 8) + (h > lim) + (h > 10) + (h > 6) + 1);
        bh = (UWORD)(h - b - 1);
        if (f & 2) {
            dx = dir == 2 ? -1 : dir == 3 ? 1 : 0;
            dy = dir == 0 ? -1 : dir == 1 ? 1 : 0;
        }
        for (;;) {
            UWORD p0x, p0y, p1x, p1y, t;                     /* (122) (118) (120) (116) */
            LONG tx, ty;
            p0x = (UWORD)(((dir & 1) ? a : aw) - (dir == 2) + (dir == 3) + dx);
            p0y = (UWORD)(((dir & 1) ? b : bh) - (dir == 0) + (dir == 1) + dy);
            tx = (dir < 2 ? ((LONG)w - 1) / 2 : dir == 2 ? (LONG)a : (LONG)aw) + dx;
            p1x = (UWORD)tx;
            ty = (dir > 1 ? ((LONG)h - 1) / 2 : dir == 0 ? (LONG)b : (LONG)bh) + dy;
            p1y = (UWORD)ty;
            if (dir == 0) p1x = (UWORD)(w - tx - 1);
            if (dir == 2) p1y = (UWORD)(h - ty - 1);
            /* 0x16f06: with flags 0x20/0x40 and a bitmap in fast memory (BytesPerRow even) the first
             * line runs the other way */
            if ((pv_vpflags & 0x60) && (TypeOfMem(rp->BitMap->Planes[0]) & MEMF_FAST)
                && !(rp->BitMap->BytesPerRow & 1)) {
                t = p0x; p0x = p1x; p1x = t;
                t = p0y; p0y = p1y; p1y = t;
            }
            SetAPen(rp, (dir & 1) ? shine : shadow);
            Move(rp, x0 + p0x, y0 + p0y);
            Draw(rp, x0 + p1x, y0 + p1y);
            /* 0x16fb4: the same line mirrored */
            SetAPen(rp, (dir & 1) ? shadow : shine);
            Move(rp, x0 + (UWORD)(dir < 2 ? w - p0x - 1 : p0x), y0 + (UWORD)(dir < 2 ? p0y : h - p0y - 1));
            Draw(rp, x0 + (UWORD)(dir < 2 ? w - p1x - 1 : p1x), y0 + (UWORD)(dir < 2 ? p1y : h - p1y - 1));
            /* 0x17096: the base */
            SetAPen(rp, (dir & 1) ? shine : shadow);
            Move(rp, x0 + (UWORD)((dir == 2 ? aw : a) + dx), y0 + (UWORD)((dir == 0 ? bh : b) + dy));
            Draw(rp, x0 + (UWORD)((dir == 3 ? a : aw) + dx), y0 + (UWORD)((dir == 1 ? b : bh) + dy));
            if (!(f & 4) || w < 10 || h < 10) break;
            a++; aw--; f &= ~4UL; b++; bh--;
        }
    } else if (k == 0x65) {
        /* 0x171aa: close, a recessed box (filled with the glyph pen) */
        WORD ox, oy;                                         /* (42) (40) */
        ox = (WORD)(w / 3 - (w % 3 == 0 && w > 9) + (sel && (w > 9 || w == 8)));
        oy = (WORD)(h / 3 - (h % 3 == 0 && h > 9) + (sel && (h > 9 || h == 8)));
        if (!inact && (DB(d, 0) & 1)) {
            SetAPen(rp, glyph);
            pv_rect(rp, x0 + ox + 1, y0 + oy, x1 - ox - 1, y1 - oy, clip, cx, cy);
        }
        pv_cbevel(rp, x0 + ox, y0 + oy, x1 - ox, y1 - oy, shadow, shine, cx, cy, 4);
    } else if (k == 0x66) {
        /* 0x17318: zoom, a recessed box and a raised one inside (the top-left quarter when not selected) */
        if (!sel && !inact && (DB(d, 0) & 1)) {
            SetAPen(rp, glyph);
            pv_rect(rp, x0 + (w >> 1) + 1, gy0, (LONG)gx1 - 1, gy1, clip, cx, cy);
            pv_rect(rp, gx0, y0 + (h >> 1) + 1, gx1, (LONG)gy1 - 1, clip, cx, cy);
        }
        pv_cbevel(rp, gx0, gy0, gx1, gy1, shadow, shine, cx, cy, 4);
        if (w <= 5 || h <= 5) return;
        if (sel) pv_cbevel(rp, (LONG)gx0 + 1, (LONG)gy0 + 1, (LONG)gx1 - 1, (LONG)gy1 - 1, shine, shadow, cx, cy, 4);
        else pv_cbevel(rp, (LONG)gx0 + 1, (LONG)gy0 + 1, x0 + (w >> 1), y0 + (h >> 1), shine, shadow, cx, cy, 4);
    } else if (k == 0x67 || k == 0x68) {
        /* 0x174a8: depth, two overlapping boxes: back (top left) and front (bottom right), the front one
         * recessed and drawn first when selected */
        LONG q3 = ((LONG)gy1 - (LONG)gy0 + 1) / 3, q5 = ((LONG)w - 6) / 5;
        WORD q5w = (WORD)q5;                                 /* (44) */
        UWORD ty = (UWORD)(gy1 - q3);                        /* (46) */
        UWORD by = (UWORD)(gy0 + q3);                        /* (48) */
        UWORD lx = (UWORD)(x0 + q5 + 1);                     /* (42) */
        UWORD rx = (UWORD)(x1 - q5 - 1);                     /* (40) */
        if (sel) {
            if (!inact && (DB(d, 0) & 1)) {
                SetAPen(rp, glyph);
                pv_rect(rp, (LONG)lx + q5w + 2, by, (LONG)rx - 1, gy1, clip, cx, cy);
            }
            pv_cbevel(rp, (LONG)lx + q5w + 1, by, rx, gy1, shadow, shine, cx, cy, 4);
            SetAPen(rp, DP(d, q[0]));
            pv_rect(rp, lx, gy0, (LONG)rx - q5w - 1, ty, clip, cx, cy);
            pv_cbevel(rp, lx, gy0, (LONG)rx - q5w - 1, ty, shine, shadow, cx, cy, 4);
        } else {
            if (!inact && (DB(d, 0) & 1)) {
                SetAPen(rp, glyph);
                pv_rect(rp, (LONG)lx + 1, gy0, (LONG)rx - q5w - 2, ty, clip, cx, cy);
            }
            pv_cbevel(rp, lx, gy0, (LONG)rx - q5w - 1, ty, shadow, shine, cx, cy, 4);
            SetAPen(rp, DP(d, q[0]));
            pv_rect(rp, (LONG)lx + q5w + 1, by, rx, gy1, clip, cx, cy);
            pv_cbevel(rp, (LONG)lx + q5w + 1, by, rx, gy1, shine, shadow, cx, cy, 4);
        }
    } else if (k == 0x69) {
        /* 0x17784: size, a triangle (bottom right) outlined; the Old XEN look (vpflags bit 0) swaps the
         * pens and leaves the fill out */
        LONG xx = x0, yy = y0, pix;
        UWORD ww = w, hh = h, xa, xb, ya, yb;                /* (46) (40) (44) (42) */
        ULONG old;                                           /* (48) */
        if (ww > hh && (LONG)ww - (LONG)hh <= 2) { xx = x0 + ww - hh; ww = hh; }
        else if (hh > ww && (LONG)hh - (LONG)ww <= 2) { yy = y0 + hh - ww; hh = ww; }
        pix = ww == 18 && hh == 10;
        old = pv_vpflags & 1;
        xa = (UWORD)(xx + (ww >= 12) + (ww >= 18) + 2);
        xb = (UWORD)(x1 - (ww >= 12) - 2);
        ya = (UWORD)(yy + (hh >= 12) + (hh >= 18) + 2);
        yb = (UWORD)(y1 - (hh >= 12) - 2);
        if (!old && !inact && (DB(d, 0) & 1)) {
            SetAPen(rp, glyph);
            AreaMove(rp, xa, yb);
            AreaDraw(rp, xb, ya);
            AreaDraw(rp, xb, yb);
            AreaEnd(rp);
            WaitBlit();
        }
        SetAPen(rp, old ? shadow : shine);
        pv_hline(rp, xa, yb, xb, clip, cx, cy);
        pv_vline(rp, xb, ya, yb, clip, cx, cy);
        SetAPen(rp, old ? shine : shadow);
        Move(rp, xa, (LONG)yb - 1);
        Draw(rp, (LONG)xb - pix - 1, ya);
        if (pix) WritePixel(rp, (LONG)xb - 1, ya);
    }
}

/* 0x14240: the cycle style glyphs: the 0x12d/0x12e mark (a recessed round box), the 0xca cycle glyph
 * (two bevels at the right) and filled arrows (2..5), drawn twice with flag 4; the others draw nothing */
static void pv_style_07D9(ULONG k, ULONG st, struct RastPort *rp, const UBYTE *fe, LONG x0, LONG y0,
                          LONG x1, LONG y1, ULONG fl, struct DrawInfo *dri, const u8 *d)
{
    LONG dis = st == 2 || st == 8;                           /* (36) */
    UWORD w, h;                                              /* (40) (38) */
    ULONG shine, shadow, glyph, m;                           /* (92) (42) D7 */
    const UBYTE *q;

    if (!rp || !dri || !d) return;
    w = (UWORD)(x1 - x0 + 1);
    h = (UWORD)(y1 - y0 + 1);
    q = pv_quad(k, st, fe, d, (fl & 8) ? 1 : 0);
    if (rp->BitMap->Depth > 1 || (fl & 0x10)) {
        glyph = DP(d, q[3]);
        shine = DP(d, q[1]);
        shadow = DP(d, q[2]);
    } else
        glyph = shine = shadow = DP(d, q[0]) == 0;
    if (!k) return;
    m = (fl & 1) ? 7 : 9;
    if (w < m || h < m) return;

    if (k == 0x12d || k == 0x12e) {
        /* 0x1437a: a recessed rounded box at the centre, its inner corner pixels set */
        LONG b = (fl & 2) ? 1 : 0;
        LONG ax = x0 + (w >> 1) + b, ay = y0 + (h >> 1) + b;                    /* D6 D5 */
        LONG ex = x0 + (w >> 1) + (w % 2) + b, ey = y0 + (h >> 1) + (h % 2) + b; /* D3 D4 */
        pv_rbevel(rp, ax - 2, ay - 2, ex + 1, ey + 1, shadow, shine, 0);
        SetAPen(rp, shadow);
        WritePixel(rp, ax - 1, ay - 1);
        SetAPen(rp, shine);
        WritePixel(rp, ex, ey);
    } else if (k == 0xca) {
        /* 0x14460: two bevels at the right, the second's shadow side in pen slot 4 unless D+3 bit 5 is
         * set or (state selected and D+1 bit 3 clear) */
        LONG yy;
        ULONG pb = shadow;
        if (w < 14 || h < 6) return;
        yy = y0 + ((LONG)h - 5) / 2;
        pv_bevel(rp, x1 - 12, yy, x1 - 8, yy + 4, shine, shadow, 4);
        if (!(DB(d, 3) & 0x20) && (st != 1 || (DB(d, 1) & 8))) pb = DW(d, 16);
        pv_bevel(rp, x1 - 12, yy, x1 - 7, yy + 5, shine, pb, 4);
    } else if (k >= 2 && k <= 5) {
        /* 0x1450e: a filled triangle; flag 4 draws a second one inside in the shine pen (selected
         * disabled with D+203 bit 0: shine first, offset by one, then the glyph pen) */
        ULONG dir = k - 2, f = fl, pen = glyph, alt = shine;  /* D7 D4 */
        WORD dx = 0, dy = 0;                                  /* (82) (80) */
        UWORD xa, xb, ya, yb, off;                            /* (90) (88) (86) (84) */
        LONG sw;
        off = (UWORD)(w > 19 ? (w >> 2) + 1 : (!(f & 1) && w > 8) + (w > 14) + (w > 10) + (w > 6) + 1);
        xa = (UWORD)(x0 + off);
        xb = (UWORD)(2 * x0 + w - (LONG)xa - 1);
        off = (UWORD)(h > 19 ? (h >> 2) + 1 : (!(f & 1) && h > 8) + (h > 14) + (h > 10) + (h > 6) + 1);
        ya = (UWORD)(y0 + off);
        yb = (UWORD)(2 * y0 + h - (LONG)ya - 1);
        if (f & 2) {
            dx = dir == 2 ? -1 : dir == 3 ? 1 : 0;
            dy = dir == 0 ? -1 : dir == 1 ? 1 : 0;
        }
        sw = dis && (f & 8) && (DB(d, 203) & 1);
        if (sw) {
            xa++; xb++; ya++; yb++;
            pen = shine; alt = glyph;
            f |= 4;
        }
        for (;;) {
            pv_tri(rp, (LONG)xa + dx, (LONG)ya + dy, (LONG)xb + dx, (LONG)yb + dy, pen, dir);
            if (!(f & 4) || w < 10 || h < 10) break;
            yb--; f &= ~4UL; xb--;
            if (sw) { xa--; ya--; }
            else { xa++; ya++; }
            pen = alt;
        }
    }
}


/* ---- image style functions: 0x14726 (scroller knob/arrows), 0x14de6 "Flat", 0x1591e "Future" ---- */

/* 0x14726: the scroller-style image: grip lines of the knob (0x12d/0x12e, 0xca) and the chevron
 * arrows (2..5) drawn as lines of the shadow and shine pens */
static void pv_style_07F6(ULONG k, ULONG st, struct RastPort *rp, const UBYTE *fe, LONG x0, LONG y0,
                          LONG x1, LONG y1, ULONG fl, struct DrawInfo *dri, const u8 *d)
{
    UWORD w = (UWORD)(x1 - x0 + 1), h = (UWORD)(y1 - y0 + 1);
    const UBYTE *q;
    ULONG pa, pb, mn;
    LONG clip;
    if (!rp || !dri || !d) return;
    clip = w < 5 || h < 15;                               /* 0x14788: clipped RectFill for small images */
    q = pv_quad(k, st, fe, d, (fl & 8) ? 1 : 0);
    if (rp->BitMap->Depth > 1 || (fl & 0x10)) {
        pa = DP(d, q[1]);                                 /* (88) shine */
        pb = DP(d, q[2]);                                 /* (124) shadow */
    } else pa = pb = DP(d, q[0]) == 0;
    if (!k) return;
    mn = (fl & 1) ? 7 : 9;
    if (w < mn || h < mn) return;
    if (k == 0xca && w >= 22) { x0++; k = 0x12e; w = 20; }   /* 0x14860 */
    mn += 2;
    if ((k == 0x12d || k == 0x12e) && w >= mn && h >= mn) {
        /* 0x148c0: three grip lines (shadow, then shine one pixel right/down) */
        UWORD sel = (fl & 2) ? 1 : 0, kk = (UWORD)(k - 0x12d), i;
        UWORD half = (UWORD)((kk ? h : w) >> 1);
        UWORD e = (UWORD)((kk ? w : h) + sel - 4), s3 = (UWORD)(sel + 3);
        for (i = 0; i < 7; i += 3) {
            UWORD m = (UWORD)(i + half + sel - 4);
            UWORD ax0 = m, ay0 = s3, ax1 = m, ay1 = e;
            if (kk) { ax0 = s3; ay1 = m; ay0 = m; ax1 = e; }
            SetAPen(rp, pb);
            pv_rect(rp, x0 + ax0, y0 + ay0, x0 + ax1, y0 + ay1, clip, 0x7fff, 0x7fff);
            SetAPen(rp, pa);
            pv_rect(rp, x0 + ax0 + (kk == 0), y0 + ay0 + kk, x0 + ax1 + (kk == 0), y0 + ay1 + kk, clip, 0x7fff, 0x7fff);
        }
        return;
    }
    if (k < 2 || k > 5) return;
    {
        /* 0x14a22: the chevron, built for "up" and rotated by pv_rot (o = k - 2) */
        UWORD o = (UWORD)(k - 2), sel = (fl & 2) ? 1 : 0, A, B, s10, i;
        UWORD X0 = 0, Y0 = 0, X1 = 0, Y1 = 0, X0m, X1m, t;
        LONG ox, oy;
        A = o < 2 ? w : h;
        B = A == w ? h : w;
        s10 = B < 10;
        for (i = 0; i < 2; i++) {
            if (i == 0) {
                X0 = (UWORD)(4 + (A > 15) + (A > 23));
                Y0 = (UWORD)(B + s10 - sel - (B > 15) - (B > 23) - 5);
                X1 = (UWORD)((A >> 1) - 1);
                Y1 = (UWORD)((A & 1) - s10 - sel + (B > 15) + (B > 23) + 4);
            } else {
                X0 = (UWORD)(A - (A > 15) - (A > 23) - 6);
                Y0 = (UWORD)(B + s10 - sel - (B > 15) - (B > 23) - 5);
                X1 = (UWORD)(A >> 1);
                Y1 = (UWORD)((B >> 1) - sel + 1);
            }
            X0m = (UWORD)(A - X0 - 1);
            X1m = (UWORD)(A - X1 - 1);
            if (rp->Layer) {                              /* 0x14bc4: ends swapped when the rp has a layer */
                t = X0; X0 = X1; X1 = t;
                t = Y0; Y0 = Y1; Y1 = t;
                t = X0m; X0m = X1m; X1m = t;
            }
            SetAPen(rp, pb);
            pv_rot(X0, Y0, &ox, &oy, B, o);
            Move(rp, x0 + ox, y0 + oy);
            pv_rot(X1, Y1, &ox, &oy, B, o);
            Draw(rp, x0 + ox, y0 + oy);
            SetAPen(rp, pa);
            pv_rot(X0m, Y0, &ox, &oy, B, o);
            Move(rp, x0 + ox, y0 + oy);
            pv_rot(X1m, Y1, &ox, &oy, B, o);
            Draw(rp, x0 + ox, y0 + oy);
        }
        if (A & 1) {                                      /* 0x14d42: the tip pixel */
            SetAPen(rp, (o & 1) ? pa : pb);
            pv_rot(A >> 1, 4 - (LONG)s10 - (LONG)sel + (B > 15) + (B > 23), &ox, &oy, B, o);
            WritePixel(rp, x0 + ox, y0 + oy);
        }
    }
}

/* 0x14de6: the "Flat" style: filled arrows (2..5), close cross, zoom box, depth arrows, size triangle */
static void pv_style_0813(ULONG k, ULONG st, struct RastPort *rp, const UBYTE *fe, LONG x0, LONG y0,
                          LONG x1, LONG y1, ULONG fl, struct DrawInfo *dri, const u8 *d)
{
    UWORD act = st == 1 || st == 6, w = (UWORD)(x1 - x0 + 1), h = (UWORD)(y1 - y0 + 1), flat;
    ULONG cx, cy, pen, mn;
    const UBYTE *q;
    LONG clip;
    if (!rp || !dri || !d) return;
    clip = w < 5 || h < 15;
    cx = ((ULONG)(UWORD)x0 << 16) | (ULONG)x1;            /* 0x14e78: (70)/(66) packed limits */
    cy = ((ULONG)(UWORD)y0 << 16) | (ULONG)y1;
    flat = !(fl & 8) && (!fe || !FT_W(fe, 34));
    q = pv_quad(k, st, fe, d, (fl & 8) ? 1 : 0);
    pen = (rp->BitMap->Depth > 1 || (fl & 0x10)) ? DP(d, q[3]) : (DP(d, q[0]) == 0);
    if (!k) return;
    mn = (fl & 1) ? 7 : 9;
    if (w < mn || h < mn) return;
    if (k >= 2 && k <= 5) {
        /* 0x14f64: arrow, inset by ax/ay; flag 4 adds a second one, offset, in the shine pen */
        UWORD t12 = (UWORD)(2 * flat + 12), ax, ay;
        ULONG o = k - 2;
        LONG X0, Y0, X1, Y1;
        if (!rp->TmpRas || !rp->AreaInfo) return;
        if (w >= 15) ax = (UWORD)((w >> 2) + ((w & 3) == 3));
        else ax = (UWORD)((w == 9) + (w >= 8) + (w >= 10) + ((LONG)w >= (LONG)(WORD)t12) + ((LONG)w >= (LONG)(WORD)t12 + 2));
        if (h >= 15) ay = (UWORD)((h >> 2) + ((h & 3) == 3));
        else ay = (UWORD)((h == 9) + (h >= 8) + (h >= 10) + ((LONG)h >= (LONG)(WORD)t12) + ((LONG)h >= (LONG)(WORD)t12 + 2));
        X1 = x0 + w - (WORD)ax - 1;
        Y1 = y0 + h - (WORD)ay - 1;
        X0 = x0 + (WORD)ax;
        Y0 = y0 + (WORD)ay;
        if (fl & 2) {
            LONG dx = o == 2 ? -1 : o == 3, dy = o == 0 ? -1 : o == 1;
            X0 += dx; Y0 += dy; Y1 += dy; X1 += dx;
        }
        for (;;) {
            pv_arrow(rp, X0, Y0, X1, Y1, pen, o);
            if (!(fl & 4) || w < 10 || h < 10) return;
            fl &= ~4UL;
            X1 -= o != 2; X0 += o != 3; Y0 += o != 1; Y1 -= o != 0;
            pen = DP(d, q[1]);
        }
    }
    if (k == 101) {
        /* 0x151cc: close: a double clipped bevel in the glyph pen, then the diagonal(s) */
        UWORD ax = (UWORD)((w >> 2) + (w > 24)), ay = (UWORD)((h >> 2) + (h > 24));
        LONG X0 = x0 + (WORD)ax, Y0 = y0 + (WORD)ay, X1 = x1 - (WORD)ax, Y1 = y1 - (WORD)ay;
        pv_cbevel(rp, X0, Y0, X1, Y1, pen, pen, cx, cy, 0);
        if ((ULONG)(X0 + 4) < (ULONG)X1 && (ULONG)(Y0 + 4) < (ULONG)Y1)
            pv_cbevel(rp, X0 + 1, Y0 + 1, X1 - 1, Y1 - 1, pen, pen, cx, cy, 0);
        if ((LONG)w - 2 * (LONG)(WORD)ax > 6 && (LONG)h - 2 * (LONG)(WORD)ay > 6) {
            SetAPen(rp, DP(d, q[0]));
            Move(rp, X0, Y1 - 2); Draw(rp, X1 - 2, Y0);
            Move(rp, X0 + 2, Y1); Draw(rp, X1, Y0 + 2);
            if (act) {
                Move(rp, X1, Y1 - 2); Draw(rp, X0 + 2, Y0);
                Move(rp, X1 - 2, Y1); Draw(rp, X0, Y0 + 2);
            }
            SetAPen(rp, pen);
            Move(rp, X0, Y1 - 1); Draw(rp, X1 - 1, Y0);
            Move(rp, X0 + 1, Y1); Draw(rp, X1, Y0 + 1);
            if (act) {
                Move(rp, X1, Y1 - 1); Draw(rp, X0 + 1, Y0);
                Move(rp, X1 - 1, Y1); Draw(rp, X0, Y0 + 1);
            }
        }
        Move(rp, X0, Y1); Draw(rp, X1, Y0);
        if (act) { Move(rp, X1, Y1); Draw(rp, X0, Y0); }
        return;
    }
    if (k == 102) {
        /* 0x1541c: zoom: a box; when not active, an L of the fill pen inside */
        UWORD zy = (UWORD)((h >> 2) + (h > 4 && h != 16) - (h < 13)), zx;
        LONG xm, ym, a, b;
        if (w <= 5 || h <= 5) return;
        SetAPen(rp, pen);
        zx = (UWORD)((w >> 2) + (w != 16) - (w < 13));
        pv_rect(rp, x0 + (WORD)zx, y0 + (WORD)zy, x1 - (WORD)zx, y1 - (WORD)zy, clip, cx, cy);
        if (act) return;
        SetAPen(rp, DP(d, q[0]));
        ym = y0 + (h >> 1);
        xm = x0 + (w >> 1);
        a = w <= 7 ? 0 : ((LONG)w + 2) / 10 - 1;          /* utility SDivMod32 */
        b = h <= 7 ? 0 : ((LONG)h + 2) / 10 - 1;
        pv_rect(rp, x0 + (WORD)zx, ym, xm + a, ym + b, clip, cx, cy);
        pv_rect(rp, xm, y0 + (WORD)zy, xm + a, ym + b, clip, cx, cy);
        return;
    }
    if (k == 103 || k == 104) {
        /* 0x155f0: depth: an up arrow and a down arrow */
        LONG mid = w >= 12 && w <= 14, h4 = h >> 2, h13 = h < 13;
        if (k == 104 && pen == DP(d, q[0])) pen = DW(d, 6 + 2 * q[0]);   /* 0x155f6: the word before */
        pv_arrow(rp, x0 + w / 6 - 2 * mid, y0 + h4 - h13 - act, x0 + ((LONG)w - 1) / 2 - mid,
                 y1 - h4 + h13 - act, pen, 0);
        pv_arrow(rp, x0 + (w >> 1) - mid, y0 + h4 - h13 + act, x1 - w / 6, y1 - h4 + h13 + act, pen, 1);
        return;
    }
    if (k == 105) {
        /* 0x1576e: size: a filled triangle and two diagonal lines of the fill pen */
        LONG w12 = w >= 12, h12 = h >= 12, dx, dy, X0, Y0, bx2, by2, XE, YE, xa, ya, xb, yb;
        dx = (w > h && (LONG)w - (LONG)h <= 2) ? (LONG)w - (LONG)h : 0;
        X0 = x0 + dx;
        dy = (h > w && (LONG)h - (LONG)w <= 2) ? (LONG)h - (LONG)w : 0;
        Y0 = y0 + dy;
        bx2 = ((ULONG)(x1 - X0) > 15) * 2;
        by2 = ((ULONG)(y1 - Y0) > 15) * 2;
        XE = x1 - (w >= 14);
        YE = y1 - (h >= 14);
        SetAPen(rp, pen);
        ya = YE - h12 - 2;
        AreaMove(rp, X0 + bx2 + w12 - (w == 14) + 2, ya);
        xa = XE - w12 - 2;
        AreaDraw(rp, xa, ya);
        AreaDraw(rp, xa, Y0 + by2 + h12 - (h == 14) + 2);
        AreaEnd(rp);
        SetAPen(rp, DP(d, q[0]));
        xb = X0 + bx2 + (LONG)((ULONG)(XE - X0 - bx2 - 3) >> 1);
        yb = Y0 + by2 + (LONG)((ULONG)(YE - Y0 - by2 - 3) >> 1);
        Move(rp, xb + 2, ya); Draw(rp, xa, yb + 2);
        Move(rp, xb + 1, ya); Draw(rp, xa, yb + 1);
    }
}

/* 0x1591e: the "Future" style: knob grips as triangle pairs (0x12d/0x12e), the 0xca double arrow,
 * filled arrows (2..5), close box, zoom box, depth box with diagonals, size corner */
static void pv_style_0843(ULONG k, ULONG st, struct RastPort *rp, const UBYTE *fe, LONG x0, LONG y0,
                          LONG x1, LONG y1, ULONG fl, struct DrawInfo *dri, const u8 *d)
{
    UWORD inact = st == 5 || st == 6, act = st == 1 || st == 6, dis = st == 2 || st == 7 || st == 8;
    UWORD w = (UWORD)(x1 - x0 + 1), h = (UWORD)(y1 - y0 + 1), flat;
    ULONG cx, cy, P1, P2, P3, mn;
    const UBYTE *q;
    LONG clip;
    if (!rp || !dri || !d) return;
    clip = w < 5 || h < 15;
    cx = ((ULONG)(UWORD)x0 << 16) | (ULONG)x1;
    cy = ((ULONG)(UWORD)y0 << 16) | (ULONG)y1;
    flat = !(fl & 8) && (!fe || !FT_W(fe, 34));
    q = pv_quad(k, st, fe, d, (fl & 8) ? 1 : 0);
    if (rp->BitMap->Depth > 1 || (fl & 0x10)) {
        P3 = DP(d, q[3]);                                 /* (112) glyph */
        P1 = DP(d, q[1]);                                 /* (120) shine */
        P2 = DP(d, q[2]);                                 /* (116) shadow */
    } else P1 = P2 = P3 = DP(d, q[0]) == 0;
    if (!k) return;
    mn = (fl & 1) ? 6 : 8;
    if (w < mn || h < mn) return;

    if (k == 0x12d || k == 0x12e) {
        /* 0x15b06: two triangles back to back (up/down or left/right) */
        LONG sel = (fl & 2) ? 1 : 0;
        mn = (fl & 1) ? 12 : 14;
        if (k == 0x12e) {
            LONG X0, X1, dy;
            if (h < mn) return;
            X0 = x0 + ((LONG)w - 5) / 2 + sel;
            X1 = x0 + w - ((LONG)w - 5) / 2 + sel - 1;
            dy = ((LONG)h - 8) / 2;
            pv_tri(rp, X0, y0 + dy + sel, X1, y0 + h / 2 + sel - 2, P3, 0);
            pv_tri(rp, X0, y0 + h / 2 + sel + 1, X1, y0 + h - dy - (h & 1) + sel - 1, P3, 1);
        } else {
            LONG dx, Y0, Y1;
            if (w < mn) return;
            dx = ((LONG)w - 8) / 2;
            Y0 = y0 + ((LONG)h - 5) / 2 + sel;
            Y1 = y0 + h - ((LONG)h - 5) / 2 + sel - 1;
            pv_tri(rp, x0 + dx + sel, Y0, x0 + w / 2 + sel - 2, Y1, P3, 2);
            pv_tri(rp, x0 + w / 2 + sel + 1, Y0, x0 + w - dx - (w & 1) + sel - 1, Y1, P3, 3);
        }
        return;
    }

    if (k == 0xca) {
        /* 0x15ce8: a right triangle of gh x gh with an inner triangle and a foot; disabled with
         * D+203 bit 0: drawn twice, first one pixel down-right in the shine pen */
        LONG gh, ox, oy, X, Y, n, dd, e;
        UBYTE q0s;
        gh = (WORD)(h >= 20 ? 12 : h - 2 * ((h > 15) + (h > 13) + (h > 11) + (h > 9)));
        if (w < 22 || h < 10) return;
        q0s = q[0];
        dd = dis && (DB(d, 203) & 1);
        n = dd ? 2 : 1;
        if (n == 2) {
            x0++;
            if (h > 13) y0++;
            P3 = DP(d, q[1]);
        }
        ox = (22 - gh) / 2;
        oy = ((LONG)h - gh) / 2;
        for (; n; n--) {
            X = x0 + ox;
            Y = y0 + oy;
            pv_tri(rp, X, Y, X + gh - 1, Y + gh - 1, P3, 3);
            if (h >= 13) {
                if (dd && n == 1) pv_tri(rp, X + 2, Y + 3, X + gh - 5, Y + gh - 4, DP(d, q[1]), 3);
                e = dd && n == 1;
                pv_tri(rp, X + e + 2, Y + e + 3, X + gh - 5, Y + gh - 4, DP(d, q0s), 3);
            }
            SetAPen(rp, DP(d, q0s));
            pv_rect(rp, X, Y + gh - 3, X + 1, Y + gh - 3, clip, cx, cy);
            if (dd && n == 1) SetAPen(rp, DP(d, q[1]));
            WritePixel(rp, X + 1, Y + gh - 4);
            if (n == 2) {
                x0--;
                if (h > 13) y0--;
                P3 = DP(d, q[3]);
            }
        }
        return;
    }

    if (k >= 2 && k <= 5) {
        /* 0x15fa2: arrow as Flat; disabled + flag 8 + D+203 bit 0: shine copy first, offset +1 */
        UWORD t12 = (UWORD)(2 * flat + 12), ax, ay;
        ULONG o = k - 2, t;
        LONG X0, Y0, dd2;
        if (!rp->TmpRas || !rp->AreaInfo) return;
        if (w >= 15) ax = (UWORD)((w >> 2) + ((w & 3) == 3));
        else ax = (UWORD)((w == 9) + (w >= 8) + (w >= 10) + ((LONG)w >= (LONG)(WORD)t12) + ((LONG)w >= (LONG)(WORD)t12 + 2));
        if (h >= 15) ay = (UWORD)((h >> 2) + ((h & 3) == 3));
        else ay = (UWORD)((h == 9) + (h >= 8) + (h >= 10) + ((LONG)h >= (LONG)(WORD)t12) + ((LONG)h >= (LONG)(WORD)t12 + 2));
        x1 -= (WORD)ax;
        y1 -= (WORD)ay;
        Y0 = y0 + (WORD)ay;
        X0 = x0 + (WORD)ax;
        if (fl & 2) {
            LONG dx = o == 2 ? -1 : o == 3, dy = o == 0 ? -1 : o == 1;
            X0 += dx; x1 += dx; Y0 += dy; y1 += dy;
        }
        dd2 = dis && (fl & 8) && (DB(d, 203) & 1);
        if (dd2) {
            x1++; y1++; Y0++; X0++;
            fl |= 4;
            t = P3; P3 = P1; P1 = t;
        }
        for (;;) {
            pv_arrow(rp, X0, Y0, x1, y1, P3, o);
            if (!(fl & 4) || w < 10 || h < 10) return;
            fl &= ~4UL;
            if (dd2) { x1--; X0--; Y0--; y1--; }
            else { X0 += o != 3; x1 -= o != 2; Y0 += o != 1; y1 -= o != 0; }
            P3 = P1;
        }
    }

    if (k == 101) {
        /* 0x16224: close: a double clipped bevel in the glyph pen */
        UWORD ax, ay;
        LONG X0, Y0, X1, Y1;
        ax = (UWORD)(w / 3 - (w % 3 == 0 && w > 9) + (act && (w > 9 || w == 8)));
        ay = (UWORD)(h / 3 - (h % 3 == 0 && h > 9) + (act && (h > 9 || h == 8)));
        X0 = x0 + (WORD)ax; Y0 = y0 + (WORD)ay; X1 = x1 - (WORD)ax; Y1 = y1 - (WORD)ay;
        pv_cbevel(rp, X0, Y0, X1, Y1, P3, P3, cx, cy, 0);
        if ((ULONG)(X0 + 4) >= (ULONG)X1 || (ULONG)(Y0 + 4) >= (ULONG)Y1) return;
        pv_cbevel(rp, X0 + 1, Y0 + 1, X1 - 1, Y1 - 1, P3, P3, cx, cy, 0);
        return;
    }

    if (k == 102) {
        /* 0x16364: zoom: a filled box, the top-left quarter when not active, the whole inset box when active */
        UWORD zw, zh, zx, zy;
        LONG ex, ey;
        zw = w >= 11 ? (UWORD)((w >> 1) + ((w & 3) != 0 && (w & 3) != 3) + 2) : (UWORD)(w - 2 * (w > 7) - 2);
        zh = h >= 11 ? (UWORD)((h >> 1) + ((h & 3) != 0 && (h & 3) != 3) + 2) : (UWORD)(h - 2 * (h > 7) - 2);
        zx = (UWORD)(((LONG)w - (WORD)zw) / 2 + 1);
        zy = (UWORD)(((LONG)h - (WORD)zh) / 2 + 1);
        if (w <= 5 || h <= 5) return;
        SetAPen(rp, P3);
        ex = act ? x1 - (WORD)zx : x0 + (w >> 1);
        ey = act ? y1 - (WORD)zy : y0 + (h >> 1);
        pv_rect(rp, x0 + (WORD)zx, y0 + (WORD)zy, ex, ey, clip, cx, cy);
        return;
    }

    if (k == 103 || k == 104) {
        /* 0x164ac: depth: a filled box and a diagonal of three lines in the fill pen */
        UWORD dx, dy;
        ULONG pen = P3;
        LONG X0, Y0, X1, Y1;
        dx = (UWORD)(w / 3 - (w % 3 == 0 && w > 9) + (act && (w > 9 || w == 8)));
        dy = (UWORD)(h / 3 - (h % 3 == 0 && h > 9) + (act && (h > 9 || h == 8)));
        if (w == 10 && h == 9 && !(g32(d) & 3)) { dx--; dy--; }
        if (k == 104 && pen == DP(d, q[0])) pen = DW(d, 6 + 2 * q[0]);   /* 0x16592: the word before */
        SetAPen(rp, pen);
        X0 = x0 + (WORD)dx; Y0 = y0 + (WORD)dy; X1 = x1 - (WORD)dx; Y1 = y1 - (WORD)dy;
        pv_rect(rp, X0, Y0, X1, Y1, clip, cx, cy);
        SetAPen(rp, DP(d, q[0]));
        Move(rp, X0, Y1); Draw(rp, X1, Y0);
        Move(rp, X1 - 1, Y0); Draw(rp, X0, Y1 - 1);
        Move(rp, X0 + 1, Y1); Draw(rp, X1, Y0 + 1);
        return;
    }

    if (k == 105) {
        /* 0x16668: size: optional filled triangle (D+0 bit 0, not inactive), shine corner, shadow diagonal */
        UWORD XL, XR, YT, YB;
        LONG big;
        if (w > h && (LONG)w - (LONG)h <= 2) { x0 += (LONG)w - (LONG)h; w = h; }
        else if (h > w && (LONG)h - (LONG)w <= 2) { y0 += (LONG)h - (LONG)w; h = w; }
        big = w == 18 && h == 10;
        XL = (UWORD)(x0 + (w >= 12) + (w >= 18) + 2);
        XR = (UWORD)(x1 - (w >= 12) - 2);
        YT = (UWORD)(y0 + (h >= 12) + (h >= 18) + 2);
        YB = (UWORD)(y1 - (h >= 12) - 2);
        if (!inact && (DB(d, 0) & 1)) {
            SetAPen(rp, P3);
            AreaMove(rp, XL, YB);
            AreaDraw(rp, XR, YT);
            AreaDraw(rp, XR, YB);
            AreaEnd(rp);
            WaitBlit();
        }
        SetAPen(rp, P1);
        pv_hline(rp, XL, YB, XR, clip, cx, cy);
        pv_vline(rp, XR, YT, YB, clip, cx, cy);
        SetAPen(rp, P2);
        Move(rp, XL, (LONG)YB - 1);
        Draw(rp, (LONG)XR - big - 1, YT);
        if (big) WritePixel(rp, (LONG)XR - 1, YT);
    }
}


/* ---- the preview: one sample window (0x6f46) and its small callees ---- */

#define RECW(o) ((ULONG)g16(pv_rec + (o)))          /* a word of the record (ctx+244) */
#define RECB(o) ((ULONG)pv_rec[o])

/* 0xf93e (LAB_04BC): the catalog string of an id, the built-in table (ctx+0) as default, from the catalog
 * (ctx+4) when locale.library is open: this is pv_str(id) */

/* 0x19140 (LAB_09D1): strlen */
static LONG pv_strlen(const char *s)
{
    const char *p = s;
    while (*p++) ;
    return (LONG)(p - 1 - s);
}

/* 0x6f46 (LAB_0235): sample window w (0 inactive, 1 active) of the preview: background, borders, bevels,
 * title bar gadgets, size gadget and arrows, scroller frames, the title text (in trp) and the knob marks */
static void pv_window(ULONG w, PvDraw *dr, const u8 *d, struct RastPort *trp)
{
    struct RastPort *rp = pv_rp;
    ULONG th = trp->TxHeight;
    ULONG titleh = th + DB(d, 158) + 1;                       /* D6, (120) */
    ULONG bl = DB(d, 154);                                     /* (84): left border */
    ULONG r158 = RECW(158), r160 = RECW(160), r162, r164;      /* (108), (100) */
    ULONG cw4026 = (UWORD)CW(4026);                            /* (128) */
    LONG x0 = CW(2256 + 8 * w), y0 = CW(2258 + 8 * w);         /* ctx+0x8d0 + 8 w */
    LONG x1 = CW(2260 + 8 * w), y1 = CW(2262 + 8 * w);
    LONG ytop = y0 + (LONG)titleh;                             /* (104) */
    LONG xr = x1 - (LONG)r158, yb = y1 - (LONG)r160;           /* (44), (92) */
    ULONG cx, cy, p172, p168, closew, zoomw, depthw, tw, m3, a, b, a2, b2;
    LONG e22, e26, xs, xe, yu, xl;
    const UBYTE *e;
    int bm;

    SetAPen(rp, DP(d, w ? 5 : 29));
    RectFill(rp, x0, y0, x1, y1);
    SetAPen(rp, DW(d, 22));
    RectFill(rp, x0 + (LONG)bl, ytop, xr, yb);
    p172 = DP(d, w ? 24 : 31);
    p168 = DP(d, w ? 28 : 32);
    cx = ((ULONG)(x0 & 0xffff) << 16) | (ULONG)x1;             /* 0x708e: OR of the whole long x1 */
    cy = ((ULONG)(y0 & 0xffff) << 16) | (ULONG)y1;
    pv_cbevel(rp, x0, y0, x1, y1, p172, p168, cx, cy, 0);
    pv_cbevel(rp, x0 + (LONG)bl - 1, ytop - 1, xr + 1, yb + 1, p168, p172, cx, cy, 0);
    if (rp->BitMap->Depth == 1)                                /* 0x712e: one plane: both pens 1 / 0 */
        p172 = p168 = w == 0 ? 1 : 0;

    bm = (DB(d, 1) & 0x20) != 0;                               /* D4: gadget sizes from the frame entry */
    e = pv_ftab + 58 * DB(d, 159);                             /* (13380) = 0x32dec, index not checked */
    e22 = (LONG)(FT_W(e, 22) << 16 | FT_W(e, 24));
    e26 = (WORD)FT_W(e, 26);
    dr->state = w ? 0 : 5;

    closew = bm ? (ULONG)(e22 + (LONG)titleh - 2 * (LONG)pv_sizeclass(titleh, FT_W(e, 20))) : (ULONG)(LONG)CW(2036);
    if (closew < 13) closew = 13;                              /* unsigned (BCC) */
    pv_sysimg(3, dr, d, x0, y0, x0 + (LONG)closew - 1, ytop - 1, 0);
    zoomw = bm ? (ULONG)(e22 + (LONG)titleh - 2 * (LONG)pv_sizeclass(titleh, FT_W(e, 20))) : (ULONG)(LONG)CW(2020);
    if (zoomw < 13) zoomw = 13;
    depthw = bm ? (ULONG)(e22 + (LONG)titleh - 2 * (LONG)pv_sizeclass(titleh, FT_W(e, 20))) : (ULONG)(LONG)CW(2012);
    if (depthw < 13) depthw = 13;
    pv_sysimg(1, dr, d, x1 - (LONG)depthw - (LONG)zoomw + 2, y0, x1 - (LONG)depthw + 1, ytop - 1, 0);
    pv_sysimg(0, dr, d, x1 - (LONG)depthw + 1, y0, x1, ytop - 1, 0);

    /* 0x72b0: size gadget, down, up, left and right arrows (the record re-read from ctx+244) */
    r158 = RECW(158); r160 = RECW(160);
    pv_sysimg(2, dr, d, x1 - (LONG)r158 + 1, y1 - (LONG)r160 + 1, x1, y1, 0);
    r164 = RECW(164); r158 = RECW(158); r162 = RECW(162);
    pv_sysimg(13, dr, d, x1 - (LONG)r158 + 1, yb - (LONG)r164 + 1, x1, yb, 0);
    yu = yb - 2 * (LONG)r164;                                  /* (40): above the up arrow */
    pv_sysimg(11, dr, d, x1 - (LONG)r158 + 1, yu + 1, x1, yb - (LONG)r164, 0);
    xl = xr - 2 * (LONG)r162;                                  /* (44): left of the left arrow */
    pv_sysimg(10, dr, d, xl + 1, yb + 1, xr - (LONG)r162, y1, 0);
    pv_sysimg(12, dr, d, xr - (LONG)r162 + 1, yb + 1, xr, y1, 0);

    /* 0x73ac: scroller frames, r158/r160 as read at 0x6f66 */
    r158 = RECW(158); r160 = RECW(160);
    a = r158 > 11; b = r158 > 17;
    a2 = r160 > 11; b2 = r160 > 17;
    m3 = bl > 2 ? bl : 3;
    xs = xr + (LONG)a + (LONG)b;
    xe = x1 - (LONG)a - (LONG)b;
    if (RECB(15) & 0x40) {
        pv_cbevel(rp, xs + 2, ytop + e26, xe - 1, yu - 2, p168, p172, cx, cy, 4);
        pv_cbevel(rp, xs + 3, ytop + e26 + 1, xe - 2, yu - 3, p172, p168, cx, cy, 3);
        pv_cbevel(rp, x0 + (LONG)m3 - 1, yb + (LONG)a2 + (LONG)b2 + 2, xl - 2, y1 - (LONG)a2 - (LONG)b2 - 1, p168, p172, cx, cy, 4);
        pv_cbevel(rp, x0 + (LONG)m3, yb + (LONG)a2 + (LONG)b2 + 3, xl - 3, y1 - (LONG)a2 - (LONG)b2 - 2, p172, p168, cx, cy, 3);
    } else {
        pv_cbevel(rp, xs + 3, ytop + e26, xe - 2, yu - 2, p172, p168, cx, cy, 3);
        pv_cbevel(rp, x0 + (LONG)m3 - 1, yb + (LONG)a2 + (LONG)b2 + 3, xl - 2, y1 - (LONG)a2 - (LONG)b2 - 2, p172, p168, cx, cy, 3);
    }

    /* 0x75d2: the title, rec+166 = 1 centred between the gadgets, 2 centred in the bar, else at +10 */
    tw = (UWORD)CW(4028 + 2 * (w ? 20 : 21));                  /* ctx+0xfbc: CW(4068) active, CW(4070) inactive */
    if (RECB(166) == 1)
        Move(trp, x0 + (LONG)closew + (LONG)((ULONG)(x1 - x0 - (LONG)zoomw - (LONG)depthw - (LONG)closew - (LONG)tw + 1) >> 1),
             y0 + (LONG)((titleh - th) >> 1) + trp->TxBaseline);
    else if (RECB(166) == 2)
        Move(trp, x0 + (LONG)((ULONG)(x1 - x0 - (LONG)tw + 1) >> 1), y0 + (LONG)((titleh - th) >> 1) + trp->TxBaseline);
    else
        Move(trp, x0 + (LONG)closew + 10, y0 + (LONG)((titleh - th) >> 1) + trp->TxBaseline);
    SetABPenDrMd(trp, DP(d, w ? 6 : 34), DP(d, w ? 5 : 29), JAM2);
    SetSoftStyle(trp, (g32(d + 4) & 3) * 2, 6);                /* bold / italic of D+4 bits 0-1 */
    Text(trp, (STRPTR)pv_str(w ? 209 : 208), pv_strlen(pv_str(w ? 209 : 208)));
    SetSoftStyle(trp, 0, 6);

    /* 0x7756: knob marks of both scrollers (rec+15 bit 7) */
    if (RECB(15) & 0x80) {
        if (r160 > 13) {
            LONG xk = x0 + (LONG)((cw4026 - 2 * r162 - r158) >> 1);
            LONG yk = yb + (LONG)(r160 >> 1);
            pv_cbevel(rp, xk - 1, yk - 1, xk + 2, yk + (LONG)(r160 & 1) + 2, p168, p172, cx, cy, 4);
            if ((DB(d, 0) & 1) && w) {
                SetAPen(rp, DW(d, 68));
                RectFill(rp, xk, yk, xk + 1, yk + (LONG)(r160 & 1) + 1);
            }
        }
        if (r158 > 13) {
            LONG yt = ytop + e26;
            ULONG n = (ULONG)(yu - 2 - yt + 1);
            if (n > 9) {
                ULONG wd = (ULONG)(x1 - (xr + 1) + 1);
                LONG xk = xr + 1 + (LONG)(wd >> 1);
                LONG yk = yt + (LONG)(n >> 1);
                pv_cbevel(rp, xk - 2, yk - 2, xk + (LONG)(wd & 1) + 1, yk + 1, p168, p172, cx, cy, 4);
                if ((DB(d, 0) & 1) && w) {
                    SetAPen(rp, DW(d, 68));
                    RectFill(rp, xk - 1, yk - 1, xk + (LONG)(wd & 1), yk);
                }
            }
        }
    }
}


/* ---- the preview: the GadTools scroller sample (0x78be) and its image builder (0xebac-0xf8d0, 0x10bdc) ---- */
static void pv_style_089B(ULONG, ULONG, struct RastPort *, const UBYTE *, LONG, LONG, LONG, LONG, ULONG, struct DrawInfo *, const u8 *);
static void pv_style_0843(ULONG, ULONG, struct RastPort *, const UBYTE *, LONG, LONG, LONG, LONG, ULONG, struct DrawInfo *, const u8 *);
static void pv_style_07F6(ULONG, ULONG, struct RastPort *, const UBYTE *, LONG, LONG, LONG, LONG, ULONG, struct DrawInfo *, const u8 *);
static void pv_style_07D9(ULONG, ULONG, struct RastPort *, const UBYTE *, LONG, LONG, LONG, LONG, ULONG, struct DrawInfo *, const u8 *);

/* the private tags of the image builder (0xf6ca) */
#define PVT_ARG   0x80000008UL                /* the part's argument (arrow 2 left / 3 right; knob 0x12d/0x12e) */
#define PVT_SCR   0x8000000aUL                /* the screen (required) */
#define PVT_SEL   0x8000000bUL                /* selected (bool) */
#define PVT_ARG2  0x8000000cUL                /* the same field as PVT_ARG */
#define PVT_PENS  0x8000000dUL                /* the D block (else dri_Pens + 40 bytes) */

/* 0x10bdc: the image raster: AllocRaster(w, 2h) with bit 4 of pv_vpflags, else a cleared chip AllocVec of the
 * same size; h == 0 returns w (D0 left unchanged: never reached, the caller checks the size first) */
static PLANEPTR pv_rasalloc(ULONG w, ULONG h)
{
    if (!w) return NULL;
    if (!h) return (PLANEPTR)w;
    h += h;
    if (pv_vpflags & 0x10) return AllocRaster(w, h);
    return AllocVec(((w + 15) >> 3 & 0xfffe) * h, MEMF_CHIP | MEMF_CLEAR);
}

/* 0x10c32: frees what pv_rasalloc gave */
static void pv_rasfree(ULONG w, ULONG h, PLANEPTR p)
{
    if (!p) return;
    if (pv_vpflags & 0x10) FreeRaster(p, w, h + h);
    else FreeVec(p);
}

/* 0xebac: a RastPort + BitMap (AllocVec 100 / 40) over planes (depth planes of the image's raster).
 * On an allocation failure the original FreeVec()s the planes, which the caller frees again (see report) */
static struct RastPort *pv_tmprp_new(ULONG w, ULONG h, PLANEPTR planes, ULONG depth)
{
    ULONG total = ((w + 15) >> 4) * 2 * h * depth, ps, i;
    struct BitMap *bm;
    struct RastPort *rp;
    if (!total) return NULL;
    ps = total / depth;
    if (!planes) return NULL;
    if (!(bm = AllocVec(40, MEMF_CLEAR))) { FreeVec(planes); return NULL; }
    if (!(rp = AllocVec(100, MEMF_CLEAR))) { FreeVec(bm); FreeVec(planes); return NULL; }
    InitBitMap(bm, depth, w, h);
    for (i = 0; i < depth; i++) bm->Planes[i] = planes + i * ps;
    InitRastPort(rp);
    rp->BitMap = bm;
    return rp;
}

/* 0xec72: frees pv_tmprp_new's RastPort and BitMap (not the planes) */
static void pv_tmprp_free(struct RastPort *rp)
{
    if (!rp) return;
    FreeVec(rp->BitMap);
    FreeVec(rp);
}

/* 0xec94: whether the part gets the extra inner bevel lines: o1 the light one (top/left), o2 the dark one;
 * a = frame type, b = recessed, c = selected (the caller clears o1/o2) */
static void pv_sclhl(ULONG a, ULONG b, const u8 *d, UBYTE *o1, ULONG c, UBYTE *o2)
{
    ULONG f = g32(d);
    if (!a && !(d[2] & 0x10)) { *o2 = 0; *o1 = 0; return; }
    if ((d[0] & 0x20) && (d[1] & 0x10)) { *o2 = 1; *o1 = 1; return; }
    if ((f & (c ? 8 : 1)) && DP(d, b ? 7 : 22) != DP(d, c ? 23 : 21)) *o1 = 1;
    if ((f & (c ? 4 : 2)) && DP(d, c ? 21 : 23) != DP(d, b ? 7 : 22)) *o2 = 1;
}

/* 0xed4e: draws one scroller part into the image's RastPort (dr->rp, origin 0,0, w x h):
 * kind 0 the knob, 1 the container, 2 an arrow button; arg = PVT_ARG (byte) */
static void pv_sclpart(ULONG kind, LONG w, PvDraw *dr, const u8 *d, LONG h, ULONG arg)
{
    struct RastPort *rp = dr->rp;
    ULONG f = g32(d), sk, fl;
    UBYTE o1 = 0, o2 = 0, hl = 0, sel, b3, b17, si, sab;          /* (87) (86) (85) (46) (45) (44) (40) (41) */
    LONG d4, d5;
    PvStyleFn fn;
    PvArea *ar;

    sel = dr->state != 0;
    if ((d[137] & 0x20) || (d[137] & 0x80)) f |= 0x20000000;
    if (kind != 2 || !sel) dr->state = 0;
    if (sel && ((kind == 0 && d[176] == 1) || (kind == 2 && !(f & 0x80000)))) hl = 1;
    b3 = (d[172] == 2 || (f & 0x1000)) ? 1 : 0;
    b17 = ((b3 == 1 && (f & 0x2000)) || (b3 == 0 && (f & 0x4000))) ? 2 : 0;
    if (kind != 0 || d[172] != 0) {
        ULONG a = kind == 2 ? 1 : kind == 0 ? (ULONG)d[172] - 1 : d[178];
        ULONG b = kind == 2 ? 0 : kind == 0 ? d[173] : d[179];
        pv_sclhl(a, b, d, &o1, (kind == 0 && sel) ? d[177] : 0, &o2);
    }
    /* 0xee86: the background; 254 / 1 are raw pens of the image's own bitmap */
    SetAPen(rp, (kind == 0 && d[172] == 0) ? (sel ? 254 : 1) : DP(d, 7));
    RectFill(rp, 0, 0, w - 1, h - 1);
    if ((kind != 0 || d[172] != 0) && (kind != 1 || d[182] != 0) && w >= 2 && h >= 2) {
        ULONG type = kind == 2 ? 1 : kind == 1 ? d[178] : (ULONG)d[172] - 1;
        ULONG rec = kind == 2 ? 0 : kind == 1 ? d[179] : d[173];
        pv_drawframe(dr, d, 0, 0, w - 1, h - 1, type, rec, (kind == 0 && sel) ? d[177] : 0,
                     (kind == 0 && b17) ? 4 : 0);
        WaitBlit();
    }
    /* 0xef78: the selected knob */
    if (kind == 0 && sel && d[172] != 0) {
        switch (d[176]) {
        case 0: SetAPen(rp, DP(d, 3)); break;
        case 1: SetAPen(rp, DP(d, 5)); break;
        case 2: SetAPen(rp, DP(d, 22)); break;
        case 3: SetAPen(rp, DP(d, 7)); break;
        }
        if (d[175]) {                                            /* D32d90 = aaaa 5555 */
            rp->AreaPtrn = (UWORD *)pv_pat1;
            rp->AreaPtSz = 1;
            SetBPen(rp, DP(d, 7));
        }
        if ((LONG)o1 + o2 + 3 <= w && (LONG)o1 + o2 + 3 <= h)
            RectFill(rp, o1 + 1, o1 + 1, w - o2 - 2, h - o2 - 2);
        rp->AreaPtrn = NULL;
        rp->AreaPtSz = 0;
        if (hl) {
            SetAPen(rp, DP(d, d[177] ? 28 : 24));
            d4 = b17 != 0;
            d5 = b17 + d4 + 1;
            if (w > d5) RectFill(rp, b17, 0, w - d4 - 2, 0);
            if (h > d5) RectFill(rp, 0, b17, 0, h - d4 - 2);
            if (b17 && w > 1 && h > 1) RectFill(rp, 1, 1, 1, 1);
            if (o1) {
                if (w > 3 && h > 1) RectFill(rp, 1, 1, w - 3, 1);
                if (h > 3 && w > 1) RectFill(rp, 1, 1, 1, h - 3);
                if (b17 && w > 2 && h > 2) RectFill(rp, 2, 2, 2, 2);
            }
            SetAPen(rp, DP(d, d[177] ? 24 : 28));
            if (w > d5) RectFill(rp, d4 + 1, h - 1, w - b17 - 1, h - 1);
            if (h > d5) RectFill(rp, w - 1, d4 + 1, w - 1, h - b17 - 1);
            if (b17 && w > 1 && h > 1) {
                RectFill(rp, w - 2, h - 2, w - 2, h - 2);
                RectFill(rp, w - 2, 1, w - 2, 1);
                RectFill(rp, 1, h - 2, 1, h - 2);
            }
            if (o2) {
                if (w > 3 && h > 1) RectFill(rp, 2, h - 2, w - 2, h - 2);
                if (h > 3 && w > 1) RectFill(rp, w - 2, 2, w - 2, h - 2);
                if (b17 && w > 2 && h > 2) {
                    RectFill(rp, w - 3, h - 3, w - 3, h - 3);
                    RectFill(rp, w - 3, 2, w - 3, 2);
                    RectFill(rp, 2, h - 3, 2, h - 3);
                }
            }
            if (!b17 && w > 1 && h > 1) {
                SetAPen(rp, DP(d, 5));
                RectFill(rp, w - 1, 0, w - 1, 0);
                RectFill(rp, 0, h - 1, 0, h - 1);
                if (o1 || o2) {
                    RectFill(rp, w - 2, 1, w - 2, 1);
                    RectFill(rp, 1, h - 2, 1, h - 2);
                }
            }
        } else if (b17) {                                        /* 0xf2de: the rounded corners */
            ULONG pa = DP(d, ((b3 == 1 && (f & 0x10)) || (b3 == 0 && (f & 0x40))) ? 21 : 3);
            ULONG pb = DP(d, ((b3 == 1 && (f & 0x20)) || (b3 == 0 && (f & 0x80))) ? 23 : 4);
            if (w > 1 && h > 1) {
                SetAPen(rp, d[177] ? pb : pa);
                RectFill(rp, 1, 1, 1, 1);
                SetAPen(rp, d[177] ? pa : pb);
                RectFill(rp, w - 2, h - 2, w - 2, h - 2);
                RectFill(rp, w - 2, 1, w - 2, 1);
                RectFill(rp, 1, h - 2, 1, h - 2);
            }
            if (w > 2 && h > 2) {
                if (o1) {
                    SetAPen(rp, DP(d, d[177] ? 23 : 21));
                    RectFill(rp, 2, 2, 2, 2);
                }
                if (o2) {
                    SetAPen(rp, DP(d, d[177] ? 21 : 23));
                    RectFill(rp, w - 3, h - 3, w - 3, h - 3);
                    RectFill(rp, w - 3, 2, w - 3, 2);
                    RectFill(rp, 2, h - 3, 2, h - 3);
                }
            }
        }
    }
    /* 0xf436 */
    if (w < 2 || h < 2) {
        SetAPen(rp, DP(d, 4));
        RectFill(rp, 0, 0, w - 1, h - 1);
    }
    /* 0xf462: the glyph (knob grip / arrow) through the record's image style, frame entry NULL */
    if (kind != 1) {
        si = kind == 0 ? d[174] : kind == 2 ? d[184] : 0;
        sab = (sel && (kind == 2 || (kind == 0 && d[177]))) ? d[186] : 0;
        switch (si) {
        case 0: fn = pv_style_0903; break;
        case 1: case 2: fn = pv_style_089B; break;
        case 3: fn = pv_style_0843; break;
        case 4: fn = pv_style_07F6; break;
        case 5: fn = pv_style_07D9; break;
        default: fn = NULL;
        }
        fl = ((o1 || o2) ? 0 : 1) | (sab ? 2 : 0) | (si == 2 ? 4 : 0) | 8;
        sk = kind == 0 ? (arg ? 0x12e : 0x12d) : arg + 2;
        if ((ar = pv_area_on(rp, (ULONG)w, (ULONG)h))) {
            if (fn) fn(sk, sel, rp, NULL, 0, 0, w - 1, h - 1, fl, dr->dri, d);
            pv_area_off(rp, ar);
        }
    }
    /* 0xf5a8: the container's inner frame */
    if (kind == 1 && d[180] && w >= 5 && h >= 4 && d[182] != 0) {
        LONG fx = d[182], fy = d[182];
        if (w <= 12 && fx == 4) fx = 3;
        if (h <= 14 && fy == 4) fy = 3;
        if (h <= 12 && fy == 3) fy = 2;
        dr->rp = rp;
        dr->state = 0;
        pv_drawframe(dr, d, fx - 1, fy - 1, w - fx, h - fy, 0, 1, 1, 0);
        WaitBlit();
        if (fy == 2 && fx > 2) {
            SetAPen(rp, DP(d, d[179] ? 7 : 22));
            h -= 2;
            w -= 3;
            WritePixel(rp, 2, 1);
            WritePixel(rp, 2, h);
            WritePixel(rp, w, 1);
            WritePixel(rp, w, h);
        }
    }
}

/* 0xf6a8: renders the part into the image's planes (tags: PVT_*); needs PVT_SCR */
static void pv_imgrender(ULONG kind, ULONG w, PLANEPTR planes, struct TagItem *tags, ULONG h, ULONG depth)
{
    struct TagItem *ts = tags, *ti;
    struct Screen *scr = NULL;
    const u8 *pens = NULL;
    ULONG arg = 0, state = 0;
    struct DrawInfo *dri;
    struct RastPort *rp;
    PvDraw dr;

    while ((ti = NextTagItem(&ts))) {
        switch (ti->ti_Tag) {
        case PVT_ARG: arg = ti->ti_Data; break;
        case PVT_SCR: scr = (struct Screen *)ti->ti_Data; break;
        case PVT_SEL: if (ti->ti_Data) state = 1; break;
        case PVT_ARG2: arg = ti->ti_Data; break;
        case PVT_PENS: pens = (const u8 *)ti->ti_Data; break;
        }
    }
    if (!scr || !(dri = GetScreenDrawInfo(scr))) return;
    if ((dri->dri_Flags & 0x4000) || pens) {                     /* bit 6 of dri+20 */
        if ((rp = pv_tmprp_new(w, h, planes, depth))) {
            rp->Flags |= 0x0800;                                 /* bset #3,(32,rp) */
            rp->RP_User = (APTR)0x44250571;
            dr.method = 0x202;
            dr.rp = rp;
            dr.offset = 0;                                       /* left uninitialised by the original */
            dr.state = state;
            dr.dri = dri;
            pv_sclpart(kind, (LONG)w, &dr, pens ? pens : (const u8 *)dri->dri_Pens + 40, (LONG)h, (UBYTE)arg);
            pv_tmprp_free(rp);
        }
    }
    FreeScreenDrawInfo(scr, dri);
}

/* 0xf7da: frees a pv_imgalloc image */
static void pv_imgfree(struct Image *im)
{
    if (!im) return;
    pv_rasfree((ULONG)(LONG)im->Width, (ULONG)((LONG)im->Height * im->Depth), (PLANEPTR)im->ImageData);
    FreeVec(im);
}

/* 0xf806: a struct Image (AllocVec 28, cleared) w x h, depth <= 8, with the part rendered into it */
static struct Image *pv_imgalloc(ULONG kind, ULONG w, struct TagItem *tags, ULONG h, ULONG depth)
{
    struct Image *im;
    if (depth > 8) depth = 8;
    if (!(((w + 15) >> 4) * 2 * h * depth)) return NULL;
    if (!(im = AllocVec(28, MEMF_CLEAR))) return NULL;
    if (!(im->ImageData = (UWORD *)pv_rasalloc(w, (ULONG)((LONG)h * (LONG)depth)))) {
        FreeVec(im);
        return NULL;
    }
    im->Width = (WORD)w;
    im->Height = (WORD)h;
    im->Depth = (WORD)depth;
    im->PlanePick = (UBYTE)((1UL << depth) - 1);
    pv_imgrender(kind, w, (PLANEPTR)im->ImageData, tags, h, depth);
    return im;
}

/* 0xf8b6: the varargs stub of pv_imgalloc (kind, w, h, depth, tags...): here the tags as an array */
static struct Image *pv_newimage(ULONG kind, ULONG w, ULONG h, ULONG depth, struct TagItem *tags)
{
    return pv_imgalloc(kind, w, tags, h, depth);
}

/* 0x78be: one GadTools scroller sample at x, y, w x h on the off-screen RastPort (D+181..185):
 * the container, its fill, the knob (sel = knob selected), the left and right arrow buttons */
static void pv_scroller(ULONG sel, LONG x, const u8 *d, LONG y, LONG w, ULONG h)
{
    struct RastPort *rp = pv_rp;
    UWORD pat[2] = { 0xaaaa, 0x5555 };                           /* D32614 copied to the stack */
    LONG bev = d[182], bw, w2, ins, off;
    ULONG depth = pv_scr->RastPort.BitMap->Depth, t, kw;
    struct Image *im;

    bw = d[183] ? (LONG)h : h < 16 ? 10 : (LONG)h - 6;          /* the arrow button width */
    w2 = w - bw - bw;                                            /* (52) the container width */
    off = d[185] ? bw : 0;                                       /* both arrows on the right unless D+185 */
    ins = (h <= 14 && bev > 3) + (h <= 12 && bev > 2);
    {
        struct TagItem tg[] = { { PVT_SCR, 0 }, { PVT_PENS, 0 }, { TAG_DONE, 0 } };
        tg[0].ti_Data = (ULONG)pv_scr; tg[1].ti_Data = (ULONG)d;
        if ((im = pv_newimage(1, (ULONG)w2, h, depth, tg))) {
            DrawImage(rp, im, off + x, y);
            pv_imgfree(im);
        }
    }
    if (d[181]) {
        rp->AreaPtrn = pat;
        rp->AreaPtSz = 1;
        SetABPenDrMd(rp, DP(d, 4), DP(d, 7), JAM2);
    } else
        SetAPen(rp, DP(d, 7));
    RectFill(rp, x + bev + off, y + bev - ins, x + w2 - bev + off - 1, y + (LONG)h - bev + ins - 1);
    rp->AreaPtrn = NULL;
    rp->AreaPtSz = 0;
    SetDrMd(rp, JAM1);
    t = (ULONG)(w2 - bev - bev);                                 /* 0x7a56: unsigned UDivMod32 */
    kw = t - t / 3;
    if (kw & 1) kw--;
    {
        struct TagItem tg[] = { { PVT_SCR, 0 }, { PVT_PENS, 0 }, { PVT_ARG2, 0 }, { PVT_SEL, 0 }, { TAG_DONE, 0 } };
        tg[0].ti_Data = (ULONG)pv_scr; tg[1].ti_Data = (ULONG)d; tg[3].ti_Data = sel;
        if ((im = pv_newimage(0, kw, h - bev - bev + ins + ins, depth, tg))) {
            DrawImage(rp, im, off + x + bev, y + bev - ins);
            pv_imgfree(im);
        }
    }
    {
        struct TagItem tg[] = { { PVT_SCR, 0 }, { PVT_PENS, 0 }, { PVT_ARG, 2 }, { TAG_DONE, 0 } };
        tg[0].ti_Data = (ULONG)pv_scr; tg[1].ti_Data = (ULONG)d;
        if ((im = pv_newimage(2, (ULONG)bw, h, depth, tg))) {
            DrawImage(rp, im, (d[185] ? 0 : w2) + x, y);
            pv_imgfree(im);
        }
    }
    {
        struct TagItem tg[] = { { PVT_SCR, 0 }, { PVT_PENS, 0 }, { PVT_ARG, 3 }, { PVT_SEL, 0 }, { TAG_DONE, 0 } };
        tg[0].ti_Data = (ULONG)pv_scr; tg[1].ti_Data = (ULONG)d; tg[3].ti_Data = sel == 0;
        if ((im = pv_newimage(2, (ULONG)bw, h, depth, tg))) {
            DrawImage(rp, im, x + w2 + bw, y);
            pv_imgfree(im);
        }
    }
}


/* pv_render.c - the preview drawer LAB_0263 (0x7bf6..0x9716), mode 1 (full redraw into pv_rp) */
#include <intuition/imageclass.h>
#include <intuition/classusr.h>


static const UWORD pv_patg[] = { 0x8888, 0x2222 };   /* D32618 (A4+9752): the disabled-button ghost pattern */

/* 0x1fe2: (x, y, w, h) -> (x0, y0, x1, y1) in place */
static void pv_rect_xywh(WORD *r) { r[2] = (WORD)(r[2] + r[0] - 1); r[3] = (WORD)(r[3] + r[1] - 1); }

static void pv_text(struct RastPort *rp, int id)
{
    const char *s = pv_str(id);
    Text(rp, (STRPTR)s, strlen(s));
}

/* 0x7bf6 mode 1: redraws the whole preview into the off-screen pv_rp (the NOPREVIEW text, bit 6 of
 * ctx+4241, and the final blit to the window are done by the MUI class) */
static void pv_render(void)
{
    struct RastPort *rp = pv_rp, trp;
    struct DrawInfo *dri = pv_dri;
    struct TagItem tg[4];
    struct Image *img;
    PvDraw dr;
    u8 dc[224];
    const u8 *d = dc;
    const UBYTE *fe;
    PvArea *ar = NULL;
    PvStyleFn fn;
    LONG wf, ysz, bl, bar, tb, half, h, x, y, y1, t, x0a, x1a, x0b, x1b, xa, xb, ghost = 0, sel, i;
    ULONG w, off, fl, l80;
    UWORD sp9, sp10;
    const char *s;
    int k;

    if (!rp || !dri) return;
    wf = pv_wfont->tf_YSize;                                  /* (ctx+136)->ta_YSize */
    ysz = (pv_fl4241 & 0x20) ? pv_scr->Font->ta_YSize : wf;
    bl = rp->TxBaseline;
    tb = (LONG)pv_rec[172] + ysz + 1;                         /* window title bar height (D+158) */
    bar = (LONG)pv_rec[231] + ysz;                            /* screen title bar (D+217) */

    trp = *rp;                                                /* 0x9a3: 100-byte copy of the RastPort */
    memcpy(dc, pv_rec + 14, 224);
    for (i = 0; i < 64; i++) p16(dc + 8 + 2 * i, pv_pens[i]);
    p16(dc + 136, (UWORD)(pv_penfail[0] >> 16)); p16(dc + 138, (UWORD)pv_penfail[0]);
    p16(dc + 140, (UWORD)(pv_penfail[1] >> 16)); p16(dc + 142, (UWORD)pv_penfail[1]);
    dc[159] = pv_ctx3035;
    memset(dc + 160, 0, 8);                                   /* ctx+3036/3040 pointers: none in the port */
    if (pv_fl4241 & 0x20) SetFont(&trp, pv_scr->RastPort.Font);
    dr.method = 0; dr.rp = rp; dr.offset = 0; dr.state = 0; dr.dri = dri;   /* method/offset unset in the original */

    /* 0x7e3e: the rects */
    t = (LONG)CW(2164) - DB(d, 154) - DW(d, 144) - CW(2188);
    CW(2184) = (WORD)(CW(2160) + DB(d, 154) + t / 2);
    CW(2186) = (WORD)(CW(2162) + tb + (LONG)((ULONG)((LONG)CW(2166) - tb - (LONG)DW(d, 146) - CW(2190)) >> 1));
    t = (LONG)CW(2172) - DB(d, 154) - DW(d, 144) - CW(2196);
    CW(2192) = (WORD)(CW(2168) + DB(d, 154) + t / 2);
    CW(2194) = CW(2186);
    CW(2210) = (WORD)(CW(2202) + bar - 1);
    CW(2206) = (WORD)bar;
    CW(2178) = (WORD)(CW(2210) + CW(2214) + 4);
    CW(2182) = (WORD)(CW(2218) - CW(2178) - 4);
    CW(2158) = (WORD)(bar + 1);
    for (i = 0; i < 4; i++) {
        CW(2280 + 2 * i) = CW(2184 + 2 * i); CW(2288 + 2 * i) = CW(2192 + 2 * i);
        CW(2304 + 2 * i) = CW(2208 + 2 * i); CW(2296 + 2 * i) = CW(2200 + 2 * i);
        CW(2272 + 2 * i) = CW(2176 + 2 * i); CW(2248 + 2 * i) = CW(2152 + 2 * i);
    }
    pv_rect_xywh(&CW(2280)); pv_rect_xywh(&CW(2288)); pv_rect_xywh(&CW(2304));
    pv_rect_xywh(&CW(2296)); pv_rect_xywh(&CW(2272)); pv_rect_xywh(&CW(2248));
    l80 = (ULONG)(LONG)CW(2188);

    SetRast(rp, DP(d, 7));

    /* 0x8026: screen title bar */
    fe = pv_ftab + 58 * DB(d, 159);
    t = (pv_fl4239 & 2) ? tb : bar + 1;
    if (DB(d, 1) & 0x20)
        w = ((ULONG)FT_W(fe, 22) << 16 | FT_W(fe, 24)) + (ULONG)t - 2 * pv_sizeclass((ULONG)t, FT_W(fe, 20)) - 1;
    else w = (ULONG)(LONG)CW(2052);
    if (w < 12) w = 12;
    w++;
    SetAPen(rp, DP(d, 10));
    RectFill(rp, 6, 4, (LONG)(UWORD)CW(4022) - 7, bar + 3);
    /* 0x80c8: the bar logo of D+164 (SBarLogo), at most bar+1 - 1 high, centred, masked when it has a mask */
    if (pv_logo_bh && pv_logo_bm) {
        LONG lw = pv_logo_bh->bmh_Width, lh = pv_logo_bh->bmh_Height, ly;
        if (lh >= (WORD)(bar + 1)) lh = (WORD)bar;
        ly = (LONG)(WORD)(((LONG)(WORD)(bar + 1) - lh) >> 1) + 4;   /* asr */
        if (pv_logo_mask) BltMaskBitMapRastPort(pv_logo_bm, 0, 0, rp, 6, ly, lw, lh, 0xE0, pv_logo_mask->Planes[0]);
        else BltBitMapRastPort(pv_logo_bm, 0, 0, rp, 6, ly, lw, lh, 0xC0);
    }
    SetAPen(rp, DP(d, 11));
    RectFill(rp, 6, bar + 4, (LONG)(UWORD)CW(4022) - 7, bar + 4);
    if (DP(d, 10) != DP(d, 42) && (pv_ctx7340 <= 12 || DP(d, 42) != DP(d, 11))) {
        x = CW(2252);
        RectFill(rp, x, 4, x, bar + 4);
        SetAPen(rp, DP(d, 42));
        RectFill(rp, 6, 4, x, 4);
        RectFill(rp, 6, 4, 6, bar + 3);
    }
    half = (LONG)((ULONG)(bar - ysz + 1) >> 1);
    Move(&trp, (pv_logo_bh ? (LONG)pv_logo_bh->bmh_Width : 0) + 12, half + trp.TxBaseline + 4);
    SetABPenDrMd(&trp, DP(d, 9), DP(d, 10), JAM2);
    pv_text(&trp, 210);
    dr.state = 0;
    pv_sysimg(5, &dr, d, (LONG)(UWORD)CW(4022) - (LONG)w - 6, 4, (LONG)(UWORD)CW(4022) - 7, bar + 4, 0);

    /* 0x829c: the two sample windows */
    pv_window(0, &dr, d, &trp);
    pv_window(1, &dr, d, &trp);

    /* 0x82cc: the cycle gadget sample */
    x0a = CW(2272); y = CW(2274); x1a = CW(2276); y1 = CW(2278);
    SetAPen(rp, DP(d, 5));
    RectFill(rp, x0a, y, x1a, y1);
    SetAPen(rp, DP(d, 7));
    RectFill(rp, x0a + DB(d, 154), y + DB(d, 156), x1a - DB(d, 155), y1 - DB(d, 157));
    pv_cbevel(rp, x0a, y, x1a, y1, DP(d, 24), DP(d, 28), 0x7fff, 0x7fff, 0);
    pv_cbevel(rp, x0a + DB(d, 154) - 1, y + DB(d, 156) - 1, x1a - DB(d, 155) + 1, y1 - DB(d, 157) + 1,
              DP(d, 28), DP(d, 24), 0x7fff, 0x7fff, 0);
    y = CW(2338); x1a = CW(2340); y1 = CW(2342);
    dr.state = 0;
    pv_drawframe(&dr, d, x0a, y, x1a, y1, 1, 0, 0, 0x100);
    if (DB(d, 206) == 5) x = x0a + 6;
    else x = x0a + ((LONG)CW(2244) - (LONG)(UWORD)CW(4072) - 22) / 2 + 22;
    Move(rp, x, (LONG)rp->TxBaseline + y + 3);
    SetABPenDrMd(rp, DP(d, 2), (ULONG)(LONG)rp->BgPen, JAM1);
    pv_text(rp, 308);
    if (DB(d, 206) == 3) ar = pv_area_on(rp, (ULONG)(LONG)CW(2244), (ULONG)(LONG)CW(2246));
    switch (DB(d, 206)) {
    case 1: case 2: fn = pv_style_089B; break;
    case 3: fn = pv_style_0843; break;
    case 4: fn = pv_style_07F6; break;
    case 5: fn = pv_style_07D9; break;
    default: fn = pv_style_0903; break;
    }
    /* D+164 NULL: the bitmap glyph (0x13764) is skipped, the style function draws it */
    fn(202, 0, rp, fe, x0a, y, x1a, y1, (DB(d, 206) == 2 ? 4 : 0) | 8, dri, d);
    if (ar) pv_area_off(rp, ar);
    if (DB(d, 206) != 5) {                                    /* 0x85d0: the separator lines */
        LONG j;
        if (dr.state == 1 && !(DB(d, 1) & 8)) k = 28;
        else {
            j = (dr.state == 1 && !(DB(d, 1) & 8)) ? 5 : 22;
            k = (DP(d, 23) == DP(d, j) || !(DB(d, 3) & 0x80)) ? 4 : 23;
        }
        SetAPen(rp, DP(d, k));
        RectFill(rp, x0a + 20, y + 2, x0a + 20, y + wf + 3);
        if (dr.state == 1 && !(DB(d, 1) & 8)) k = 24;
        else {
            j = (dr.state == 1 && !(DB(d, 1) & 8)) ? 5 : 22;
            k = (DP(d, 21) == DP(d, j) || !(DB(d, 3) & 0x40)) ? 3 : 21;
        }
        SetAPen(rp, DP(d, k));
        RectFill(rp, x0a + 21, y + 2, x0a + 21, y + wf + 3);
    }

    /* 0x86c2: the two scrollers */
    h = wf + 6;
    pv_scroller(0, 6, d, y, (ULONG)(UWORD)CW(4026), (ULONG)h);
    pv_scroller(1, (LONG)(UWORD)CW(4026) + 10, d, y, (ULONG)(UWORD)CW(4026), (ULONG)h);

    /* 0x870a: the menu box */
    x = CW(2208); y = CW(2202);
    SetAPen(rp, DP(d, 9));
    RectFill(rp, x, y, CW(2300), CW(2302));
    if (pv_ctx7340 > 12 && DP(d, 10) != DP(d, 42)) {
        SetAPen(rp, DP(d, 42));
        RectFill(rp, x, CW(2306), CW(2308) - 1, CW(2306));
        RectFill(rp, x, CW(2306), x, CW(2310) - 1);
        SetAPen(rp, DP(d, 11));
        RectFill(rp, x + 1, CW(2310), CW(2308), CW(2310));
        RectFill(rp, CW(2308), CW(2306) + 1, CW(2308), CW(2310));
        if (!(pv_scr->ViewPort.ColorMap->VPModeID & 0xfff00000UL) &&
            (LONG)(UWORD)dri->dri_Resolution.Y >= 2 * (LONG)(UWORD)dri->dri_Resolution.X) {
            SetAPen(rp, DP(d, 42));
            RectFill(rp, x + 1, CW(2306) + 1, x + 1, CW(2310) - 1);
            SetAPen(rp, DP(d, 11));
            RectFill(rp, CW(2308) - 1, CW(2306) + 1, CW(2308) - 1, CW(2310) - 1);
        } else ghost = 1;
        SetAPen(rp, DP(d, 11) == DP(d, 42) ? DP(d, 11) : ghost ? DP(d, 10) : DP(d, 42));
        WritePixel(rp, x, CW(2310));
        if (DP(d, 42) != DP(d, 11) && !ghost) SetAPen(rp, DP(d, 11));
        WritePixel(rp, CW(2308), CW(2306));
    } else RectFill(rp, x, CW(2306), CW(2308), CW(2310));
    Move(&trp, x + 4, y + trp.TxBaseline + half);
    SetABPenDrMd(&trp, DP(d, 10), DP(d, 9), JAM2);
    pv_text(&trp, 217);
    SetABPenDrMd(rp, DP(d, 10), DP(d, 9), JAM2);
    RectFill(rp, x - ghost + 2, CW(2306) + 1, CW(2308) + ghost - 2, CW(2310) - 1);
    SetABPenDrMd(rp, DP(d, 9), DP(d, 9), JAM1);
    t = y + bar;                                              /* (52,A7) */
    for (i = 0; i < 3; i++) {
        Move(rp, x + 5 + (i == 1 ? CW(2140) + 2 : 0), t + bl + 2 + i * (wf + 1));
        pv_text(rp, 218 + (int)i);
    }
    sp10 = dri->dri_Pens[BARBLOCKPEN]; sp9 = dri->dri_Pens[BARDETAILPEN];
    dri->dri_Pens[BARBLOCKPEN] = (UWORD)DP(d, 10); dri->dri_Pens[BARDETAILPEN] = (UWORD)DP(d, 9);
    tg[0].ti_Tag = SYSIA_Which; tg[0].ti_Data = AMIGAKEY;
    tg[1].ti_Tag = SYSIA_DrawInfo; tg[1].ti_Data = (ULONG)dri;
    tg[2].ti_Tag = SYSIA_ReferenceFont; tg[2].ti_Data = (ULONG)rp->Font;
    tg[3].ti_Tag = TAG_DONE; tg[3].ti_Data = 0;
    if ((img = (struct Image *)NewObjectA(NULL, (UBYTE *)"sysiclass", tg))) {
        LONG ix, iy = bl - CW(2150) + 1;
        if (iy < 0) iy = 0;
        iy += t + 2;
        ix = x + (LONG)(UWORD)CW(4032) - img->Width - (LONG)(UWORD)CW(4054) - 1;
        DrawImage(rp, img, ix, iy);
        DrawImage(rp, img, ix, iy + 2 * (wf + 1));
        DisposeObject(img);
    }
    tg[0].ti_Data = MENUCHECK;
    if ((img = (struct Image *)NewObjectA(NULL, (UBYTE *)"sysiclass", tg))) {
        DrawImage(rp, img, x + 5, t + wf + bl - CW(2150) + 4);
        DisposeObject(img);
    }
    dri->dri_Pens[BARBLOCKPEN] = sp10; dri->dri_Pens[BARDETAILPEN] = sp9;
    xa = x + (LONG)(UWORD)CW(4032) - (LONG)(UWORD)CW(4054) + 1;
    Move(rp, xa, t + bl + 2);
    Text(rp, (STRPTR)"N", 1);                                 /* D32630 */
    Move(rp, xa, t + bl + 2 + 2 * (wf + 1));
    Text(rp, (STRPTR)"E", 1);                                 /* D32632 */

    /* 0x8bd8: the frame samples */
    SetABPenDrMd(rp, DP(d, 8), DP(d, 7), JAM1);
    Move(rp, CW(2184) + (((LONG)CW(2188) - (LONG)(UWORD)CW(4044)) >> 1), CW(2186) + bl);
    pv_text(rp, 211);
    Move(rp, CW(2192) + (((LONG)CW(2196) - (LONG)(UWORD)CW(4046)) >> 1), CW(2186) + bl);
    pv_text(rp, 212);
    x0a = CW(2184); x1a = CW(2284); x0b = CW(2192); x1b = CW(2292);
    y = CW(2186) + wf + 6;
    y1 = wf + y + 5;
    t = bl + y + 3;
    sel = (DB(d, 2) & 0x80) || (DB(d, 202) & 1);
    dr.state = 0;
    pv_drawframe(&dr, d, x0a, y, x1a, y1, 1, 0, 0, 0x100);
    pv_drawframe(&dr, d, x0b, y, x1b, y1, 0, 0, 0, 0x100);
    SetAPen(rp, DP(d, 2));
    off = (l80 - (ULONG)(UWORD)CW(4034)) >> 1;
    xa = x0a + (LONG)off; xb = x0b + (LONG)off;
    Move(rp, xa, t); pv_text(rp, 213);
    Move(rp, xb, t); pv_text(rp, 213);
    y = y1 + 3; y1 = wf + y + 5;
    t = bl + y + ((DB(d, 203) & 2) ? 1 : 0) + 3;
    dr.state = 1;
    pv_drawframe(&dr, d, x0a, y, x1a, y1, 1, 0, 0, 0x100);
    pv_drawframe(&dr, d, x0b, y, x1b, y1, 0, 0, 0, 0x100);
    SetAPen(rp, DP(d, sel ? 2 : 6));
    Move(rp, xa + ((DB(d, 203) & 2) ? 1 : 0), t); pv_text(rp, 213);
    Move(rp, xb + ((DB(d, 203) & 2) ? 1 : 0), t); pv_text(rp, 213);
    y = y1 + 3; y1 = wf + y + 5; t = bl + y + 3;
    dr.state = 0;
    pv_drawframe(&dr, d, x0a, y, x1a, y1, 1, 1, 0, 0);
    pv_drawframe(&dr, d, x0b, y, x1b, y1, 0, 1, 0, 0);
    SetAPen(rp, DP(d, 2));
    off = (l80 - (ULONG)(UWORD)CW(4036)) >> 1;
    xa = x0a + (LONG)off; xb = x0b + (LONG)off;
    Move(rp, xa, t); pv_text(rp, 214);
    Move(rp, xb, t); pv_text(rp, 214);
    y = y1 + 3; y1 = wf + y + 5; t = bl + y + 3;
    dr.state = 1;
    pv_drawframe(&dr, d, x0a, y, x1a, y1, 1, 1, 0, 0);
    pv_drawframe(&dr, d, x0b, y, x1b, y1, 0, 1, 0, 0);
    Move(rp, xa, t); pv_text(rp, 214);                        /* no SetAPen: the pen drawframe left */
    Move(rp, xb, t); pv_text(rp, 214);
    y = y1 + 3; y1 = wf + y + 5; t = bl + y + 3;
    dr.state = 0;
    pv_drawframe(&dr, d, x0a, y, x1a, y1, 2, !(DB(d, 203) & 4), 0, 0);
    pv_drawframe(&dr, d, x0b, y, x1b, y1 + 2, 3, 1, 0, 0);
    xa = x0a + (LONG)((l80 - (ULONG)(UWORD)CW(4038)) >> 1);
    Move(rp, xa, t); pv_text(rp, 215);
    SetDrMd(rp, COMPLEMENT);                                  /* the string gadget cursor */
    s = pv_str(215);
    xa += (WORD)TextLength(rp, (STRPTR)s, strlen(s) - 1);
    i = (WORD)TextLength(rp, (STRPTR)s + strlen(s) - 1, 1);
    RectFill(rp, xa, y + 3, xa + i - 1, wf + y + 2);
    SetDrMd(rp, JAM1);
    Move(rp, x0b + (LONG)((l80 - (ULONG)(UWORD)CW(4040)) >> 1), t + 1);
    pv_text(rp, 216);

    /* 0x9294: check box and MX */
    x0a = CW(2216); y = CW(2218); x1a = CW(2316);
    dr.state = 1;
    pv_sysimg(14, &dr, d, x0a, y, x1a, wf + y + 5, 0);
    Move(rp, x1a + 8, y + bl + 3);
    pv_text(rp, 223);
    y = wf + y + 8; y1 = wf + y + 5;
    dr.state = 0;
    pv_sysimg(15, &dr, d, x0a, y, x1a, y1, 0);
    dr.state = 1;
    pv_sysimg(15, &dr, d, x0a + wf + 8, y, x1a + wf + 8, y1, 0);
    Move(rp, x1a + wf + 8 + 8, y + bl + 3);
    pv_text(rp, 222);

    /* 0x93b4: the buttons (the second one disabled, ghosted) */
    t = (LONG)CW(2180) - DB(d, 154) - DB(d, 155);
    {
        ULONG avail = (ULONG)(t - 8), bw = (ULONG)(UWORD)CW(4060) + 48;
        LONG bx, by, bx1, tx;
        if (bw > avail) bw = avail;
        bx = CW(2176) + DB(d, 154) + (LONG)((avail - bw) >> 1) + 4;
        by = CW(2178) + (LONG)((ULONG)((LONG)CW(2182) - h - h - 2) >> 1);
        tx = bx + (LONG)((bw - (ULONG)(UWORD)CW(4060)) >> 1);
        fl = 0x100;
        if (DB(d, 203) & 1) { dr.state = 2; if (DB(d, 2) & 8) fl = 0x180; }
        else dr.state = 0;
        bx1 = bx + (LONG)bw - 1;
        pv_drawframe(&dr, d, bx, by, bx1, h + by - 1, 1, 0, 0, fl);
        if (DB(d, 203) & 1) {
            Move(rp, tx + 1, by + bl + 4);
            SetAPen(rp, DP(d, 40));
            pv_text(rp, 221);
            SetAPen(rp, DP(d, 41));
        } else SetAPen(rp, DP(d, 2));
        Move(rp, tx, by + bl + 3);
        pv_text(rp, 221);
        if (!(DB(d, 203) & 1)) {
            rp->AreaPtrn = (UWORD *)pv_patg; rp->AreaPtSz = 1;
            SetAPen(rp, 1);
            RectFill(rp, bx, by, bx1, h + by - 1);
            rp->AreaPtrn = NULL; rp->AreaPtSz = 0;
        }
        fl = 0x100;
        if (DB(d, 202) & 4) { dr.state = 2; if (DB(d, 2) & 8) fl = 0x180; }
        else dr.state = 0;
        by = by + wf + 8;
        y1 = h + by;
        pv_drawframe(&dr, d, bx, by, bx1, y1 - 1, 2, !(DB(d, 203) & 4), 0, fl);
        SetAPen(rp, DP(d, (DB(d, 202) & 4) ? 41 : 2));
        Move(rp, tx, by + bl + 3);
        pv_text(rp, 221);
        if (!(DB(d, 202) & 4)) {
            rp->AreaPtrn = (UWORD *)pv_patg; rp->AreaPtSz = 1;
            SetAPen(rp, 1);
            RectFill(rp, bx + 6, by + 3, bx + (LONG)bw - 7, y1 - 4);
            rp->AreaPtrn = NULL; rp->AreaPtSz = 0;
        }
    }
    WaitBlit();
}



/* the record's style (0x10262: by name among the editor's built-in ones, Stricmp; an empty name =
 * Standard; another name = a style of its own with no imagery function and frame 1, 0x101a4) and the
 * context of the record shown: ctx+244, ctx+3035, the Global flags (PRHD, (13070) of the imagery code) */
static void pv_prepare(void)
{
    static const char *const nm[4] = { "Standard", "XEN", "Future", "Flat" };
    static const PvStyleFn fn[4] = { pv_style_0903, pv_style_089B, pv_style_0843, pv_style_0813 };
    static const UBYTE fr[4] = { 0, 1, 2, 6 };
    static ULONG village;                                    /* 0: not probed yet */
    char name[24];
    int i;
    pv_rec = R();
    snprintf(name, sizeof name, "%.20s", (const char *)pv_rec + R_STYLE);
    pv_stylefn = pv_style_0903; pv_styleframe = 0;
    if (name[0] && name[0] != '/') {
        pv_stylefn = NULL; pv_styleframe = 1;
        for (i = 0; i < 4; i++) if (!Stricmp((STRPTR)name, (STRPTR)nm[i])) { pv_stylefn = fn[i]; pv_styleframe = fr[i]; }
    }
    pv_ctx3035 = (UBYTE)(pv_rec[173] == 0xff ? pv_styleframe : pv_rec[173]);
    pv_ctx7340 = (ULONG)npens;
    /* ctx+4242 as 0x17b8 / 0xe8cc build it before 0x10acc stores it in (13070): bit 0 = file 0x10 (Old XEN
     * look), bit 1 = file 0x2000; bit 6 = village.library opens (0xe866); bits 3, 4, 7 = bits 2, 3, 4 of
     * ctx+4239 */
    if (!village) {
        struct Library *vl = OpenLibrary((STRPTR)"village.library", 0);
        village = vl ? 0x40 : 1;
        if (vl) CloseLibrary(vl);
    }
    pv_vpflags = (village & 0x40) | ((gp.flags & 0x10) ? 1 : 0) | ((gp.flags & 0x2000) ? 2 : 0) | ((pv_fl4239 & 4) ? 8 : 0) |
                 ((pv_fl4239 & 8) ? 0x10 : 0) | ((pv_fl4239 & 0x10) ? 0x80 : 0);
    pv_logo_load((const char *)pv_rec + R_BMDIR);
}



/* the preview as a MUI area (the editor's gadget 6): the image of 0x7bf6 drawn off-screen when the record
 * changed, blitted as the editor blits it; "Preview turned off" with Settings/Show Preview? unchecked */
static ULONG pv_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                         register Msg msg __asm("a1"))
{
    switch (msg->MethodID) {
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        pv_open(obj);
        return TRUE;
    case MUIM_Cleanup:
        pv_close();
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        WORD w = pv_ok ? CW(4022) : 64, h = pv_ok ? CW(4024) : 16;
        DoSuperMethodA(cl, obj, msg);
        m->MinMaxInfo->MinWidth += w; m->MinMaxInfo->DefWidth += w; m->MinMaxInfo->MaxWidth += MUI_MAXMAX;
        m->MinMaxInfo->MinHeight += h; m->MinMaxInfo->DefHeight += h; m->MinMaxInfo->MaxHeight += h;
        return 0;
    }
    case MUIM_Draw: {
        struct RastPort *rp;
        LONG L, T, W, H;
        DoSuperMethodA(cl, obj, msg);
        if (!(((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT)) return 0;
        rp = _rp(obj); L = _mleft(obj); T = _mtop(obj); W = _mwidth(obj); H = _mheight(obj);
        SetAPen(rp, _dri(obj)->dri_Pens[BACKGROUNDPEN]);
        RectFill(rp, L, T, L + W - 1, T + H - 1);
        if (!pv_show) {                   /* 0x7c1e: "Preview turned off", centred, TEXTPEN */
            const char *t = pv_str(313);
            LONG n = (LONG)strlen(t), tw = TextLength(rp, (STRPTR)t, n);
            Move(rp, L + (LONG)((ULONG)(W - tw) >> 1), T + (H - rp->TxHeight) / 2 + rp->TxBaseline);
            SetAPen(rp, _dri(obj)->dri_Pens[TEXTPEN]);
            Text(rp, (STRPTR)t, n);
            return 0;
        }
        if (!pv_ok) return 0;
        if (pv_dirty) { pv_prepare(); pv_render(); pv_dirty = 0; }
        /* 0x96a0: the image less its 2-pixel margin, centred vertically as in the gadget */
        BltBitMapRastPort(pv_bm, 2, 2, rp, L + 2, T + (H - (LONG)(UWORD)CW(4024)) / 2 + 2,
                          (LONG)(UWORD)CW(4022) - 4, (LONG)(UWORD)CW(4024) - 4, 0xC0);
        return 0;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* one call whenever the record shown changed (an edit, another screen's record, Reset, Last Saved, Restore,
 * Open..., Recall Template): new pens, new image */
static void pv_changed(void)
{
    if (!o_prev) return;
    if (pv_ok) { pv_pens_get(); pv_dirty = 1; }
    if (muiRenderInfo(o_prev) && _win(o_prev)) MUI_Redraw(o_prev, MADF_DRAWOBJECT);
}

/* Settings/Show Preview? (0xd1a2: bchg #6 of ctx+4241) */
HOOK(pv_menu_func)
{
    (void)h; (void)o;
    pv_show = args[0] != 0;
    if (pv_show) pv_fl4241 &= (UBYTE)~0x40; else pv_fl4241 |= 0x40;
    if (o_prev && muiRenderInfo(o_prev) && _win(o_prev)) MUI_Redraw(o_prev, MADF_DRAWOBJECT);
    return 0;
}
HOOKDEF(pv_menu_hook, pv_menu_func);


/* the Delay slider shows "Off" at 51 (0x3878) */
static ULONG delay_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                            register Msg msg __asm("a1"))
{
    if (msg->MethodID == MUIM_Numeric_Stringify) {
        static char b[8];
        LONG v = ((struct MUIP_Numeric_Stringify *)msg)->value;
        if (v >= 51) return (ULONG)TR(139, "Off");
        snprintf(b, sizeof b, "%3ld", (long)v);
        return (ULONG)b;
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* ---- the options list (h1 0x4a4, table D286a/D2972): one bit of D+0 or D+4 each -------------------- */
static const u16 op_id[33] = { 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240,
                               279, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 309, 310, 253 };
static const u32 op_mask[33] = { 0, 1, 2, 4, 8, 0x10, 0x20, 0, 0x40, 0x80, 0, 0x100, 0x200, 0x1000, 0x10000, 0x40000,
    0x80000, 0x400, 0x800, 0x100000, 0x2000, 0x4000, 0x2000000, 0x8000, 0x20000, 0, 0x1000000, 0x400000, 0x800000,
    0x200000, 1, 2, 0x8000000 };
static const char *const op_def[33] = { "Button, CheckBox & MX frames", "Double bright edges in raised frames",
    "Double dark edges in raised frames", "Double bright edges in recessed frames", "Double dark edges in recessed frames",
    "Only use Halfshine for bright edges", "Only use Halfshadow for dark edges",
    "Default, Ridge, IconDropBox & other simple frames", "Use Halfshine for bright edges", "Use Halfshadow for dark edges",
    "Miscellaneous frame options", "Simple EdgesOnly Button frames (raised)", "Simple EdgesOnly Button frames (recessed)",
    "Force Default frames to be Button frames", "Dither Foreground pen", "Dither Fill pen", "Don't fill \"selected\" frames",
    "Use Fill pens for selected edges", "Use Disabled pens for disabled frames", "Thick four-color fallback frames",
    "Round edges for Button frames", "Round edges for Default frames", "3D check image in CheckBox",
    "XEN look for Button frames", "Alternate look for \"selected\" frames", "Window frames and system gadgets",
    "Fill recessed areas of 3D system images", "Put border around window scrollbars",
    "Put hole in window scrollbars (BOOPSI only)", "Make square titlebar gadgets", "Bold style for window titles",
    "Italic style for window titles", "Don't optimize border rendering" };
static int op_word(int i) { return i == 30 || i == 31; }    /* D+4 */

/* the Global menu (0x6aa4, d39e): PRHD flag bits; Old XEN look is file bit 0x10 */
static const u16 gl_id[7] = { 190, 191, 192, 193, 194, 195, 196 };
static const char *const gl_def[7] = { "K\0Patch KingCON", "G\0Patch AmigaGuide", "S\0Patch SAS/C",
                                       "M\0Patch MagicMenu", "X\0Old XEN look", "Z\0Don't use Template", "B\0Bound hit box" };
static const u32 gl_mask[7] = { 2, 4, 8, 0x20, 0x10, 0x1000, 0x4000 };

/* ---- gadgets of pages 1-3 bound to record bytes ------------------------------------------------------ */
enum { V_BYTE, V_BIT, V_WORD, V_PLUS2, V_FRAME, V_POP62, V_POP63, V_POP65 };
typedef struct { int off, bit, kind, isslider; } VBind;
#define NC2 48
static VBind c2[NC2];
static int nc2;

static int vget(const VBind *b)
{
    u8 *r = R();
    switch (b->kind) {
    case V_BYTE: return r[b->off];
    case V_BIT: return (r[b->off] >> b->bit) & 1;
    case V_WORD: return g16(r + b->off);
    case V_PLUS2: return r[b->off] - 2;
    case V_FRAME: return r[b->off] == 0xff ? 0 : r[b->off] + 1;
    case V_POP62: return 2 * ((r[216] >> 1) & 1) + ((r[217] >> 3) & 1);
    case V_POP63: return ((r[217] >> 7) & 1) + ((r[217] >> 6) & 1);
    case V_POP65: return 2 * ((r[216] >> 3) & 1) + ((r[217] >> 5) & 1);
    }
    return 0;
}
static void vset(const VBind *b, int v)
{
    u8 *r = R();
    switch (b->kind) {
    case V_BYTE: r[b->off] = (u8)v; break;
    case V_BIT: if (v) r[b->off] |= (u8)(1 << b->bit); else r[b->off] &= (u8)~(1 << b->bit); break;
    case V_WORD: p16(r + b->off, (u16)v); break;
    case V_PLUS2: r[b->off] = (u8)(v + 2); break;
    case V_FRAME: r[b->off] = v ? (u8)(v - 1) : 0xff; break;
    case V_POP62: r[217] = (u8)((r[217] & ~8) | (v & 1 ? 8 : 0)); r[216] = (u8)((r[216] & ~2) | (v & 2 ? 2 : 0)); break;
    case V_POP63: r[217] = (u8)((r[217] & ~0xc0) | (v == 1 ? 0x40 : v == 2 ? 0xc0 : 0)); break;
    case V_POP65: r[217] = (u8)((r[217] & ~0x20) | (v & 1 ? 0x20 : 0)); r[216] = (u8)((r[216] & ~8) | (v & 2 ? 8 : 0)); break;
    }
}

/* ---- showing the record ------------------------------------------------------------------------------ */
static void show_pen(int rewrite)
{
    int slot = slot_now(), p = shown_pen(slot), nc = ncol_scr(), act, dis;
    {                                     /* 0xe3b4: 57/58 become 314/315 with intuition V47 */
        int e = pl_map[pen_item], id = pl_desc[e], v47 = npens > 12 && (id == 57 || id == 58);
        nnset(o_pdesc, MUIA_Text_Contents, (ULONG)TR(v47 ? id + 257 : id, v47 ? (id == 57 ? "Menu bright edges" : "Menu dark edges")
                                                                               : pl_ddef[e]));
    }
    nnset(o_pal, PGA_Sel, p);
    /* 0x3980 / 0x39da: the Absolute/Relative cycle (the lock bits of the editor's pen allocation are not kept) */
    if (is_wb() && (p < 4 || fourcol)) act = 0;
    else if (is_wb() && p >= nc - 4) act = 1;
    else act = (g16(R() + R_PENS + 2 * slot) & 0xff00) != 0;
    dis = nc < 4 || (is_wb() && (fourcol || nc < 8 || p < 4 || p >= nc - 4));
    nnset(o_absrel, MUIA_Cycle_Active, act);
    set(o_absrel, MUIA_Disabled, dis);
    /* 0x3a44, after a choice: the pen is rewritten into the kind shown */
    if (rewrite) p16(R() + R_PENS + 2 * slot, gui_pen_mode(g16(R() + R_PENS + 2 * slot), act, slot, ncol_rec(), npens, is_wb()));
}

static void show_lock(void);

static void show_pal(void)
{
    int n = is_wb() && (fourcol || scr_depth < 3) ? (scr_depth < 2 ? 1 << scr_depth : 4) : ncol_rec();
    set(o_pal, PGA_Count, n);
    set(o_pal, PGA_Update, TRUE);
    set(o_pal, MUIA_Disabled, scr_depth < 2);
}

static void show(void)
{
    u8 *r = R();
    int i, k;
    quiet = 1;
    nnset(o_name, MUIA_Text_Contents, (ULONG)(r[R_PUB] ? (char *)r + R_PUB : (char *)r + R_TITLE));
    /* page 0 */
    set(o_modepg, MUIA_Group_ActivePage, is_wb() ? 0 : 1);
    nnset(o_mode[0], MUIA_Cycle_Active, fourcol);
    set(o_mode[0], MUIA_Disabled, scr_depth < 3);
    nnset(o_mode[1], MUIA_Cycle_Active, all_pens());
    pens_list();
    if (pen_item >= pl_n) pen_item = 0;
    nnset(o_pens, MUIA_List_Active, pen_item);
    show_pal();
    show_pen(0);
    /* page 1 */
    for (k = -1, i = 0; i < nstyles; i++) if (!Stricmp((STRPTR)style_names[i], (STRPTR)r + R_STYLE)) k = i;
    nnset(o_style, MUIA_List_Active, k >= 0 ? k : MUIV_List_Active_Off);
    nnset(o_bmtxt, MUIA_Text_Contents, (ULONG)FilePart((STRPTR)r + R_BMDIR));
    /* bound cycles and sliders */
    for (i = 0; i < nc2; i++) {
        ULONG a = c2[i].isslider ? MUIA_Numeric_Value : MUIA_Cycle_Active;
        nnset(o_c2[i], a, vget(&c2[i]));
    }
    for (i = 29; i <= 37; i++) if (o_c2[i]) set(o_c2[i], MUIA_Disabled, r[221] == 51);
    for (i = 0; i < 33; i++)
        if (op_mask[i]) nnset(o_opt[i], MUIA_Selected, (g32(r + R_D + (op_word(i) ? 4 : 0)) & op_mask[i]) != 0);
    for (i = 0; i < 7; i++) nnset(o_glob[i], MUIA_Selected, (gp.flags & gl_mask[i]) != 0);
    show_lock();
    quiet = 0;
    pv_changed();                         /* the record shown changed: its preview */
}

/* ---- page 3, colour locking (0x5c5e): the colours the custom pens use (all pens on a screen other than
 * the Workbench with "All pens"), one lock bit each at rec+856 ------------------------------------------ */
static void lock_table(void)
{
    int i, j, k, c, nc = ncol_rec();
    lock_n = 0;
    for (i = 0; i < GUI_NPEN && lock_n < 64; i++) {
        if (!is_wb() && all_pens()) { if (i >= npens && i < 21) continue; }
        else if (i < 21) continue;
        c = gui_pen_of(g16(R() + R_PENS + 2 * i), nc) & 0xff;
        for (k = 0, j = 0; j < lock_n; j++) if (lock_tab[j] == c) k = 1;
        if (!(!is_wb() && all_pens()))
            for (j = 0; j < npens; j++) if ((gui_pen_of(g16(R() + R_PENS + 2 * j), nc) & 0xff) == c) k = 1;
        if (!k) lock_tab[lock_n++] = (u8)c;
    }
}
static int locked(int c) { return (R()[R_LOCKS + (c >> 3)] >> (c & 7)) & 1; }
static void show_lock(void)
{
    char t[48];
    lock_table();
    if (lock_sel >= lock_n) lock_sel = 0;
    set(o_lock_grp, MUIA_Disabled, lock_n == 0);
    set(o_lock_pal, PGA_Table, (ULONG)lock_tab);
    set(o_lock_pal, PGA_Count, lock_n);
    nnset(o_lock_pal, PGA_Sel, lock_sel);
    snprintf(t, sizeof t, TR(159, "Color index: %ld"), (long)(lock_n ? lock_tab[lock_sel] : 0));
    nnset(o_lock_num, MUIA_Text_Contents, (ULONG)t);
    nnset(o_lock_cy, MUIA_Cycle_Active, lock_n ? locked(lock_tab[lock_sel]) : 0);
    set(o_lock_cy, MUIA_Disabled, lock_n == 0 || scr_depth < 2);
    nnset(o_lock_auto, MUIA_Selected, !((R()[167] & 8) && !is_wb() && all_pens()));
    set(o_lock_auto, MUIA_Disabled, !(!is_wb() && all_pens()));
}

/* ---- the live screens (0x624, 0x69c, 0xac3a) --------------------------------------------------------- */
static int pat_match(const char *pat, const char *name)     /* 0x552 */
{
    size_t l;
    if ((!pat || !*pat) && (!name || !*name)) return 1;
    if (!pat || !*pat || !name || !*name) return 0;
    l = strlen(pat);
    if (l >= 2 && pat[l - 2] == '#' && pat[l - 1] == '?') return !Strnicmp((STRPTR)pat, (STRPTR)name, (LONG)(l - 2));
    return !Stricmp((STRPTR)pat, (STRPTR)name);
}
static int pub_name(struct Screen *s, char *buf, int len)  /* 0x4f4 */
{
    struct List *l;
    struct PubScreenNode *n;
    int ok = 0;
    buf[0] = 0;
    if (!(l = LockPubScreenList())) return 0;
    for (n = (struct PubScreenNode *)l->lh_Head; n->psn_Node.ln_Succ; n = (struct PubScreenNode *)n->psn_Node.ln_Succ)
        if (n->psn_Screen == s && n->psn_Node.ln_Name) { snprintf(buf, len, "%s", n->psn_Node.ln_Name); ok = 1; break; }
    UnlockPubScreenList();
    return ok;
}
/* 0x69c: a record filled from its screen */
static void rec_from_screen(u8 *r, struct Screen *s, int init, int wb)
{
    struct DrawInfo *di;
    ULONG *rgb;
    int i, n;
    if (init) {
        pub_name(s, (char *)r + R_PUB, 80);            /* bug 5: the editor copies up to 139 */
        if (s->Title) snprintf((char *)r + R_TITLE, 256, "%s", (char *)s->Title);
    }
    p32(r + R_MODEID, GetVPModeID(&s->ViewPort));
    p16(r + R_DEPTH, s->RastPort.BitMap->Depth);
    if (((!wb && !(r[167] & 4)) || (r[14] & 0x10)) && (di = GetScreenDrawInfo(s)) != NULL) {
        for (i = 0; i < npens && i < di->dri_NumPens; i++) { p16(r + R_PENS + 2 * i, di->dri_Pens[i]); p16(r + R_PENS4 + 2 * i, di->dri_Pens[i]); }
        FreeScreenDrawInfo(s, di);
    }
    n = 1 << (s->RastPort.BitMap->Depth > 8 ? 8 : s->RastPort.BitMap->Depth);
    if ((rgb = malloc(3 * 4 * n)) != NULL) {
        GetRGB32(s->ViewPort.ColorMap, 0, n, rgb);
        for (i = 0; i < 3 * n && R_RGB + i < GUI_REC; i++) r[R_RGB + i] = (u8)(rgb[i] >> 24);
        free(rgb);
    }
}
/* 0x624: the open screen of a record */
static struct Screen *rec_screen(const u8 *r)
{
    struct Screen *s;
    char pn[80];
    ULONG lk = LockIBase(0);
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen) {
        if ((s->Flags & (PUBLICSCREEN | WBENCHSCREEN)) && (s->Flags & 15) != 15) {
            pub_name(s, pn, sizeof pn);
            if (pat_match((const char *)r + R_PUB, pn)) break;
        } else if (pat_match((const char *)r + R_TITLE, s->Title ? (char *)s->Title : "")) break;
    }
    UnlockIBase(lk);
    return s;
}
/* 0xb56 + 0x912: the template given to a record whose screen is open (Recall Template: the screen the
 * editor shows, here the record's screen, else the default public screen) */
static void rec_template(u8 *r, int wb, int recall)
{
    struct Screen *s, *ps = NULL;
    struct DrawInfo *di;
    u16 dri[13];
    int i, depth;
    if (recall && !rec_screen(r)) ps = LockPubScreen(NULL);
    Forbid();
    if ((s = ps ? ps : rec_screen(r)) != NULL && (di = GetScreenDrawInfo(s)) != NULL) {
        for (i = 0; i < 13; i++) dri[i] = i < di->dri_NumPens ? di->dri_Pens[i] : 0;
        depth = di->dri_Depth;
        FreeScreenDrawInfo(s, di);
        gui_record_from_template(r, gp.gdef, dri, depth, npens, wb);
    }
    Permit();
    if (ps) UnlockPubScreen(NULL, ps);
}
/* the Workbench record when the file has none (0x1ab6) */
static void ensure_wb(void)
{
    struct Screen *s;
    if (gp.n && !strcmp((char *)gp.rec[0] + R_PUB, "Workbench")) return;
    if (gp.n >= GUI_MAXREC) return;
    memmove(gp.rec[1], gp.rec[0], (size_t)gp.n * GUI_REC);
    gp.n++;
    memset(gp.rec[0], 0, GUI_REC);
    if ((s = LockPubScreen((STRPTR)"Workbench")) != NULL) {
        gp.rec[0][14] |= 0x10;
        rec_from_screen(gp.rec[0], s, 1, 1);
        gp.rec[0][14] &= (u8)~0x10;
        UnlockPubScreen(NULL, s);
    }
    gp.rec[0][167] |= 4;
    rec_template(gp.rec[0], 1, 0);
}

/* ---- loading (0x14b6) ---------------------------------------------------------------------------------- */
/* mode 0 start/Last Saved (no question), 1 Open (Add/Apply/Replace when the file holds one screen);
 * keep: choose the screen of the same name again. 0 ok, else the text shown */
static const char *load(const char *path, const char *pal, int mode, int keep)
{
    static GuiPrefs f;
    static char m[160];
    u8 *b = NULL, *pb = NULL;
    u32 len = 0, plen = 0;
    int has, err, choice = 0, i;
    char name[256];
    snprintf(name, sizeof name, "%s", gp.n ? (char *)(R()[R_PUB] ? R() + R_PUB : R() + R_TITLE) : "");
    if (!io_load(path, &b, &len)) {
        if (mode) { snprintf(m, sizeof m, TR(260, "Unable to open file\n\"%s\"."), path); return m; }
        gp.n = 0;
        ensure_wb();
        cur = 0;
        return NULL;
    }
    memset(&f, 0, sizeof f);
    memcpy(f.gdef, gp.gdef, GUI_GDEF);                    /* what a short GDEF chunk leaves keeps its value */
    err = gui_parse(&f, b, len, &has);
    free(b);
    if (err) {
        gp.n = 0;
        ensure_wb();
        cur = 0;
        return TR(err, err == 263 ? "The file is corrupted." : "Not enough memory.");
    }
    if (mode == 1 && f.n == 1) {
        char *fn = FilePart((STRPTR)path);
        choice = MUI_Request(app, win, 0, (STRPTR)TR(0, "GUI Preferences"), (STRPTR)"_Add|A_pply|_Replace",
                             (STRPTR)TR(255, "File \"%s\" contains\nonly one screen definition. Do you want\nto add it to the "
                             "current list,\nto apply it to the current screen, or\nto replace the current list with it?"),
                             (ULONG)fn);
    }
    if (f.gdef_read) memcpy(gp.gdef, f.gdef, GUI_GDEF);
    if (!choice) { gp.flags = f.flags; gp.n = 0; }
    if (choice == 2 && gp.n) {                            /* 0x195c: Apply to the current screen */
        u8 *r = f.rec[0], *c = R();
        memcpy(r, c, 14);
        strcpy((char *)r + R_TITLE, (char *)c + R_TITLE);
        strcpy((char *)r + R_PUB, (char *)c + R_PUB);
        r[167] = (u8)((r[167] & ~4) | (c[167] & 4));
        memcpy(r + R_PENS, c + R_PENS, 128);
        memcpy(r + R_PENS4, c + R_PENS4, 128);
        memcpy(r + 174, c + 174, 8);
        memcpy(c, r, GUI_REC);
    } else
        for (i = 0; i < f.n; i++) {
            u8 *r = f.rec[i];
            if (!strcmp((char *)r + R_PUB, "Workbench") && gp.n && !strcmp((char *)gp.rec[0] + R_PUB, "Workbench")) {
                memcpy(r, gp.rec[0], 14); memcpy(r + 174, gp.rec[0] + 174, 8);
                memcpy(gp.rec[0], r, GUI_REC);
            } else if (gp.n < GUI_MAXREC) memcpy(gp.rec[gp.n++], r, GUI_REC);
        }
    ensure_wb();
    if (pal && io_load(pal, &pb, &plen)) {                /* 0x1ba6 */
        gui_after_load(&gp, pb, plen, npens);
        free(pb);
    } else gui_after_load(&gp, NULL, 0, npens);
    cur = 0;
    if (keep)
        for (i = 0; i < gp.n; i++)
            if (!strcmp((char *)(gp.rec[i][R_PUB] ? gp.rec[i] + R_PUB : gp.rec[i] + R_TITLE), name)) { cur = i; break; }
    return NULL;
}

static void choose(int i)                                 /* 0x2928: the record to edit */
{
    struct Screen *s;
    if (i < 0 || i >= gp.n) i = 0;
    cur = i;
    if (R()[14] & 0x10) { R()[14] &= (u8)~0x10; rec_template(R(), is_wb(), 0); }
    if ((s = rec_screen(R())) != NULL) rec_from_screen(R(), s, 0, is_wb());
    pen_item = 0;
    fourcol = is_wb() && scr_depth < 3;
    memcpy(backup, R(), GUI_REC);
}

/* ---- writing ---------------------------------------------------------------------------------------------- */
/* the message VisualPrefs waits for after ENV:Sys/gui.prefs (0x1318): 36 bytes, command 2 (6 when the
 * Workbench pens changed in palette.prefs), the texts of its "reset the Workbench" requester */
struct VPMsg { struct Message m; ULONG cmd; STRPTR text, retry, cancel; };
static void tell_vp(int pens_changed)
{
    struct MsgPort *vp, *rp;
    struct VPMsg msg;
    Delay(5);
    Forbid();
    if ((vp = FindPort((STRPTR)"VisualPrefs")) != NULL && (rp = CreateMsgPort()) != NULL) {
        memset(&msg, 0, sizeof msg);
        msg.m.mn_ReplyPort = rp;
        msg.m.mn_Length = sizeof msg;
        msg.cmd = pens_changed ? 6 : 2;
        msg.text = (STRPTR)TR(257, "Intuition is attempting to reset the\nWorkbench screen. Please close all windows,\n"
                                   "except drawers.");
        msg.retry = (STRPTR)TR(207, "Retry");
        msg.cancel = (STRPTR)TR(165, "Cancel");
        PutMsg(vp, &msg.m);
        Permit();
        WaitPort(rp);
        Forbid();
        while (GetMsg(rp)) ;
        DeleteMsgPort(rp);
    }
    Permit();
}

static int put_file(const char *path, const u8 *b, u32 len)
{
    BPTR f = Open((STRPTR)path, MODE_NEWFILE);
    LONG w = -1;
    if (f) { w = Write(f, (APTR)b, (LONG)len); Close(f); }
    return w == (LONG)len;
}

/* 0xe50: the lock bits of colours no pen of the record uses are cleared before a save */
static void clear_locks(void)
{
    int c, i, used, nc = ncol_scr(), keepstd = !is_wb() && all_pens();
    for (c = 0; c < 256; c++) {
        used = 0;
        if (c < nc) {
            for (i = 21; i <= 43; i++) if ((gui_pen_of(g16(R() + R_PENS + 2 * i), ncol_rec()) & 0xff) == c) used = 1;
            if (!used && keepstd)
                for (i = 0; i < npens; i++) if ((gui_pen_of(g16(R() + R_PENS + 2 * i), ncol_rec()) & 0xff) == c) used = 1;
        }
        if (!used) R()[R_LOCKS + (c >> 3)] &= (u8)~(1 << (c & 7));
    }
}

/* the editor's built-in palette.prefs (434 bytes), copied from VisualPrefs (SYS:Prefs/GUI, DATA hunk 2,
 * offset 0x1d8a): the file written when there is none to patch */
static const u8 gui_def_palette[434] = {
    0x46,0x4f,0x52,0x4d,0x00,0x00,0x01,0xaa,0x50,0x52,0x45,0x46,0x50,0x52,0x48,0x44,
    0x00,0x00,0x00,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x50,0x41,0x4c,0x54,0x00,0x00,
    0x01,0x90,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x01,0x00,0x02,0x00,0x01,0x00,0x03,0x00,0x01,
    0x00,0x00,0x00,0x02,0x00,0x01,0x00,0x02,0x00,0x01,0xff,0xff,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x01,0x00,0x02,0x00,0x01,0x00,0x03,0x00,0x01,
    0x00,0x00,0x00,0x02,0x00,0x01,0x00,0x02,0x00,0x01,0xff,0xff,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0xaa,0xaa,0xaa,0xaa,0xaa,0xaa,0x00,0x01,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x02,0xff,0xff,0xff,0xff,0xff,0xff,0x00,0x03,0x66,0x66,0x88,0x88,
    0xbb,0xbb,0x00,0x04,0xee,0xee,0x44,0x44,0x44,0x44,0x00,0x05,0x55,0x55,0xdd,0xdd,
    0x55,0x55,0x00,0x06,0x00,0x00,0x44,0x44,0xdd,0xdd,0x00,0x07,0xee,0xee,0x99,0x99,
    0x00,0x00,0xff,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,
};

/* 0x1024: gui.prefs and (pal != NULL) palette.prefs; the message after an ENV: file */
static const char *save_pair(const char *path, const char *pal, int only)
{
    static char m[120];
    u8 *b, *pb = NULL, *img = NULL;
    u32 len, plen = 0;
    int diff = 0, missing = 0;
    clear_locks();
    if (!(b = gui_build(&gp, pal != NULL, only, npens, &len))) return TR(262, "Not enough memory.");
    if (!put_file(path, b, len)) { free(b); snprintf(m, sizeof m, TR(260, "Unable to open file\n\"%s\"."), path); return m; }
    free(b);
    if (!pal) return NULL;
    /* palette.prefs read as a 434-byte image, else the editor's built-in file (hunk 2 0x1d8a) */
    if (io_load(pal, &pb, &plen) && plen >= 434) img = pb;
    else {
        free(pb); pb = NULL;
        if ((img = malloc(sizeof gui_def_palette)) != NULL) memcpy(img, gui_def_palette, sizeof gui_def_palette);
        missing = 1;
    }
    if (img) diff = gui_pal_patch(gp.rec[0], img, missing, npens);
    else diff = 1;
    if (pal[3] == ':') tell_vp(diff);                     /* ENV: only (0x12c0) */
    if (img) {
        u32 n = img == pb ? plen : 434;
        if (!put_file(pal, img, n)) { free(img); snprintf(m, sizeof m, TR(260, "Unable to open file\n\"%s\"."), pal); return m; }
        free(img);
    }
    return NULL;
}

static int pending(Page *p) { (void)p; return built && memcmp(&gp, &gp_snap, sizeof gp) != 0; }

static const char *write_gui(Page *p, int archive)        /* Save (0xc4e0, id 9) and Use (id 10) */
{
    const char *e;
    if (!built || (!p->shown && !pending(p))) return NULL;
    if (archive && (e = save_pair(F_ARC, P_ARC, -1)) != NULL) return e;
    if ((e = save_pair(F_ENV, P_ENV, -1)) != NULL) return e;
    gp_snap = gp;
    return NULL;
}

/* ---- the file operations of the host's menus -------------------------------------------------------- */
static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"), register char *path __asm("a1"))
{
    const char *e = NULL;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: e = load(path, NULL, 1, 1); choose(cur); break;                     /* Open (0xc810) */
    case 1: {                                                                    /* Save As (0xca7e) */
        LONG only = MUI_Request(app, win, 0, (STRPTR)TR(0, "GUI Preferences"), (STRPTR)"_Current|_All",
                                (STRPTR)TR(256, "Do you want to save only the\ncurrent screen's settings or to save\n"
                                "all screen settings?"));
        e = save_pair(path, NULL, only ? cur : -1);
        break;
    }
    case 2: gui_reset_rec(R(), npens, is_wb()); break;                          /* Reset To Defaults (0xcd8c) */
    case 3: e = load(F_ARC, P_ARC, 0, 1); choose(cur); break;                  /* Last Saved (0xceaa) */
    case 4:                                                                      /* Restore (0xd00e) */
        memcpy(backup, R(), 14); memcpy(backup + 174, R() + 174, 8);
        memcpy(R(), backup, GUI_REC);
        break;
    }
    if (e) say(e);
    show();
    return e ? 1 : 0;
}
static struct Hook fileop_hook[5];

/* ---- gadget events ------------------------------------------------------------------------------------ */
enum { E_PGCY = 1000, E_MODE0, E_MODE1, E_PENS, E_PAL, E_ABSREL, E_STYLE, E_BMDIR, E_SUB1, E_PART, E_LOCKALL,
       E_FREEALL, E_LOCKPAL, E_LOCKCY, E_LOCKAUTO, E_SCRSEL, E_SELLIST, E_SELSTR, E_SELCY, E_SELOK, E_SELDEL,
       E_SELCANCEL, E_RESCAN, E_DELALL, E_OPT = 2000, E_GLOB = 2100, E_TW = 2200 };

static void sel_show(void);
static void rescan(void);

static LONG ev_edit(struct Hook *h, Object *o, ULONG *args)
{
    int i = (int)args[0];
    LONG v = 0;
    (void)h;
    if (quiet || !built) return 0;
    if (i < NC2) {                                       /* a bound cycle or slider */
        ULONG a = c2[i].isslider ? MUIA_Numeric_Value : MUIA_Cycle_Active;
        get(o, a, &v);
        vset(&c2[i], (int)v);
        if (o == o_delay) { int k; for (k = 29; k <= 37; k++) if (o_c2[k]) set(o_c2[k], MUIA_Disabled, v == 51); }
        if (o == o_zmin && R()[225] > R()[226]) { R()[226] = R()[225]; nnset(o_zmax, MUIA_Numeric_Value, R()[226]); }
        if (o == o_zmax && R()[225] > R()[226]) { R()[225] = R()[226]; nnset(o_zmin, MUIA_Numeric_Value, R()[225]); }
        return 0;
    }
    if (i >= E_OPT && i < E_OPT + 33) {                   /* 0xab7a: eor of the item's mask */
        int k = i - E_OPT;
        u8 *d = R() + R_D + (op_word(k) ? 4 : 0);
        get(o, MUIA_Selected, &v);
        p32(d, v ? g32(d) | op_mask[k] : g32(d) & ~op_mask[k]);
        return 0;
    }
    if (i >= E_GLOB && i < E_GLOB + 7) {
        get(o, MUIA_Selected, &v);
        gp.flags = v ? gp.flags | gl_mask[i - E_GLOB] : gp.flags & ~gl_mask[i - E_GLOB];
        return 0;
    }
    switch (i) {
    case E_MODE0: get(o, MUIA_Cycle_Active, &v); fourcol = (int)v; show_pal(); show_pen(1); break;     /* 0xb8f2 */
    case E_MODE1:                                                                                      /* 0xbb2e */
        get(o, MUIA_Cycle_Active, &v);
        if (v) R()[167] |= 4; else R()[167] &= (u8)~4;
        pen_item = 0;
        quiet = 1; pens_list(); nnset(o_pens, MUIA_List_Active, 0); quiet = 0;
        show_pen(1); show_lock();
        break;
    case E_PENS: get(o, MUIA_List_Active, &v); if (v >= 0) { pen_item = (int)v; show_pen(1); } break;     /* 0xbb86 */
    case E_PAL: {                                                                                      /* 0xbc42 */
        int slot = slot_now();
        u8 *pens = pens_edit();
        get(o, PGA_Sel, &v);
        p16(pens + 2 * slot, gui_pen_click(g16(pens + 2 * slot), slot, (int)v, ncol_scr(), npens, is_wb()));
        show_pen(1); show_lock();
        break;
    }
    case E_ABSREL: {                                                                                   /* 0xbd34 */
        int slot = slot_now();
        get(o, MUIA_Cycle_Active, &v);
        p16(R() + R_PENS + 2 * slot, gui_pen_mode(g16(R() + R_PENS + 2 * slot), (int)v, slot, ncol_rec(), npens, is_wb()));
        break;
    }
    case E_STYLE:                                                                                      /* 0xbd50 */
        get(o, MUIA_List_Active, &v);
        if (v >= 0 && v < nstyles) snprintf((char *)R() + R_STYLE, 20, "%s", style_names[v]);
        break;
    case E_BMDIR: {                                                                                    /* 0xbda2 */
        struct FileRequester *fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE);
        if (!fr) break;
        if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(o), ASLFR_SleepWindow, TRUE,
                               ASLFR_TitleText, (ULONG)TR(79, "Select bitmap directory"),
                               ASLFR_InitialDrawer, (ULONG)(R() + R_BMDIR), ASLFR_DrawersOnly, TRUE,
                               ASLFR_RejectIcons, TRUE, TAG_DONE)) {
            char path[1200] = "";
            if (fr->fr_Drawer && fr->fr_Drawer[0]) {
                BPTR l = Lock((STRPTR)fr->fr_Drawer, ACCESS_READ);
                if (l) { NameFromLock(l, (STRPTR)path, sizeof path); UnLock(l); }
                else snprintf(path, sizeof path, "%s", fr->fr_Drawer);
            }
            snprintf((char *)R() + R_BMDIR, 76, "%s", path);         /* 75 characters (0x1916c, rec+695) */
            nnset(o_bmtxt, MUIA_Text_Contents, (ULONG)FilePart((STRPTR)R() + R_BMDIR));
        }
        MUI_FreeAslRequest(fr);
        break;
    }
    case E_SUB1: get(o, MUIA_Cycle_Active, &v); sub1 = (int)v; set(o_sub1pg, MUIA_Group_ActivePage, v); break;
    case E_PART: get(o, MUIA_List_Active, &v); if (v >= 0) { sub2 = (int)v; set(o_part_pg, MUIA_Group_ActivePage, v); } break;
    case E_LOCKALL: case E_FREEALL: {                                                            /* 0xc374 */
        int k;
        for (k = 0; k < lock_n; k++) {                    /* bug 4: the editor walks all 64 table bytes */
            int c = lock_tab[k];
            if (i == E_LOCKALL) R()[R_LOCKS + (c >> 3)] |= (u8)(1 << (c & 7));
            else R()[R_LOCKS + (c >> 3)] &= (u8)~(1 << (c & 7));
        }
        nnset(o_lock_cy, MUIA_Cycle_Active, i == E_LOCKALL);
        break;
    }
    case E_LOCKPAL: get(o, PGA_Sel, &v); lock_sel = (int)v; show_lock(); break;               /* 0xc3fa */
    case E_LOCKCY: {                                                                            /* 0xc476 */
        int c = lock_n ? lock_tab[lock_sel] : 0;
        get(o, MUIA_Cycle_Active, &v);
        if (lock_n) { if (v) R()[R_LOCKS + (c >> 3)] |= (u8)(1 << (c & 7)); else R()[R_LOCKS + (c >> 3)] &= (u8)~(1 << (c & 7)); }
        break;
    }
    case E_LOCKAUTO: get(o, MUIA_Selected, &v); if (v) R()[167] &= (u8)~8; else R()[167] |= 8; break;   /* 0xc4b6 */
    }
    return 0;
}
/* every edit of the record shown redraws the preview */
HOOK(ev_func)
{
    LONG r = ev_edit(h, o, args);
    if (!quiet && built) pv_changed();
    return r;
}
HOOKDEF(ev_hook, ev_func);

/* ---- the screen selector (0xae4e, a mode of the editor's window) ------------------------------------- */
static const char *rec_name(const u8 *r) { return r[R_PUB] ? (const char *)r + R_PUB : (const char *)r + R_TITLE; }

static void sel_fill(void)
{
    int i;
    quiet = 1;
    DoMethod(o_sel_list, MUIM_List_Clear);
    for (i = 0; i < gp.n; i++) DoMethod(o_sel_list, MUIM_List_InsertSingle, (ULONG)rec_name(gp.rec[i]), MUIV_List_Insert_Bottom);
    if (sel_idx >= gp.n) sel_idx = 0;
    nnset(o_sel_list, MUIA_List_Active, sel_idx);
    quiet = 0;
    sel_show();
}
static void sel_show(void)
{
    u8 *r = gp.rec[sel_idx];
    quiet = 1;
    nnset(o_sel_lab, MUIA_Text_Contents, (ULONG)(r[R_PUB] ? TR(202, "PubName pattern") : TR(201, "Title pattern")));
    nnset(o_sel_str, MUIA_String_Contents, (ULONG)rec_name(r));
    set(o_sel_str, MUIA_Disabled, sel_idx == 0);
    nnset(o_sel_cy, MUIA_Cycle_Active, r[167] & 1);
    quiet = 0;
}
static void rec_remove(int i)
{
    if (i <= 0 || i >= gp.n) return;
    memmove(gp.rec[i], gp.rec[i + 1], (size_t)(gp.n - i - 1) * GUI_REC);
    gp.n--;
    if (cur > i) cur--;
    if (sel_idx >= i && sel_idx > 0) sel_idx--;
}
/* 0xac3a: the temporary records go, every open screen with a title, 600 pixels wide or more, that no
 * record matches gets a temporary one (rec+14 bit 4: not saved until chosen) */
static void rescan(void)
{
    struct Screen *s;
    int i, k;
    char pn[80];
    for (i = gp.n - 1; i > 0; i--) if ((gp.rec[i][14] & 0x10) && i != cur) rec_remove(i);
    Forbid();
    for (s = IntuitionBase->FirstScreen; s && gp.n < GUI_MAXREC; s = s->NextScreen) {
        int pub = pub_name(s, pn, sizeof pn);
        if (!s->Title || s->Width < 600) continue;
        for (k = 0, i = 0; i < gp.n && !k; i++)               /* 0xdd2 */
            k = pub ? pat_match((char *)gp.rec[i] + R_PUB, pn) : pat_match((char *)gp.rec[i] + R_TITLE, (char *)s->Title);
        if (k) continue;
        memset(gp.rec[gp.n], 0, GUI_REC);
        rec_from_screen(gp.rec[gp.n], s, 1, 0);
        gp.rec[gp.n][14] |= 0x10;
        gp.n++;
    }
    Permit();
}
/* 0xace4: Delete */
static void sel_delete(void)
{
    u8 *r = gp.rec[sel_idx];
    struct Screen *s = rec_screen(r);
    char m[200];
    if (!s && sel_idx != cur && sel_idx != 0) { rec_remove(sel_idx); sel_fill(); return; }
    if (s && sel_idx != cur) rec_from_screen(r, s, 1, sel_idx == 0);
    if (!strcmp((char *)r + R_PUB, "Workbench") || sel_idx == 0)
        snprintf(m, sizeof m, "%s\n%s", TR(267, "Can't delete this screen definition."), TR(268, "The Workbench screen must always be present."));
    else if (sel_idx == cur)
        snprintf(m, sizeof m, "%s\n%s", TR(267, "Can't delete this screen definition."), TR(269, "You must first stop editing it."));
    else if (s && (r[14] & 0x10))
        snprintf(m, sizeof m, "%s\n%s", TR(267, "Can't delete this screen definition."), TR(270, "You must first close the screen."));
    else { r[14] |= 0x10; sel_fill(); return; }
    say(m);
}
HOOK(sel_func)
{
    LONG v = 0;
    (void)h;
    if (quiet || !built) return 0;
    switch ((int)args[0]) {
    case E_SCRSEL: {                                      /* "<": the selector (0xae4e) */
        struct Screen *ws = NULL;
        int i;
        rescan();
        sel_idx = cur;
        get(win, MUIA_Window_Screen, &ws);
        if (ws) for (i = 0; i < gp.n; i++) if (rec_screen(gp.rec[i]) == ws) { sel_idx = i; break; }
        sel_fill();
        set(o_main, MUIA_Group_ActivePage, 1);
        break;
    }
    case E_SELLIST: get(o, MUIA_List_Active, &v); if (v >= 0 && v < gp.n) { sel_idx = (int)v; sel_show(); } break;
    case E_SELSTR: {
        u8 *r = gp.rec[sel_idx];
        get(o, MUIA_String_Contents, &v);
        if (sel_idx && v) snprintf((char *)r + (r[R_PUB] ? R_PUB : R_TITLE), r[R_PUB] ? 80 : 256, "%s", (char *)v);
        sel_fill();
        break;
    }
    case E_SELCY: {                                       /* Patch / Ignore (rec+167 bit 0) */
        u8 *r = gp.rec[sel_idx];
        struct Screen *s;
        get(o, MUIA_Cycle_Active, &v);
        r[167] = (u8)((r[167] & ~1) | (v ? 1 : 0));
        if (v && (r[14] & 0x10)) { if ((s = rec_screen(r)) != NULL) rec_from_screen(r, s, 0, sel_idx == 0); rec_template(r, sel_idx == 0, 0); }
        sel_fill();
        break;
    }
    case E_SELOK:
        if (!(gp.rec[sel_idx][167] & 1) && sel_idx != cur) choose(sel_idx);
        set(o_main, MUIA_Group_ActivePage, 0);
        show();
        break;
    case E_SELDEL: sel_delete(); break;
    case E_RESCAN: rescan(); sel_fill(); break;
    case E_DELALL: {                                      /* 0xafac: all but the Workbench and the one edited */
        int i;
        for (i = gp.n - 1; i > 0; i--) if (i != cur) rec_remove(i);
        rescan();
        sel_fill();
        break;
    }
    case E_SELCANCEL: set(o_main, MUIA_Group_ActivePage, 0); show(); break;
    }
    return 0;
}
HOOKDEF(sel_hook, sel_func);

/* ---- Template options (0x9798) and Save/Use As Template (0xcc3c, 0x1ce0) ----------------------------- */
static int tw_archive;
static void tw_show(void)
{
    u8 *g = gp.gdef;
    u32 m = g32(g + 416), b = g32(g + 420);
    int auto_ = !(b & 1);
    quiet = 1;
    nnset(o_tw[0], MUIA_Radio_Active, auto_);
    nnset(o_tw[1], MUIA_Radio_Active, m == 1 ? 2 : m == 2 ? 1 : (int)m);
    nnset(o_tw[2], MUIA_Numeric_Value, g[216] ? g[216] : 1);
    nnset(o_tw[3], MUIA_Selected, (g[153] & 4) != 0);
    nnset(o_tw[4], MUIA_Selected, (b & 2) != 0);
    nnset(o_tw[5], MUIA_Selected, (b & 4) != 0);
    set(o_tw[1], MUIA_Disabled, auto_); set(o_tw[2], MUIA_Disabled, auto_); set(o_tw[4], MUIA_Disabled, auto_);
    quiet = 0;
}
static const char *put_template(const char *path)
{
    static char m[120];
    u8 *b = NULL, *o;
    u32 len = 0, ol = 0;
    int had = io_load(path, &b, &len);
    o = gui_put_template(had ? b : NULL, had ? len : 0, gp.gdef, &ol);
    free(b);
    if (!o) return TR(262, "Not enough memory.");
    if (!put_file(path, o, ol)) { free(o); snprintf(m, sizeof m, TR(260, "Unable to open file\n\"%s\"."), path); return m; }
    free(o);
    if (path[3] == ':') tell_vp(0);
    return NULL;
}
HOOK(tw_func)
{
    int i = (int)args[0];
    LONG v = 0;
    u8 *g = gp.gdef;
    (void)h;
    if (quiet) return 0;
    switch (i) {
    case 0: get(o, MUIA_Radio_Active, &v); p32(g + 420, v ? g32(g + 420) & ~1UL : g32(g + 420) | 1); tw_show(); break;
    case 1: get(o, MUIA_Radio_Active, &v); p32(g + 416, v == 1 ? 2 : v == 2 ? 1 : (u32)v); break;
    case 2: get(o, MUIA_Numeric_Value, &v); g[216] = (u8)v; break;
    case 3: get(o, MUIA_Selected, &v); g[153] = (u8)(v ? g[153] | 4 : g[153] & ~4); break;
    case 4: get(o, MUIA_Selected, &v); p32(g + 420, v ? g32(g + 420) | 2 : g32(g + 420) & ~2UL); break;
    case 5: get(o, MUIA_Selected, &v); p32(g + 420, v ? g32(g + 420) | 4 : g32(g + 420) & ~4UL); break;
    case 6: {                                             /* Proceed */
        u8 rgb[3 * GUI_NPEN];
        const char *e = NULL;
        int k;
        set(tw, MUIA_Window_Open, FALSE);
        for (k = 0; k < GUI_NPEN; k++) {
            int c = gui_pen_of(g16(R() + R_PENS + 2 * k), ncol_rec()) & 0xff;
            memcpy(rgb + 3 * k, R() + R_RGB + 3 * c, 3);
        }
        gui_template_from(g, R(), rgb);
        if (tw_archive) e = put_template(F_ARC);
        if (!e) e = put_template(F_ENV);
        if (e) say(e);
        break;
    }
    case 7:                                               /* Cancel: the template as it was */
        set(tw, MUIA_Window_Open, FALSE);
        memcpy(g, tw_save, 224); memcpy(g + 416, tw_save + 224, 8);
        break;
    }
    return 0;
}
HOOKDEF(tw_hook, tw_func);

static void tw_open(int archive)
{
    static const char *mx1[3], *mx2[5];
    int i;
    tw_archive = archive;
    memcpy(tw_save, gp.gdef, 224); memcpy(tw_save + 224, gp.gdef + 416, 8);
    if (!tw) {
        Object *proceed, *cancel;
        mx1[0] = TR(170, "Use current pen settings"); mx1[1] = TR(171, "Choose pens automatically"); mx1[2] = NULL;
        mx2[0] = TR(174, "Use fallback values"); mx2[1] = TR(173, "Use selected values"); mx2[2] = TR(172, "Find best match");
        mx2[3] = TR(294, "Allocate new color"); mx2[4] = NULL;
        tw = WindowObject, MUIA_Window_Title, TR(290, "Template options"), MUIA_Window_RefWindow, win,
            MUIA_Window_LeftEdge, MUIV_Window_LeftEdge_Centered, MUIA_Window_TopEdge, MUIV_Window_TopEdge_Centered,
            WindowContents, VGroup,
                Child, HGroup,
                    Child, VGroup, GroupFrameT(TR(291, "How to assign pens:")),
                        Child, o_tw[0] = RadioObject, MUIA_Radio_Entries, mx1, End,
                        Child, HGroup, Child, o_tw[3] = MUI_MakeObject(MUIO_Checkmark, NULL), Child, LLabel1(TR(289, "All pens")), Child, HSpace(0), End,
                        Child, HGroup, Child, o_tw[4] = MUI_MakeObject(MUIO_Checkmark, NULL), Child, LLabel1(TR(292, "Lock pens")), Child, HSpace(0), End,
                        Child, HGroup, Child, o_tw[5] = MUI_MakeObject(MUIO_Checkmark, NULL), Child, LLabel1(TR(296, "Allow nameless screens")), Child, HSpace(0), End,
                        End,
                    Child, VGroup, GroupFrameT(TR(293, "Resolve bad/missing pens:")),
                        Child, o_tw[1] = RadioObject, MUIA_Radio_Entries, mx2, End,
                        Child, HGroup, Child, Label1(TR(295, "Bitplane threshold")), Child, o_tw[2] = slider(1, 8, 0), End,
                        End,
                    End,
                Child, HGroup,
                    Child, proceed = MUI_MakeObject(MUIO_Button, (ULONG)TR(297, "Proceed")),
                    Child, HSpace(0),
                    Child, cancel = MUI_MakeObject(MUIO_Button, (ULONG)TR(165, "Cancel")),
                    End,
                End,
            End;
        if (!tw) return;
        DoMethod(app, OM_ADDMEMBER, (ULONG)tw);
        DoMethod(o_tw[0], MUIM_Notify, MUIA_Radio_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tw_hook, 0);
        DoMethod(o_tw[1], MUIM_Notify, MUIA_Radio_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tw_hook, 1);
        DoMethod(o_tw[2], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tw_hook, 2);
        for (i = 3; i <= 5; i++)
            DoMethod(o_tw[i], MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tw_hook, i);
        DoMethod(proceed, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tw_hook, 6);
        DoMethod(cancel, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tw_hook, 7);
        DoMethod(tw, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tw_hook, 7);
    }
    tw_show();
    set(tw, MUIA_Window_Open, TRUE);
}

HOOK(menu_func)
{
    (void)o; (void)args;
    switch ((int)(LONG)h->h_Data) {
    case 0: tw_open(1); break;                            /* Save As Template... */
    case 1: tw_open(0); break;                            /* Use As Template... */
    case 2: rec_template(R(), is_wb(), 1); show(); break; /* Recall Template (0xd0d2) */
    case 3:                                               /* Color Palette... (0xd334), Workbench only */
        if (!is_wb()) { DisplayBeep(NULL); break; }
        {
            BPTR in = Open((STRPTR)"NIL:", MODE_NEWFILE);
            if (SystemTags((STRPTR)"SYS:Prefs/Palette", SYS_Input, (ULONG)in, SYS_Output, 0, SYS_Asynch, TRUE,
                           NP_StackSize, 8000, TAG_DONE) != 0 && in) Close(in);
        }
        break;
    }
    return 0;
}
static struct Hook mhook[4];

/* ---- the page ---------------------------------------------------------------------------------------- */
static void watch(Object *o, ULONG attr, struct Hook *hk, int i)
{
    if (o) DoMethod(o, MUIM_Notify, attr, attr == MUIA_Pressed ? FALSE : MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                    (ULONG)hk, i);
}
static const char **labels(const u16 *ids, const char *const *defs, int n)
{
    const char **l = malloc(sizeof(char *) * (n + 1));
    int i;
    if (!l) return NULL;
    for (i = 0; i < n; i++) l[i] = ids ? TR(ids[i], defs[i]) : defs[i];
    l[n] = NULL;
    return l;
}
static Object *cyc(int idx, int off, int bit, int kind, const u16 *ids, const char *const *defs, int n)
{
    Object *o = CycleObject, MUIA_Cycle_Entries, labels(ids, defs, n), MUIA_CycleChain, 1, End;
    c2[idx].off = off; c2[idx].bit = bit; c2[idx].kind = kind; c2[idx].isslider = 0;
    if (o) watch(o, MUIA_Cycle_Active, &ev_hook, idx);
    if (idx >= nc2) nc2 = idx + 1;
    return o_c2[idx] = o;
}
static Object *sld(int idx, int off, int kind, int min, int max)
{
    Object *o = slider(min, max, 0);
    c2[idx].off = off; c2[idx].bit = 0; c2[idx].kind = kind; c2[idx].isslider = 1;
    if (o) { set(o, MUIA_CycleChain, 1); watch(o, MUIA_Numeric_Value, &ev_hook, idx); }
    if (idx >= nc2) nc2 = idx + 1;
    return o_c2[idx] = o;
}
static Object *head(int id, const char *def)
{
    char *t = malloc(80);
    if (t) snprintf(t, 80, "\33c\33b%s", TR(id, def));
    return TextObject, MUIA_Text_Contents, (ULONG)t, End;
}
static Object *lrow(int id, const char *def, Object *g)
{
    return HGroup, Child, Label1(TR(id, def)), Child, g, End;
}

static void styles(void)                                  /* 0xf3a: LIBS:GUIStyles/#?.style */
{
    struct DevProc *dp = NULL;
    char drawers[8][256];
    int nd = 0, i;
    nstyles = 0;
    /* every drawer of LIBS: (bug 3: the editor skips the first one). Not NameFromLock under LockDosList as the
     * editor walks the assign: a packet sent while the list is locked can deadlock with a handler (27.12.2026,
     * V4 Standalone: the page never opened and the list stayed locked); GetDeviceProc gives each drawer of a
     * multi-assign in turn, the previous one freed by the next call */
    while (nd < 8 && (dp = GetDeviceProc((STRPTR)"LIBS:", dp)) != NULL)
        if (dp->dvp_Lock && NameFromLock(dp->dvp_Lock, (STRPTR)drawers[nd], 256)) nd++;
    if (dp) FreeDeviceProc(dp);
    for (i = 0; i < nd; i++) {
        struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
        BPTR l;
        AddPart((STRPTR)drawers[i], (STRPTR)"GUIStyles", 256);
        if (fib && (l = Lock((STRPTR)drawers[i], ACCESS_READ)) != 0) {
            if (Examine(l, fib) && fib->fib_DirEntryType > 0)
                while (ExNext(l, fib) && nstyles < 64) {
                    size_t n = strlen((char *)fib->fib_FileName);
                    if (n > 6 && !Stricmp((STRPTR)fib->fib_FileName + n - 6, (STRPTR)".style")) {
                        snprintf(style_names[nstyles], sizeof style_names[0], "%.*s", (int)(n - 6), (char *)fib->fib_FileName);
                        nstyles++;
                    }
                }
            UnLock(l);
        }
        if (fib) FreeDosObject(DOS_FIB, fib);
    }
}

static Object *page(Page *p)
{
    static const u16 pg_id[4] = { 67, 68, 69, 70 }, m0_id[2] = { 71, 72 }, m1_id[2] = { 288, 289 }, ar_id[2] = { 73, 74 },
        s1_id[3] = { 80, 81, 82 }, wt_id[3] = { 95, 96, 97 }, part_id[6] = { 98, 99, 100, 101, 102, 103 },
        fr3[3] = { 107, 108, 109 }, fr2[2] = { 108, 109 }, fe[2] = { 110, 111 }, st6[6] = { 112, 114, 115, 116, 117, 118 },
        sty6[6] = { 113, 114, 115, 116, 117, 118 }, hf[2] = { 119, 120 }, hp[4] = { 121, 122, 123, 124 }, rr[2] = { 125, 126 },
        sd[2] = { 127, 128 }, sb[2] = { 129, 130 }, asp[2] = { 132, 133 }, side[2] = { 134, 135 }, shi[2] = { 136, 137 },
        pb[4] = { 142, 143, 144, 145 }, af[3] = { 146, 147, 148 }, ts[2] = { 149, 150 }, pw[4] = { 151, 152, 306, 307 },
        bm[3] = { 282, 283, 284 }, ef[2] = { 111, 110 }, dis1[2] = { 153, 287 }, dis2[2] = { 153, 154 }, lk[2] = { 155, 156 },
        sht[2] = { 157, 158 }, fl[2] = { 160, 161 }, pi[2] = { 203, 204 };
    static const char *const pg_d[4] = { "Pens", "System", "GadTools", "Color locking" }, *const m0_d[2] = { "Multicolor", "Four-color" },
        *const m1_d[2] = { "Custom pens only", "All pens" }, *const ar_d[2] = { "Absolute", "Relative" },
        *const s1_d[3] = { "Gadget sizes", "Border sizes", "Titlebar height" },
        *const wt_d[3] = { "Left side", "Center (rel.)", "Center (abs.)" },
        *const part_d[6] = { "Prop knob", "Prop container", "Prop buttons", "Cycle", "String", "Misc" },
        *const fr3_d[3] = { "Old frame", "Default frame", "Button frame" }, *const fr2_d[2] = { "Default frame", "Button frame" },
        *const fe_d[2] = { "Filled frame", "EdgesOnly frame" },
        *const st6_d[6] = { "Clean style", "XEN style", "XEN2 style", "Fut./Flat style", "Nova style", "NeXTStep style" },
        *const sty6_d[6] = { "Standard style", "XEN style", "XEN2 style", "Fut./Flat style", "Nova style", "NeXTStep style" },
        *const hf_d[2] = { "Solid fill", "Dithered fill" }, *const hp_d[4] = { "Shine pen", "Fill pen", "Foreground pen", "Background pen" },
        *const rr_d[2] = { "Raised look", "Recessed look" }, *const sd_d[2] = { "Single border", "Double border" },
        *const sb_d[2] = { "Solid backfill", "Dither backfill" }, *const asp_d[2] = { "Ignore aspect", "Square aspect" },
        *const side_d[2] = { "Same side", "Opposite sides" }, *const shi_d[2] = { "Don't shift im.", "Shift image" },
        *const pb_d[4] = { "Center on item", "Put below", "Center & shadow", "Below & shadow" },
        *const af_d[3] = { "No active frame", "Raised active", "Recessed active" }, *const ts_d[2] = { "Transient", "Sticky" },
        *const pw_d[4] = { "Partial width", "Full width", "Partial & transp.", "Full & transp." },
        *const bm_d[3] = { "Use window", "Direct blit", "Blit & lock" }, *const ef_d[2] = { "EdgesOnly frame", "Filled frame" },
        *const dis1_d[2] = { "Normal disable", "Special disable" }, *const dis2_d[2] = { "Normal disable", "Text 3D disable" },
        *const lk_d[2] = { "Standard look", "XEN look" }, *const sht_d[2] = { "Don't shift text", "Shift text" },
        *const fl_d[2] = { "Free", "Locked" }, *const pi_d[2] = { "Patch", "Ignore" };
    static const char *frames[20];
    static const char *const frame_names[18] = { "Standard", "Enhanced", "GadTools 1", "GadTools 2", "GadTools 3", "GadTools 4",
        "Borderless", "Simple 1", "Simple 2", "Simple 3", "Simple 4", "Filled 1", "Filled 2", "Filled 3", "Filled 4",
        "Recessed 1", "Recessed 2", NULL };
    Object *pg0, *pg1, *pg2, *pg3, *opts, *glob, *selpg, *ed, *g, *b_sel, *b, *sel_ok, *sel_del, *sel_cancel, *b_rescan, *b_delall,
        *o_lockall, *o_freeall, *sp2[6];
    struct Library *ib;
    struct Screen *ps;
    int i;
    p->wintitle = TR(0, "GUI Preferences");
    /* 0xd900: 13 pens when intuition's lib_Version (IntuitionBase+20) is 47 or more; not OpenLibrary(47),
     * which succeeds on the V4 although the library says 41 (measured 24.11) */
    npens = 12;
    if ((ib = OpenLibrary((STRPTR)"intuition.library", 0)) != NULL) { if (ib->lib_Version >= 47) npens = 13; CloseLibrary(ib); }
    if ((ps = LockPubScreen(NULL)) != NULL) {
        scr_depth = GetBitMapAttr(ps->RastPort.BitMap, BMA_DEPTH);
        if (scr_depth > 8) scr_depth = 8;
        UnlockPubScreen(NULL, ps);
    }
    if (!pal_mcc) pal_mcc = MUI_CreateCustomClass(NULL, MUIC_Area, NULL, sizeof(struct PalData), (APTR)pal_dispatch);
    if (!delay_mcc) delay_mcc = MUI_CreateCustomClass(NULL, MUIC_Slider, NULL, 4, (APTR)delay_dispatch);
    if (!pv_mcc) pv_mcc = MUI_CreateCustomClass(NULL, MUIC_Area, NULL, 4, (APTR)pv_dispatch);
    if (!pal_mcc || !delay_mcc || !pv_mcc) return NULL;
    /* start (0xe750): the template's defaults, ENV:Sys/gui.prefs with ENV:Sys/palette.prefs */
    memset(&gp, 0, sizeof gp);
    gui_gdef_defaults(gp.gdef, npens);
    {
        const char *e = load(F_ENV, P_ENV, 0, 0);
        if (e) say(e);
    }
    choose(0);
    gp_snap = gp;
    styles();
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    for (i = 0; i < 4; i++) { mhook[i].h_Entry = (APTR)menu_func; mhook[i].h_Data = (APTR)(LONG)i; }
    {
        static char k[5];
        p->menu[0].label = (const char *)NM_BARLABEL;
        p->menu[1].label = cat_menu(CATALOG, 178, "Save As Template...", &k[0]); p->menu[1].key = "T"; p->menu[1].hook = &mhook[0];
        p->menu[2].label = cat_menu(CATALOG, 179, "Use As Template...", &k[1]); p->menu[2].key = "Y"; p->menu[2].hook = &mhook[1];
        p->menu[3].label = (const char *)NM_BARLABEL;
        p->menu[4].label = cat_menu(CATALOG, 302, "Color Palette...", &k[2]); p->menu[4].key = "P"; p->menu[4].hook = &mhook[3];
        p->edit[0].label = cat_menu(CATALOG, 186, "Recall Template", NULL); p->edit[0].key = "C"; p->edit[0].hook = &mhook[2];
        p->edit_after = 1;
        /* Settings/Show Preview? (0xd1a2), checked unless NOPREVIEW */
        p->setmenu.title = cat_menu(CATALOG, 311, "Show Preview?", &k[3]);
        p->setmenu.item[0] = NULL;
        p->setmenu.item[1] = k[3] ? &k[3] : "H";
        p->setmenu.checked = pv_show;
        p->setmenu.hook = &pv_menu_hook;
    }
    nc2 = 0;
    frames[0] = TR(77, "Auto");
    for (i = 0; i < 18; i++) frames[i + 1] = frame_names[i];
    /* page 0, Pens (0x3bc8) */
    pg0 = VGroup,
        Child, o_modepg = PageGroup,
            Child, o_mode[0] = CycleObject, MUIA_Cycle_Entries, labels(m0_id, m0_d, 2), MUIA_CycleChain, 1, End,
            Child, o_mode[1] = CycleObject, MUIA_Cycle_Entries, labels(m1_id, m1_d, 2), MUIA_CycleChain, 1, End,
            End,
        Child, ListviewObject, MUIA_CycleChain, 1, MUIA_Listview_List, o_pens = str_list(), End,
        Child, o_pdesc = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
        Child, o_pal = NewObject(pal_mcc->mcc_Class, NULL, TextFrame, PGA_Count, 4, TAG_DONE),
        Child, o_absrel = CycleObject, MUIA_Cycle_Entries, labels(ar_id, ar_d, 2), MUIA_CycleChain, 1, End,
        End;
    /* page 1, System (0x3f66) */
    {
        Object *sz0, *sz1, *sz2;
        sz0 = VGroup,
            Child, head(83, "Sizing gadget"),
            Child, lrow(85, "Width", sld(1, 158, V_WORD, 10, 32)), Child, lrow(86, "Height", sld(2, 160, V_WORD, 10, 32)),
            Child, head(84, "Arrow gadgets"),
            Child, lrow(85, "Width", sld(3, 162, V_WORD, 10, 32)), Child, lrow(86, "Height", sld(4, 164, V_WORD, 10, 32)),
            End;
        sz1 = VGroup,
            Child, head(87, "Sides borders"),
            Child, lrow(89, "Left", sld(5, 168, V_BYTE, 1, 10)), Child, lrow(90, "Right", sld(6, 169, V_BYTE, 1, 10)),
            Child, head(88, "Top/bottom borders"),
            Child, lrow(91, "Top", sld(7, 170, V_BYTE, 1, 10)), Child, lrow(92, "Bottom", sld(8, 171, V_BYTE, 1, 10)),
            End;
        sz2 = VGroup,
            Child, head(93, "Height increment"),
            Child, lrow(305, "Window", sld(9, 172, V_PLUS2, 0, 8)), Child, lrow(304, "Screen", sld(10, 231, V_PLUS2, 0, 8)),
            Child, VSpace(0),
            End;
        pg1 = VGroup,
            Child, VGroup, GroupFrameT(TR(75, "Gadget style")),
                Child, ListviewObject, MUIA_CycleChain, 1, MUIA_Listview_List, o_style = str_list(), End,
                End,
            Child, HGroup,
                Child, Label2(TR(78, "Bitmaps")),
                Child, o_bmtxt = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
                Child, b = MUI_MakeObject(MUIO_Button, (ULONG)"?"),
                End,
            Child, HGroup, Child, Label2(TR(76, "Frame")), Child, cyc(0, 173, 0, V_FRAME, NULL, frames, 18), End,
            Child, o_sub1 = CycleObject, MUIA_Cycle_Entries, labels(s1_id, s1_d, 3), MUIA_CycleChain, 1, End,
            Child, o_sub1pg = PageGroup, Child, sz0, Child, sz1, Child, sz2, End,
            Child, VGroup, GroupFrameT(TR(94, "Window titles")), Child, cyc(11, 166, 0, V_BYTE, wt_id, wt_d, 3), End,
            End;
        for (i = 0; i < nstyles; i++) DoMethod(o_style, MUIM_List_InsertSingle, (ULONG)style_names[i], MUIV_List_Insert_Bottom);
        watch(b, MUIA_Pressed, &ev_hook, E_BMDIR);
    }
    /* page 2, GadTools (0x4908) */
    sp2[0] = VGroup, Child, head(104, "Appearance"),
        Child, cyc(12, 186, 0, V_BYTE, fr3, fr3_d, 3), Child, cyc(13, 187, 0, V_BYTE, fe, fe_d, 2), Child, cyc(14, 188, 0, V_BYTE, st6, st6_d, 6),
        Child, head(105, "Highlight options"),
        Child, cyc(15, 189, 0, V_BYTE, hf, hf_d, 2), Child, cyc(16, 190, 0, V_BYTE, hp, hp_d, 4), Child, cyc(17, 191, 0, V_BYTE, rr, rr_d, 2), Child, VSpace(0), End;
    sp2[1] = VGroup, Child, head(104, "Appearance"),
        Child, cyc(18, 192, 0, V_BYTE, fr2, fr2_d, 2), Child, cyc(19, 193, 0, V_BYTE, fe, fe_d, 2), Child, cyc(20, 194, 0, V_BYTE, sd, sd_d, 2),
        Child, cyc(21, 195, 0, V_BYTE, sb, sb_d, 2), Child, lrow(131, "Thickness", sld(22, 196, V_BYTE, 0, 4)), Child, VSpace(0), End;
    sp2[2] = VGroup, Child, head(104, "Appearance"),
        Child, cyc(23, 197, 0, V_BYTE, asp, asp_d, 2), Child, cyc(24, 198, 0, V_BYTE, sty6, sty6_d, 6), Child, cyc(25, 199, 0, V_BYTE, side, side_d, 2),
        Child, head(105, "Highlight options"), Child, cyc(26, 200, 0, V_BYTE, shi, shi_d, 2), Child, VSpace(0), End;
    o_delay = NewObject(delay_mcc->mcc_Class, NULL, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 51, MUIA_CycleChain, 1, TAG_DONE);
    c2[28].off = 221; c2[28].kind = V_BYTE; c2[28].isslider = 1; o_c2[28] = o_delay;
    if (o_delay) watch(o_delay, MUIA_Numeric_Value, &ev_hook, 28);
    sp2[3] = VGroup, Child, head(104, "Appearance"), Child, cyc(27, 220, 0, V_BYTE, sty6, sty6_d, 6),
        Child, head(106, "Pop-up behavior"), Child, lrow(138, "Delay", o_delay),
        Child, cyc(29, 0, 0, V_POP62, pb, pb_d, 4), Child, cyc(30, 0, 0, V_POP63, af, af_d, 3), Child, cyc(31, 217, 4, V_BIT, ts, ts_d, 2),
        Child, cyc(32, 0, 0, V_POP65, pw, pw_d, 4), Child, cyc(33, 224, 0, V_BYTE, bm, bm_d, 3),
        Child, lrow(285, "Min. zoom time", o_zmin = sld(34, 225, V_BYTE, 0, 50)),
        Child, lrow(286, "Max. zoom time", o_zmax = sld(35, 226, V_BYTE, 0, 50)),
        Child, lrow(140, "Min. # of items", sld(36, 222, V_BYTE, 1, 10)),
        Child, lrow(141, "Item height incr.", sld(37, 223, V_BYTE, 0, 10)), Child, VSpace(0), End;
    sp2[4] = VGroup, Child, head(104, "Appearance"), Child, cyc(38, 217, 2, V_BIT, ef, ef_d, 2),
        Child, cyc(39, 216, 2, V_BIT, dis1, dis1_d, 2), Child, VSpace(0), End;
    sp2[5] = VGroup, Child, head(104, "Appearance"), Child, cyc(40, 217, 0, V_BIT, dis2, dis2_d, 2), Child, cyc(41, 216, 0, V_BIT, lk, lk_d, 2),
        Child, head(105, "Highlight options"), Child, cyc(42, 217, 1, V_BIT, sht, sht_d, 2), Child, VSpace(0), End;
    if (nc2 < 43) nc2 = 43;
    pg2 = HGroup,
        Child, ListviewObject, MUIA_CycleChain, 1, MUIA_Listview_List, o_part = str_list(), End,
        Child, o_part_pg = PageGroup, Child, sp2[0], Child, sp2[1], Child, sp2[2], Child, sp2[3], Child, sp2[4], Child, sp2[5], End,
        End;
    for (i = 0; i < 6; i++) DoMethod(o_part, MUIM_List_InsertSingle, (ULONG)TR(part_id[i], part_d[i]), MUIV_List_Insert_Bottom);
    /* page 3, Color locking (0x5c32) */
    pg3 = o_lock_grp = VGroup,
        Child, HGroup,
            Child, o_lockall = MUI_MakeObject(MUIO_Button, (ULONG)TR(298, "Lock all")),
            Child, o_freeall = MUI_MakeObject(MUIO_Button, (ULONG)TR(299, "Free all")),
            End,
        Child, o_lock_pal = NewObject(pal_mcc->mcc_Class, NULL, TextFrame, PGA_Count, 0, TAG_DONE),
        Child, o_lock_num = TextObject, TextFrame, MUIA_Text_PreParse, "\33c", End,
        Child, o_lock_cy = CycleObject, MUIA_Cycle_Entries, labels(fl, fl_d, 2), MUIA_CycleChain, 1, End,
        Child, HGroup, Child, HSpace(0), Child, o_lock_auto = MUI_MakeObject(MUIO_Checkmark, NULL),
            Child, LLabel1(TR(300, "Auto lock std")), Child, HSpace(0), End,
        Child, VSpace(0),                 /* else this page caps the height of all the pages */
        End;
    /* the options list (id 8) and the Global menu */
    opts = VirtgroupObject, End;
    for (i = 0; i < 33; i++) {
        const char *t = TR(op_id[i] == 251 && npens > 12 ? 316 : op_id[i], op_def[i]);
        if (!op_mask[i]) {
            if (i) DoMethod(opts, OM_ADDMEMBER, (ULONG)VSpace(4));
            DoMethod(opts, OM_ADDMEMBER, (ULONG)(o_opt[i] = head(op_id[i], t)));
            continue;
        }
        o_opt[i] = MUI_MakeObject(MUIO_Checkmark, NULL);
        DoMethod(opts, OM_ADDMEMBER, (ULONG)(HGroup, Child, o_opt[i], Child, LLabel1(t), Child, HSpace(0), End));
        watch(o_opt[i], MUIA_Selected, &ev_hook, E_OPT + i);
    }
    glob = ColGroup(2), GroupFrameT(TR(189, "Global")), End;
    for (i = 0; i < 7; i++) {
        o_glob[i] = MUI_MakeObject(MUIO_Checkmark, NULL);
        DoMethod(glob, OM_ADDMEMBER, (ULONG)(HGroup, Child, o_glob[i], Child, LLabel1(cat_menu(CATALOG, gl_id[i], gl_def[i] + 2, NULL)),
                                                    Child, HSpace(0), End));
        watch(o_glob[i], MUIA_Selected, &ev_hook, E_GLOB + i);
    }
    DoMethod(glob, OM_ADDMEMBER, (ULONG)HSpace(0));
    ed = VGroup,
        Child, HGroup,
        Child, VGroup, MUIA_Weight, 120,
            Child, o_pgcy = CycleObject, MUIA_Cycle_Entries, labels(pg_id, pg_d, 4), MUIA_CycleChain, 1, End,
            Child, o_pages = PageGroup, Child, pg0, Child, pg1, Child, pg2, Child, pg3, End,
            End,
        Child, VGroup,
            /* the preview (gadget 6), at the top of the right column above the options, as in the editor's window */
            Child, HGroup, Child, HSpace(0), Child, o_prev = NewObject(pv_mcc->mcc_Class, NULL, TAG_DONE), Child, HSpace(0), End,
            Child, HGroup, GroupFrameT(TR(162, "Options for frames and windows")),
                Child, ScrollgroupObject, MUIA_Scrollgroup_FreeHoriz, FALSE, MUIA_Scrollgroup_Contents, opts, End,
                /* at least about six options shown, as the editor's list (a virtual group alone opens two high) */
                Child, RectangleObject, MUIA_FixWidth, 0, MUIA_FixHeightTxt, "\n\n\n\n\n\n\n\n\n\n", End,
                End,
            Child, glob,
            End,
        End,
        End;
    /* the screen selector (0x6576) */
    selpg = VGroup, GroupFrameT(TR(198, "Select a screen")),
        Child, HGroup,
            Child, b_rescan = MUI_MakeObject(MUIO_Button, (ULONG)TR(199, "Rescan")),
            Child, b_delall = MUI_MakeObject(MUIO_Button, (ULONG)TR(200, "Delete all")),
            End,
        Child, ListviewObject, MUIA_CycleChain, 1, MUIA_Listview_List, o_sel_list = str_list(), End,
        Child, HGroup,
            Child, o_sel_lab = TextObject, MUIA_Text_SetMin, TRUE, End,
            Child, o_sel_str = StringObject, StringFrame, MUIA_String_MaxLen, 80, MUIA_CycleChain, 1, End,
            Child, o_sel_cy = CycleObject, MUIA_Cycle_Entries, labels(pi, pi_d, 2), MUIA_CycleChain, 1, End,
            End,
        Child, HGroup,
            Child, sel_ok = MUI_MakeObject(MUIO_Button, (ULONG)TR(205, "OK")),
            Child, sel_del = MUI_MakeObject(MUIO_Button, (ULONG)TR(206, "Delete")),
            Child, sel_cancel = MUI_MakeObject(MUIO_Button, (ULONG)TR(165, "Cancel")),
            End,
        End;
    g = VGroup,
        Child, HGroup,
            Child, o_name = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
            Child, b_sel = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
                MUIA_Text_Contents, "<", MUIA_Text_PreParse, "\33c", MUIA_Text_SetMax, TRUE, MUIA_HorizWeight, 0, End,
            End,
        Child, o_main = PageGroup, Child, ed, Child, selpg, End,
        End;
    if (!g) return NULL;
    watch(o_pgcy, MUIA_Cycle_Active, &ev_hook, E_PGCY);
    DoMethod(o_pgcy, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, (ULONG)o_pages, 3, MUIM_Set, MUIA_Group_ActivePage, MUIV_TriggerValue);
    watch(o_mode[0], MUIA_Cycle_Active, &ev_hook, E_MODE0);
    watch(o_mode[1], MUIA_Cycle_Active, &ev_hook, E_MODE1);
    watch(o_pens, MUIA_List_Active, &ev_hook, E_PENS);
    watch(o_pal, PGA_Sel, &ev_hook, E_PAL);
    watch(o_absrel, MUIA_Cycle_Active, &ev_hook, E_ABSREL);
    watch(o_style, MUIA_List_Active, &ev_hook, E_STYLE);
    watch(o_sub1, MUIA_Cycle_Active, &ev_hook, E_SUB1);
    watch(o_part, MUIA_List_Active, &ev_hook, E_PART);
    watch(o_lockall, MUIA_Pressed, &ev_hook, E_LOCKALL);
    watch(o_freeall, MUIA_Pressed, &ev_hook, E_FREEALL);
    watch(o_lock_pal, PGA_Sel, &ev_hook, E_LOCKPAL);
    watch(o_lock_cy, MUIA_Cycle_Active, &ev_hook, E_LOCKCY);
    watch(o_lock_auto, MUIA_Selected, &ev_hook, E_LOCKAUTO);
    watch(b_sel, MUIA_Pressed, &sel_hook, E_SCRSEL);
    watch(o_sel_list, MUIA_List_Active, &sel_hook, E_SELLIST);
    watch(o_sel_str, MUIA_String_Acknowledge, &sel_hook, E_SELSTR);
    watch(o_sel_cy, MUIA_Cycle_Active, &sel_hook, E_SELCY);
    watch(sel_ok, MUIA_Pressed, &sel_hook, E_SELOK);
    watch(sel_del, MUIA_Pressed, &sel_hook, E_SELDEL);
    watch(sel_cancel, MUIA_Pressed, &sel_hook, E_SELCANCEL);
    watch(b_rescan, MUIA_Pressed, &sel_hook, E_RESCAN);
    watch(b_delall, MUIA_Pressed, &sel_hook, E_DELALL);
    nnset(o_part, MUIA_List_Active, 0);
    built = 1;
    show();
    return g;
}

static void ex(void)
{
    built = 0;
    tw = NULL;
    if (pal_mcc) { MUI_DeleteCustomClass(pal_mcc); pal_mcc = NULL; }
    if (delay_mcc) { MUI_DeleteCustomClass(delay_mcc); delay_mcc = NULL; }
    o_prev = NULL;
    if (pv_mcc) { MUI_DeleteCustomClass(pv_mcc); pv_mcc = NULL; }
}
#endif

static const Module mod = {
    .name = "VisualPrefs", .title = "VisualPrefs", .version = "0.6", .kind = MK_ACTION, .editor = "SYS:Prefs/GUI",
    .categories = AP_CATEGORY_LOOK, .wintitle = "GUI Preferences",
    .page = PAGE(page), .exit = EXIT(ex), .write = WRITE(write_gui),
};
AP_INFO("Renaud Schweingruber",
        "GUI 41.33, VisualPrefs (Massimo Tantignone)",
        "The look of windows and gadgets drawn by VisualPrefs (ENV:Sys/gui.prefs) and the Workbench pens it keeps in palette.prefs.")
AP_MODULE(mod, VisualPrefs, "0.6 (27.12.2026)")
