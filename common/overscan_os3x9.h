/* overscan_os3x9.h - the shared code of Overscan_OS39 (AmigaOS 3.9 Prefs/Overscan 45.1) and Overscan_OS35
 * (AmigaOS 3.5 Prefs/Overscan 44.13): overscan.prefs, one OSCN chunk a monitor. 44.13 is the same program as
 * 45.1 built by another compiler (the same data hunk, strings, window, edit screen and file code); the
 * addresses in the code below are 45.1's ("35:" = 44.13's second code hunk, "D35:" its data hunk).
 * Specs: docs/overscan-os35-spec-2026-11-24.md, docs/overscan-os39-spec-2026-11-24.md. Both editors read the
 * files with the same IFF rules (45.1: 0xa64 + 0x2c92, 35:0xb00 + 0x2c92; o35_scan below) and show the same
 * error texts (45.1: 0xf34, 35:0xffe; catalog 4 and 5), the ENV: file's errors at start once the window is
 * open. Before including, a module defines O3X9_V35 1 (AmigaOS 3.5) or leaves it 0 (AmigaOS 3.9). With 1:
 *  - the sync limits compare as the 44.13 code does (unsigned, 35:0x3094, 0x319c, 0x327a; 45.1 signed);
 *  - the edit screen's colours and arrows come from 44.13 (D35:0x2c8) or, when 45.1 is installed, from 45.1
 *    (the same 160 bytes but the TextAttr's name pointer, D:0x2e0).
 * The pure part (the reader's rules, the writer) is outside AP_NO_GUI for the host tests (tests/test_core.c).
 */
#ifndef O3X9_V35
#define O3X9_V35 0
#endif

#define O35_ERR_IFF 1                    /* the editor's "Error in IFF file\n%s" (35:0xffe kind 1, catalog 5) */

typedef void (*O35Rec)(const unsigned char *rec, unsigned long id, void *ud);

static inline unsigned long o35_be32(const unsigned char *p)
{
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | p[3];
}
static inline void o35_put32(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v;
}
static inline void o35_put16(unsigned char *p, long v) { p[0] = (unsigned char)(v >> 8); p[1] = (unsigned char)v; }

/* the reader of 45.1 and 44.13 (0xa64, 35:0xb00; OSCN 0x2c92, 35:0x2c92) on a whole file: 0 or O35_ERR_IFF.
 * An empty file: nothing (ParseIFF ends at once, spec open point 1); a FORM of type PREF, else an error; PRHD
 * and OSCN are its stop chunks: a PRHD must give 6 bytes with version 0 (else IFFERR_MANGLED); an OSCN of 0 bytes is passed over,
 * of 1 to 35 bytes is an error (ReadChunkBytes short), of 36 or more gives its first 36 bytes; a mode without
 * a monitor part is the default monitor's (PAL 0x21000, NTSC 0x11000; 35:0x2cd4). Other chunks are skipped;
 * a chunk cut by the end of the file is an error; bytes after the FORM are not read (open point 2). Records
 * read before an error stay applied, as in the editor. */
static inline int o35_scan(const unsigned char *b, unsigned long len, int pal, O35Rec cb, void *ud)
{
    unsigned long p, end, ck, sz, id;
    if (!len) return 0;
    if (len < 12 || o35_be32(b) != 0x464F524DUL || o35_be32(b + 8) != 0x50524546UL) return O35_ERR_IFF;
    end = o35_be32(b + 4) + 8;
    if (end > len || end < 12) end = len;
    for (p = 12; p < end; p += 8 + ((sz + 1) & ~1UL)) {
        if (end - p < 8) return O35_ERR_IFF;
        ck = o35_be32(b + p);
        sz = o35_be32(b + p + 4);
        if (sz > end - p - 8) return O35_ERR_IFF;
        if (ck == 0x50524844UL) {                                                  /* PRHD (35:0xc06) */
            if (sz < 6 || b[p + 8]) return O35_ERR_IFF;
        } else if (ck == 0x4F53434EUL && sz) {                                     /* OSCN */
            if (sz < 36) return O35_ERR_IFF;
            id = o35_be32(b + p + 8 + 16);
            if (!(id & 0xFFFF1000UL)) id = (id & 0xEFFFUL) | (pal ? 0x21000UL : 0x11000UL);
            cb(b + p + 8, id, ud);
        }
    }
    return 0;
}

/* what the writer keeps of an entry (35:0x2afc) */
typedef struct O35Out {
    unsigned long id;
    unsigned short hs[4];                /* HStart, HStop, VStart, VStop */
    short vp_x, vp_y;                    /* MonitorInfo.ViewPosition */
    short tw, th;                        /* the text area's size */
    short std[4];                        /* the graphics area: MinX, MinY, MaxX, MaxY */
} O35Out;

/* the writer (0xbfa + 0x2ad6, 35:0xcba + 0x2afc): FORM PREF, PRHD of 6 zero bytes (B:0x550, B35:0x540), one
 * OSCN of 36 bytes an entry in list order: os_Reserved 0, os_Magic, the sync, the mode, the view position, the
 * text size, the graphics area */
static inline unsigned char *o35_build(const O35Out *e, int n, unsigned long *len)
{
    unsigned long l = 12 + 14 + (unsigned long)n * 44;
    unsigned char *b = calloc(1, l), *q;
    int i;
    if (!b) return NULL;
    memcpy(b, "FORM", 4); o35_put32(b + 4, l - 8); memcpy(b + 8, "PREF", 4);
    memcpy(b + 12, "PRHD", 4); o35_put32(b + 16, 6);
    for (q = b + 26, i = 0; i < n; i++, q += 44, e++) {
        unsigned char *r = q + 8;
        memcpy(q, "OSCN", 4); o35_put32(q + 4, 36);
        o35_put32(r + 4, 0xFEDCBA89UL);
        o35_put16(r + 8, e->hs[0]); o35_put16(r + 10, e->hs[1]); o35_put16(r + 12, e->hs[2]); o35_put16(r + 14, e->hs[3]);
        o35_put32(r + 16, e->id);
        o35_put16(r + 20, e->vp_x); o35_put16(r + 22, e->vp_y);
        o35_put16(r + 24, e->tw); o35_put16(r + 26, e->th);
        o35_put16(r + 28, e->std[0]); o35_put16(r + 30, e->std[1]); o35_put16(r + 32, e->std[2]); o35_put16(r + 34, e->std[3]);
    }
    *len = l;
    return b;
}

/* ---- the CLI (UniPrefs <Module> [FROM=file] USE|SAVE without a window: overscan39_cli below) ----
 * 45.1 0x11fe..0x124c (44.13 35:0x12b2..0x1308): FROM given = mode 2, else ENV:Sys/overscan.prefs = mode 0
 * (0x1206); EDIT -> the window; else USE or SAVE: the file is read onto the list (0x1226 -> 0x2d4e + 0xa64; the
 * list as InitEdData 0x2e34 made it, records before an error stay applied), then SAVE -> 0x2c52: ENVARC: (0x2bde
 * mode 1), and ENV: only when that worked; else USE -> 0x2c78: ENV: (mode 0); no window. A read error shows its
 * message (0xf34: kind 0 = catalog 4 + Fault, a file not opened, silent for mode 0 and 205 (0xbca); kind 1 =
 * catalog 5, an IFF error); a write error the same (0xbfa). ENVARC: is protected (e cleared) after Close (0xcf4,
 * mode != 0); ENV: is not. RC: 0 (0x20000d8 is set by the start-up checks only). Here: a file not opened or not
 * written gives 20 (the 3.1 editor's RC for a file it could not open, 31:0x536); ENVARC: is protected only when
 * written (bug 6). UniPrefs passes FROM alone like USE (save 0); the original opens its window for it. */
