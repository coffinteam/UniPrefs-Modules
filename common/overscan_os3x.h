/* overscan_os3x.h - the shared code of Overscan_OS31 and Overscan_OS30: overscan.prefs as AmigaOS 3.1
 * Prefs/Overscan 40.2 and AmigaOS 3.0 Prefs/Overscan 39.2 edit it (two load files). Facts and offsets:
 * docs/overscan-os31-os30-spec-2026-11-24.md ("31:" = 40.2 code hunk, "30:" = 39.2 code hunk, "D:" = data
 * hunk). Before including, a module defines O3X_V31 1 (AmigaOS 3.1) or 0 (AmigaOS 3.0).
 *
 * The two versions share the list, the file layout, the reader, the defaults, the window and the edit
 * screen's handles (31:0x1108/30:0x1108, 31:0x19be/30:0x1a08, 31:0x29da, 31:0x17b6/30:0x1800,
 * 31:0x2f90-0x39b8 = 30:0x2ca8-0x36b2). They differ in:
 *  - the record: 3.1 writes os_Magic and the programmable sync (HStart..VStop), 3.0 has 16 reserved bytes;
 *  - how a record is fitted to its mode (31:0x14f0, 30:0x1496);
 *  - the edit screen: 3.1 shows the sync arrows, uses chroma keying and an exclusive screen; 3.0 has none of
 *    these, colour 0 black, and labels its OK button "Use" (catalog 20).
 *
 * Original bugs not copied (spec section 8): 1 no monitor of the window's screen in the list: the size texts
 * read through a NULL entry (here: nothing shown, Edit ghosted); 2 3.0 writes 16 uninitialised stack bytes
 * at the start of every OSCN record (here: zeros); 3 divisions by the mode's or the view's resolution are not
 * guarded (here: a zero divisor or factor counts as 1, a zero resolution beeps); 4 3.1: a failed
 * OpenScreen leaves the monitor's live sync at the entry's values (here: restored).
 *
 * The pure part (records, defaults, fitting, sync limits, reader, writer) is outside AP_NO_GUI for the host
 * tests (tests/test_core.c).
 */

/* AmigaOS 3.1.4 Prefs/Overscan 45.4 (Overscan_OS314) is the 3.1 editor rebuilt: a module defines O3X_V31 1 and
 * O3X_V314 1. Its differences (docs/overscan-os314-spec-2026-11-24.md, "314:" = its code hunk): the file name
 * Overscan.prefs, a monitor whose nominal size is its maximum is not listed (314:0x1210), no monitor of the
 * screen selects the first entry (314:0x195a), "x" in the size texts, the data hunk offset of the edit screen's
 * colours and arrows (D:0x314), the window's two framed groups. */
#ifndef O3X_V314
#define O3X_V314 0
#endif
/* AmigaOS 3.2.3 Prefs/Overscan 47.13 (Overscan_OS323) is the 3.1.4 editor rebuilt: a module defines O3X_V31 1,
 * O3X_V314 1 and O3X_V323 1. Its differences (docs/overscan-os323-spec-2026-11-24.md, "323:" = its code hunk, the
 * only one with data): the catalog number of "Error accessing file" (29, its code 6: 323:0x2fe0, 0x3068), the edit
 * screen's colours and arrows in the code hunk (323:0x32a4), the edit screen opened with the window's font and its
 * texts drawn in topaz 8 (323:0x4698, 0x472a, 0x49f2). */
#ifndef O3X_V323
#define O3X_V323 0
#endif
#if O3X_V314
#define O3X_ENV "ENV:Sys/Overscan.prefs"         /* 314:0x6f6 */
#define O3X_ENVARC "ENVARC:Sys/Overscan.prefs"   /* 314:0x744 */
#define O3X_TIMES "x"                            /* 314:0x239e.. (catalog 5006-5009, 5013) */
#else
#define O3X_ENV "ENV:Sys/overscan.prefs"
#define O3X_ENVARC "ENVARC:Sys/overscan.prefs"
#define O3X_TIMES "\327"
#endif

#define O3X_MAGIC 0xFEDCBA89UL           /* os_Magic, 31:0x1780 and 31:0x19d8 */
#define O3X_REC 36                       /* the OSCN record: ReadChunkBytes / WriteChunkBytes 36 */
#define O3X_PART 0xFFFF1000UL            /* the monitor part of a mode (andi.w #$1000 on a long) */
#define O3X_ERR_CHUNK 2                  /* "Unknown IFF chunk" (catalog 25) */
#define O3X_ERR_IFF 4                    /* "Error processing IFF file\n%s" (catalog 27) */
#define O3X_ERR_ACCESS 5                 /* "Error accessing file\n%s,\n%s" (catalog 28) */
#if O3X_V323
#define O3X_CAT_ACCESS 29                /* 3.2.3: its code 6, catalog 29 (323:0x2fe0); 28 is the AmigaGuide text */
#else
#define O3X_CAT_ACCESS 28
#endif

typedef struct O3Rect { short MinX, MinY, MaxX, MaxY; } O3Rect;

/* what the display database gives for a mode: GetDisplayInfoData DTAG_DISP, DTAG_MNTR, DTAG_DIMS */
typedef struct O3Disp {
    short res_x, res_y;                  /* DisplayInfo.Resolution */
    short vres_x, vres_y;                /* MonitorInfo.ViewResolution */
    short vp_x, vp_y;                    /* MonitorInfo.ViewPosition */
    short dvp_x, dvp_y;                  /* MonitorInfo.DefaultViewPosition */
    O3Rect vprange;                      /* MonitorInfo.ViewPositionRange */
    O3Rect nominal, maxo, txt, std;      /* DimensionInfo Nominal, MaxOScan, TxtOScan, StdOScan */
} O3Disp;

/* a list entry (31: node of 298 bytes, 30: 290): the monitor's preferred mode, its database values, (3.1)
 * the programmable sync, and the SpecialMonitor's limits the editor reads through MonitorInfo.Mspc */
typedef struct O3Mon {
    unsigned long id;
    unsigned short hs[4];                /* HStart, HStop, VStart, VStop (31: node+18; 0 without a sync) */
    O3Disp d;
    int special;                         /* MonitorSpec with ms_Special */
    unsigned short denise, tcc, minrow;  /* DeniseMinDisplayColumn, total_colorclocks, min_row */
    void *mspc;                          /* the MonitorSpec (GUI only) */
    char name[32];                       /* 29 characters, ".monitor" off, a capital; NTSC/PAL upper case */
} O3Mon;

static inline short o3x_w(const O3Rect *r) { return (short)(r->MaxX - r->MinX + 1); }   /* 31:0x2f30 */
static inline short o3x_h(const O3Rect *r) { return (short)(r->MaxY - r->MinY + 1); }   /* 31:0x2f40 */
static inline void o3x_shift(O3Rect *r, long dx, long dy)                                /* 31:0x2f52 */
{
    r->MinX = (short)(r->MinX + dx); r->MaxX = (short)(r->MaxX + dx);
    r->MinY = (short)(r->MinY + dy); r->MaxY = (short)(r->MaxY + dy);
}
/* 31:0x2f70: divs.w remainder made positive. m = 0 traps in the original (bug 3): 0 here */
static inline short o3x_wmod(long v, short m)
{
    long r;
    if (!m) return 0;
    r = (long)(short)v % m;
    if (r < 0) r += m;
    return (short)r;
}
/* the mode / view resolution factor (divs.w VR / Res); 0 (a coarser mode or a zero resolution) is 1 here */
static inline short o3x_fac(short vres, short res)
{
    short f = res ? (short)(vres / res) : 0;
    return f ? f : 1;
}
static inline long o3x_scale(long v, short num, short den) { return den ? v * num / den : 0; }  /* 48d8 * 48f8 / */

static inline unsigned long o3x_be32(const unsigned char *p)
{
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | p[3];
}
static inline short o3x_be16(const unsigned char *p) { return (short)((p[0] << 8) | p[1]); }
static inline void o3x_put32(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v;
}
static inline void o3x_put16(unsigned char *p, long v) { p[0] = (unsigned char)(v >> 8); p[1] = (unsigned char)v; }

/* the defaults (31:0x17f8, 30:0x1842): text and graphics area = the nominal size; the maximum area moved by
 * ViewPosition - DefaultViewPosition (no resolution factor: spec open point 2); the default view position */
static inline void o3x_defaults(O3Mon *m)
{
    m->d.txt = m->d.nominal;
    m->d.std = m->d.nominal;
    o3x_shift(&m->d.maxo, m->d.vp_x - m->d.dvp_x, m->d.vp_y - m->d.dvp_y);
    m->d.vp_x = m->d.dvp_x;
    m->d.vp_y = m->d.dvp_y;
}

/* 3.1.4 lists a monitor only when its nominal and maximum sizes differ (314:0x1210-0x123a); 3.1/3.0 list all */
static inline int o3x_listed(const O3Disp *d, int v314)
{
    return !v314 || o3x_w(&d->nominal) != o3x_w(&d->maxo) || o3x_h(&d->nominal) != o3x_h(&d->maxo);
}

/* 3.1: the sync kept in range (31:0x2c30) */
static inline void o3x_sync_check(O3Mon *m)
{
    long half, vmax;
    if (!m->special) return;
    half = ((long)m->denise + 1) >> 1;
    if ((long)m->hs[1] > half - 1) m->hs[1] = (unsigned short)(half - 1);
    if (m->hs[0] < 2) m->hs[0] = 2;
    vmax = (long)((unsigned long)m->tcc * m->minrow) - m->tcc;
    if ((long)m->hs[3] > vmax) m->hs[3] = (unsigned short)vmax;
    if (m->hs[2] < m->tcc) m->hs[2] = m->tcc;
}

