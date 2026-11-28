/* wbpattern_os323 - the pure code of the module WBPattern_OS323 (AmigaOS 3.2.3 Prefs/WBPattern 47.19), shared
 * with the host tests. Offsets are in the 47.19 code hunk 0 (docs/wbpattern-os323-spec-2026-11-24.md).
 *
 * 47.19 keeps each pattern in a bitmap of the Workbench's depth (at most 8 planes) as 45.7 does, but writes at most
 * 3 planes (0x4c76), and a file pattern of exactly 3 planes fills the planes above with its plane 2 (0x4ade): pens
 * 4-7 become the screen's last four pens. New: the layout (wbp_Flags bits 12-13). The pixel and plane helpers are
 * 45.7's (wbpattern_os314.h).
 */
#ifndef WBPATTERN_OS323_H
#define WBPATTERN_OS323_H

#include "wbpattern_os314.h"

#define WBP5_FILED      3           /* planes written: min(depth, 3) (0x4c76) */
#define WBP5_LAYOUT     0x3000      /* wbp_Flags bits 12-13: Tiled 0, Centered 1, Scaled 2, Interpolated 3 */

/* a pattern read from a PTRN chunk (0x4a88): plane k below the bitmap's depth d: k < wbp_Depth reads 32 bytes,
 * else wbp_Depth 3 copies plane 2 (0x4ade), else it is cleared (BltClear 0x4b26). A plane the chunk does not hold
 * stays clear (the editor drops the whole pattern then: bug 3) */
static inline void wbp5_from_file(const unsigned char *b, unsigned long len, int dfile, int d,
                                  unsigned char pat[WBP4_PAT])
{
    int k;
    wbp4_from_file(b, len, dfile, d, pat);
    if (dfile == 3)
        for (k = 3; k < d && k < WBP4_MAXD; k++) memcpy(pat + k * WBP4_PLANE, pat + 2 * WBP4_PLANE, WBP4_PLANE);
}

/* the planes the writer puts in the file for a bitmap of d planes (0x4c76) */
static inline int wbp5_filed(int d)
{
    return d < WBP5_FILED ? (d < 0 ? 0 : d) : WBP5_FILED;
}

/* the reader (0x4a62) and the writer (0x4c9e): a Windows or Screen placement (wbp_Which > 0) with the layout
 * Centered gets Tiled; flags is wbp_Flags' high byte */
static inline unsigned char wbp5_layout_fix(unsigned char flagshi, int which)
{
    return (unsigned char)(which > 0 && (flagshi & 0x30) == 0x10 ? flagshi & ~0x10 : flagshi);
}

/* the Layout cycle (gadget 29): the Workbench's offers the four layouts, the others' Tiled, Scaled, Interpolated
 * (labels a4+5680, 0x3596); the layout of a cycle position (0x39ee) and the position of a layout */
static inline int wbp5_layout_of(int code, int which)
{
    return code + (which > 0 && code > 0 ? 1 : 0);
}

static inline int wbp5_code_of(int layout, int which)
{
    return layout - (which > 0 && layout > 0 ? 1 : 0);
}

#endif