#define O35_ENV "ENV:Sys/overscan.prefs"         /* 0x2bac */
#define O35_ENVARC "ENVARC:Sys/overscan.prefs"   /* 0x2bc3 */

typedef struct O35Io {
    long (*load)(const char *path, unsigned char **b, unsigned long *len);   /* 0 and the file (malloc), IoErr, -1 */
    long (*save)(const char *path, const unsigned char *b, unsigned long len, int protect); /* 0, IoErr, -1 */
    void (*text)(char *buf, int len, int kind, const char *path, long err);   /* kind 0 (catalog 4) or 1 (5) */
} O35Io;

typedef unsigned char *(*O35File)(unsigned long *len, void *ud);   /* the writer's file of the list */

static inline void o35_cli_line(char *msg, int msglen, const char *t)
{
    int n = (int)strlen(msg);
    if (n && n + 1 < msglen) msg[n++] = '\n';
    snprintf(msg + n, msglen - n, "%s", t);
}

static inline void o35_cli_norec(const unsigned char *r, unsigned long id, void *ud) { (void)r; (void)id; (void)ud; }

static inline int o35_cli(const char *from, int save, int pal, O35Rec rec, O35File file, void *ud, const O35Io *io,
                          char *msg, int msglen)
{
    const char *path = from ? from : O35_ENV;
    unsigned char *b = NULL;
    unsigned long len = 0;
    long e;
    int rc = 0;
    char t[300];
    msg[0] = 0;
    if ((e = io->load(path, &b, &len)) != 0) {
        if (e < 0 || from || e != 205) {
            io->text(t, sizeof(t), e < 0, path, e);
            o35_cli_line(msg, msglen, t);
            if (e > 0) rc = 20;
        }
    } else {
        int r = o35_scan(b, len, pal, rec ? rec : o35_cli_norec, ud);
        free(b);
        if (r) {
            io->text(t, sizeof(t), 1, path, 0);
            o35_cli_line(msg, msglen, t);
        }
    }
    if (!(b = file(&len, ud))) {
        io->text(t, sizeof(t), 0, save ? O35_ENVARC : O35_ENV, 103);
        o35_cli_line(msg, msglen, t);
        return 20;
    }
    if (save && (e = io->save(O35_ENVARC, b, len, 1)) != 0) path = O35_ENVARC;
    else if ((e = io->save(O35_ENV, b, len, 0)) != 0) path = O35_ENV;
    free(b);
    if (e) {
        io->text(t, sizeof(t), e < 0, path, e);
        o35_cli_line(msg, msglen, t);
        rc = 20;
    }
    return rc;
}

#ifndef AP_NO_GUI
/* below the sync's limit: 44.13 compares unsigned (35:0x30aa, 0x319c, 0x327a), 45.1 signed */
#if O3X9_V35
#define O3X9_BELOW(v, max) ((ULONG)(v) < (ULONG)(max))
#else
#define O3X9_BELOW(v, max) ((LONG)(v) < (LONG)(max))
#endif
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
#include <graphics/monitor.h>
#include <graphics/videocontrol.h>
#include <graphics/gfxbase.h>
#include <graphics/regions.h>
#include <intuition/intuitionbase.h>
#include <prefs/overscan.h>

/* the editor's buffer sizes (0x38, 0x58, 0x60) and the OSCN record */
typedef char chk_di[sizeof(struct DisplayInfo) == 0x38 ? 1 : -1];
typedef char chk_dim[sizeof(struct DimensionInfo) == 0x58 ? 1 : -1];
typedef char chk_mi[sizeof(struct MonitorInfo) == 0x60 ? 1 : -1];
typedef char chk_os[sizeof(struct OverscanPrefs) == 36 ? 1 : -1];

/* a list entry as the editor keeps it (its ListBrowserNode + 14 .. 298) */
typedef struct Mon {
    ULONG id;                    /* the monitor's preferred mode (node+14) */
    UWORD hs[4];                 /* HStart, HStop, VStart, VStop: the SpecialMonitor's sync (node+18) */
    struct DisplayInfo di;       /* node+26 */
    struct DimensionInfo dim;    /* node+82 */
    struct MonitorInfo mi;       /* node+170 */
    char name[32];               /* node+266, 29 characters */
} Mon;

static Mon *mcur, *mdef, *mstart;   /* the editor's 0x684, 0x556, 0x7b2 */
static int nmon, cur = -1;         /* cur: the entry shown (0x8e0), -1 none yet */
static Object *mlist, *sz[4], *bedit[2];
static char sz_txt[4][40];
static const char *names[64];
static Page *opg;

static WORD rw(const struct Rectangle *r) { return (WORD)(r->MaxX - r->MinX + 1); }   /* 0x32b6 */
static WORD rh(const struct Rectangle *r) { return (WORD)(r->MaxY - r->MinY + 1); }   /* 0x32cc */
static void rshift(struct Rectangle *r, WORD dx, WORD dy)                             /* 0x32e4 */
{
    r->MinX += dx; r->MaxX += dx; r->MinY += dy; r->MaxY += dy;
}
static WORD wmod(WORD v, WORD m)                                                      /* 0x3306 */
{
    WORD r;
    if (!m) return 0;
    r = (WORD)((LONG)v % (LONG)m);
    if (r < 0) r += m;
    return r;
}

/* ---- the monitors (0x1d06) ---- */
static int mon_fill(Mon *m, ULONG id)
{
    DisplayInfoHandle h = FindDisplayInfo(id);
    return h && GetDisplayInfoData(h, (UBYTE *)&m->di, sizeof(m->di), DTAG_DISP, (ULONG)-1) &&
           GetDisplayInfoData(h, (UBYTE *)&m->mi, sizeof(m->mi), DTAG_MNTR, (ULONG)-1);
}