/* the text and graphics areas of a record aligned to the view resolution (31:0x162e-0x170a, 30:0x1588-0x165e) */
static inline void o3x_areas(const unsigned char *r, short xr, short yr, O3Rect *t, O3Rect *s)
{
    short tx = o3x_be16(r + 24), ty = o3x_be16(r + 26);
    t->MinX = 0;
    t->MinY = 0;
    t->MaxX = (short)(tx - o3x_wmod(tx, xr) - 1);
    t->MaxY = (short)(ty - o3x_wmod(ty, yr) - 1);
    s->MinX = o3x_be16(r + 28); s->MinY = o3x_be16(r + 30); s->MaxX = o3x_be16(r + 32); s->MaxY = o3x_be16(r + 34);
    s->MinX = (short)(s->MinX - o3x_wmod(s->MinX, xr));
    s->MinY = (short)(s->MinY - o3x_wmod(s->MinY, yr));
    s->MaxX = (short)(s->MaxX - o3x_wmod(s->MaxX + 1, xr));
    s->MaxY = (short)(s->MaxY - o3x_wmod(s->MaxY + 1, yr));
}

static inline void o3x_clamp_vp(const O3Rect *rg, short *x, short *y)
{
    if (*x < rg->MinX) *x = rg->MinX; else if (*x > rg->MaxX) *x = rg->MaxX;
    if (*y < rg->MinY) *y = rg->MinY; else if (*y > rg->MaxY) *y = rg->MaxY;
}

/* 3.1 (31:0x14f0): a record onto its entry, from the mode's fresh database values f: the view position into
 * its range, the maximum area moved by the change, the areas aligned, inside the maximum (31:0x1460) and
 * around the nominal size (31:0x14a8); with os_Magic the sync too, kept in range */
static inline void o3x_apply31(const unsigned char *r, const O3Disp *f, O3Mon *m)
{
    O3Disp d = *f;
    O3Rect t, s, *a;
    short vx = o3x_be16(r + 20), vy = o3x_be16(r + 22);
    int k;
    o3x_clamp_vp(&d.vprange, &vx, &vy);
    o3x_shift(&d.maxo, o3x_scale((long)d.vp_x - vx, d.vres_x, d.res_x), o3x_scale((long)d.vp_y - vy, d.vres_y, d.res_y));
    o3x_areas(r, o3x_fac(d.vres_x, d.res_x), o3x_fac(d.vres_y, d.res_y), &t, &s);
    d.vp_x = vx;
    d.vp_y = vy;
    for (k = 0; k < 2; k++) {
        a = k ? &s : &t;
        if (a->MinX < d.maxo.MinX) a->MinX = d.maxo.MinX;
        if (a->MinY < d.maxo.MinY) a->MinY = d.maxo.MinY;
        if (a->MaxX > d.maxo.MaxX) a->MaxX = d.maxo.MaxX;
        if (a->MaxY > d.maxo.MaxY) a->MaxY = d.maxo.MaxY;
        if (a->MinX > d.nominal.MinX) a->MinX = d.nominal.MinX;
        if (a->MinY > d.nominal.MinY) a->MinY = d.nominal.MinY;
        if (a->MaxX < d.nominal.MaxX) a->MaxX = d.nominal.MaxX;
        if (a->MaxY < d.nominal.MaxY) a->MaxY = d.nominal.MaxY;
    }
    d.txt = t;
    d.std = s;
    m->d = d;
    if (o3x_be32(r + 4) == O3X_MAGIC) {
        m->hs[0] = (unsigned short)o3x_be16(r + 8); m->hs[1] = (unsigned short)o3x_be16(r + 10);
        m->hs[2] = (unsigned short)o3x_be16(r + 12); m->hs[3] = (unsigned short)o3x_be16(r + 14);
        o3x_sync_check(m);
    }
}

/* 3.0 (30:0x1496): the maximum area moved by the record's view position as written, then the position into
 * its range; a text area wider (higher) than the maximum becomes 0..max.MaxX; the maximum moved to hold the
 * text area and to start at 0 or before; a graphics area wider (higher) than the maximum becomes its span */
static inline void o3x_apply30(const unsigned char *r, const O3Disp *f, O3Mon *m)
{
    O3Disp d = *f;
    O3Rect t, s;
    short vx = o3x_be16(r + 20), vy = o3x_be16(r + 22);
    o3x_shift(&d.maxo, o3x_scale((long)d.vp_x - vx, d.vres_x, d.res_x), o3x_scale((long)d.vp_y - vy, d.vres_y, d.res_y));
    o3x_areas(r, o3x_fac(d.vres_x, d.res_x), o3x_fac(d.vres_y, d.res_y), &t, &s);
    o3x_clamp_vp(&d.vprange, &vx, &vy);
    d.vp_x = vx;
    d.vp_y = vy;
    if (t.MaxX - t.MinX > d.maxo.MaxX - d.maxo.MinX) { t.MinX = 0; t.MaxX = d.maxo.MaxX; }
    if (t.MaxY - t.MinY > d.maxo.MaxY - d.maxo.MinY) { t.MinY = 0; t.MaxY = d.maxo.MaxY; }
    if (t.MaxX > d.maxo.MaxX) o3x_shift(&d.maxo, t.MaxX - d.maxo.MaxX, 0);
    if (t.MaxY > d.maxo.MaxY) o3x_shift(&d.maxo, 0, t.MaxY - d.maxo.MaxY);
    if (d.maxo.MinX > 0) o3x_shift(&d.maxo, -d.maxo.MinX, 0);
    if (d.maxo.MinY > 0) o3x_shift(&d.maxo, 0, -d.maxo.MinY);
    if (s.MaxX - s.MinX > d.maxo.MaxX - d.maxo.MinX) { s.MinX = d.maxo.MinX; s.MaxX = d.maxo.MaxX; }
    if (s.MaxY - s.MinY > d.maxo.MaxY - d.maxo.MinY) { s.MinY = d.maxo.MinY; s.MaxY = d.maxo.MaxY; }
    d.txt = t;
    d.std = s;
    m->d = d;
}

/* the fresh database values of a mode: 0 when the mode has none (the original then leaves the entry alone) */
typedef int (*O3Fresh)(unsigned long id, O3Disp *out, void *ud);

/* the reader (31:0x29da + 0x18d0, 30:0x2a1e + 0x191a) on a whole file: FORM PREF; PRHD (6 bytes, not
 * checked); each OSCN of 36 bytes or more onto the first entry of its mode (a mode without a monitor part is
 * the default monitor's: PAL 0x21000 or NTSC 0x11000). Returns 0, O3X_ERR_CHUNK or O3X_ERR_IFF as the
 * original: no FORM: IFF error; another FORM type: unknown chunk; an OSCN shorter than 36 bytes: IFF error;
 * at the end without PRHD: the last chunk handler's result (unknown chunk when no OSCN was read) */
static inline int o3x_parse(const unsigned char *b, unsigned long len, O3Mon *m, int n, int pal, int v31,
                            O3Fresh fresh, void *ud)
{
    unsigned long p, end, ck, sz, id;
    int code = O3X_ERR_CHUNK, prhd = 0, i;
    if (len < 12 || o3x_be32(b) != 0x464F524DUL) return O3X_ERR_IFF;            /* FORM */
    if (o3x_be32(b + 8) != 0x50524546UL) return O3X_ERR_CHUNK;                    /* PREF */
    end = o3x_be32(b + 4) + 8;
    if (end > len) end = len;
    for (p = 12; p + 8 <= end; p += 8 + ((sz + 1) & ~1UL)) {
        ck = o3x_be32(b + p);
        sz = o3x_be32(b + p + 4);
        if (sz > end - p - 8) return code;                                        /* cut: ParseIFF fails */
        if (ck == 0x50524844UL) {                                                 /* PRHD */
            if (sz < 6) return code;
            prhd = 1;
        } else if (ck == 0x4F53434EUL) {                                          /* OSCN */
            O3Disp f;
            if (sz < O3X_REC) return O3X_ERR_IFF;
            code = 0;
            id = o3x_be32(b + p + 8 + 16);
            if (!(id & O3X_PART)) id = (id & 0xEFFFUL) | (pal ? 0x21000UL : 0x11000UL);
            for (i = 0; i < n; i++) if (m[i].id == id) break;
            if (i < n && fresh(m[i].id, &f, ud)) {
                if (v31) o3x_apply31(b + p + 8, &f, &m[i]);
                else o3x_apply30(b + p + 8, &f, &m[i]);
            }
        }
    }
    return prhd ? 0 : code;
}

/* the writer (31:0x2b36 + 0x19be, 30:0x2b7a + 0x1a08): FORM PREF, PRHD 0,0,0, one OSCN of 36 bytes for each
 * entry in list order. 3.1: os_Reserved 0, os_Magic, the sync; 3.0: those 16 bytes reserved (zeros here: bug 2) */
static inline unsigned char *o3x_build(const O3Mon *m, int n, int v31, unsigned long *len)
{
    unsigned long l = 12 + 14 + (unsigned long)n * 44;
    unsigned char *b = calloc(1, l), *q;
    int i;
    if (!b) return NULL;
    memcpy(b, "FORM", 4); o3x_put32(b + 4, l - 8); memcpy(b + 8, "PREF", 4);
    memcpy(b + 12, "PRHD", 4); o3x_put32(b + 16, 6);
    for (q = b + 26, i = 0; i < n; i++, q += 44) {
        const O3Mon *e = &m[i];
        unsigned char *r = q + 8;
        memcpy(q, "OSCN", 4); o3x_put32(q + 4, O3X_REC);
        if (v31) {
            o3x_put32(r + 4, O3X_MAGIC);
            o3x_put16(r + 8, e->hs[0]); o3x_put16(r + 10, e->hs[1]); o3x_put16(r + 12, e->hs[2]); o3x_put16(r + 14, e->hs[3]);
        }
        o3x_put32(r + 16, e->id);
        o3x_put16(r + 20, e->d.vp_x); o3x_put16(r + 22, e->d.vp_y);
        o3x_put16(r + 24, o3x_w(&e->d.txt)); o3x_put16(r + 26, o3x_h(&e->d.txt));
        o3x_put16(r + 28, e->d.std.MinX); o3x_put16(r + 30, e->d.std.MinY);
        o3x_put16(r + 32, e->d.std.MaxX); o3x_put16(r + 34, e->d.std.MaxY);
    }
    *len = l;
    return b;
}

