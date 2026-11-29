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
/* ===================================================================================================
 * The page. Layout of the editor's main window (0x6150 + 0x3acc): the screen being edited and "<" (the
 * screen selector, a mode of the window: here a page of its own), the page cycle Pens / System / GadTools /
 * Color locking, and the options list "Options for frames and windows". Its menus: Project Save As
 * Template..., Use As Template..., Extras Color Palette... (Project menu here), Edit Recall Template, Global
 * (a group of checkmarks here, the host has no such menu). The editor's live preview is not carried over.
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

HOOK(ev_func)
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
    struct DosList *dl;
    char drawers[8][256];
    int nd = 0, i;
    nstyles = 0;
    if ((dl = LockDosList(LDF_ASSIGNS | LDF_READ)) != NULL) {
        if ((dl = FindDosEntry(dl, (STRPTR)"LIBS", LDF_ASSIGNS)) != NULL) {
            struct AssignList *al;
            if (dl->dol_Lock && NameFromLock(dl->dol_Lock, (STRPTR)drawers[nd], 256)) nd++;   /* bug 3: the editor skips this one */
            for (al = (struct AssignList *)BADDR(dl->dol_misc.dol_assign.dol_List); al && nd < 8; al = al->al_Next)
                if (NameFromLock(al->al_Lock, (STRPTR)drawers[nd], 256)) nd++;
        }
        UnLockDosList(LDF_ASSIGNS | LDF_READ);
    }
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
    if (!pal_mcc || !delay_mcc) return NULL;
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
        static char k[3];
        p->menu[0].label = (const char *)NM_BARLABEL;
        p->menu[1].label = cat_menu(CATALOG, 178, "Save As Template...", &k[0]); p->menu[1].key = "T"; p->menu[1].hook = &mhook[0];
        p->menu[2].label = cat_menu(CATALOG, 179, "Use As Template...", &k[1]); p->menu[2].key = "Y"; p->menu[2].hook = &mhook[1];
        p->menu[3].label = (const char *)NM_BARLABEL;
        p->menu[4].label = cat_menu(CATALOG, 302, "Color Palette...", &k[2]); p->menu[4].key = "P"; p->menu[4].hook = &mhook[3];
        p->edit[0].label = cat_menu(CATALOG, 186, "Recall Template", NULL); p->edit[0].key = "C"; p->edit[0].hook = &mhook[2];
        p->edit_after = 1;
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
        Child, cyc(15, 189, 0, V_BYTE, hf, hf_d, 2), Child, cyc(16, 190, 0, V_BYTE, hp, hp_d, 4), Child, cyc(17, 191, 0, V_BYTE, rr, rr_d, 2), End;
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
        Child, lrow(141, "Item height incr.", sld(37, 223, V_BYTE, 0, 10)), End;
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
    ed = HGroup,
        Child, VGroup, MUIA_Weight, 120,
            Child, o_pgcy = CycleObject, MUIA_Cycle_Entries, labels(pg_id, pg_d, 4), MUIA_CycleChain, 1, End,
            Child, o_pages = PageGroup, Child, pg0, Child, pg1, Child, pg2, Child, pg3, End,
            End,
        Child, VGroup,
            Child, ScrollgroupObject, GroupFrameT(TR(162, "Options for frames and windows")), MUIA_Scrollgroup_FreeHoriz, FALSE,
                MUIA_Scrollgroup_Contents, opts, End,
            Child, glob,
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
}
#endif

static const Module mod = {
    .name = "VisualPrefs", .title = "VisualPrefs", .version = "0.5", .kind = MK_ACTION, .editor = "SYS:Prefs/GUI",
    .categories = AP_CATEGORY_LOOK, .wintitle = "GUI Preferences",
    .page = PAGE(page), .exit = EXIT(ex), .write = WRITE(write_gui),
};
AP_INFO("Renaud Schweingruber",
        "GUI 41.33, VisualPrefs (Massimo Tantignone)",
        "The look of windows and gadgets drawn by VisualPrefs (ENV:Sys/gui.prefs) and the Workbench pens it keeps in palette.prefs.")
AP_MODULE(mod, VisualPrefs, "0.5 (28.11.2026)")