static void mons_build(void)
{
    ULONG id = INVALID_ID;
    int cap = 0;
    while ((id = NextDisplayInfo(id)) != INVALID_ID) {
        Mon m;
        ULONG part = id & 0xFFFF1000UL;
        int i, at;
        if (!part) continue;                                 /* the default monitor */
        for (i = 0; i < nmon; i++) if ((mcur[i].id & 0xFFFF1000UL) == part) break;
        if (i < nmon) continue;                              /* one entry a monitor */
        memset(&m, 0, sizeof(m));
        if (!mon_fill(&m, id) || m.di.NotAvailable || !(m.di.PropertyFlags & DIPF_IS_WB)) continue;
        m.id = m.mi.PreferredModeID;                         /* the entry is its preferred mode */
        if (!mon_fill(&m, m.id)) continue;
        {
            DisplayInfoHandle h = FindDisplayInfo(m.id);
            if (!h || !GetDisplayInfoData(h, (UBYTE *)&m.dim, sizeof(m.dim), DTAG_DIMS, (ULONG)-1)) continue;
        }
        if (m.mi.Mspc) {
            struct MonitorSpec *ms = m.mi.Mspc;
            if (ms->ms_Special) {
                m.hs[0] = ms->ms_Special->hsync.asi_Start;
                m.hs[1] = ms->ms_Special->hsync.asi_Stop;
                m.hs[2] = ms->ms_Special->vsync.asi_Start;
                m.hs[3] = ms->ms_Special->vsync.asi_Stop;
            }
            if (ms->ms_Node.xln_Name) {                      /* 29 characters, ".monitor" off, a capital */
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
            Mon *nm = realloc(mcur, (cap + 8) * sizeof(Mon));
            if (!nm) break;
            mcur = nm;
            cap += 8;
        }
        for (at = 0; at < nmon; at++)                        /* before the first not smaller (Stricmp) */
            if (Stricmp((STRPTR)mcur[at].name, (STRPTR)m.name) >= 0) break;
        memmove(&mcur[at + 1], &mcur[at], (nmon - at) * sizeof(Mon));
        mcur[at] = m;
        nmon++;
    }
}

/* the defaults (0x2e34): text and graphics sizes = the nominal size, the default view position, the maximum
 * size moved by what that changes */
static void defaults_make(void)
{
    int i;
    for (i = 0; i < nmon; i++) {
        Mon *m = &mdef[i];
        m->dim.TxtOScan = m->dim.Nominal;
        m->dim.StdOScan = m->dim.Nominal;
        rshift(&m->dim.MaxOScan, (WORD)(m->mi.ViewPosition.x - m->mi.DefaultViewPosition.x),
               (WORD)(m->mi.ViewPosition.y - m->mi.DefaultViewPosition.y));
        m->mi.ViewPosition = m->mi.DefaultViewPosition;
    }
}

/* the sync values kept in range (0x2fe4) */
static void sync_check(Mon *m)
{
    struct MonitorSpec *ms = m->mi.Mspc;
    if (!ms || !ms->ms_Special) return;
    {
        UWORD half = (UWORD)((ms->DeniseMinDisplayColumn + 1) >> 1);
        ULONG vmax = (ULONG)ms->min_row * ms->total_colorclocks - ms->total_colorclocks;
        if ((LONG)half - 1 < (LONG)m->hs[1]) m->hs[1] = (UWORD)(half - 1);
        if (m->hs[0] <= 1) m->hs[0] = 2;
        if (O3X9_BELOW(vmax, m->hs[3])) m->hs[3] = (UWORD)(ms->min_row * ms->total_colorclocks - ms->total_colorclocks);
        if (ms->total_colorclocks > m->hs[2]) m->hs[2] = ms->total_colorclocks;
    }
}

/* an OSCN record onto its entry (0x23a4): the view position in its range, the sizes rescaled to the mode,
 * the text and graphics areas inside the maximum and around the nominal size */
static void oscn_apply(const struct OverscanPrefs *o, Mon *m)
{
    DisplayInfoHandle h = FindDisplayInfo(m->id);
    struct DisplayInfo di;
    struct MonitorInfo mi;
    struct DimensionInfo dim;
    WORD xr, yr;
    Point vp;
    struct Rectangle t, s;
    int k;
    if (!h || !GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, (ULONG)-1) ||
        !GetDisplayInfoData(h, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, (ULONG)-1) ||
        !GetDisplayInfoData(h, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, (ULONG)-1)) return;
    xr = di.Resolution.x ? (WORD)((ULONG)(LONG)mi.ViewResolution.x / (ULONG)(LONG)di.Resolution.x) : 0;
    yr = di.Resolution.y ? (WORD)((ULONG)(LONG)mi.ViewResolution.y / (ULONG)(LONG)di.Resolution.y) : 0;
    if (!xr) xr = 1;
    if (!yr) yr = 1;
    vp = o->os_ViewPos;
    if (mi.ViewPositionRange.MinX > vp.x || mi.ViewPositionRange.MaxX < vp.x)
        vp.x = mi.ViewPositionRange.MinX > vp.x ? mi.ViewPositionRange.MinX : mi.ViewPositionRange.MaxX;
    if (mi.ViewPositionRange.MinY > vp.y || mi.ViewPositionRange.MaxY < vp.y)
        vp.y = mi.ViewPositionRange.MinY > vp.y ? mi.ViewPositionRange.MinY : mi.ViewPositionRange.MaxY;
    if (di.Resolution.x && di.Resolution.y)
        rshift(&dim.MaxOScan, (WORD)(((LONG)mi.ViewPosition.x - vp.x) * mi.ViewResolution.x / di.Resolution.x),
               (WORD)(((LONG)mi.ViewPosition.y - vp.y) * mi.ViewResolution.y / di.Resolution.y));
    t.MinX = 0;
    t.MinY = 0;
    t.MaxX = (WORD)(o->os_Text.x - wmod(o->os_Text.x, xr) - 1);
    t.MaxY = (WORD)(o->os_Text.y - wmod(o->os_Text.y, yr) - 1);
    s = o->os_Standard;
    s.MinX -= wmod(s.MinX, xr);
    s.MinY -= wmod(s.MinY, yr);
    s.MaxX -= wmod((WORD)(s.MaxX + 1), xr);
    s.MaxY -= wmod((WORD)(s.MaxY + 1), yr);
    mi.ViewPosition = vp;
    for (k = 0; k < 2; k++) {
        struct Rectangle *r = k ? &s : &t;
        if (dim.MaxOScan.MinX > r->MinX) r->MinX = dim.MaxOScan.MinX;      /* inside the maximum (0x2320) */
        if (dim.MaxOScan.MinY > r->MinY) r->MinY = dim.MaxOScan.MinY;
        if (dim.MaxOScan.MaxX < r->MaxX) r->MaxX = dim.MaxOScan.MaxX;
        if (dim.MaxOScan.MaxY < r->MaxY) r->MaxY = dim.MaxOScan.MaxY;
        if (dim.Nominal.MinX < r->MinX) r->MinX = dim.Nominal.MinX;        /* around the nominal (0x2362) */
        if (dim.Nominal.MinY < r->MinY) r->MinY = dim.Nominal.MinY;
        if (dim.Nominal.MaxX > r->MaxX) r->MaxX = dim.Nominal.MaxX;
        if (dim.Nominal.MaxY > r->MaxY) r->MaxY = dim.Nominal.MaxY;
    }
    dim.TxtOScan = t;
    dim.StdOScan = s;
    m->dim = dim;
    m->di = di;
    m->mi = mi;
    if (o->os_Magic == OSCAN_MAGIC) {
        m->hs[0] = o->os_HStart; m->hs[1] = o->os_HStop;
        m->hs[2] = o->os_VStart; m->hs[3] = o->os_VStop;
        sync_check(m);
    }
}

/* the file services the host keeps to itself, as its own amiga_io.c does them */
static void os_protect(const char *path) { SetProtection((STRPTR)path, FIBF_EXECUTE); }   /* e cleared */

/* ---- the file: the reader's rules (o35_scan) and the editor's messages (45.1:0xf34, 35:0xffe) ---- */
static char err35[300];
static int start35;                  /* the ENV: file at start gave an error: shown once the window is open */

static void err35_dos(const char *path, LONG e)      /* 0xfca, 35:0x106a: catalog 4 + path, then Fault */
{
    size_t n;
    snprintf(err35, sizeof(err35), TR(4, "Error in file\n%s"), path);
    n = strlen(err35);
    if (n + 2 < sizeof(err35)) {
        err35[n++] = '\n';
        err35[n] = 0;
        Fault(e, NULL, (STRPTR)(err35 + n), (LONG)(sizeof(err35) - n));
    }
}
static void err35_iff(const char *path)              /* 0x1034, 35:0x10ec: catalog 5 with the path */
{
    snprintf(err35, sizeof(err35), TR(5, "Error in IFF file\n%s"), path);
}
static void err35_show(void)                         /* EasyRequest: catalog 1, gadget catalog 28 */
{
    MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)TR(28, "OK"), (STRPTR)"%s", (ULONG)err35);
}

static void rec35(const unsigned char *r, unsigned long id, void *ud)   /* 0x2d20, 35:0x2d30: the first entry of the mode */
{
    struct OverscanPrefs o;
    int i;
    (void)ud;
    memcpy(&o, r, sizeof(o));
    o.os_DisplayID = id;
    for (i = 0; i < nmon; i++) if (mcur[i].id == id) { oscn_apply(&o, &mcur[i]); break; }
}