/* what the file keeps of an entry differs */
static inline int o3x_differs(const O3Mon *a, const O3Mon *b, int v31)
{
    return a->id != b->id || (v31 && memcmp(a->hs, b->hs, sizeof(a->hs))) || a->d.vp_x != b->d.vp_x ||
           a->d.vp_y != b->d.vp_y || memcmp(&a->d.txt, &b->d.txt, sizeof(O3Rect)) ||
           memcmp(&a->d.std, &b->d.std, sizeof(O3Rect));
}

/* ---- the CLI (UniPrefs <Module> [FROM=file] USE|SAVE without a window: overscan_cli below) ----
 * The editors' frame (31:0x382..0x48c, 30: the same offsets, 314:0x34e..0x436, 323:0x324..0x43c): ReadArgs
 * FROM,EDIT/S,USE/S,SAVE/S,PUBSCREEN/K; USE = mode 1, SAVE = mode 2 (SAVE wins over USE), EDIT = mode 0 (wins).
 * The list and its defaults are built first; current = defaults (31:0x3f0); FROM, or ENV:Sys/overscan.prefs, is
 * read onto current (31:0x3fc / 0x422): on an error the requester (31:0x28e2) shows its text, except for ENV:
 * with IoErr 205 (31:0x432), and current = defaults again (31:0x41a, 0x44c). Mode 2 runs command 2 (Save,
 * 31:0x9b2): ENVARC:, and only when that worked ENV:; mode 1 runs command 8 (Use, 31:0x9e0): ENV:; no window. Each
 * file is protected (e cleared) after its Close (31:0x2be8). RC (31:0x536): 20 when 546(a2), the IoErr of the
 * last Open that failed (31:0x2996), is set, else 0. Here: a file not opened or not written gives 20; a missing
 * ENV: (205, no message) gives 0 (bug 5 of the spec: the original's RC is 20 then). UniPrefs passes FROM alone
 * like USE (save 0); the original opens its window for FROM alone (mode 0). */
typedef struct O3Io {
    long (*load)(const char *path, unsigned char **b, unsigned long *len);   /* 0 and the file (malloc), or IoErr */
    long (*save)(const char *path, const unsigned char *b, unsigned long len); /* 0, IoErr (not opened), -1 (not written) */
    void (*text)(char *buf, int len, int code, const char *path, long err);   /* the requester's text for a code */
} O3Io;

static inline void o3x_cli_line(char *msg, int msglen, const char *t)
{
    int n = (int)strlen(msg);
    if (n && n + 1 < msglen) msg[n++] = '\n';
    snprintf(msg + n, msglen - n, "%s", t);
}

/* cur: n entries (the list), def: their defaults; 0 or 20, msg the requesters' texts, one a line */
static inline int o3x_cli(const char *from, int save, O3Mon *cur, const O3Mon *def, int n, int pal, int v31,
                          O3Fresh fresh, void *ud, const O3Io *io, char *msg, int msglen)
{
    const char *path = from ? from : O3X_ENV;
    unsigned char *b = NULL;
    unsigned long len = 0;
    long e;
    int code, rc = 0;
    char t[300];
    msg[0] = 0;
    if (n) memcpy(cur, def, n * sizeof(O3Mon));
    if ((e = io->load(path, &b, &len)) != 0) {
        if (from || e != 205) {
            io->text(t, sizeof(t), O3X_ERR_ACCESS, path, e);
            o3x_cli_line(msg, msglen, t);
            rc = 20;
        }
    } else {
        code = o3x_parse(b, len, cur, n, pal, v31, fresh, ud);
        free(b);
        if (code) {
            io->text(t, sizeof(t), code, path, 0);
            o3x_cli_line(msg, msglen, t);
            if (n) memcpy(cur, def, n * sizeof(O3Mon));
        }
    }
    if (!(b = o3x_build(cur, n, v31, &len))) {
        io->text(t, sizeof(t), O3X_ERR_ACCESS, save ? O3X_ENVARC : O3X_ENV, 103);
        o3x_cli_line(msg, msglen, t);
        return 20;
    }
    if (save && (e = io->save(O3X_ENVARC, b, len)) != 0) path = O3X_ENVARC;
    else if ((e = io->save(O3X_ENV, b, len)) != 0) path = O3X_ENV;
    free(b);
    if (e) {
        io->text(t, sizeof(t), e > 0 ? O3X_ERR_ACCESS : O3X_ERR_IFF, path, e);
        o3x_cli_line(msg, msglen, t);
        rc = 20;
    }
    return rc;
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
#include <graphics/monitor.h>
#include <graphics/videocontrol.h>
#include <graphics/gfxbase.h>
#include <graphics/regions.h>
#include <intuition/intuitionbase.h>

/* the edit screen's colours, 3 ColorSpecs (index, red, green, blue; -1 ends), copied from the editors' data:
 * 3.1 40.2 hunk 1 (data) offset 0x47c, the same in 3.1.4 45.4 hunk 1 0x314 and 3.2.3 47.13 hunk 0 0x32a4;
 * 3.0 39.2 hunk 1 offset 0x494 (colour 0 black) */
#if O3X_V31
static const WORD o3x_colors[12] = { 0, 3, 3, 3, 1, 10, 10, 10, -1, 0, 0, 0 };
/* the sync arrows: UniPrefs' own (overscan_art.h, tools/overscan_art.py), in the place of the editors' Borders */
#include "overscan_art.h"
#else
static const WORD o3x_colors[12] = { 0, 0, 0, 0, 1, 10, 10, 10, -1, 0, 0, 0 };
#endif

typedef char o3x_chk_di[sizeof(struct DisplayInfo) == 0x38 ? 1 : -1];
typedef char o3x_chk_dim[sizeof(struct DimensionInfo) == 0x58 ? 1 : -1];
typedef char o3x_chk_mi[sizeof(struct MonitorInfo) == 0x60 ? 1 : -1];

static O3Mon *mcur, *mdef, *mstart;  /* the editor's lists 856 (current), 554 (defaults), 1158 (start copy) */
static int nmon, cur = -1;           /* cur: the entry shown (its 2006), -1 none */
static int start_err;                /* ENV unreadable at start: shown once the window is open */
static Object *mlist, *sz[4], *bedit[2];
static char sz_txt[4][48];
static const char *names[64];

static void rect_of(O3Rect *o, const struct Rectangle *r) { o->MinX = r->MinX; o->MinY = r->MinY; o->MaxX = r->MaxX; o->MaxY = r->MaxY; }

/* the database values of a mode (GetDisplayInfoData DISP 56, MNTR 96, DIMS 88) */
static int db_get(ULONG id, O3Disp *o, struct MonitorInfo *mio, struct DisplayInfo *dio)
{
    DisplayInfoHandle h = FindDisplayInfo(id);
    struct DisplayInfo di;
    struct MonitorInfo mi;
    struct DimensionInfo dim;
    if (!h || !GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, (ULONG)-1) ||
        !GetDisplayInfoData(h, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, (ULONG)-1) ||
        !GetDisplayInfoData(h, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, (ULONG)-1)) return 0;
    o->res_x = di.Resolution.x; o->res_y = di.Resolution.y;
    o->vres_x = mi.ViewResolution.x; o->vres_y = mi.ViewResolution.y;
    o->vp_x = mi.ViewPosition.x; o->vp_y = mi.ViewPosition.y;
    o->dvp_x = mi.DefaultViewPosition.x; o->dvp_y = mi.DefaultViewPosition.y;
    rect_of(&o->vprange, &mi.ViewPositionRange);
    rect_of(&o->nominal, &dim.Nominal);
    rect_of(&o->maxo, &dim.MaxOScan);
    rect_of(&o->txt, &dim.TxtOScan);
    rect_of(&o->std, &dim.StdOScan);
    if (mio) *mio = mi;
    if (dio) *dio = di;
    return 1;
}
static int db_fresh(unsigned long id, O3Disp *out, void *ud) { (void)ud; return db_get(id, out, NULL, NULL); }

static int pal_default(void)               /* the default monitor is PAL (31:0x1914, DIPF_IS_PAL) */
{
    struct DisplayInfo di;
    DisplayInfoHandle h = FindDisplayInfo(0);
    return h && GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, (ULONG)-1) && (di.PropertyFlags & DIPF_IS_PAL);
}

/* the list (31:0x1108, 30:0x1108): one entry a monitor (its first mode of that monitor part that is available
 * and a Workbench mode), the entry = the monitor's preferred mode; sorted by name (Stricmp) */
