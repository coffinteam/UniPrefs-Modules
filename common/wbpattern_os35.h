/* wbpattern_os35 - the pure code of the module WBPattern_OS35 (AmigaOS 3.5 Prefs/WBPattern 44.16), shared with
 * the host tests. Offsets are in the 44.16 code hunk 1 (docs/wbpattern-os35-spec-2026-11-24.md).
 *
 * 44.16 keeps each placement's pattern as palette entries (0 .. 2^D - 1) in 3 planes at most: D = 3 on a
 * Workbench of 3 planes or more, else its depth (0x4104). The file holds D planes of 32 bytes.
 */
#ifndef WBPATTERN_OS35_H
#define WBPATTERN_OS35_H

#define WBP35_N      3          /* placements: Workbench, Windows, Screen (wbp_Which) */
#define WBP35_PLANE  32         /* one plane: 16 rows of 2 bytes (AllocBitMap 16 x 16, 0x3994) */
#define WBP35_PAT    96         /* 3 planes */
#define WBP35_NAME   1024       /* a picture name: 1024 bytes a placement (EdData+84 + 1024 x Which) */

/* the planes the editor works with on a Workbench of depth d (0x4114): 3 from 3 planes up, else d */
static inline int wbp35_planes(int d)
{
    return d > 2 ? 3 : d < 0 ? 0 : d;
}

/* a pattern read from a PTRN chunk (0x3d36): planes k < wbp_Depth (a signed BYTE) are read, 32 bytes each,
 * the other planes of the 3 are cleared; the bytes of the chunk after the header (len of them) */
static inline void wbp35_from_file(const unsigned char *b, unsigned long len, int dfile, unsigned char pat[WBP35_PAT])
{
    int k;
    memset(pat, 0, WBP35_PAT);
    for (k = 0; k < 3; k++)
        if (k < dfile && (unsigned long)(k + 1) * WBP35_PLANE <= len)
            memcpy(pat + k * WBP35_PLANE, b + k * WBP35_PLANE, WBP35_PLANE);
}

static inline int wbp35_get(const unsigned char *pat, int x, int y)
{
    int p, c = 0;
    for (p = 0; p < 3; p++)
        if (pat[p * WBP35_PLANE + y * 2 + x / 8] & (0x80 >> (x & 7))) c |= 1 << p;
    return c;
}

static inline void wbp35_set(unsigned char *pat, int x, int y, int c)
{
    int p;
    for (p = 0; p < 3; p++) {
        unsigned char *q = pat + p * WBP35_PLANE + y * 2 + x / 8;
        if (c & (1 << p)) *q |= (unsigned char)(0x80 >> (x & 7));
        else *q &= (unsigned char)~(0x80 >> (x & 7));
    }
}

/* the pens of the window (0x28be, 0x469c): entry e < 2^D becomes a pen and back, a pixel of a higher entry
 * becomes pen 0, entry 0 */
static inline void wbp35_clip(unsigned char pat[WBP35_PAT], int d)
{
    int x, y, n = 1 << wbp35_planes(d);
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++)
            if (wbp35_get(pat, x, y) >= n) wbp35_set(pat, x, y, 0);
}

/* the writer (0x387a): d planes (wbp_DataLength 32 x d, 0x3a2c), wbp_Depth d, or 0 when those planes are
 * all clear (0x39e4); the return value is wbp_Depth */
static inline int wbp35_to_file(const unsigned char pat[WBP35_PAT], int d, unsigned char out[WBP35_PAT])
{
    int k, set = 0;
    d = wbp35_planes(d);
    memcpy(out, pat, (size_t)d * WBP35_PLANE);
    for (k = 0; k < d * WBP35_PLANE; k++) if (out[k]) set = 1;
    return set ? d : 0;
}

/* a placement as the window writes it back after reading its chunk (old, n bytes; NULL = none, the defaults
 * of 0x3fc6: wbp_Which, WBPF_PATTERN, an empty pattern): the header as read but wbp_Depth and
 * wbp_DataLength; a pattern: d planes; a picture: its name up to the first NUL, at most 1023 bytes, wbp_Depth
 * 0 (0x3ab4). out holds 24 + WBP35_NAME bytes; the return value is the chunk's size */
static inline unsigned long wbp35_chunk(const unsigned char *old, unsigned long n, int which, int d, unsigned char *out)
{
    unsigned long len = 0;
    memset(out, 0, 24);
    if (old && n >= 24) memcpy(out, old, 24);
    else { out[17] = (unsigned char)which; out[19] = 1; }
    if (out[19] & 1) {
        unsigned char pat[WBP35_PAT];
        if (old && n >= 24) wbp35_from_file(old + 24, n - 24, (signed char)old[21], pat);
        else memset(pat, 0, sizeof(pat));
        wbp35_clip(pat, d);
        out[21] = (unsigned char)wbp35_to_file(pat, d, out + 24);
        len = (unsigned long)wbp35_planes(d) * WBP35_PLANE;
    } else {
        unsigned long l = ((unsigned long)out[22] << 8) | out[23];
        if (l > n - 24) l = n - 24;
        if (l > WBP35_NAME - 1) l = WBP35_NAME - 1;
        while (len < l && old[24 + len]) { out[24 + len] = old[24 + len]; len++; }
        out[21] = 0;
    }
    out[22] = (unsigned char)(len >> 8);
    out[23] = (unsigned char)len;
    return 24 + len;
}

/* preset k (0-7) of the editor's chip data (hunk 3 offset 64 x k, struct Image at D+0xe66: 16 x 16, 2 planes,
 * PlanePick 3, PlaneOnOff 0): as the pattern DrawImage leaves (0x3264): planes 0 and 1, plane 2 clear */
static inline void wbp35_preset(const unsigned char *h3, int k, unsigned char pat[WBP35_PAT])
{
    memset(pat, 0, WBP35_PAT);
    memcpy(pat, h3 + 64 * k, 64);
}

#endif