/* 0x2d4e + 0xa64, 35:0x2d64 + 0xb00: mode 0 = ENV: (a missing file is no error), 1 = ENVARC:, 2 = a file; 1 = read, 0 = error
 * (err35 set). The records before an error stay applied. */
static int file_read(const char *path, int mode)
{
    BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
    struct DisplayInfo di;
    DisplayInfoHandle h;
    LONG n, e;
    u8 *b = NULL;
    int pal = 0, r;
    if (!fh) {
        e = IoErr();
        if (!mode && e == ERROR_OBJECT_NOT_FOUND) return 1;
        err35_dos(path, e);
        return 0;
    }
    Seek(fh, 0, OFFSET_END);
    n = Seek(fh, 0, OFFSET_BEGINNING);
    if (n < 0 || !(b = malloc(n ? n : 1)) || Read(fh, b, n) != n) {   /* IFFERR_READ / NOMEM */
        free(b);
        Close(fh);
        err35_iff(path);
        return 0;
    }
    Close(fh);
    h = FindDisplayInfo(0);
    if (h && GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, (ULONG)-1) && (di.PropertyFlags & DIPF_IS_PAL))
        pal = 1;
    r = o35_scan(b, (unsigned long)n, pal, rec35, NULL);
    free(b);
    if (r) { err35_iff(path); return 0; }
    return 1;
}

/* the file of the current list (0x2ad6, 35:0x2afc), or NULL (no memory) */
static unsigned char *list_file(unsigned long *len, void *ud)
{
    O35Out *e = calloc(nmon ? nmon : 1, sizeof(O35Out));
    u8 *b;
    int i;
    (void)ud;
    if (!e) return NULL;
    for (i = 0; i < nmon; i++) {
        const Mon *m = &mcur[i];
        e[i].id = m->id;
        memcpy(e[i].hs, m->hs, sizeof(e[i].hs));
        e[i].vp_x = m->mi.ViewPosition.x; e[i].vp_y = m->mi.ViewPosition.y;
        e[i].tw = rw(&m->dim.TxtOScan); e[i].th = rh(&m->dim.TxtOScan);
        e[i].std[0] = m->dim.StdOScan.MinX; e[i].std[1] = m->dim.StdOScan.MinY;
        e[i].std[2] = m->dim.StdOScan.MaxX; e[i].std[3] = m->dim.StdOScan.MaxY;
    }
    b = o35_build(e, nmon, len);
    free(e);
    return b;
}

/* 0xbfa + 0x2ad6, 35:0xcba + 0x2afc: NULL, or the editor's message (the file not opened: catalog 4; not written: catalog 5) */
static const char *file_write(const char *path)
{
    unsigned long len = 0;
    u8 *b;
    BPTR fh;
    LONG w;
    int ok;
    if (!(b = list_file(&len, NULL))) { err35_dos(path, ERROR_NO_FREE_STORE); return err35; }
    if (!(fh = Open((STRPTR)path, MODE_NEWFILE))) { LONG x = IoErr(); free(b); err35_dos(path, x); return err35; }
    w = Write(fh, (APTR)b, (LONG)len);
    ok = Close(fh) && w == (LONG)len;
    free(b);
    if (ok) return NULL;
    err35_iff(path);
    return err35;
}

static int written(const Mon *a, const Mon *b)      /* what the file keeps differs */
{
    return a->id != b->id || memcmp(a->hs, b->hs, sizeof(a->hs)) ||
           memcmp(&a->mi.ViewPosition, &b->mi.ViewPosition, sizeof(Point)) ||
           memcmp(&a->dim.TxtOScan, &b->dim.TxtOScan, sizeof(struct Rectangle)) ||
           memcmp(&a->dim.StdOScan, &b->dim.StdOScan, sizeof(struct Rectangle));
}

/* ---- the page ---- */
static void size_text(char *buf, int len, const struct Rectangle *r)
{
    snprintf(buf, len, TR(5018, "%4lu \327 %4lu"), (unsigned long)(UWORD)rw(r), (unsigned long)(UWORD)rh(r));
}

static void shown(void)                              /* 0x27e8: the four sizes; Edit ghosted for a fixed size */
{
    int i, fixed = 1;
    for (i = 0; i < 4; i++) sz_txt[i][0] = 0;
    if (cur >= 0 && cur < nmon) {
        Mon *m = &mcur[cur];
        size_text(sz_txt[0], 40, &m->dim.Nominal);
        size_text(sz_txt[1], 40, &m->dim.TxtOScan);
        size_text(sz_txt[2], 40, &m->dim.StdOScan);
        size_text(sz_txt[3], 40, &m->dim.MaxOScan);
        fixed = rw(&m->dim.Nominal) == rw(&m->dim.MaxOScan) && rh(&m->dim.Nominal) == rh(&m->dim.MaxOScan);
    }
    for (i = 0; i < 4; i++) set(sz[i], MUIA_Text_Contents, (ULONG)sz_txt[i]);
    set(bedit[0], MUIA_Disabled, fixed);
    set(bedit[1], MUIA_Disabled, fixed);
}

/* the Workbench's monitor selected (0x2906); not listed: no entry selected, the shown one kept */
static void select_wb(void)
{
    struct Screen *s = LockPubScreen((STRPTR)"Workbench");
    ULONG part;
    int i;
    if (s) {
        part = GetVPModeID(&s->ViewPort) & 0xFFFF1000UL;
        UnlockPubScreen(NULL, s);
    } else {
        struct Window *iw = NULL;
        if (win) get(win, MUIA_Window_Window, &iw);
        part = iw ? GetVPModeID(&iw->WScreen->ViewPort) & 0xFFFF1000UL : 0;
    }
    if (!part) {
        struct DisplayInfo di;
        DisplayInfoHandle h = FindDisplayInfo(0);
        part = 0x11000;
        if (h && GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, (ULONG)-1) && (di.PropertyFlags & DIPF_IS_PAL))
            part += 0x10000;
    }
    for (i = 0; i < nmon; i++) if ((mcur[i].id & 0xFFFF1000UL) == part) break;
    if (i < nmon) cur = i;
    nnset(mlist, MUIA_List_Active, i < nmon ? i : MUIV_List_Active_Off);
    if (i < nmon) {                          /* the entry at the top, as the original's list shows it (V4 23.11) */
        /* pushed: run once the window has laid the list out */
        DoMethod(app, MUIM_Application_PushMethod, (ULONG)mlist, 2, MUIM_List_Jump, MUIV_List_Jump_Bottom);
        DoMethod(app, MUIM_Application_PushMethod, (ULONG)mlist, 2, MUIM_List_Jump, i);   /* (as far as the list
                                                                                         can scroll) */
    }
    shown();
}

HOOK(sel_func)
{
    LONG a = MUIV_List_Active_Off;
    (void)h; (void)o; (void)args;
    get(mlist, MUIA_List_Active, &a);
    if (a >= 0 && a < nmon) cur = a;
    shown();
    return 0;
}
HOOKDEF(sel_hook, sel_func);