static void mons_build(void)
{
    ULONG id = INVALID_ID;
    int cap = 0;
    while ((id = NextDisplayInfo(id)) != INVALID_ID) {
        O3Mon m;
        struct MonitorInfo mi;
        struct DisplayInfo di;
        ULONG part = id & O3X_PART;
        int i, at;
        DisplayInfoHandle h;
        if (!part) continue;
        for (i = 0; i < nmon; i++) if ((mcur[i].id & O3X_PART) == part) break;
        if (i < nmon) continue;
        memset(&m, 0, sizeof(m));
        h = FindDisplayInfo(id);
        if (!h || !GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, (ULONG)-1) ||
            !GetDisplayInfoData(h, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, (ULONG)-1)) continue;
        if (di.NotAvailable || !(di.PropertyFlags & DIPF_IS_WB)) continue;
        m.id = mi.PreferredModeID;
        if (!db_get(m.id, &m.d, &mi, NULL)) continue;
        if (!o3x_listed(&m.d, O3X_V314)) continue;   /* 3.1.4: not listed (leaked there: 3.1.4 bug 1) */
        if (mi.Mspc) {
            struct MonitorSpec *ms = mi.Mspc;
            m.mspc = ms;
#if O3X_V31
            if (ms->ms_Special) {                /* 31:0x1238 */
                m.special = 1;
                m.denise = ms->DeniseMinDisplayColumn;
                m.tcc = ms->total_colorclocks;
                m.minrow = ms->min_row;
                m.hs[0] = ms->ms_Special->hsync.asi_Start; m.hs[1] = ms->ms_Special->hsync.asi_Stop;
                m.hs[2] = ms->ms_Special->vsync.asi_Start; m.hs[3] = ms->ms_Special->vsync.asi_Stop;
            }
#endif
            if (ms->ms_Node.xln_Name) {
                size_t n;
                strncpy(m.name, ms->ms_Node.xln_Name, 29);
                m.name[29] = 0;
                n = strlen(m.name);
                if (n > 8 && !Stricmp((STRPTR)(m.name + n - 8), (STRPTR)".monitor")) m.name[n - 8] = 0;
                m.name[0] = (char)ToUpper((UBYTE)m.name[0]);
                if (!Stricmp((STRPTR)m.name, (STRPTR)"NTSC") || !Stricmp((STRPTR)m.name, (STRPTR)"PAL"))
                    for (n = 0; m.name[n]; n++) m.name[n] = (char)ToUpper((UBYTE)m.name[n]);
            }
        }
        if (nmon == cap) {
            O3Mon *nm = realloc(mcur, (cap + 8) * sizeof(O3Mon));
            if (!nm) break;
            mcur = nm;
            cap += 8;
        }
        for (at = 0; at < nmon; at++)
            if (Stricmp((STRPTR)mcur[at].name, (STRPTR)m.name) >= 0) break;
        memmove(&mcur[at + 1], &mcur[at], (nmon - at) * sizeof(O3Mon));
        mcur[at] = m;
        nmon++;
    }
}

/* ---- the files ---- */
static LONG os_load(const char *path, u8 **buf, u32 *len)     /* 0 = ok, else IoErr() */
{
    BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
    LONG n, e;
    u8 *b;
    if (!fh) return IoErr() ? IoErr() : ERROR_OBJECT_NOT_FOUND;
    Seek(fh, 0, OFFSET_END);
    n = Seek(fh, 0, OFFSET_BEGINNING);
    if (n < 0 || !(b = malloc(n ? n : 1))) { e = IoErr(); Close(fh); return e ? e : ERROR_NO_FREE_STORE; }
    if (Read(fh, b, n) != n) { e = IoErr(); free(b); Close(fh); return e ? e : ERROR_SEEK_ERROR; }
    Close(fh);
    *buf = b;
    *len = (u32)n;
    return 0;
}

static char err_msg[300];
static LONG err_io;

/* the message the original's requester shows for a code (31:0x28e2, 0x283c): 2 -> 25, 4 -> 27, 5 -> 28 (3.2.3: 29) */
static const char *err_text(int code, const char *path)
{
    char f[100];
    if (code == O3X_ERR_ACCESS) {
        Fault(err_io, NULL, (STRPTR)f, sizeof(f));
        snprintf(err_msg, sizeof(err_msg), TR(O3X_CAT_ACCESS, "Error accessing file\n%s,\n%s"), path, f);
    } else if (code == O3X_ERR_IFF) snprintf(err_msg, sizeof(err_msg), TR(27, "Error processing IFF file\n%s"), path);
    else snprintf(err_msg, sizeof(err_msg), "%s", TR(25, "Unknown IFF chunk"));
    return err_msg;
}

static void err_req(const char *msg)
{
    MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)TR(22, "OK"), (STRPTR)"%s", (ULONG)msg);
}

static int file_read(const char *path)                   /* 0 or an error code; records applied as they come */
{
    u8 *b = NULL;
    u32 len = 0;
    int code;
    if ((err_io = os_load(path, &b, &len)) != 0) return O3X_ERR_ACCESS;
    code = o3x_parse(b, len, mcur, nmon, pal_default(), O3X_V31, db_fresh, NULL);
    free(b);
    return code;
}

static int file_write(const char *path)                  /* 31:0x2b36: the protection set once opened */
{
    unsigned long len;
    u8 *b = o3x_build(mcur, nmon, O3X_V31, &len);
    BPTR fh;
    LONG w;
    int ok;
    if (!b) { err_io = ERROR_NO_FREE_STORE; return O3X_ERR_ACCESS; }
    if (!(fh = Open((STRPTR)path, MODE_NEWFILE))) { err_io = IoErr(); free(b); return O3X_ERR_ACCESS; }
    w = Write(fh, b, (LONG)len);
    ok = Close(fh) && w == (LONG)len;
    free(b);
    SetProtection((STRPTR)path, FIBF_EXECUTE);
    return ok ? 0 : O3X_ERR_IFF;
}

/* ---- the page ---- */
static void shown(void)               /* 31:0x1e50: the four sizes; Edit ghosted when the size is fixed */
{
    static const LONG ids[4] = { 5006, 5007, 5008, 5009 };
    static const char *const def[4] = { " Minimum Size: %4lu " O3X_TIMES " %4lu", "    Text Size: %4lu " O3X_TIMES " %4lu",
                                        "Graphics Size: %4lu " O3X_TIMES " %4lu", " Maximum Size: %4lu " O3X_TIMES " %4lu" };
    int i, fixed = 1;
    for (i = 0; i < 4; i++) sz_txt[i][0] = 0;
    if (cur >= 0 && cur < nmon) {
        O3Disp *d = &mcur[cur].d;
        const O3Rect *r[4];
        r[0] = &d->nominal; r[1] = &d->txt; r[2] = &d->std; r[3] = &d->maxo;
        for (i = 0; i < 4; i++)
            snprintf(sz_txt[i], sizeof(sz_txt[i]), TR(ids[i], def[i]), (unsigned long)(long)o3x_w(r[i]),
                     (unsigned long)(long)o3x_h(r[i]));
        fixed = o3x_w(&d->nominal) == o3x_w(&d->maxo) && o3x_h(&d->nominal) == o3x_h(&d->maxo);
    }
    for (i = 0; i < 4; i++) set(sz[i], MUIA_Text_Contents, (ULONG)sz_txt[i]);
    set(bedit[0], MUIA_Disabled, fixed);
    set(bedit[1], MUIA_Disabled, fixed);
}

/* the monitor of the window's screen selected (31:0x1ac4): the first entry of its monitor part, the default
 * monitor for a mode without one; none: no entry selected, nothing shown (bug 1) */
static void select_screen(void)
{
    struct Window *iw = NULL;
    ULONG part = 0;
    int i;
    if (win) get(win, MUIA_Window_Window, &iw);
    if (iw) part = GetVPModeID(&iw->WScreen->ViewPort) & O3X_PART;
    if (!part) part = pal_default() ? 0x21000UL : 0x11000UL;
    for (i = 0; i < nmon; i++) if ((mcur[i].id & O3X_PART) == part) break;
#if O3X_V314
    if (i == nmon) i = 0;             /* 314:0x195a: the first entry (an empty list: nothing, 3.1.4 bug 2) */
#endif
    cur = i < nmon ? i : -1;
    nnset(mlist, MUIA_List_Active, i < nmon ? i : MUIV_List_Active_Off);
    if (i < nmon) DoMethod(mlist, MUIM_List_Jump, i);   /* GTLV_MakeVisible */
    shown();
}

HOOK(sel_func)                        /* 31:0x20dc: the entry of the list's index */
{
    LONG a = MUIV_List_Active_Off;
    (void)h; (void)o; (void)args;
    get(mlist, MUIA_List_Active, &a);
    if (a >= 0 && a < nmon) cur = a;
    shown();
    return 0;
}
HOOKDEF(sel_hook, sel_func);

/* ---- the edit screen (31:0x4124, 30:0x3d12) ---- */
static struct {
    WORD hw, hh;                      /* handle size = 1024 / resolution (31:2038/2040) */
    WORD nw, nh;                      /* nominal size (2034/2036) */
    WORD xr, yr;                      /* view / mode resolution (2042/2044) */
    O3Rect max, std, txt;             /* 2010, 2018, 2026: screen coordinates */
    O3Rect r, old, save;              /* 2054, 2062, 2070 */
    WORD hp[6], hpold[6];             /* 2078, 2090 */
    WORD off[4];                      /* 2102..2108 */
    WORD lim[8];                      /* 2110..2124 */
    WORD selx, sely;                  /* 2126, 2128 */
    WORD base_x, base_y, vp_x, vp_y;  /* 2130, 2134 */
    struct RastPort *rp;              /* the screen's (2046) */
    struct Region *rg;                /* 2050 */
} ed;
#define L_MINX0 0
#define L_MINY0 1
#define L_MAXX0 2
#define L_MAXY0 3
#define L_MINX1 4
#define L_MINY1 5
#define L_MAXX1 6
#define L_MAXY1 7

static void ed_rect(const O3Rect *r)                 /* 31:0x31a6, complemented */
{
    WORD p[8];
    Move(ed.rp, r->MinX, r->MinY);
    p[0] = r->MaxX; p[1] = r->MinY; p[2] = r->MaxX; p[3] = r->MaxY;
    p[4] = r->MinX; p[5] = r->MaxY; p[6] = r->MinX; p[7] = (WORD)(r->MinY + 1);
    PolyDraw(ed.rp, 4, p);
}

static void ed_handles_at(const O3Rect *r, WORD *hp) /* 31:0x321a */
{
    hp[0] = (WORD)(r->MinX + 1);
    hp[1] = (WORD)(r->MinY + 1);
    hp[2] = (WORD)(((LONG)r->MinX + r->MaxX - ed.hw) >> 1);
    hp[3] = (WORD)(((LONG)r->MinY + r->MaxY - ed.hh) >> 1);
    hp[4] = (WORD)(r->MaxX - ed.hw);
    hp[5] = (WORD)(r->MaxY - ed.hh);
}

static void ed_handles(const WORD *hp)               /* 31:0x3670: the nine handles */
{
    int i, j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            RectFill(ed.rp, hp[i * 2], hp[j * 2 + 1], hp[i * 2] + ed.hw - 1, hp[j * 2 + 1] + ed.hh - 1);
}

