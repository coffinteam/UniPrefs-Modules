/* wbpattern_os314 - the pure code of the module WBPattern_OS314 (AmigaOS 3.1.4 Prefs/WBPattern 45.7), shared
 * with the host tests. Offsets are in the 45.7 code hunk (docs/wbpattern-os314-spec-2026-11-24.md).
 *
 * 45.7 keeps each placement's pattern in a bitmap of the Workbench's own depth (at most 8 planes, 0x1ec0), not
 * in 3 planes as 39.12 does: the file holds up to 8 planes of 32 bytes, and the pattern's pixels are screen pens.
 * The hex helpers and the presets' layout are 39.12's (wbpattern_os3x.h, its pure part).
 */
#ifndef WBPATTERN_OS314_H
#define WBPATTERN_OS314_H

#include "wbpattern_os3x.h"

#define WBP4_N      3           /* placements: Workbench, Windows, Screen (wbp_Which) */
#define WBP4_PLANE  32          /* one plane: 16 rows of 2 bytes */
#define WBP4_MAXD   8           /* the depth is clamped to 8 (0x1ec8, 0x2076, 0x4396) */
#define WBP4_PAT    (WBP4_MAXD * WBP4_PLANE)
#define WBP4_NAME   300         /* a picture name: 300 bytes (EdData+1710 + 300 x Which, the path buffers) */

/* a pattern read from a PTRN chunk (0x41b2): for each plane k of the editor's bitmap (dstart planes, the
 * Workbench's depth at start-up): k < wbp_Depth (a signed BYTE, 0x41bc) reads 32 bytes, k >= wbp_Depth is
 * cleared (BltClear, 0x4230). Planes of the file beyond dstart are not read. A plane the chunk does not hold
 * is left clear (the editor drops the whole pattern then: bug 3) */
static inline void wbp4_from_file(const unsigned char *b, unsigned long len, int dfile, int dstart,
                                  unsigned char pat[WBP4_PAT])
{
    int k;
    memset(pat, 0, WBP4_PAT);
    for (k = 0; k < dstart && k < WBP4_MAXD; k++)
        if (k < dfile && (unsigned long)(k + 1) * WBP4_PLANE <= len)
            memcpy(pat + k * WBP4_PLANE, b + k * WBP4_PLANE, WBP4_PLANE);
}

/* a pattern as the writer puts it (0x43f4): d planes, wbp_DataLength 32 x d (0x4480), wbp_Depth d, or 0 when
 * those planes are all clear (0x4490); the return value is wbp_Depth */
static inline int wbp4_to_file(const unsigned char pat[WBP4_PAT], int d, unsigned char out[WBP4_PAT])
{
    int k, set = 0;
    if (d < 0) d = 0;
    if (d > WBP4_MAXD) d = WBP4_MAXD;
    memcpy(out, pat, (size_t)d * WBP4_PLANE);
    for (k = 0; k < d * WBP4_PLANE; k++) if (out[k]) set = 1;
    return set ? d : 0;
}

/* a pixel of a pattern of d planes: its pen */
static inline int wbp4_get(const unsigned char *pat, int d, int x, int y)
{
    int p, c = 0;
    for (p = 0; p < d; p++)
        if (pat[p * WBP4_PLANE + y * 2 + x / 8] & (0x80 >> (x & 7))) c |= 1 << p;
    return c;
}

static inline void wbp4_set(unsigned char *pat, int d, int x, int y, int pen)
{
    int p;
    for (p = 0; p < d; p++) {
        unsigned char *q = pat + p * WBP4_PLANE + y * 2 + x / 8;
        if (pen & (1 << p)) *q |= (unsigned char)(0x80 >> (x & 7));
        else *q &= (unsigned char)~(0x80 >> (x & 7));
    }
}

/* the palette's colour table (0x207e): entries 0-3 are pens 0-3, entries 4-7 the screen's last four pens
 * (2^d - 4 .. 2^d - 1); the palette shows min(d, 3) planes of it (0x2b0a). The pen of entry i */
static inline int wbp4_pen_of(int i, int d)
{
    if (d < 3) return i & ((1 << (d > 0 ? d : 0)) - 1);
    return i < 4 ? i : (1 << d) - 8 + i;
}

/* the entry of a pen, -1 for a pen the palette does not offer (one read from a file, d > 3) */
static inline int wbp4_index_of(int pen, int d)
{
    if (d < 3) return pen & ((1 << (d > 0 ? d : 0)) - 1);
    if (pen < 4) return pen;
    if (pen >= (1 << d) - 4 && pen < (1 << d)) return pen - (1 << d) + 8;
    return -1;
}

#endif