/* ---- the edit screen (0x43fe) ---- */
static struct {
    WORD hw, hh;                 /* handle size 0xa14/0xa16 = 1024 / resolution */
    WORD nw, nh;                 /* nominal size 0xa10/0xa12 */
    WORD xr, yr;                 /* view / mode resolution 0xa18/0xa1a */
    struct Rectangle max, std, txt;   /* 0x9f8, 0xa00, 0xa08: screen coordinates */
    struct Rectangle r, old, save;    /* 0xa24, 0xa2c, 0xa34 */
    WORD hp[6], hpold[6];        /* handle positions 0xa3c, 0xa48 */
    WORD off[4];                 /* 0xa54..0xa5a: MinX, MinY, MaxX, MaxY minus the mouse */
    WORD lim[8];                 /* 0xa5c..0xa6a */
    WORD selx, sely;             /* 0xa6c, 0xa6e */
    Point base, vp;              /* 0xa70, 0xa74 */
    struct RastPort *rp;         /* the screen's (0xa1c) */
    struct Region *rg;           /* 0xa20 */
} ed;
#define L_MINX0 0                /* 0xa5c */
#define L_MINY0 1                /* 0xa5e */
#define L_MAXX0 2                /* 0xa60 */
#define L_MAXY0 3                /* 0xa62 */
#define L_MINX1 4                /* 0xa64 */
#define L_MINY1 5                /* 0xa66 */
#define L_MAXX1 6                /* 0xa68 */
#define L_MAXY1 7                /* 0xa6a */

static void ed_rect(const struct Rectangle *r)       /* 0x3584, complemented */
{
    WORD p[8];
    Move(ed.rp, r->MinX, r->MinY);
    p[0] = r->MaxX; p[1] = r->MinY; p[2] = r->MaxX; p[3] = r->MaxY;
    p[4] = r->MinX; p[5] = r->MaxY; p[6] = r->MinX; p[7] = (WORD)(r->MinY + 1);
    PolyDraw(ed.rp, 4, p);
}

static void ed_handles_at(const struct Rectangle *r, WORD *hp)   /* 0x35f0 */
{
    hp[0] = (WORD)(r->MinX + 1);
    hp[1] = (WORD)(r->MinY + 1);
    hp[2] = (WORD)(((LONG)r->MinX + r->MaxX - ed.hw) >> 1);
    hp[3] = (WORD)(((LONG)r->MinY + r->MaxY - ed.hh) >> 1);
    hp[4] = (WORD)(r->MaxX - ed.hw);
    hp[5] = (WORD)(r->MaxY - ed.hh);
}

static void ed_handles(const WORD *hp)               /* 0x3a24: the nine handles */
{
    int i, j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            RectFill(ed.rp, hp[i * 2], hp[j * 2 + 1], hp[i * 2] + ed.hw - 1, hp[j * 2 + 1] + ed.hh - 1);
}

static void ed_mark(const WORD *hp, const WORD *hpo) /* 0x366a: the dragged handle, the old one off */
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

static void ed_readouts(void)                        /* 0x3d2e */
{
    char t[80];
    WORD w = rw(&ed.max), y;
    SetDrMd(ed.rp, JAM2);
    snprintf(t, sizeof(t), TR(5014, "Current Position: (%4lu,%4lu)"), (unsigned long)(UWORD)ed.r.MinX,
             (unsigned long)(UWORD)ed.r.MinY);
    y = (WORD)(rh(&ed.max) - ed.hh - 64);
    Move(ed.rp, (w - TextLength(ed.rp, (STRPTR)t, strlen(t))) / 2, y);
    Text(ed.rp, (STRPTR)t, strlen(t));
    snprintf(t, sizeof(t), TR(5013, "    Current Size: %4lu \327 %4lu"), (unsigned long)(UWORD)rw(&ed.r),
             (unsigned long)(UWORD)rh(&ed.r));
    y = (WORD)(rh(&ed.max) - ed.hh - 55);
    Move(ed.rp, (w - TextLength(ed.rp, (STRPTR)t, strlen(t))) / 2, y);
    Text(ed.rp, (STRPTR)t, strlen(t));
    SetDrMd(ed.rp, COMPLEMENT);
}

static void ed_title(const char *s)                  /* 0x3e9c: centred lines from y = handle + 25, 9 apart */
{
    WORD y = (WORD)(ed.hh + 25);
    for (;;) {
        int n = 0;
        while (s[n] && s[n] != '\n') n++;
        if (n > 1) {
            Move(ed.rp, (rw(&ed.max) - TextLength(ed.rp, (STRPTR)s, n)) / 2, y);
            Text(ed.rp, (STRPTR)s, n);
        }
        if (!s[n]) break;
        s += n + 1;
        y += 9;
    }
    ed_readouts();
}

static int ed_hit(WORD x, WORD y)                    /* 0x3328: a handle under the pointer starts a drag */
{
    struct Rectangle *r = &ed.r;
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
    x -= wmod(x, ed.xr);
    y -= wmod(y, ed.yr);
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

static void clamp(WORD *v, WORD lo, WORD hi)
{
    if (lo > *v) *v = lo;
    else if (hi < *v) *v = hi;
}

static void ed_drag(WORD x, WORD y)                  /* 0x3776 */
{
    struct Rectangle *r = &ed.r;
    x -= wmod(x, ed.xr);
    y -= wmod(y, ed.yr);
    if (ed.selx == 1) { r->MinX = (WORD)(x + ed.off[0]); clamp(&r->MinX, ed.lim[L_MINX0], ed.lim[L_MINX1]); }
    else if (ed.selx == 3) { r->MaxX = (WORD)(x + ed.off[2]); clamp(&r->MaxX, ed.lim[L_MAXX0], ed.lim[L_MAXX1]); }
    if (ed.sely == 1) { r->MinY = (WORD)(y + ed.off[1]); clamp(&r->MinY, ed.lim[L_MINY0], ed.lim[L_MINY1]); }
    else if (ed.sely == 3) { r->MaxY = (WORD)(y + ed.off[3]); clamp(&r->MaxY, ed.lim[L_MAXY0], ed.lim[L_MAXY1]); }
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

/* the programmable sync moved (0x3066 .. 0x3168): the live SpecialMonitor and the chip registers */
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
    case 4:                                          /* left (0x3066) */
        if ((LONG)(((ms->DeniseMinDisplayColumn + 1) >> 1) - 1) > (LONG)hs->asi_Stop) {
            hs->asi_Start++; hs->asi_Stop++;
            HSSTRT = hs->asi_Start; HSSTOP = hs->asi_Stop;
        }
        break;
    case 5:                                          /* right (0x30b8) */
        if (hs->asi_Start > 2) {
            hs->asi_Start--; hs->asi_Stop--;
            HSSTRT = hs->asi_Start; HSSTOP = hs->asi_Stop;
        }
        break;
    case 2:                                          /* up (0x30f6) */
        if (O3X9_BELOW(vs->asi_Stop, (ULONG)ms->min_row * ms->total_colorclocks - ms->total_colorclocks)) {
            vs->asi_Start += ms->total_colorclocks; vs->asi_Stop += ms->total_colorclocks;
            VSSTRT = (UWORD)(vs->asi_Start / ms->total_colorclocks);
            VSSTOP = (UWORD)(vs->asi_Stop / ms->total_colorclocks);
        }
        break;
    case 3:                                          /* down (0x3168) */
        if (ms->total_colorclocks < vs->asi_Start) {
            vs->asi_Start -= ms->total_colorclocks; vs->asi_Stop -= ms->total_colorclocks;
            VSSTRT = (UWORD)(vs->asi_Start / ms->total_colorclocks);
            VSSTOP = (UWORD)(vs->asi_Stop / ms->total_colorclocks);
        }
        break;
    }
}