static void ed_mark(const WORD *hp, const WORD *hpo) /* 31:0x3294: the dragged handle, the old one off */
{
    struct Rectangle r;
    struct RegionRectangle *rr;
    ClearRegion(ed.rg);
    r.MinX = hp[(ed.selx - 1) * 2]; r.MinY = hp[(ed.sely - 1) * 2 + 1];
    r.MaxX = (WORD)(r.MinX + ed.hw - 1); r.MaxY = (WORD)(r.MinY + ed.hh - 1);
    OrRectRegion(ed.rg, &r);
    if (hpo) {
        r.MinX = hpo[(ed.selx - 1) * 2]; r.MinY = hpo[(ed.sely - 1) * 2 + 1];
        r.MaxX = (WORD)(r.MinX + ed.hw - 1); r.MaxY = (WORD)(r.MinY + ed.hh - 1);
        XorRectRegion(ed.rg, &r);
    }
    for (rr = ed.rg->RegionRectangle; rr; rr = rr->Next)
        RectFill(ed.rp, ed.rg->bounds.MinX + rr->bounds.MinX, ed.rg->bounds.MinY + rr->bounds.MinY,
                 ed.rg->bounds.MinX + rr->bounds.MaxX, ed.rg->bounds.MinY + rr->bounds.MaxY);
}

static void ed_centre(const char *t, int n, WORD y)
{
    Move(ed.rp, (o3x_w(&ed.max) - TextLength(ed.rp, (STRPTR)t, n)) / 2, y);
    Text(ed.rp, (STRPTR)t, n);
}

static void ed_readouts(void)                        /* 31:0x39ba */
{
    char t[80];
    SetDrMd(ed.rp, JAM2);
    snprintf(t, sizeof(t), TR(5014, "Current Position: (%4lu,%4lu)"), (unsigned long)(long)ed.r.MinX,
             (unsigned long)(long)ed.r.MinY);
    ed_centre(t, strlen(t), (WORD)(o3x_h(&ed.max) - ed.hh - 64));
    snprintf(t, sizeof(t), TR(5013, "    Current Size: %4lu " O3X_TIMES " %4lu"), (unsigned long)(long)o3x_w(&ed.r),
             (unsigned long)(long)o3x_h(&ed.r));
    ed_centre(t, strlen(t), (WORD)(o3x_h(&ed.max) - ed.hh - 55));
    SetDrMd(ed.rp, COMPLEMENT);
}

static void ed_title(const char *s)                  /* 31:0x3b9a: centred lines from y = handle + 25, 9 apart */
{
    WORD y = (WORD)(ed.hh + 25);
    for (;;) {
        int n = 0;
        while (s[n] && s[n] != '\n') n++;
        if (n > 1) ed_centre(s, n, y);
        if (!s[n]) break;
        s += n + 1;
        y += 9;
    }
    ed_readouts();
}

static int ed_hit(WORD x, WORD y)                    /* 31:0x2f90: a handle under the pointer starts a drag */
{
    O3Rect *r = &ed.r;
    WORD mx = (WORD)(((LONG)r->MinX + r->MaxX - ed.hw) >> 1), my = (WORD)(((LONG)r->MinY + r->MaxY - ed.hh) >> 1);
    ed.selx = ed.sely = 0;
    if (x >= r->MinX && x <= r->MinX + ed.hw) ed.selx = 1;
    else if (x >= mx && x <= mx + ed.hw) ed.selx = 2;
    else if (x >= r->MaxX - ed.hw && x <= r->MaxX) ed.selx = 3;
    if (y >= r->MinY && y <= r->MinY + ed.hh) ed.sely = 1;
    else if (y >= my && y <= my + ed.hh) ed.sely = 2;
    else if (y >= r->MaxY - ed.hh && y <= r->MaxY) ed.sely = 3;
    if (!ed.selx || !ed.sely) return 0;
    ed.old = ed.save = *r;
    memcpy(ed.hpold, ed.hp, sizeof(ed.hp));
    x -= o3x_wmod(x, ed.xr);
    y -= o3x_wmod(y, ed.yr);
    ed.off[0] = (WORD)(r->MinX - x); ed.off[2] = (WORD)(r->MaxX - x);
    ed.off[1] = (WORD)(r->MinY - y); ed.off[3] = (WORD)(r->MaxY - y);
    if (ed.selx == 2 && ed.sely == 2) {              /* the whole area moves inside the maximum */
        ed.lim[L_MAXX0] = ed.max.MinX; ed.lim[L_MINX1] = ed.max.MaxX;
        ed.lim[L_MAXY0] = ed.max.MinY; ed.lim[L_MINY1] = ed.max.MaxY;
    } else {                                         /* a side: never smaller than the nominal size */
        ed.lim[L_MINX1] = (WORD)(r->MaxX - ed.nw + 1); ed.lim[L_MAXX0] = (WORD)(r->MinX + ed.nw - 1);
        ed.lim[L_MINY1] = (WORD)(r->MaxY - ed.nh + 1); ed.lim[L_MAXY0] = (WORD)(r->MinY + ed.nh - 1);
    }
    return 1;
}

static void clampw(short *v, WORD lo, WORD hi)
{
    if (*v < lo) *v = lo;
    else if (*v > hi) *v = hi;
}

static void ed_drag(WORD x, WORD y)                  /* 31:0x33b4 */
{
    O3Rect *r = &ed.r;
    x -= o3x_wmod(x, ed.xr);
    y -= o3x_wmod(y, ed.yr);
    if (ed.selx == 1) { r->MinX = (WORD)(x + ed.off[0]); clampw(&r->MinX, ed.lim[L_MINX0], ed.lim[L_MINX1]); }
    else if (ed.selx == 3) { r->MaxX = (WORD)(x + ed.off[2]); clampw(&r->MaxX, ed.lim[L_MAXX0], ed.lim[L_MAXX1]); }
    if (ed.sely == 1) { r->MinY = (WORD)(y + ed.off[1]); clampw(&r->MinY, ed.lim[L_MINY0], ed.lim[L_MINY1]); }
    else if (ed.sely == 3) { r->MaxY = (WORD)(y + ed.off[3]); clampw(&r->MaxY, ed.lim[L_MAXY0], ed.lim[L_MAXY1]); }
    else if (ed.sely == 2 && ed.selx == 2) {
        r->MinX = (WORD)(x + ed.off[0]); r->MaxX = (WORD)(x + ed.off[2]);
        r->MinY = (WORD)(y + ed.off[1]); r->MaxY = (WORD)(y + ed.off[3]);
        if (r->MinX < ed.lim[L_MINX0]) { r->MaxX += ed.lim[L_MINX0] - r->MinX; r->MinX = ed.lim[L_MINX0]; }
        else if (r->MinX > ed.lim[L_MINX1]) { r->MaxX -= r->MinX - ed.lim[L_MINX1]; r->MinX = ed.lim[L_MINX1]; }
        if (r->MaxX < ed.lim[L_MAXX0]) { r->MinX += ed.lim[L_MAXX0] - r->MaxX; r->MaxX = ed.lim[L_MAXX0]; }
        else if (r->MaxX > ed.lim[L_MAXX1]) { r->MinX -= r->MaxX - ed.lim[L_MAXX1]; r->MaxX = ed.lim[L_MAXX1]; }
        if (r->MinY < ed.lim[L_MINY0]) { r->MaxY += ed.lim[L_MINY0] - r->MinY; r->MinY = ed.lim[L_MINY0]; }
        else if (r->MinY > ed.lim[L_MINY1]) { r->MaxY -= r->MinY - ed.lim[L_MINY1]; r->MinY = ed.lim[L_MINY1]; }
        if (r->MaxY < ed.lim[L_MAXY0]) { r->MinY += ed.lim[L_MAXY0] - r->MaxY; r->MaxY = ed.lim[L_MAXY0]; }
        else if (r->MaxY > ed.lim[L_MAXY1]) { r->MinY -= r->MaxY - ed.lim[L_MAXY1]; r->MaxY = ed.lim[L_MAXY1]; }
    }
    if (memcmp(&ed.old, r, sizeof(*r))) {
        ed_handles_at(r, ed.hp);
        ed_rect(r);
        ed_rect(&ed.old);
        ed_mark(ed.hp, ed.hpold);
        ed.old = *r;
        memcpy(ed.hpold, ed.hp, sizeof(ed.hp));
    }
}

#if O3X_V31
/* the programmable sync moved (31:0x2ca8 left, 0x2d04 right, 0x2d4e up, 0x2dc4 down): the live
 * SpecialMonitor and the chip registers HSSTRT, HSSTOP, VSSTRT, VSSTOP */
#define HSSTRT (*(volatile UWORD *)0xdff1de)
#define HSSTOP (*(volatile UWORD *)0xdff1c2)
#define VSSTRT (*(volatile UWORD *)0xdff1e0)
#define VSSTOP (*(volatile UWORD *)0xdff1ca)
static void sync_step(struct MonitorSpec *ms, int k)
{
    struct SpecialMonitor *sp;
    struct AnalogSignalInterval *hs, *vs;
    if (!ms || !(sp = ms->ms_Special)) return;
    hs = &sp->hsync;
    vs = &sp->vsync;
    switch (k) {
    case 4:
        if ((LONG)(((ms->DeniseMinDisplayColumn + 1) >> 1) - 1) > (LONG)hs->asi_Stop) {
            hs->asi_Start++; hs->asi_Stop++;
            HSSTRT = hs->asi_Start; HSSTOP = hs->asi_Stop;
        }
        break;
    case 5:
        if (hs->asi_Start > 2) {
            hs->asi_Start--; hs->asi_Stop--;
            HSSTRT = hs->asi_Start; HSSTOP = hs->asi_Stop;
        }
        break;
    case 2:
        if ((LONG)((ULONG)ms->min_row * ms->total_colorclocks - ms->total_colorclocks) > (LONG)vs->asi_Stop) {
            vs->asi_Start += ms->total_colorclocks; vs->asi_Stop += ms->total_colorclocks;
            VSSTRT = (UWORD)(vs->asi_Start / ms->total_colorclocks);
            VSSTOP = (UWORD)(vs->asi_Stop / ms->total_colorclocks);
        }
        break;
    case 3:
        if (ms->total_colorclocks < vs->asi_Start) {
            vs->asi_Start -= ms->total_colorclocks; vs->asi_Stop -= ms->total_colorclocks;
            VSSTRT = (UWORD)(vs->asi_Start / ms->total_colorclocks);
            VSSTOP = (UWORD)(vs->asi_Stop / ms->total_colorclocks);
        }
        break;
    }
}

