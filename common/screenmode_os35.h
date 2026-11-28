/* screenmode_os35.h - the pure part of ScreenMode_OS35: screenmode.prefs as AmigaOS 3.5 Prefs/Screenmode 44.13
 * (30.9.99) edits it. Offsets "0x..." are in 44.13's second code hunk (hunk 1), "data 0x..." in its data hunk
 * (hunk 2); docs/screenmode-os35-spec-2026-11-24.md has the whole analysis. Used by the module and by the host
 * tests (tests/test_core.c); the 3.1 helpers it shares (monitor fix-up, list filter, clamps, the name format)
 * come from screenmode_os3x.h, pure part only, unchanged. */
#ifndef SCREENMODE_OS35_H
#define SCREENMODE_OS35_H

#ifndef SCREENMODE_OS3X_H
#define SM3X_PURE_ONLY
#include "screenmode_os3x.h"
#endif

#define SM35_FILE "screenmode.prefs"     /* 0x32e5 ENV:Sys/screenmode.prefs, 0x32fe ENVARC:Sys/screenmode.prefs */
#define SM35_DEEP 15                     /* 0x242e, 0x25ce: from 15 bits the depth is the mode's maximum, slider ghosted */
#define SM35_MAXDEPTH 32                 /* the key's bound: a mode's MaxDepth, taken as it is (0x23ae) */
#define SM35_MONMAX 47                   /* 0x1fd8: the monitor name is strcpy'd into 49 bytes, ":" appended */

/* the defaults (data 0x2b8, 28 bytes): reserved 0, DisplayID 0x19000 (NTSC Hires), width and height -1, depth 2,
 * control 1 (autoscroll); at start (0x2f92) the id becomes 0x19000 when GfxBase->DisplayFlags has NTSC (1), else
 * 0x29000 when it has PAL (4); neither: the table's 0x19000 stays */
static inline void sm35_default(unsigned char *d, unsigned dispflags)
{
    unsigned long id = (dispflags & SM3X_NTSC) ? 0x19000UL : (dispflags & SM3X_PAL) ? 0x29000UL : 0x19000UL;
    memset(d, 0, 28);
    d[16] = (unsigned char)(id >> 24); d[17] = (unsigned char)(id >> 16);
    d[18] = (unsigned char)(id >> 8); d[19] = (unsigned char)id;
    d[20] = d[21] = d[22] = d[23] = 0xff;
    d[25] = 2;
    d[27] = 1;
}

/* the depth the window keeps for a mode (0x2416-0x2434, written to the settings): above MaxDepth = MaxDepth,
 * and a mode of 15 bits or more always gets its MaxDepth */
static inline unsigned sm35_depth(unsigned depth, unsigned maxdepth)
{
    return (depth > maxdepth || maxdepth >= SM35_DEEP) ? maxdepth : depth;
}

/* "Maximum Colors" (0x2782): 1 << MaxDepth, 16777216 above 24 bits */
static inline unsigned long sm35_colors(unsigned maxdepth)
{
    return maxdepth > 24 ? 16777216UL : 1UL << maxdepth;
}

/* the monitor part of a mode without a name (0x1f86-0x205e): the MonitorSpec's name, ".monitor" removed when
 * the name is longer than 8 (Stricmp of the last 8), then ":"; the caller upper-cases it (utility ToUpper; the
 * original's loop is broken, bug 1). Bug 2: the copy is unbounded (49 bytes): cut at SM35_MONMAX here */
static inline void sm35_monitor(char *out, int len, const char *mon)
{
    char n[SM35_MONMAX + 1];
    int l, i;
    snprintf(n, sizeof(n), "%s", mon ? mon : "");
    l = (int)strlen(n);
    if (l > 8) {
        const char *e = n + l - 8, *x = ".monitor";
        for (i = 0; i < 8; i++) {
            char a = e[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (a != x[i]) break;
        }
        if (i == 8) n[l - 8] = 0;
    }
    snprintf(out, len, "%s:", n);
}

/* the rate line (0x289e-0x2924): Hz = 1e9 / (colour clocks x 280 ns x rows), "%lU Hz, %lu%s%02lu kHz" with the
 * line rate in kHz (two decimals, the locale's decimal point). Bug 3: the original takes the line rate as the
 * truncated Hz x rows (PAL: 50 x 312 = 15.60 kHz); here 1e9 / (colour clocks x 280 ns) (PAL 15.73 kHz). Bug 4: no
 * line (0 = none) when rows or colour clocks are 0, where the original divides by zero */
static inline int sm35_rate(char *out, int len, unsigned rows, unsigned clocks, const char *point)
{
    unsigned long line, hz;
    if (!rows || !clocks) return 0;
    line = 1000000000UL / ((unsigned long)clocks * 280UL);
    hz = 1000000000UL / ((unsigned long)rows * clocks * 280UL);
    snprintf(out, len, "%lu Hz, %lu%s%02lu kHz", hz, line / 1000, point ? point : ".", (line % 1000) / 10);
    return 1;
}

#endif