static int sync_arrows(struct MonitorSpec *ms)       /* 0x31c6: the arrows are shown */
{
    struct SpecialMonitor *sp;
    if (!ms || !(sp = ms->ms_Special)) return 0;
    if (O3X9_BELOW(sp->vsync.asi_Stop, (ULONG)ms->min_row * ms->total_colorclocks - ms->total_colorclocks) ||
        sp->vsync.asi_Start > ms->total_colorclocks || sp->hsync.asi_Start > 2 ||
        (LONG)(((ms->DeniseMinDisplayColumn + 1) >> 1) - 1) > (LONG)sp->hsync.asi_Stop) return 1;
    return 0;
}

/* a gadget's frame and centred text in the screen's pens (0x3ffc, 0x3f60) */
static void ed_button(struct Window *w, struct Gadget *g, LONG txt)
{
    struct RastPort *rp = w->RPort;
    WORD x0 = g->LeftEdge, y0 = g->TopEdge, x1 = (WORD)(x0 + g->Width - 1), y1 = (WORD)(y0 + g->Height - 1);
    const char *s = txt ? TR(txt, txt == 5016 ? "OK" : "Cancel") : "";
    SetAPen(rp, ed.rp->FgPen);
    SetBPen(rp, ed.rp->BgPen);
    RectFill(rp, x0, y0, x1, y0);
    RectFill(rp, x0, y1, x1, y1);
    RectFill(rp, x0, y0 + 1, x0 + 1, y1 - 1);
    RectFill(rp, x1 - 1, y0 + 1, x1, y1 - 1);
    Move(rp, x0 + w->BorderLeft + (g->Width - TextLength(rp, (STRPTR)s, strlen(s))) / 2, y1 - 4 + w->BorderTop);
    Text(rp, (STRPTR)s, strlen(s));
}

/* the events (0x40e6): 1 = OK */
static int ed_loop(struct Window *w, struct MonitorSpec *ms)
{
    int drag = 0, held = 0, wait = 0;
    struct Gadget *hg = NULL;
    ULONG sig = (1UL << w->UserPort->mp_SigBit) | SIGBREAKF_CTRL_C;
    for (;;) {
        struct IntuiMessage *im;
        ULONG got = Wait(sig);
        if (got & SIGBREAKF_CTRL_C) { Signal(FindTask(NULL), SIGBREAKF_CTRL_C); return 0; }
        while ((im = (struct IntuiMessage *)GetMsg(w->UserPort)) != NULL) {
            struct IntuiMessage m = *im;
            ReplyMsg((struct Message *)im);
            switch (m.Class) {
            case IDCMP_RAWKEY:                       /* the cursor keys move the sync */
                if (m.Code == 79) sync_step(ms, 4);
                else if (m.Code == 78) sync_step(ms, 5);
                else if (m.Code == 77) sync_step(ms, 3);
                else if (m.Code == 76) sync_step(ms, 2);
                break;
            case IDCMP_VANILLAKEY:
                if (m.Code == 13 || m.Code == 'v') return 1;
                if (m.Code == 27 || m.Code == 'b') return 0;
                break;
            case IDCMP_INACTIVEWINDOW:
                held = 0;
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
                held = 0;
                break;
            case IDCMP_MOUSEMOVE:
                if (drag) { ed_drag(w->MouseX, w->MouseY); ed_readouts(); }
                break;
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
            case IDCMP_GADGETUP:
                held = 0;
                hg = (struct Gadget *)m.IAddress;
                if (hg->GadgetID == 0) return 1;
                if (hg->GadgetID == 1) return 0;
                break;
            }
        }
    }
}

/* OK (0x3b1e): the other area follows, the text area's corner becomes the view position */
static void ed_commit(Mon *m, int text)
{
    WORD dw = (WORD)(rw(&ed.txt) - rw(&ed.std)), dh = (WORD)(rh(&ed.txt) - rh(&ed.std)), dx, dy;
    if (dw <= 0) dw = 0;
    if (dh <= 0) dh = 0;
    if (text) { ed.std.MaxX += dw; ed.std.MaxY += dh; }
    else { ed.txt.MaxX -= dw; ed.txt.MaxY -= dh; }
    dx = (WORD)(ed.std.MinX - ed.txt.MinX);
    if (dx <= 0) { dx = (WORD)(ed.std.MaxX - ed.txt.MaxX); if (dx >= 0) dx = 0; }
    dy = (WORD)(ed.std.MinY - ed.txt.MinY);
    if (dy <= 0) { dy = (WORD)(ed.std.MaxY - ed.txt.MaxY); if (dy >= 0) dy = 0; }
    if (text) rshift(&ed.std, (WORD)-dx, (WORD)-dy);
    else rshift(&ed.txt, dx, dy);
    if (m->mi.ViewResolution.x && m->mi.ViewResolution.y) {
        ed.vp.x = (WORD)((LONG)ed.txt.MinX * m->di.Resolution.x / m->mi.ViewResolution.x + ed.base.x);
        ed.vp.y = (WORD)((LONG)ed.txt.MinY * m->di.Resolution.y / m->mi.ViewResolution.y + ed.base.y);
    }
    if (m->di.Resolution.x && m->di.Resolution.y)
        rshift(&m->dim.MaxOScan, (WORD)(((LONG)m->mi.ViewPosition.x - ed.vp.x) * m->mi.ViewResolution.x / m->di.Resolution.x),
               (WORD)(((LONG)m->mi.ViewPosition.y - ed.vp.y) * m->mi.ViewResolution.y / m->di.Resolution.y));
    dx = (WORD)-ed.txt.MinX;
    dy = (WORD)-ed.txt.MinY;
    rshift(&ed.txt, dx, dy);
    rshift(&ed.std, dx, dy);
    m->dim.TxtOScan = ed.txt;
    m->dim.StdOScan = ed.std;
    m->mi.ViewPosition = ed.vp;
}

/* the edit screen's colours, 3 ColorSpecs (index, red, green, blue; -1 ends), copied from the editors' data:
 * 3.9 45.1 hunk 1 (data) offset 0x2c8, the same in 3.5 44.13 hunk 2 offset 0x2c8. The sync arrows are
 * UniPrefs' own (overscan_art.h, tools/overscan_art.py), in the place of the editors' Borders at 0x2e8.. */
static const WORD edit_colors[12] = { 0, 3, 3, 3, 1, 10, 10, 10, -1, 0, 0, 0 };
#include "overscan_art.h"