static int sync_arrows(struct MonitorSpec *ms)       /* 31:0x2e2c: the arrows are shown */
{
    struct SpecialMonitor *sp;
    if (!ms || !(sp = ms->ms_Special)) return 0;
    return (LONG)((ULONG)ms->min_row * ms->total_colorclocks - ms->total_colorclocks) > (LONG)sp->vsync.asi_Stop ||
           sp->vsync.asi_Start > ms->total_colorclocks || sp->hsync.asi_Start > 2 ||
           (LONG)(((ms->DeniseMinDisplayColumn + 1) >> 1) - 1) > (LONG)sp->hsync.asi_Stop;
}
#endif

/* a gadget's frame and centred text in the screen's pens (31:0x3c56 + 0x1cf2) */
static void ed_button(struct Window *w, struct Gadget *g, const char *s)
{
    struct RastPort *rp = w->RPort;
    WORD x0 = g->LeftEdge, y0 = g->TopEdge, x1 = (WORD)(x0 + g->Width - 1), y1 = (WORD)(y0 + g->Height - 1);
    SetAPen(rp, ed.rp->FgPen);
    SetBPen(rp, ed.rp->BgPen);
    RectFill(rp, x0, y0, x1, y0);
    RectFill(rp, x0, y1, x1, y1);
    RectFill(rp, x0, y0 + 1, x0 + 1, y1 - 1);
    RectFill(rp, x1 - 1, y0 + 1, x1, y1 - 1);
    Move(rp, x0 + w->BorderLeft + (g->Width - TextLength(rp, (STRPTR)s, strlen(s))) / 2, y1 - 4 + w->BorderTop);
    Text(rp, (STRPTR)s, strlen(s));
}

/* the events (31:0x3d8c, 30:0x3a86): 1 = OK */
static int ed_loop(struct Window *w, struct MonitorSpec *ms)
{
    int drag = 0;
#if O3X_V31
    int held = 0, wait = 0;
    struct Gadget *hg = NULL;
#endif
    ULONG sig = (1UL << w->UserPort->mp_SigBit) | SIGBREAKF_CTRL_C;
    (void)ms;
    for (;;) {
        struct IntuiMessage *im;
        ULONG got = Wait(sig);
        if (got & SIGBREAKF_CTRL_C) { Signal(FindTask(NULL), SIGBREAKF_CTRL_C); return 0; }
        while ((im = (struct IntuiMessage *)GetMsg(w->UserPort)) != NULL) {
            struct IntuiMessage m = *im;
            ReplyMsg((struct Message *)im);
            switch (m.Class) {
#if O3X_V31
            case IDCMP_RAWKEY:                       /* the cursor keys move the sync */
                if (m.Code == 79) sync_step(ms, 4);
                else if (m.Code == 78) sync_step(ms, 5);
                else if (m.Code == 77) sync_step(ms, 3);
                else if (m.Code == 76) sync_step(ms, 2);
                break;
#endif
            case IDCMP_VANILLAKEY:
                if (m.Code == 13 || m.Code == 'v') return 1;
                if (m.Code == 27 || m.Code == 'b') return 0;
                break;
            case IDCMP_INACTIVEWINDOW:
#if O3X_V31
                held = 0;
#endif
                if (!drag) break;
                /* fall through: the drag ends and is undone */
            case IDCMP_MOUSEBUTTONS:
                if (drag) {
                    if (m.Class == IDCMP_INACTIVEWINDOW || m.Code == SELECTUP || m.Code == MENUDOWN) {
                        drag = 0;
                        ed_mark(ed.hp, NULL);
                        if (m.Class == IDCMP_INACTIVEWINDOW || m.Code == MENUDOWN) {   /* undone */
                            ed_rect(&ed.r);
                            ed.r = ed.save;
                            ed_handles_at(&ed.r, ed.hp);
                            ed_rect(&ed.r);
                            ed_handles(ed.hp);
                            ed_readouts();
                        } else ed_handles(ed.hp);
                    }
                } else if (m.Code == SELECTDOWN && (drag = ed_hit(m.MouseX, m.MouseY)) != 0) {
                    ed_handles(ed.hp);
                    ed_mark(ed.hp, NULL);
                }
#if O3X_V31
                held = 0;
#endif
                break;
            case IDCMP_MOUSEMOVE:
                if (drag) { ed_drag(w->MouseX, w->MouseY); ed_readouts(); }
                break;
#if O3X_V31
            case IDCMP_GADGETDOWN:                   /* an arrow: at once, then repeated after 4 ticks */
                hg = (struct Gadget *)m.IAddress;
                held = 1;
                wait = 4;
                sync_step(ms, hg->GadgetID);
                break;
            case IDCMP_INTUITICKS:
                if (!held) break;
                if (wait) { wait--; break; }
                if (hg && (hg->Flags & GFLG_SELECTED)) sync_step(ms, hg->GadgetID);
                break;
#endif
            case IDCMP_GADGETUP:
#if O3X_V31
                held = 0;
#endif
                if (((struct Gadget *)m.IAddress)->GadgetID == 0) return 1;
                if (((struct Gadget *)m.IAddress)->GadgetID == 1) return 0;
                break;
            }
        }
    }
}

/* OK (31:0x3788): the other area follows, the text area's corner becomes the view position */
static void ed_commit(O3Mon *m, int text)
{
    WORD dw = (WORD)(o3x_w(&ed.txt) - o3x_w(&ed.std)), dh = (WORD)(o3x_h(&ed.txt) - o3x_h(&ed.std)), dx, dy;
    if (dw <= 0) dw = 0;
    if (dh <= 0) dh = 0;
    if (text) { ed.std.MaxX += dw; ed.std.MaxY += dh; }
    else { ed.txt.MaxX -= dw; ed.txt.MaxY -= dh; }
    dx = (WORD)(ed.std.MinX - ed.txt.MinX);
    if (dx <= 0) { dx = (WORD)(ed.std.MaxX - ed.txt.MaxX); if (dx >= 0) dx = 0; }
    dy = (WORD)(ed.std.MinY - ed.txt.MinY);
    if (dy <= 0) { dy = (WORD)(ed.std.MaxY - ed.txt.MaxY); if (dy >= 0) dy = 0; }
    if (text) o3x_shift(&ed.std, -dx, -dy);
    else o3x_shift(&ed.txt, dx, dy);
    ed.vp_x = (WORD)(o3x_scale(ed.txt.MinX, m->d.res_x, m->d.vres_x) + ed.base_x);
    ed.vp_y = (WORD)(o3x_scale(ed.txt.MinY, m->d.res_y, m->d.vres_y) + ed.base_y);
    o3x_shift(&m->d.maxo, o3x_scale((LONG)m->d.vp_x - ed.vp_x, m->d.vres_x, m->d.res_x),
              o3x_scale((LONG)m->d.vp_y - ed.vp_y, m->d.vres_y, m->d.res_y));
    dx = (WORD)-ed.txt.MinX;
    dy = (WORD)-ed.txt.MinY;
    o3x_shift(&ed.txt, dx, dy);
    o3x_shift(&ed.std, dx, dy);
    m->d.txt = ed.txt;
    m->d.std = ed.std;
    m->d.vp_x = ed.vp_x;
    m->d.vp_y = ed.vp_y;
}