static int edit(Mon *m, int text)
{
    static const struct TextAttr topaz8 = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct TagItem vc[] = { { VTAG_CHROMA_PEN_SET, 1 }, { VTAG_CHROMAKEY_SET, 1 }, { TAG_DONE, 0 } };
    struct ColorSpec cs[3];
    struct Border bd[4];
    WORD xy[4][16];
    struct Gadget g[6];
    struct Screen *s;
    struct Window *w = NULL;
    struct MonitorSpec *ms = m->mi.Mspc;
    struct AnalogSignalInterval sh = { 0, 0 }, sv = { 0, 0 };
    int opened = 0, ok = 0, i, arrows;
    memset(&ed, 0, sizeof(ed));
    ed.vp = m->mi.ViewPosition;
    if (m->mi.ViewResolution.x && m->mi.ViewResolution.y) {
        ed.base.x = (WORD)((LONG)m->dim.MaxOScan.MinX * m->di.Resolution.x / m->mi.ViewResolution.x + ed.vp.x);
        ed.base.y = (WORD)((LONG)m->dim.MaxOScan.MinY * m->di.Resolution.y / m->mi.ViewResolution.y + ed.vp.y);
    }
    ed.max = m->dim.MaxOScan; ed.std = m->dim.StdOScan; ed.txt = m->dim.TxtOScan;      /* 0x3a92 */
    rshift(&ed.max, (WORD)-m->dim.MaxOScan.MinX, (WORD)-m->dim.MaxOScan.MinY);
    rshift(&ed.std, (WORD)-m->dim.MaxOScan.MinX, (WORD)-m->dim.MaxOScan.MinY);
    rshift(&ed.txt, (WORD)-m->dim.MaxOScan.MinX, (WORD)-m->dim.MaxOScan.MinY);
    ed.lim[L_MINX0] = ed.max.MinX; ed.lim[L_MAXX1] = ed.max.MaxX;       /* 0x49e2..0x4a06, after 0x3a92 */
    ed.lim[L_MINY0] = ed.max.MinY; ed.lim[L_MAXY1] = ed.max.MaxY;
    ed.nw = rw(&m->dim.Nominal); ed.nh = rh(&m->dim.Nominal);
    ed.xr = m->di.Resolution.x ? (WORD)(m->mi.ViewResolution.x / m->di.Resolution.x) : 1;
    ed.yr = m->di.Resolution.y ? (WORD)(m->mi.ViewResolution.y / m->di.Resolution.y) : 1;
    ed.hw = m->di.Resolution.x ? (WORD)(1024 / m->di.Resolution.x) : 8;
    ed.hh = m->di.Resolution.y ? (WORD)(1024 / m->di.Resolution.y) : 8;
    if (!(ed.rg = NewRegion())) goto beep;
    if (ms && ms->ms_Special) {                      /* the entry's sync on the live monitor while editing */
        sh = ms->ms_Special->hsync; sv = ms->ms_Special->vsync;
        ms->ms_Special->hsync.asi_Start = m->hs[0]; ms->ms_Special->hsync.asi_Stop = m->hs[1];
        ms->ms_Special->vsync.asi_Start = m->hs[2]; ms->ms_Special->vsync.asi_Stop = m->hs[3];
    }
    memset(cs, 0, sizeof(cs));
    for (i = 0; i < 3; i++) {
        cs[i].ColorIndex = edit_colors[i * 4];
        cs[i].Red = (UWORD)edit_colors[i * 4 + 1];
        cs[i].Green = (UWORD)edit_colors[i * 4 + 2];
        cs[i].Blue = (UWORD)edit_colors[i * 4 + 3];
    }
    s = OpenScreenTags(NULL, SA_DisplayID, m->id, SA_Overscan, OSCAN_MAX, SA_ShowTitle, FALSE,
                       SA_Colors, (ULONG)cs, SA_Font, (ULONG)&topaz8, SA_Exclusive, TRUE,
                       SA_VideoControl, (ULONG)vc, TAG_DONE);
    if (!s) goto restore;
    if (ms && ms->ms_Special) {
        HSSTRT = m->hs[0]; HSSTOP = m->hs[1];
        if (ms->total_colorclocks) { VSSTRT = (UWORD)(m->hs[2] / ms->total_colorclocks); VSSTOP = (UWORD)(m->hs[3] / ms->total_colorclocks); }
    }
    /* the gadgets: OK (0), Cancel (1); the sync arrows up (2), down (3), left (4), right (5) */
    memset(g, 0, sizeof(g));
    memset(bd, 0, sizeof(bd));
    for (i = 0; i < 2; i++) {
        g[i].TopEdge = (WORD)(s->Height - ed.hh - 45);
        g[i].Width = 87; g[i].Height = 14;
        g[i].Activation = GACT_RELVERIFY; g[i].GadgetType = GTYP_BOOLGADGET; g[i].GadgetID = (UWORD)i;
    }
    g[0].LeftEdge = (WORD)(ed.hw + 70);
    g[1].LeftEdge = (WORD)(s->Width - ed.hw - 157);
    g[0].NextGadget = &g[1];
    arrows = sync_arrows(ms);
    if (arrows) {
        static const WORD at[4][2] = { { 75, -10 }, { 75, 26 }, { 45, 10 }, { 100, 10 } };   /* up, down, left, right */
        static const WORD as[4][2] = { { 25, 20 }, { 25, 20 }, { 30, 16 }, { 30, 16 } };
        static const WORD bo[4][2] = { { 8, 7 }, { 8, 7 }, { 11, 6 }, { 13, 6 } };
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
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 0, WA_Width, s->Width, WA_Height, s->Height,
                       WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_GADGETDOWN | IDCMP_GADGETUP |
                       IDCMP_RAWKEY | IDCMP_INACTIVEWINDOW | IDCMP_VANILLAKEY | IDCMP_INTUITICKS,
                       WA_Flags, WFLG_BACKDROP | WFLG_REPORTMOUSE | WFLG_BORDERLESS | WFLG_ACTIVATE | WFLG_RMBTRAP |
                       WFLG_NOCAREREFRESH, WA_CustomScreen, (ULONG)s, WA_Gadgets, (ULONG)&g[0], TAG_DONE);
    if (w) {
        opened = 1;
        ed.rp = &s->RastPort;
        SetABPenDrMd(ed.rp, 0, 1, JAM2);
        SetRast(ed.rp, 1);
        if (arrows) {
            RefreshGList(&g[2], w, NULL, 4);
            for (i = 2; i < 6; i++) ed_button(w, &g[i], 0);
        }
        ed_button(w, &g[0], 5016);
        ed_button(w, &g[1], 5017);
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
            if (ms && ms->ms_Special) {
                m->hs[0] = ms->ms_Special->hsync.asi_Start; m->hs[1] = ms->ms_Special->hsync.asi_Stop;
                m->hs[2] = ms->ms_Special->vsync.asi_Start; m->hs[3] = ms->ms_Special->vsync.asi_Stop;
            }
        }
        CloseWindow(w);
    }
    CloseScreen(s);
restore:
    if (ms && ms->ms_Special) {                      /* the live sync back; the chips too if it is shown */
        ULONG lk;
        ms->ms_Special->hsync = sh;
        ms->ms_Special->vsync = sv;
        lk = LockIBase(0);
        if (GfxBase->current_monitor == ms) {
            HSSTRT = sh.asi_Start; HSSTOP = sh.asi_Stop;
            if (ms->total_colorclocks) { VSSTRT = (UWORD)(sv.asi_Start / ms->total_colorclocks); VSSTOP = (UWORD)(sv.asi_Stop / ms->total_colorclocks); }
        }
        UnlockIBase(lk);
    }
    DisposeRegion(ed.rg);
beep:
    if (!opened) DisplayBeep(NULL);
    return ok;
}

HOOK(edit_func)                                      /* Edit Text Size... (13), Edit Graphics Size... (14) */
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

/* ---- the menus and the buttons ---- */

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    int op = (int)(LONG)h->h_Data;
    (void)p;
    switch (op) {
    case 0:                                          /* Open... (0x2d4e mode 2): onto the current values */
        if (!file_read(path, 2)) { select_wb(); err35_show(); return 1; }   /* 0x2dba: selected in any case */
        select_wb();
        return 0;
    case 1:                                          /* Save As... */
        if (file_write(path)) { err35_show(); return 1; }
        os_protect(path);
        return 0;
    case 2:                                          /* Reset To Defaults (0x2dcc) */
        memcpy(mcur, mdef, nmon * sizeof(Mon));
        select_wb();
        return 0;
    case 3:                                          /* Last Saved (0x2dea): ENVARC onto the current values */
        if (!file_read("ENVARC:Sys/overscan.prefs", 1)) { select_wb(); err35_show(); return 1; }   /* missing: shown */
        select_wb();
        return 0;
    case 4:                                          /* Restore (0x2dfc) */
        memcpy(mcur, mstart, nmon * sizeof(Mon));
        select_wb();
        return 0;
    }
    return 0;
}
static struct Hook fileop_hook[5];

static int pending(Page *p)
{
    int i;
    (void)p;
    for (i = 0; i < nmon; i++) if (written(&mcur[i], &mstart[i])) return 1;
    return 0;
}

/* Save (0x2c52): ENVARC then ENV; Use (0x2c78): ENV */
static const char *write_prefs(Page *p, int archive)    /* 35:0x2c64, 0x2c82 */
{
    const char *e;
    (void)p;
    if (archive) {
        if ((e = file_write("ENVARC:Sys/overscan.prefs")) != NULL) return e;
        os_protect("ENVARC:Sys/overscan.prefs");
    }
    if ((e = file_write("ENV:Sys/overscan.prefs")) != NULL) return e;
    memcpy(mstart, mcur, nmon * sizeof(Mon));       /* the page starts from what was written */
    return NULL;
}

static Object *page(Page *p)
{
    const char *const lab[4] = { TR(5006, "Minimum Size:"), TR(5007, "Text Size:"), TR(5008, "Graphics Size:"), TR(5009, "Maximum Size:") };
    Object *cols = ColGroup(2), End;
    int i;
    p->wintitle = TR(5000, "Overscan Preferences");
    opg = p;
    if (!mcur) {                                     /* 0x2e34, then ENV (0x2d4e), then the start-up copy (0x2e1a) */
        mons_build();
        if (nmon) {
            mdef = malloc(nmon * sizeof(Mon));
            mstart = malloc(nmon * sizeof(Mon));
            if (!mdef || !mstart) { free(mdef); free(mstart); mdef = mstart = NULL; nmon = 0; }
            else {
                memcpy(mdef, mcur, nmon * sizeof(Mon));
                defaults_make();
                start35 = !file_read("ENV:Sys/overscan.prefs", 0);
                memcpy(mstart, mcur, nmon * sizeof(Mon));
            }
        }
    }
    mlist = str_list();
    for (i = 0; i < nmon && i < (int)SIZEOF(names) - 1; i++) {
        names[i] = mcur[i].name;
        DoMethod(mlist, MUIM_List_InsertSingle, (ULONG)names[i], MUIV_List_Insert_Bottom);
    }
    for (i = 0; i < 4; i++) {
        sz[i] = TextObject, MUIA_Text_Contents, "", End;
        DoMethod(cols, OM_ADDMEMBER, (ULONG)Label1(lab[i]));
        DoMethod(cols, OM_ADDMEMBER, (ULONG)sz[i]);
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
    return HGroup,
        Child, VGroup, GroupFrameT(TR(5003, "Monitor Types")), Child, listview(mlist), End,
        Child, VGroup, GroupFrameT(TR(5015, "Dimensions")),
            Child, cols,
            Child, bedit[0],
            Child, bedit[1],
            Child, VSpace(0),
            End,
        End;
}

static void after(Page *p)                           /* the Workbench's monitor (0x2906) */
{
    (void)p;
    select_wb();
    if (start35) { start35 = 0; err35_show(); }
}

static void ex(void)
{
    free(mcur); free(mdef); free(mstart);
    mcur = mdef = mstart = NULL;
    nmon = 0;
    cur = -1;
    mlist = NULL;
    opg = NULL;
    start35 = 0;
}

/* the CLI's files on the Amiga, as the page reads and writes them */
static inline long o35_cli_load(const char *path, unsigned char **b, unsigned long *len)
{
    BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
    LONG n;
    if (!fh) { LONG e = IoErr(); return e ? e : ERROR_OBJECT_NOT_FOUND; }
    Seek(fh, 0, OFFSET_END);
    n = Seek(fh, 0, OFFSET_BEGINNING);
    if (n < 0 || !(*b = malloc(n ? n : 1))) { Close(fh); return -1; }          /* IFFERR_READ / NOMEM: kind 1 */
    if (Read(fh, *b, n) != n) { free(*b); *b = NULL; Close(fh); return -1; }
    Close(fh);
    *len = (unsigned long)n;
    return 0;
}
static inline long o35_cli_save(const char *path, const unsigned char *b, unsigned long len, int protect)
{
    BPTR fh = Open((STRPTR)path, MODE_NEWFILE);
    LONG w;
    int ok;
    if (!fh) { LONG e = IoErr(); return e ? e : ERROR_OBJECT_NOT_FOUND; }
    w = Write(fh, (APTR)b, (LONG)len);
    ok = Close(fh) && w == (LONG)len;
    if (ok && protect) os_protect(path);            /* 0xcf4 (bug 6: the original protects a failed file too) */
    return ok ? 0 : -1;
}
static inline void o35_cli_text(char *buf, int len, int kind, const char *path, long err)
{
    char *c;
    if (kind) err35_iff(path);
    else err35_dos(path, err);
    snprintf(buf, len, "%s", err35);
    for (c = buf; *c; c++) if (*c == '\n') *c = ' ';   /* the requester's lines on one line */
}
static inline int o35_cli_run(const char *from, int save, char *msg, int msglen)
{
    static const O35Io io = { o35_cli_load, o35_cli_save, o35_cli_text };
    struct DisplayInfo di;
    DisplayInfoHandle h;
    int pal = 0, rc;
    if (mcur) { snprintf(msg, msglen, "the page is open"); return 20; }
    mons_build();                                    /* 0x2e34 */
    h = FindDisplayInfo(0);                          /* the default monitor (0x2cd4; bug 3: unchecked there) */
    if (h && GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, (ULONG)-1) && (di.PropertyFlags & DIPF_IS_PAL))
        pal = 1;
    rc = o35_cli(from, save, pal, rec35, list_file, NULL, &io, msg, msglen);
    ex();
    return rc;
}
#else
/* the host tests' display database (tests/test_core.c): the default monitor, a record onto the list, the file of
 * the list; without it (make check) no monitor */
int o35_host_db(int *pal, O35Rec *rec, O35File *file, void **ud) __attribute__((weak));
static inline unsigned char *o35_cli_empty(unsigned long *len, void *ud) { (void)ud; return o35_build(NULL, 0, len); }
static inline long o35_cli_load(const char *path, unsigned char **b, unsigned long *len)
{
    u8 *x;
    u32 l;
    if (!io_load(path, &x, &l)) return 205;
    *b = x;
    *len = l;
    return 0;
}
static inline long o35_cli_save(const char *path, const unsigned char *b, unsigned long len, int protect)
{
    (void)protect;
    return io_save(path, b, (u32)len) ? 0 : 1;
}
static inline void o35_cli_text(char *buf, int len, int kind, const char *path, long err)
{
    if (kind) snprintf(buf, len, "Error in IFF file %s", path);
    else snprintf(buf, len, "Error in file %s, error %ld", path, err);
}
static inline int o35_cli_run(const char *from, int save, char *msg, int msglen)
{
    static const O35Io io = { o35_cli_load, o35_cli_save, o35_cli_text };
    O35Rec rec = NULL;
    O35File file = o35_cli_empty;
    void *ud = NULL;
    int pal = 0;
    if (o35_host_db && !o35_host_db(&pal, &rec, &file, &ud)) { snprintf(msg, msglen, "no database"); return 20; }
    return o35_cli(from, save, pal, rec, file, ud, &io, msg, msglen);
}
#endif

/* the descriptor's cli (MF_EXT): UniPrefs <Module> [FROM=file] USE|SAVE, the editor's CLI (o35_cli above) */
static inline int overscan39_cli(const char *from, int save, char *msg, int msglen)
{
    if (save == 2) return -1;                       /* neither USE nor SAVE: the editor opens its window */
    return o35_cli_run(from, save, msg, msglen);
}