static int edit(O3Mon *m, int text)
{
    static const struct TextAttr topaz8 = { (STRPTR)"topaz.font", 8, 0, O3X_V323 ? FPF_ROMFONT : 0 };   /* 323:0x337c */
    struct ColorSpec cs[3];
    struct Gadget g[6];
    struct Screen *s;
    struct Window *w = NULL;
    struct MonitorSpec *ms = m->mspc;
    int opened = 0, ok = 0, i;
#if O3X_V31
    struct TagItem vc[] = { { VTAG_CHROMA_PEN_SET, 1 }, { VTAG_CHROMAKEY_SET, 1 }, { TAG_DONE, 0 } };
    struct Border bd[4];
    WORD xy[4][16];
    struct AnalogSignalInterval sh = { 0, 0 }, sv = { 0, 0 };
    int arrows, special = ms && ms->ms_Special;
#endif
#if O3X_V323
    struct TextFont *tf8;
    struct TextAttr wta;               /* the main window's font (323:0x464): the system default font */
#endif
    memset(&ed, 0, sizeof(ed));
    if (!m->d.res_x || !m->d.res_y || !m->d.vres_x || !m->d.vres_y) goto beep;   /* bug 3 */
    ed.vp_x = m->d.vp_x;
    ed.vp_y = m->d.vp_y;
    ed.base_x = (WORD)(o3x_scale(m->d.maxo.MinX, m->d.res_x, m->d.vres_x) + ed.vp_x);
    ed.base_y = (WORD)(o3x_scale(m->d.maxo.MinY, m->d.res_y, m->d.vres_y) + ed.vp_y);
    ed.max = m->d.maxo; ed.std = m->d.std; ed.txt = m->d.txt;      /* 31:0x36e6 */
    o3x_shift(&ed.max, -m->d.maxo.MinX, -m->d.maxo.MinY);
    o3x_shift(&ed.std, -m->d.maxo.MinX, -m->d.maxo.MinY);
    o3x_shift(&ed.txt, -m->d.maxo.MinX, -m->d.maxo.MinY);
    ed.nw = o3x_w(&m->d.nominal); ed.nh = o3x_h(&m->d.nominal);
    ed.xr = o3x_fac(m->d.vres_x, m->d.res_x);
    ed.yr = o3x_fac(m->d.vres_y, m->d.res_y);
    ed.hw = (WORD)(1024 / m->d.res_x);
    ed.hh = (WORD)(1024 / m->d.res_y);
#if O3X_V323
    if (!(tf8 = OpenFont((struct TextAttr *)&topaz8))) goto beep;   /* 323:0x4698: the edit screen's texts */
    wta.ta_Name = GfxBase->DefaultFont->tf_Message.mn_Node.ln_Name;
    wta.ta_YSize = GfxBase->DefaultFont->tf_YSize;
    wta.ta_Style = 0;
    wta.ta_Flags = 0;
    if (!(ed.rg = NewRegion())) goto font;
#else
    if (!(ed.rg = NewRegion())) goto beep;
#endif
#if O3X_V31
    if (special) {                                   /* the entry's sync on the live monitor while editing */
        sh = ms->ms_Special->hsync; sv = ms->ms_Special->vsync;
        ms->ms_Special->hsync.asi_Start = m->hs[0]; ms->ms_Special->hsync.asi_Stop = m->hs[1];
        ms->ms_Special->vsync.asi_Start = m->hs[2]; ms->ms_Special->vsync.asi_Stop = m->hs[3];
    }
#endif
    memset(cs, 0, sizeof(cs));
    for (i = 0; i < 3; i++) {
        cs[i].ColorIndex = o3x_colors[i * 4];
        cs[i].Red = (UWORD)o3x_colors[i * 4 + 1];
        cs[i].Green = (UWORD)o3x_colors[i * 4 + 2];
        cs[i].Blue = (UWORD)o3x_colors[i * 4 + 3];
    }
    s = OpenScreenTags(NULL, SA_DisplayID, m->id, SA_Overscan, OSCAN_MAX, SA_ShowTitle, FALSE,
#if O3X_V323
                       SA_Colors, (ULONG)cs, SA_Font, (ULONG)&wta,     /* 323:0x472a */
#else
                       SA_Colors, (ULONG)cs, SA_Font, (ULONG)&topaz8,
#endif
#if O3X_V31
                       SA_Exclusive, TRUE, SA_VideoControl, (ULONG)vc,
#endif
                       TAG_DONE);
    if (!s) goto restore;                            /* bug 4: the sync is restored */
#if O3X_V31
    if (special && ms->total_colorclocks) {
        HSSTRT = m->hs[0]; HSSTOP = m->hs[1];
        VSSTRT = (UWORD)(m->hs[2] / ms->total_colorclocks); VSSTOP = (UWORD)(m->hs[3] / ms->total_colorclocks);
    }
#endif
    /* OK (0) and Cancel (1); 3.1: the sync arrows up (2), down (3), left (4), right (5) */
    memset(g, 0, sizeof(g));
    for (i = 0; i < 2; i++) {
        g[i].TopEdge = (WORD)(s->Height - ed.hh - 45);
        g[i].Width = 87; g[i].Height = 14;
        g[i].Activation = GACT_RELVERIFY; g[i].GadgetType = GTYP_BOOLGADGET; g[i].GadgetID = (UWORD)i;
    }
    g[0].LeftEdge = (WORD)(ed.hw + 70);
    g[1].LeftEdge = (WORD)(s->Width - ed.hw - 157);
    g[0].NextGadget = &g[1];
#if O3X_V31
    memset(bd, 0, sizeof(bd));
    arrows = sync_arrows(ms);
    if (arrows) {
        static const WORD at[4][2] = { { 75, -10 }, { 75, 26 }, { 45, 10 }, { 100, 10 } };   /* up, down, left, right */
        static const WORD as[4][2] = { { 25, 20 }, { 25, 20 }, { 30, 16 }, { 30, 16 } };
        static const WORD bo[4][2] = { { 8, 7 }, { 8, 7 }, { 11, 6 }, { 13, 6 } };          /* D:0x514.. */
        static const UBYTE art[4] = { OVS_ART_UP, OVS_ART_DOWN, OVS_ART_LEFT, OVS_ART_RIGHT };
        WORD top = g[0].TopEdge;
        for (i = 0; i < 4; i++) {
            int k;
            struct Gadget *a = &g[2 + i];
            for (k = 0; k < 16; k++) xy[i][k] = ovs_art_arrows[art[i]][k];
            bd[i].LeftEdge = bo[i][0]; bd[i].TopEdge = bo[i][1];
            bd[i].FrontPen = 0; bd[i].DrawMode = JAM2; bd[i].Count = 8; bd[i].XY = xy[i];
            a->LeftEdge = (WORD)(ed.hw + at[i][0]); a->TopEdge = (WORD)(top + at[i][1]);
            a->Width = as[i][0]; a->Height = as[i][1];
            a->Activation = GACT_RELVERIFY | GACT_IMMEDIATE; a->GadgetType = GTYP_BOOLGADGET;
            a->GadgetRender = &bd[i]; a->GadgetID = (UWORD)(2 + i);
        }
        g[2].NextGadget = &g[4]; g[4].NextGadget = &g[5]; g[5].NextGadget = &g[3];
        g[0].LeftEdge = g[1].LeftEdge;               /* OK above Cancel */
        g[1].TopEdge += 16;
        g[1].NextGadget = &g[2];
    }
#endif
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 0, WA_Width, s->Width, WA_Height, s->Height,
#if O3X_V31
                       WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_GADGETDOWN | IDCMP_GADGETUP |
                       IDCMP_RAWKEY | IDCMP_INACTIVEWINDOW | IDCMP_VANILLAKEY | IDCMP_INTUITICKS,
#else
                       WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_GADGETUP | IDCMP_INACTIVEWINDOW |
                       IDCMP_VANILLAKEY,
#endif
                       WA_Flags, WFLG_BACKDROP | WFLG_REPORTMOUSE | WFLG_BORDERLESS | WFLG_ACTIVATE | WFLG_RMBTRAP |
                       WFLG_NOCAREREFRESH, WA_CustomScreen, (ULONG)s, WA_Gadgets, (ULONG)&g[0], TAG_DONE);
    if (w) {
        opened = 1;
        ed.rp = &s->RastPort;
#if O3X_V323
        SetFont(w->RPort, tf8);                      /* 323:0x49f2: the window's, then the screen's */
        SetFont(ed.rp, tf8);
#endif
#if O3X_V31
        SetABPenDrMd(ed.rp, 0, 1, JAM2);             /* 31:0x4608 */
        SetRast(ed.rp, 1);
        if (arrows) {
            RefreshGList(&g[2], w, NULL, 4);
            for (i = 2; i < 6; i++) ed_button(w, &g[i], "");
        }
        ed_button(w, &g[0], TR(22, "OK"));
#else
        if (GfxBase->DisplayFlags & GENLOC) {        /* 30:0x3f54: genlocked: pens swapped, no clear */
            SetAPen(ed.rp, 1);
            SetBPen(ed.rp, 0);
        } else {
            SetAPen(ed.rp, 0);
            SetBPen(ed.rp, 1);
            SetRast(ed.rp, 1);
        }
        SetDrMd(ed.rp, JAM2);
        ed_button(w, &g[0], TR(20, "Use"));
#endif
        ed_button(w, &g[1], TR(21, "Cancel"));
        ed.lim[L_MINX0] = ed.max.MinX; ed.lim[L_MAXX1] = ed.max.MaxX;   /* 31:0x46a2 */
        ed.lim[L_MINY0] = ed.max.MinY; ed.lim[L_MAXY1] = ed.max.MaxY;
        ed.r = text ? ed.txt : ed.std;
        ed_title(text ? TR(5011, "Use the handles to size\nand place your Text overscan\narea. It may be as big as\n"
                                 "you like, but the whole area\nshould remain visible.")
                      : TR(5012, "Use the handles to size and\nplace your Graphics overscan\narea. It should fill your\n"
                                 "whole screen."));
        ed_handles_at(&ed.r, ed.hp);
        ed.old = ed.r;
        memcpy(ed.hpold, ed.hp, sizeof(ed.hp));
        ed_rect(&ed.r);
        ed_handles(ed.hp);
        if ((ok = ed_loop(w, ms)) != 0) {
            if (text) ed.txt = ed.r; else ed.std = ed.r;
            ed_commit(m, text);
#if O3X_V31
            if (special) {
                m->hs[0] = ms->ms_Special->hsync.asi_Start; m->hs[1] = ms->ms_Special->hsync.asi_Stop;
                m->hs[2] = ms->ms_Special->vsync.asi_Start; m->hs[3] = ms->ms_Special->vsync.asi_Stop;
            }
#endif
        }
        CloseWindow(w);
    }
    CloseScreen(s);
restore:
#if O3X_V31
    if (special) {                                   /* the live sync back; the chips too if it is shown */
        ULONG lk;
        ms->ms_Special->hsync = sh;
        ms->ms_Special->vsync = sv;
        lk = LockIBase(0);
        if (GfxBase->current_monitor == ms && ms->total_colorclocks) {
            HSSTRT = sh.asi_Start; HSSTOP = sh.asi_Stop;
            VSSTRT = (UWORD)(sv.asi_Start / ms->total_colorclocks); VSSTOP = (UWORD)(sv.asi_Stop / ms->total_colorclocks);
        }
        UnlockIBase(lk);
    }
#endif
    DisposeRegion(ed.rg);
#if O3X_V323
font:
    CloseFont(tf8);                                  /* 323:0x4c02 */
#endif
beep:
    if (!opened) DisplayBeep(NULL);
    return ok;
}

HOOK(edit_func)                       /* Edit Text Size... (12), Edit Graphics Size... (13): 31:0x20fc */
{
    (void)h; (void)o;
    if (cur < 0 || cur >= nmon) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    edit(&mcur[cur], args[0] != 0);
    set(app, MUIA_Application_Sleep, FALSE);
    shown();
    return 0;
}
HOOKDEF(edit_hook, edit_func);

/* ---- the menus and the buttons (31:0x912) ---- */
static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    int op = (int)(LONG)h->h_Data, code;
    (void)p;
    switch (op) {
    case 0:                           /* Open... (31:0x98c): onto the current values */
        if ((code = file_read(path)) != 0) { err_req(err_text(code, path)); return 1; }
        shown();
        return 0;
    case 1:                           /* Save As... (31:0x9fc) */
        if ((code = file_write(path)) != 0) { err_req(err_text(code, path)); return 1; }
        return 0;
    case 2:                           /* Reset To Defaults (31:0xa2e) */
        memcpy(mcur, mdef, nmon * sizeof(O3Mon));
        shown();
        return 0;
    case 3:                           /* Last Saved (31:0xa4a): ENVARC onto the current values */
        if ((code = file_read(O3X_ENVARC)) != 0) {
            err_req(err_text(code, O3X_ENVARC));
            shown();
            return 1;
        }
        shown();
        return 0;
    case 4:                           /* Restore (31:0xa5e): the values at start */
        memcpy(mcur, mstart, nmon * sizeof(O3Mon));
        shown();
        return 0;
    }
    return 0;
}
static struct Hook fileop_hook[5];

static int pending(Page *p)
{
    int i;
    (void)p;
    for (i = 0; i < nmon; i++) if (o3x_differs(&mcur[i], &mstart[i], O3X_V31)) return 1;
    return 0;
}

/* Save (31:0x9b2): ENVARC, then ENV when it worked; Use (31:0x9e0): ENV */
static const char *write_prefs(Page *p, int archive)
{
    int code;
    (void)p;
    if (archive && (code = file_write(O3X_ENVARC)) != 0) return err_text(code, O3X_ENVARC);
    if ((code = file_write(O3X_ENV)) != 0) return err_text(code, O3X_ENV);
    memcpy(mstart, mcur, nmon * sizeof(O3Mon));     /* the page starts from what was written */
    return NULL;
}

static Object *page(Page *p)
{
    Object *box;
    int i;
    p->wintitle = TR(5000, "Overscan Preferences");
    if (!mcur) {                      /* 31:0x22e (list, defaults), 0x3de (current = defaults, then ENV) */
        mons_build();
        if (nmon) {
            mdef = malloc(nmon * sizeof(O3Mon));
            mstart = malloc(nmon * sizeof(O3Mon));
            if (!mdef || !mstart) { free(mdef); free(mstart); mdef = mstart = NULL; free(mcur); mcur = NULL; nmon = 0; }
            else {
                memcpy(mdef, mcur, nmon * sizeof(O3Mon));
                for (i = 0; i < nmon; i++) o3x_defaults(&mdef[i]);
                memcpy(mcur, mdef, nmon * sizeof(O3Mon));
                if ((start_err = file_read(O3X_ENV)) != 0) {   /* 31:0x422 */
                    if (start_err == O3X_ERR_ACCESS && err_io == ERROR_OBJECT_NOT_FOUND) start_err = 0;
                    else err_text(start_err, O3X_ENV);
                    memcpy(mcur, mdef, nmon * sizeof(O3Mon));
                }
                memcpy(mstart, mcur, nmon * sizeof(O3Mon));
            }
        }
    }
    mlist = str_list();
    for (i = 0; i < nmon && i < (int)SIZEOF(names) - 1; i++) {
        names[i] = mcur[i].name;
        DoMethod(mlist, MUIM_List_InsertSingle, (ULONG)names[i], MUIV_List_Insert_Bottom);
    }
    box = VGroup, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Group_Spacing, 0, End;
    for (i = 0; i < 4; i++) {
        sz[i] = TextObject, MUIA_Font, MUIV_Font_Fixed, MUIA_Text_Contents, "", End;
        DoMethod(box, OM_ADDMEMBER, (ULONG)sz[i]);
    }
    bedit[0] = SimpleButton(TR(5004, "Edit Text Size..."));
    bedit[1] = SimpleButton(TR(5005, "Edit Graphics Size..."));
    DoMethod(bedit[0], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&edit_hook, 1);
    DoMethod(bedit[1], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&edit_hook, 0);
    DoMethod(mlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&sel_hook);
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
#if O3X_V314
    /* 3.1.4 (314:0x18b6, 0x1d3a, D:0x282..0x311): two framed groups with their titles in the top line, "Monitor
     * Types" (the list 146 x 86 at 28,18) and "Dimensions" (a recessed box 260 x 49 at 216,18 with the four sizes,
     * the two buttons 260 x 14 at 216,71 and 216,89); Save, Use, Cancel below */
    return HGroup,
        Child, VGroup, GroupFrameT(TR(5003, "Monitor Types")),
            Child, listview(mlist),
            End,
        Child, VGroup, GroupFrameT(TR(5015, "Dimensions")),
            Child, box,
            Child, bedit[0],
            Child, bedit[1],
            Child, VSpace(0),
            End,
        End;
#else
    /* the window (31:0x1aa2, D:0x2ca..): the list 146 x 80 at 8,18 under its label; "Dimensions" centred over
     * a recessed box 240 x 44 at 170,18 with the four sizes; the two buttons 240 x 14 at 170,66 and 170,83 */
    return HGroup,
        Child, VGroup, MUIA_Group_Spacing, 2,
            Child, TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, TR(5003, "Monitor Types"), End,
            Child, listview(mlist),
            End,
        Child, VGroup, MUIA_Group_Spacing, 2,
            Child, TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, TR(5015, "Dimensions"), End,
            Child, box,
            Child, bedit[0],
            Child, bedit[1],
            Child, VSpace(0),
            End,
        End;
#endif
}

static void after(Page *p)            /* the monitor of the window's screen; the start error, if any */
{
    (void)p;
    select_screen();
    if (start_err) { start_err = 0; err_req(err_msg); }
}

static void ex(void)
{
    free(mcur); free(mdef); free(mstart);
    mcur = mdef = mstart = NULL;
    nmon = 0;
    cur = -1;
    mlist = NULL;
}

/* the CLI's files on the Amiga, as the page reads and writes them (os_load, file_write, err_text) */
static inline long o3x_cli_load(const char *path, unsigned char **b, unsigned long *len)
{
    u32 l = 0;
    LONG e = os_load(path, b, &l);
    *len = l;
    return e;
}
static inline long o3x_cli_save(const char *path, const unsigned char *b, unsigned long len)
{
    BPTR fh = Open((STRPTR)path, MODE_NEWFILE);
    LONG w;
    int ok;
    if (!fh) { LONG e = IoErr(); return e ? e : ERROR_OBJECT_NOT_FOUND; }
    w = Write(fh, (APTR)b, (LONG)len);
    ok = Close(fh) && w == (LONG)len;
    SetProtection((STRPTR)path, FIBF_EXECUTE);       /* 31:0x2be8, after Close in any case */
    return ok ? 0 : -1;
}
static inline void o3x_cli_text(char *buf, int len, int code, const char *path, long err)
{
    char *c;
    err_io = err;
    snprintf(buf, len, "%s", err_text(code, path));
    for (c = buf; *c; c++) if (*c == '\n') *c = ' ';   /* the requester's lines on one line */
}

static inline int o3x_cli_run(const char *from, int save, char *msg, int msglen)
{
    static const O3Io io = { o3x_cli_load, o3x_cli_save, o3x_cli_text };
    int i, rc;
    if (mcur) { snprintf(msg, msglen, "the page is open"); return 20; }
    mons_build();                                     /* 31:0x22e: the list, then its defaults (31:0x17f8) */
    mdef = malloc((nmon ? nmon : 1) * sizeof(O3Mon));
    if (!mdef) { snprintf(msg, msglen, "out of memory"); ex(); return 20; }
    if (nmon) memcpy(mdef, mcur, nmon * sizeof(O3Mon));
    for (i = 0; i < nmon; i++) o3x_defaults(&mdef[i]);
    rc = o3x_cli(from, save, mcur, mdef, nmon, pal_default(), O3X_V31, db_fresh, NULL, &io, msg, msglen);
    ex();
    return rc;
}
#else
#if defined(O3X_V31) && !O3X_V31
#define O3X_CLI_V31 0
#else
#define O3X_CLI_V31 1                     /* tests/test_core.c includes this header without a module's O3X_V31 */
#endif
/* the host tests' display database (tests/test_core.c): the list with its defaults, the default monitor, the
 * database values; without it (make check) no monitor */
int o3x_host_db(O3Mon **list, O3Mon **defs, int *n, int *pal, O3Fresh *fresh) __attribute__((weak));
static inline long o3x_cli_load(const char *path, unsigned char **b, unsigned long *len)
{
    u8 *x;
    u32 l;
    if (!io_load(path, &x, &l)) return 205;
    *b = x;
    *len = l;
    return 0;
}
static inline long o3x_cli_save(const char *path, const unsigned char *b, unsigned long len)
{
    return io_save(path, b, (u32)len) ? 0 : 1;
}
static inline void o3x_cli_text(char *buf, int len, int code, const char *path, long err)
{
    if (code == O3X_ERR_ACCESS) snprintf(buf, len, "Error accessing file %s, error %ld", path, err);
    else if (code == O3X_ERR_IFF) snprintf(buf, len, "Error processing IFF file %s", path);
    else snprintf(buf, len, "Unknown IFF chunk");
}
static inline int o3x_cli_run(const char *from, int save, char *msg, int msglen)
{
    static const O3Io io = { o3x_cli_load, o3x_cli_save, o3x_cli_text };
    O3Mon *list = NULL, *defs = NULL;
    O3Fresh fresh = NULL;
    int n = 0, pal = 0;
    if (o3x_host_db && !o3x_host_db(&list, &defs, &n, &pal, &fresh)) { snprintf(msg, msglen, "no database"); return 20; }
    return o3x_cli(from, save, list, defs, n, pal, O3X_CLI_V31, fresh, NULL, &io, msg, msglen);
}
#endif

/* the descriptor's cli (MF_EXT): UniPrefs <Module> [FROM=file] USE|SAVE, the editor's CLI (o3x_cli above) */
static inline int overscan_cli(const char *from, int save, char *msg, int msglen)
{
    if (save == 2) return -1;                       /* neither USE nor SAVE: the editor opens its window */
    return o3x_cli_run(from, save, msg, msglen);
}
