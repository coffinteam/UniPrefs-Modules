/* MagicMenu - ENV:MagicMenu.prefs (the "MagicMenu/2:" Name=Value text) for the MagicMenu commodity; page like
 * MagicMenuPrefs 3.1 (15.8.2026, Version 3 by Jan Zahurancik / AmiKit, after MagicMenu 2.35's editor).
 * docs/magicmenu-spec-2026-11-24.md has the editor's behaviour with its code offsets (C:x = code hunk 0,
 * D:x = data hunk 3).
 *
 * The settings are the commodity's 600-byte structure (magic 20041970, version 2); the file holds 73 of its
 * fields by name (table D:0x478). mm_read/mm_build are the editor's RestoreData/StoreData (C:0xa464, C:0xa72c)
 * with ReadPrefs' rule (C:0xc10), mm_to_gui/mm_from_gui its structure -> gadgets (C:0x5804) and gadgets ->
 * structure (C:0x6054) passes; all pure and host-tested (the user's file comes back byte for byte, the defaults
 * as the editor writes them).
 * Live effect: Save, Use and Test send the structure to the commodity's port "MagicMenu" (MMC_NEWCONFIG, C:0x84c);
 * at start the page asks the commodity for its settings (MMC_GETCONFIG, C:0x734), else reads ENV:.
 * The help texts are UniPrefs' own words (help_def), or the editor's catalog's.
 *
 * Original bugs not copied (spec section 8): 1 a file without the closing '#' line re-reads its last line (error
 * or endless loop); 2 Use ignores a failed ENV: write; 3 Test starts MagicMenu but does not wait for its port;
 * 4 a failed start leaks two NIL: handles; 5 an empty text value is read past its end; 6 the backdrop file and
 * the keyboard shortcut cut to 198 characters by their gadgets; 7 an empty file is parsed from uninitialised
 * memory.
 * Not carried over: the sample menu preview (exclusive screen pens, see spec 7), About, the editor's own screen.
 * The Settings menu's three checkmarks are on the Keyboard page.
 */
#include "kit.h"

#define MM_SIZE   600
#define MM_MAGIC  20041970UL
#define MM_VER    2
#define MM_NITEMS 73

/* dos errors as RestoreData returns them */
#define E_NOTFOUND  205
#define E_REQUIRED  116
#define E_NEEDSARG  117
#define E_TOOMANY   118
#define E_WRONGTYPE 212

/* field offsets in the structure (MMPrefs of MagicMenu 2.35 + the 3.x tail from 0x234) */
enum {
    O_MENUTYPE = 8, O_ENABLED = 9, O_MARKSUB = 10, O_DBLBORDER = 11, O_NONBLOCK = 12, O_KCENABLED = 13,
    O_KCGOTOP = 14, O_KCALTR = 15, O_KCPUCENTER = 16, O_PREFSCR = 17, O_DELAYED = 18, O_FRAMES = 19,
    O_SHADOWS = 20, O_PDMODE = 21, O_PDLOOK = 22, O_PUMODE = 23, O_PULOOK = 24, O_KCKEY = 25, O_PREC = 226,
    O_PENS = 228, O_TRANSP = 300, O_HIDIS = 301, O_SEPSTYLE = 302, O_VERIFY = 303, O_FIX = 304, O_BACKFILL = 305,
    O_PDTRANSP = 561, O_TRANSHI = 562, O_TRANSBF = 563, O_SHDIST = 564, O_SHINT = 565, O_SHCOL = 566,
    O_PDDELAY = 578, O_PDCENTER = 580, O_PDSEP = 582, O_PDMARK = 584, O_PDDBL = 586, O_PDFRAMES = 588,
    O_PDSHADOWS = 590, O_PDSHDIST = 592, O_PDSHINT = 594, O_PDBG = 596, O_PDSEL = 598
    /* each O_PDx + 1 = the same for pop-up menus */
};
#define KCKEY_LEN   200
#define BACKFILL_LEN 256

enum { T_UBYTE = 1, T_WORD = 2, T_BOOL = 4, T_ULONG = 7, T_TEXT = 9 };   /* storage.h SIT_ numbers */
typedef struct { const char *name; unsigned short off, size; unsigned char type; } MMItem;

/* the editor's item table (D:0x478, 16 bytes each): file order = table order */
static const MMItem mm_items[MM_NITEMS] = {
    { "MenuType", 8, 1, T_UBYTE }, { "Enabled", 9, 1, T_BOOL }, { "MarkSub", 10, 1, T_BOOL },
    { "DblBorder", 11, 1, T_BOOL }, { "NonBlocking", 12, 1, T_BOOL }, { "KCEnabled", 13, 1, T_BOOL },
    { "KCGoTop", 14, 1, T_BOOL }, { "KCAltRCommand", 15, 1, T_BOOL }, { "KCPUCenter", 16, 1, T_BOOL },
    { "PreferScreenColours", 17, 1, T_BOOL }, { "Delayed", 18, 1, T_BOOL }, { "DrawFrames", 19, 1, T_BOOL },
    { "CastShadows", 20, 1, T_BOOL }, { "PDMode", 21, 1, T_UBYTE }, { "PDLook", 22, 1, T_UBYTE },
    { "PUMode", 23, 1, T_UBYTE }, { "PULook", 24, 1, T_UBYTE }, { "KCKeyStr", 25, 200, T_TEXT },
    { "Precision", 226, 2, T_WORD },
    { "LightEdge.R", 228, 4, T_ULONG }, { "LightEdge.G", 232, 4, T_ULONG }, { "LightEdge.B", 236, 4, T_ULONG },
    { "DarkEdge.R", 240, 4, T_ULONG }, { "DarkEdge.G", 244, 4, T_ULONG }, { "DarkEdge.B", 248, 4, T_ULONG },
    { "Background.R", 252, 4, T_ULONG }, { "Background.G", 256, 4, T_ULONG }, { "Background.B", 260, 4, T_ULONG },
    { "Text.R", 264, 4, T_ULONG }, { "Text.G", 268, 4, T_ULONG }, { "Text.B", 272, 4, T_ULONG },
    { "HighText.R", 276, 4, T_ULONG }, { "HighText.G", 280, 4, T_ULONG }, { "HighText.B", 284, 4, T_ULONG },
    { "Fill.R", 288, 4, T_ULONG }, { "Fill.G", 292, 4, T_ULONG }, { "Fill.B", 296, 4, T_ULONG },
    { "Transparency", 300, 1, T_BOOL }, { "HighlightDisabled", 301, 1, T_BOOL },
    { "SeparatorBarStyle", 302, 1, T_UBYTE }, { "VerifyPatches", 303, 1, T_BOOL }, { "FixPatches", 304, 1, T_BOOL },
    { "Backfill", 305, 256, T_TEXT }, { "PDTransparent", 561, 1, T_BOOL }, { "TransHighlight", 562, 1, T_BOOL },
    { "TransBackfill", 563, 1, T_BOOL }, { "ShadowDistance", 564, 1, T_UBYTE }, { "ShadowIntensity", 565, 1, T_UBYTE },
    { "PDOpenDelay", 578, 1, T_UBYTE }, { "PUOpenDelay", 579, 1, T_UBYTE }, { "PDCenterBox", 580, 1, T_UBYTE },
    { "PUCenterBox", 581, 1, T_UBYTE }, { "PDSeparatorStyle", 582, 1, T_UBYTE }, { "PUSeparatorStyle", 583, 1, T_UBYTE },
    { "PDMarkSub", 584, 1, T_UBYTE }, { "PUMarkSub", 585, 1, T_UBYTE }, { "PDDblBorder", 586, 1, T_UBYTE },
    { "PUDblBorder", 587, 1, T_UBYTE }, { "PDDrawFrames", 588, 1, T_UBYTE }, { "PUDrawFrames", 589, 1, T_UBYTE },
    { "PDCastShadows", 590, 1, T_UBYTE }, { "PUCastShadows", 591, 1, T_UBYTE }, { "PDShadowDist", 592, 1, T_UBYTE },
    { "PUShadowDist", 593, 1, T_UBYTE }, { "PDShadowInt", 594, 1, T_UBYTE }, { "PUShadowInt", 595, 1, T_UBYTE },
    { "PDBackground", 596, 1, T_UBYTE }, { "PUBackground", 597, 1, T_UBYTE }, { "PDSelColour", 598, 1, T_UBYTE },
    { "PUSelColour", 599, 1, T_UBYTE },
    { "ShadowCol.R", 566, 4, T_ULONG }, { "ShadowCol.G", 570, 4, T_ULONG }, { "ShadowCol.B", 574, 4, T_ULONG },
};

static u32 g32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static void p32(u8 *b, u32 v) { b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }

/* the editor's built-in structure (D:0x208): what Reset To Defaults copies */
void mm_defaults(u8 *p)
{
    static const unsigned short on[] = { O_ENABLED, O_MARKSUB, O_NONBLOCK, O_KCENABLED, O_KCGOTOP, O_KCALTR, O_KCPUCENTER,
                             O_FRAMES, O_SHADOWS, O_PDTRANSP };
    unsigned i;
    memset(p, 0, MM_SIZE);
    p32(p, MM_MAGIC);
    p32(p + 4, MM_VER);
    p[O_MENUTYPE] = 2;                                   /* pointer position dependent */
    for (i = 0; i < SIZEOF(on); i++) p[on[i]] = 1;
    p[O_PDLOOK] = p[O_PULOOK] = 2;                       /* Multicolor 3D */
    strcpy((char *)p + O_KCKEY, "ramiga space");
    p[O_PREC + 1] = 32;                                  /* GUI */
    for (i = 0; i < 3; i++) {
        p32(p + O_PENS + 4 * i, 0xffffffffUL);           /* bright edges */
        p32(p + O_PENS + 24 + 4 * i, 0x95959595UL);      /* background */
    }
    p32(p + O_PENS + 60, 0x3b3b3b3bUL);                  /* selected background */
    p32(p + O_PENS + 64, 0x67676767UL);
    p32(p + O_PENS + 68, 0xa3a3a3a3UL);
}

static int lc(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int ieq(const char *a, const char *b)
{
    while (*a && lc((unsigned char)*a) == lc((unsigned char)*b)) { a++; b++; }
    return lc((unsigned char)*a) == lc((unsigned char)*b);
}

/* dos.library StrToLong: blanks, a sign, digits; the count of characters taken, -1 for none */
static long str_to_long(const char *s, long *v)
{
    const char *p = s;
    long x = 0;
    int neg = 0, d = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '-' || *p == '+') neg = *p++ == '-';
    while (*p >= '0' && *p <= '9') { x = x * 10 + (*p++ - '0'); d++; }
    if (!d) return -1;
    *v = neg ? -x : x;
    return (long)(p - s);
}

/* FGets(fh, buf, 1023) and GetLine (C:0xa1ec): the next non-empty line, '\n' removed; -1 at the end (bug 1) */
static int next_line(const u8 *b, u32 len, u32 *pos, char *buf)
{
    for (;;) {
        u32 n = 0;
        long l;
        if (*pos >= len) return -1;
        while (*pos < len && n < 1022) {
            char c = (char)b[(*pos)++];
            buf[n++] = c;
            if (c == '\n') break;
        }
        buf[n] = 0;
        l = (long)strlen(buf);
        while (l > 0 && buf[l - 1] == '\n') l--;
        if (l > 0) { buf[l] = 0; return 0; }
    }
}

/* PrepareItem (C:0xa264): one value into its field */
static int prepare(u8 *p, const MMItem *it, char *s)
{
    u8 *t = p + it->off;
    if (it->type == T_TEXT) {
        int size = it->size;
        long l;
        if (!*s) return E_WRONGTYPE;                    /* bug 5: the editor steps past the end */
        s++;                                            /* the opening quote, not checked */
        l = (long)strlen(s);
        if (l <= 0 || s[l - 1] != '"') return E_WRONGTYPE;
        s[l - 1] = 0;
        while (--size > 0) {
            unsigned char c = (unsigned char)*s++;
            if (!c) break;
            if (c == '\\') {
                c = (unsigned char)*s++;
                if (!c) return E_WRONGTYPE;
                if (c == '\\') *t++ = c;
                else if (c >= '0' && c <= '3' && s[0] >= '0' && s[0] <= '7' && s[1] >= '0' && s[1] <= '7') {
                    *t++ = (u8)(((c & 3) << 6) + ((s[0] & 7) << 3) + (s[1] & 7));
                    s += 2;
                } else return E_WRONGTYPE;
            } else *t++ = c;
        }
        *t = 0;
        return 0;
    }
    if (it->type == T_BOOL) {
        if (ieq(s, "Yes")) *t = 1;
        else if (ieq(s, "No")) *t = 0;
        else return E_WRONGTYPE;
        return 0;
    }
    {
        u32 un = 0;
        long sg = 0;
        if (s[0] == '0' && s[1] == 'x') {               /* hex: any character taken as c & 15 (+9 above '9') */
            unsigned char c;
            s += 2;
            while ((c = (unsigned char)*s++) != 0) un = un * 16 + (c <= '9' ? (c & 15u) : (c & 15u) + 9);
        } else {
            str_to_long(s, &sg);
            un = (u32)sg;
        }
        switch (it->type) {
        case T_UBYTE: *t = (u8)un; break;
        case T_WORD: t[0] = (u8)(sg >> 8); t[1] = (u8)sg; break;   /* hex gives 0 here, as in the editor */
        case T_ULONG: p32(t, un); break;
        }
    }
    return 0;
}

/* RestoreData (C:0xa464) on the whole text: 0 or a dos error; *nfound as the editor counts */
static int mm_restore(const u8 *b, u32 len, u8 *p, long *nfound)
{
    static char buf[1024];
    unsigned char found[MM_NITEMS];
    u32 pos = 0;
    long l, v;
    int i, err;
    *nfound = 0;
    if (next_line(b, len, &pos, buf) < 0) return E_WRONGTYPE;        /* bug 7 */
    l = (long)strlen(buf);
    err = E_WRONGTYPE;
    for (i = 0; i < 9 && lc((unsigned char)buf[i]) == lc((unsigned char)"MagicMenu"[i]); i++) ;   /* Strnicmp */
    if (i == 9 && buf[l - 1] == ':') {
        {
            char *fp = buf, *c;
            buf[l - 1] = 0;
            for (c = buf; *c; c++) if (*c == '/' || *c == ':') fp = c + 1;   /* FilePart */
            if (str_to_long(fp, &v) > 0 && v >= MM_VER) err = 0;
        }
    }
    if (err) return err;
    memset(found, 0, sizeof found);
    for (;;) {
        char *k, *arg = NULL;
        int idx = -1;
        int end = next_line(b, len, &pos, buf) < 0;      /* bug 1: the end of the text ends it as '#' does */
        if (end || buf[0] == '#') {
            for (i = 0; i < MM_NITEMS; i++) if (!found[i]) return E_REQUIRED;
            return 0;
        }
        for (k = buf; *k == ' ' || *k == '\t'; k++) ;
        for (i = 0; k[i]; i++) if (k[i] == '=') { arg = k + i + 1; k[i] = 0; break; }
        if (!arg) return E_NEEDSARG;
        for (i = 0; i < MM_NITEMS; i++) if (ieq(k, mm_items[i].name)) { idx = i; break; }
        if (idx < 0) continue;                           /* unknown names are skipped */
        if (found[idx]++ > 0) return E_TOOMANY;
        if ((err = prepare(p, &mm_items[idx], arg)) != 0) return err;
        if (idx == 0 || found[idx - 1]) (*nfound)++;
    }
}

/* ReadPrefs (C:0xc10): a zeroed structure filled from the text; taken when complete, or when only items are
 * missing and at least 37 were found in table order (an older file); 0 = p replaced */
int mm_read(const u8 *b, u32 len, u8 *p)
{
    static u8 loc[MM_SIZE];
    long n = 0;
    int err;
    memset(loc, 0, sizeof loc);
    err = mm_restore(b, len, loc, &n);
    if (err && !(n >= 37 && err == E_REQUIRED)) return err;
    memcpy(p, loc, MM_SIZE);
    return 0;
}

/* StoreData (C:0xa72c): the text the editor writes (RawDoFmt: hex in capitals) */
u8 *mm_build(const u8 *p, u32 *len)
{
    u32 cap = 8192, o = 0;
    char *b = malloc(cap), esc[1024];
    int i;
    if (!b) return NULL;
    o += (u32)snprintf(b + o, cap - o, "MagicMenu/%d:\n", MM_VER);
    for (i = 0; i < MM_NITEMS; i++) {
        const MMItem *it = &mm_items[i];
        const u8 *t = p + it->off;
        o += (u32)snprintf(b + o, cap - o, "\t%s=", it->name);
        switch (it->type) {
        case T_UBYTE: o += (u32)snprintf(b + o, cap - o, "0x%02X\n", t[0]); break;
        case T_WORD: o += (u32)snprintf(b + o, cap - o, "%d\n", (int)(short)(t[0] << 8 | t[1])); break;
        case T_BOOL: o += (u32)snprintf(b + o, cap - o, "%s\n", t[0] ? "Yes" : "No"); break;
        case T_ULONG: o += (u32)snprintf(b + o, cap - o, "0x%08lX\n", (unsigned long)g32(t)); break;
        default: {
            long n = 0, k = 0, j = 0;
            while (n < it->size && t[n]) n++;
            if (n > 0)
                do {
                    unsigned char c = t[j];
                    if (c < ' ' || c == '"' || c == '*' || (c >= 127 && c <= 160)) {
                        esc[k++] = '\\';
                        esc[k++] = (char)('0' + (c >> 6));
                        esc[k++] = (char)('0' + ((c >> 3) & 7));
                        esc[k++] = (char)('0' + (c & 7));
                    } else if (c == '\\') {
                        esc[k++] = '\\';
                        esc[k++] = '\\';
                    } else esc[k++] = (char)c;
                    j++;
                } while (k < 1020 && j < n);
            esc[k] = 0;
            o += (u32)snprintf(b + o, cap - o, "\"%s\"\n", esc);
        }
        }
    }
    o += (u32)snprintf(b + o, cap - o, "#\n");
    *len = o;
    return (u8 *)b;
}

/* ---- the gadgets: structure -> gadgets (C:0x5804) and gadgets -> structure (C:0x6054) -------------------- */

/* cycle and slider values; [0] pull-down column, [1] pop-up column */
typedef struct {
    int pd, pu;                     /* Pull-down menu, Pop-up menu checkboxes */
    int mode[2], look[2];           /* Menu control 0..2, Menu style 0..2 */
    int center[2], recess[2], frame[2], shadow[2];   /* 0 Yes, 1 No */
    int sep[2];                     /* 0 Lite, 1 Bold */
    int mark[2];                    /* 0 Text, 1 Arrow */
    int delay[2];                   /* 0 Off, 1..10 (x 100 ms) */
    int dist[2], inten[2];          /* 1..10, 1..100 */
    int bg[2];                      /* 0 Solid Color, 1 Transparent, 2 Image, 3 Transparent Image */
    int selc[2];                    /* 0 Highlighted, 1 'Selected background' pen */
    int kc, gotop, altr;            /* Keyboard page */
    int nonblock, verify, fix;      /* the editor's Settings menu */
    int prec, prefscr;              /* 0 Exact, 1 Image, 2 Icon, 3 GUI */
    char key[KCKEY_LEN], backfill[BACKFILL_LEN];
} MMGui;

static int tri(int v, int old) { return v == 1 ? 0 : v == 2 ? 1 : old != 0; }   /* C:0x57a8: 1 no, 2 yes, else old */

static int sh_dist(const u8 *p, int pu)          /* C:0x56c8 */
{
    int v = p[O_PDSHDIST + pu];
    if (!v || v > 10) v = p[O_SHDIST];
    return v && v <= 10 ? v : 2;
}

static int sh_int(const u8 *p, int pu)           /* C:0x57d0 */
{
    int v = p[O_PDSHINT + pu];
    if (!v || v > 100) v = p[O_SHINT];
    return v && v <= 100 ? v : 25;
}

static int open_delay(const u8 *p, int pu)       /* C:0x575c */
{
    int v = p[O_PDDELAY + pu];
    if (v == 0xff) return 0;
    if (v && v <= 10) return v;
    return p[O_DELAYED] ? 1 : 0;
}

static int background(const u8 *p, int pu)       /* C:0x56fc: 1..4 */
{
    int v = p[O_PDBG + pu];
    if (v && v <= 4) return v;
    if (p[O_BACKFILL]) return p[O_TRANSBF] ? 4 : 3;
    if (!p[O_TRANSP]) return 1;
    return pu || p[O_PDTRANSP] ? 2 : 1;
}

static int prec_index(int v)                     /* C:0x5020 */
{
    if (v == -1) return 0;
    if (v >= 0 && v < 16) return 1;
    if (v >= 16 && v < 32) return 2;
    return 3;
}

void mm_to_gui(const u8 *p, MMGui *g)
{
    int k;
    memset(g, 0, sizeof *g);
    g->pd = p[O_MENUTYPE] != 1;
    g->pu = p[O_MENUTYPE] != 0;
    g->mode[0] = p[O_PDMODE]; g->look[0] = p[O_PDLOOK];
    g->mode[1] = p[O_PUMODE]; g->look[1] = p[O_PULOOK];
    g->center[0] = tri(p[O_PDCENTER], 0) ? 0 : 1;
    g->center[1] = tri(p[O_PDCENTER + 1], p[O_KCPUCENTER]) ? 0 : 1;
    for (k = 0; k < 2; k++) {
        g->sep[k] = tri(p[O_PDSEP + k], p[O_SEPSTYLE] != 0);
        g->mark[k] = tri(p[O_PDMARK + k], p[O_MARKSUB]);
        g->recess[k] = tri(p[O_PDDBL + k], p[O_DBLBORDER]) ? 0 : 1;
        g->frame[k] = tri(p[O_PDFRAMES + k], p[O_FRAMES]) ? 0 : 1;
        g->shadow[k] = tri(p[O_PDSHADOWS + k], p[O_SHADOWS]) ? 0 : 1;
        g->dist[k] = sh_dist(p, k);
        g->inten[k] = sh_int(p, k);
        g->delay[k] = open_delay(p, k);
        g->bg[k] = background(p, k) - 1;
        g->selc[k] = tri(p[O_PDSEL + k], p[O_TRANSHI]);
    }
    g->nonblock = p[O_NONBLOCK] != 0;
    g->verify = p[O_VERIFY] != 0;
    g->fix = p[O_FIX] != 0;
    g->kc = p[O_KCENABLED] != 0;
    g->gotop = p[O_KCGOTOP] != 0;
    g->altr = p[O_KCALTR] != 0;
    memcpy(g->key, p + O_KCKEY, KCKEY_LEN - 1);
    memcpy(g->backfill, p + O_BACKFILL, BACKFILL_LEN - 1);
    g->prec = prec_index((short)(p[O_PREC] << 8 | p[O_PREC + 1]));
    g->prefscr = p[O_PREFSCR] != 0;
}

/* C:0x5f24: the old global flag from the two columns (the keyboard counts as pull-down) */
static int both(const MMGui *g, int a, int b)
{
    int pd = g->pd || g->kc, pu = g->pu;
    if (!pd && !pu) pd = pu = 1;
    return (pd && a == 2) || (pu && b == 2);
}

/* C:0x5fcc: the old global value: the pull-down column's unless only pop-up menus are on */
static int pick(const MMGui *g, int a, int b)
{
    int pd = g->pd || g->kc;
    return pd || !g->pu ? a : b;
}

void mm_from_gui(const MMGui *g, u8 *p)
{
    static const short prec_val[4] = { -1, 0, 16, 32 };   /* C:0x9fc0 */
    int k;
    p[O_PDMODE] = (u8)g->mode[0]; p[O_PDLOOK] = (u8)g->look[0];
    p[O_PUMODE] = (u8)g->mode[1]; p[O_PULOOK] = (u8)g->look[1];
    p[O_PDCENTER + 1] = g->center[1] ? 1 : 2;
    p[O_KCPUCENTER] = !g->center[1];
    p[O_MENUTYPE] = g->pd && !g->pu ? 0 : g->pu && !g->pd ? 1 : 2;
    for (k = 0; k < 2; k++) {
        p[O_PDSEP + k] = g->sep[k] ? 2 : 1;
        p[O_PDMARK + k] = g->mark[k] ? 2 : 1;
        p[O_PDDBL + k] = g->recess[k] ? 1 : 2;
        p[O_PDSHDIST + k] = (u8)g->dist[k];
        p[O_PDSHINT + k] = (u8)g->inten[k];
        p[O_PDDELAY + k] = g->delay[k] ? (u8)g->delay[k] : 0xff;
        p[O_PDFRAMES + k] = g->frame[k] ? 1 : 2;
        p[O_PDSHADOWS + k] = g->shadow[k] ? 1 : 2;
        p[O_PDBG + k] = (u8)(g->bg[k] + 1);
        p[O_PDSEL + k] = g->selc[k] ? 2 : 1;
    }
    p[O_SEPSTYLE] = (u8)both(g, p[O_PDSEP], p[O_PDSEP + 1]);
    memset(p + O_BACKFILL, 0, BACKFILL_LEN);
    strncpy((char *)p + O_BACKFILL, g->backfill, BACKFILL_LEN - 1);
    p[O_PDCENTER] = g->center[0] ? 1 : 2;
    p[O_MARKSUB] = (u8)both(g, p[O_PDMARK], p[O_PDMARK + 1]);
    p[O_DBLBORDER] = (u8)both(g, p[O_PDDBL], p[O_PDDBL + 1]);
    p[O_NONBLOCK] = (u8)g->nonblock;
    p[O_VERIFY] = (u8)g->verify;
    p[O_FIX] = (u8)g->fix;
    p[O_SHDIST] = (u8)pick(g, p[O_PDSHDIST], p[O_PDSHDIST + 1]);
    p[O_SHINT] = (u8)pick(g, p[O_PDSHINT], p[O_PDSHINT + 1]);
    p[O_DELAYED] = !(p[O_PDDELAY] == 0xff && p[O_PDDELAY + 1] == 0xff);
    p[O_FRAMES] = (u8)both(g, p[O_PDFRAMES], p[O_PDFRAMES + 1]);
    p[O_SHADOWS] = (u8)both(g, p[O_PDSHADOWS], p[O_PDSHADOWS + 1]);
    p[O_TRANSP] = !(p[O_PDBG] == 1 && p[O_PDBG + 1] == 1);
    p[O_PDTRANSP] = p[O_PDBG] != 1;
    p[O_TRANSBF] = p[O_PDBG] == 4 || p[O_PDBG + 1] == 4;
    p[O_TRANSHI] = (u8)both(g, p[O_PDSEL], p[O_PDSEL + 1]);
    p[O_KCENABLED] = (u8)g->kc;
    p[O_KCGOTOP] = (u8)g->gotop;
    p[O_KCALTR] = (u8)g->altr;
    memset(p + O_KCKEY, 0, KCKEY_LEN);
    strncpy((char *)p + O_KCKEY, g->key, KCKEY_LEN - 1);
    p[O_PREC] = (u8)((unsigned short)prec_val[g->prec & 3] >> 8);
    p[O_PREC + 1] = (u8)prec_val[g->prec & 3];
    p[O_PREFSCR] = (u8)g->prefscr;
}

/* one pass through the gadgets, as every Save, Use, Test and Save As makes before writing */
void mm_fix(u8 *p)
{
    static MMGui g;
    mm_to_gui(p, &g);
    mm_from_gui(&g, p);
}

#ifdef AP_NO_GUI
/* host tests: a file read over the defaults (as at start without the commodity), the gadgets' pass, written */
u8 *mm_rebuild(const u8 *b, u32 len, u32 *olen, int *err)
{
    static u8 p[MM_SIZE];
    mm_defaults(p);
    *err = mm_read(b, len, p);
    mm_fix(p);
    return mm_build(p, olen);
}

/* Reset To Defaults then Save */
u8 *mm_default_file(u32 *olen)
{
    static u8 p[MM_SIZE];
    mm_defaults(p);
    mm_fix(p);
    return mm_build(p, olen);
}
#endif

#ifndef AP_NO_GUI
#include <dos/dostags.h>
#define CATALOG  "magicmenu.catalog"
#define EDITOR   "SYS:Prefs/MagicMenu"
#define ENVFILE  "ENV:MagicMenu.prefs"
#define ARCFILE  "ENVARC:MagicMenu.prefs"
#define PORTNAME "MagicMenu"

enum { MMC_VOID, MMC_NEWCONFIG, MMC_REMOVE, MMC_GETCONFIG, MMC_ENABLE };
struct MMMessage {
    struct Message msg;
    ULONG cls, arg1, arg2, arg3;
    APTR ptr1, ptr2, ptr3;
};

static u8 cur[MM_SIZE], start[MM_SIZE], snap[MM_SIZE], testp[MM_SIZE];
static MMGui gui;
static char popkey[200];
static int built, quiet, test_valid, pen_sel;
static struct MsgPort *reply;

/* gadgets */
enum { G_PD, G_PU, G_MODE, G_LOOK = G_MODE + 2, G_CENTER = G_LOOK + 2, G_RECESS = G_CENTER + 2,
       G_FRAME = G_RECESS + 2, G_SHADOW = G_FRAME + 2, G_SEP = G_SHADOW + 2, G_MARK = G_SEP + 2,
       G_DELAY = G_MARK + 2, G_DIST = G_DELAY + 2, G_INTEN = G_DIST + 2, G_BG = G_INTEN + 2, G_SELC = G_BG + 2,
       G_KC = G_SELC + 2, G_GOTOP, G_ALTR, G_KEY, G_NONBLOCK, G_VERIFY, G_FIX, G_BACKFILL, G_PREC, G_PREFSCR,
       G_PEN, G_COLOR, G_N };
static Object *go[G_N], *popasl;
static int truecolor;

static void init_msg(struct MMMessage *m)        /* C:0x6d4 */
{
    memset(m, 0, sizeof *m);
    m->msg.mn_ReplyPort = reply;
    m->msg.mn_Length = sizeof *m;
}

/* AskPrefs (C:0x734): the running commodity's structure; 1 = got */
static int ask_prefs(u8 *p, char *key)
{
    struct MMMessage m;
    struct MsgPort *port;
    int ok = 0;
    if (!reply) return 0;
    init_msg(&m);
    m.cls = MMC_GETCONFIG;
    Forbid();
    if ((port = FindPort((STRPTR)PORTNAME)) != NULL) {
        PutMsg(port, &m.msg);
        WaitPort(reply);
        GetMsg(reply);
        if (m.cls == MMC_GETCONFIG && m.ptr1) {
            ULONG n = m.arg2 ? (m.arg2 > MM_SIZE ? MM_SIZE : m.arg2) : 564;
            memset(p, 0, MM_SIZE);
            CopyMem(m.ptr1, p, n);
            if (key && m.ptr2) { strncpy(key, (char *)m.ptr2, 99); key[99] = 0; }
            ok = 1;
        }
    }
    Permit();
    return ok;
}

/* NewPrefs (C:0x84c): the structure to the commodity; 1 = taken */
static int new_prefs(u8 *p)
{
    struct MMMessage m;
    struct MsgPort *port;
    int ok = 0;
    if (!reply) return 0;
    init_msg(&m);
    m.cls = MMC_NEWCONFIG;
    m.arg2 = MM_SIZE;
    m.ptr1 = p;
    m.ptr2 = popkey;
    p32(p, MM_MAGIC);
    p32(p + 4, MM_VER);
    Forbid();
    if ((port = FindPort((STRPTR)PORTNAME)) != NULL) {
        PutMsg(port, &m.msg);
        WaitPort(reply);
        GetMsg(reply);
        ok = m.cls == MMC_NEWCONFIG;
    }
    Permit();
    return ok;
}

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)"MagicMenu", (STRPTR)"OK", (STRPTR)"%s", (ULONG)t);
}

/* ShowError (C:0xbc8): the catalog text, then the dos error */
static void show_error(LONG id, const char *def, LONG err)
{
    char f[100], t[200];
    Fault(err, NULL, (STRPTR)f, sizeof f);
    snprintf(t, sizeof t, "%s\n%s", TR(id, def), f);
    say(t);
}

/* the help bubbles (catalog ids 90..153): UniPrefs' own English words, with the information of the editor's
 * built-in texts; a catalog text replaces them as in the editor. NULL: an id the page does not use as help. */
static const char *const help_def[64] = {
        /* 90 */
        "Hold and release: the menu stays open only while the menu\n"
        "button is held down. Sticky, open on move: the menu stays open\n"
        "after the button is released, and a submenu opens as soon as\n"
        "the pointer reaches its item. Sticky, open on click: the menu\n"
        "stays open as well, but a submenu opens only on a click. In\n"
        "both sticky modes the left button makes the choice.",
        /* 91 */
        "The drawing style of the menus. Standard and Old 3D use the\n"
        "screen's own colours; only Multicolor 3D uses the pens set on\n"
        "the Background & Colors tab.",
        /* 92 */ NULL,
        /* 93 */
        "Place the menu, item and submenu boxes so that the entry\n"
        "chosen last in that menu lies right under the pointer: the\n"
        "same choice can then be made again without moving the mouse.",
        /* 94 */
        "Multicolor 3D only. Lite: the separator bar stays inside the\n"
        "width of the menu texts and uses shades of the background.\n"
        "Bold: the bar runs from edge to edge of the box and uses the\n"
        "'Bright edges' and 'Dark edges' pens.",
        /* 95 */
        "The picture file for the two image backgrounds. One picture\n"
        "serves pull-down and pop-up menus alike, repeated as tiles\n"
        "when the menu is bigger than the picture.",
        /* 96 */
        "The mark of an entry that leads to a submenu. Text keeps what\n"
        "the program drew itself (most often a guillemet). Arrow puts\n"
        "MagicMenu's own arrow there instead, in the 'Bright edges',\n"
        "'Dark edges' and 'Selected background' pens.",
        /* 97 */
        "Yes: the menu box appears sunk in and the highlight of the\n"
        "entries is inverted to match. No: the box stands out like an\n"
        "unpressed button. Both use the 'Bright edges' and 'Dark edges'\n"
        "pens.",
        /* 98 */ NULL,
        /* 99 */
        "Check now and then that MagicMenu is still at the head of the\n"
        "OS patch chain; when another patch has come in front of it,\n"
        "MagicMenu stops itself so that the system does not crash.",
        /* 100 */
        "Watch each new OS patch as it is installed and keep\n"
        "MagicMenu's own patches at the head of the chain.",
        /* 101 */
        "The time the pointer must rest before a pull-down menu\n"
        "opens. Off, at the far left, opens it at once.",
        /* 102 */
        "The time the pointer must rest before a pop-up menu opens.\n"
        "Off, at the far left, opens it at once. Only up and down\n"
        "movement is counted, as a pop-up menu is a vertical list.",
        /* 103 */
        "Besides colouring the entry under the pointer, draw a sunken\n"
        "3D frame around it so that the choice is easier to see. Uses\n"
        "the 'Bright edges' and 'Dark edges' pens.",
        /* 104 */
        "Give the menus a drop shadow (3D looks only). On a screen with\n"
        "a palette it is drawn in the 'Shadow' pen; on a truecolor\n"
        "screen the pixels under it are darkened and no pen is used.",
        /* 105 */ NULL,
        /* 106 */ NULL,
        /* 107 */ NULL,
        /* 108 */
        "Turns menu control by the keyboard on or off as a whole.",
        /* 109 */
        "In keyboard mode, put the mouse pointer at the right\n"
        "end of the screen's title bar.",
        /* 110 */
        "Start keyboard mode with [Right Amiga]+[Right Alt], the\n"
        "usual Intuition shortcut for the menus.",
        /* 111 */
        "The Commodities key description that starts keyboard mode,\n"
        "such as 'ramiga space'.",
        /* 112 */
        "The menu colour to change. Only the Multicolor 3D look uses\n"
        "these pens. 'Text' and 'Selected text' are the colours of the\n"
        "entries, 'Background' and 'Selected background' the colours\n"
        "behind them; the two edge pens draw all 3D borders and frames,\n"
        "the Bold separator bar and the arrow mark.",
        /* 113 */
        "Changes the chosen menu colour.",
        /* 114 */ NULL,
        /* 115 */
        "How far a screen pen may be from the wanted colour when it is\n"
        "allocated: Exact accepts no difference, GUI the largest. This\n"
        "matters on palette screens only; a truecolor screen shows\n"
        "every colour as it is.",
        /* 116 */
        "Do not use the pens above: take the menu colours from the\n"
        "user-interface pens of the screen.",
        /* 117 */ NULL,
        /* 118 */ NULL,
        /* 119 */
        "Pass the settings to the running MagicMenu, without\n"
        "writing them to a file.",
        /* 120 */ NULL,
        /* 121 */ NULL,
        /* 122 */ NULL,
        /* 123 */ NULL,
        /* 124 */
        "The size of the drop shadow, in pixels, on all screens. Its\n"
        "colour comes from the 'Shadow' pen on a palette screen and\n"
        "from the intensity slider below on a truecolor screen.",
        /* 125 */
        "How dark the shadow makes what lies beneath it, on truecolor\n"
        "screens only (a palette screen draws it in the 'Shadow' pen).\n"
        "The screen the menus open on decides which of the two\n"
        "applies, which is why both can be set here.",
        /* 126 */
        "The colour of the drop shadow on palette screens. A\n"
        "truecolor screen darkens the pixels under the shadow\n"
        "instead and does not use this colour.",
        /* 127 */ NULL,
        /* 128 */ NULL,
        /* 129 */
        "The menu button opens a pull-down menu at the screen's\n"
        "title bar. When pop-up menus are on too, the pointer decides:\n"
        "on the title bar a pull-down menu, elsewhere a pop-up menu.\n"
        "At least one of the two menu types is always on.",
        /* 130 */
        "The menu button opens a pop-up menu where the pointer is.\n"
        "When pull-down menus are on too, the pointer decides: on the\n"
        "title bar a pull-down menu, elsewhere a pop-up menu. At least\n"
        "one of the two menu types is always on.",
        /* 131 */ NULL,
        /* 132 */ NULL,
        /* 133 */ NULL,
        /* 134 */
        "Place a submenu box centred on the item that opened it, or on\n"
        "the entry chosen last in it. The menu box itself always opens\n"
        "right below the menu bar.",
        /* 135 */ NULL,
        /* 136 */ NULL,
        /* 137 */ NULL,
        /* 138 */ NULL,
        /* 139 */ NULL,
        /* 140 */ NULL,
        /* 141 */ NULL,
        /* 142 */ NULL,
        /* 143 */ NULL,
        /* 144 */ NULL,
        /* 145 */ NULL,
        /* 146 */
        "The fill of the menu. Solid Color: opaque. Transparent: the\n"
        "screen behind shows through, blurred. Image: the backdrop\n"
        "picture repeated over the menu. Transparent Image: both mixed.\n"
        "The plain fill and the tint use the 'Background' pen. Needs the\n"
        "Multicolor 3D look; transparency also needs a high- or\n"
        "truecolor screen.",
        /* 147 */
        "How the entry under the pointer is shown on a transparent\n"
        "background. Highlighted: what shows through it is made\n"
        "brighter. The other choice blends it half and half with the\n"
        "'Selected background' pen, the pen that also fills the\n"
        "selected entry of a menu that is not transparent.",
        /* 148 */ NULL,
        /* 149 */ NULL,
        /* 150 */ NULL,
        /* 151 */ NULL,
        /* 152 */ NULL,
        /* 153 */
        "TIP: rest the mouse pointer on any gadget, on any tab, to see its help.",
};

static const char *help(LONG id)
{
    const char *def = id >= 90 && id <= 153 ? help_def[id - 90] : NULL;
    const char *s = cat_str(CATALOG, id, def);
    return s && *s ? s : def;
}

static void sethelp(Object *o, LONG id)
{
    const char *s = help(id);
    if (o && s) set(o, MUIA_ShortHelp, (ULONG)s);
}

static Object *pen_rgb_obj(void) { return go[G_COLOR]; }

static u8 *pen_ptr(int i) { return cur + (i == 6 ? O_SHCOL : O_PENS + 12 * i); }   /* C:0x5688 */

static void show_pen(void)
{
    ULONG rgb[3];
    u8 *c = pen_ptr(pen_sel);
    rgb[0] = g32(c); rgb[1] = g32(c + 4); rgb[2] = g32(c + 8);
    nnset(pen_rgb_obj(), MUIA_Coloradjust_RGB, (ULONG)rgb);
}

/* the editor's ghosting (C:0x848c) */
static void ghost(void)
{
    const MMGui *g = &gui;
    int pdk = g->pd || g->kc, k;
    int mc3d = (pdk && g->look[0] == 2) || (g->pu && g->look[1] == 2);
    int col[2], img, shad3d[2], mcshad;
    col[0] = pdk && g->look[0] == 2 && g->bg[0] != 0;
    col[1] = g->pu && g->look[1] == 2 && g->bg[1] != 0;
    img = (pdk && (g->bg[0] == 2 || g->bg[0] == 3)) || (g->pu && (g->bg[1] == 2 || g->bg[1] == 3));
    shad3d[0] = pdk && g->look[0] && !g->shadow[0];
    shad3d[1] = g->pu && g->look[1] && !g->shadow[1];
    mcshad = (pdk && g->look[0] == 2 && !g->shadow[0]) || (g->pu && g->look[1] == 2 && !g->shadow[1]);
    set(go[G_BG], MUIA_Disabled, !(pdk && g->look[0] == 2));
    set(go[G_BG + 1], MUIA_Disabled, !(g->pu && g->look[1] == 2));
    for (k = 0; k < 2; k++) {
        int on = k ? g->pu : pdk;
        set(go[G_SELC + k], MUIA_Disabled, !col[k]);
        set(go[G_DIST + k], MUIA_Disabled, !shad3d[k]);
        set(go[G_INTEN + k], MUIA_Disabled, !shad3d[k]);
        set(go[G_LOOK + k], MUIA_Disabled, !on);
        set(go[G_CENTER + k], MUIA_Disabled, !on);
        set(go[G_MARK + k], MUIA_Disabled, !on);
        set(go[G_RECESS + k], MUIA_Disabled, !(on && g->look[k]));
        set(go[G_FRAME + k], MUIA_Disabled, !(on && g->look[k]));
        set(go[G_SHADOW + k], MUIA_Disabled, !(on && g->look[k]));
        set(go[G_SEP + k], MUIA_Disabled, !(on && g->look[k] == 2));
    }
    set(go[G_MODE], MUIA_Disabled, !g->pd);             /* the checkbox alone, not the keyboard */
    set(go[G_MODE + 1], MUIA_Disabled, !g->pu);
    set(go[G_DELAY], MUIA_Disabled, !g->pd);
    set(go[G_DELAY + 1], MUIA_Disabled, !g->pu);
    set(popasl, MUIA_Disabled, !img);
    set(go[G_PEN], MUIA_Disabled, !(mc3d && !g->prefscr));
    set(go[G_PREFSCR], MUIA_Disabled, !mc3d);
    sethelp(go[G_PEN], pen_sel == 6 ? 126 : 112);
    set(go[G_COLOR], MUIA_Disabled, !(mc3d && !g->prefscr && (pen_sel != 6 || (mcshad && !truecolor))));
    set(go[G_PREC], MUIA_Disabled, !(mc3d && !truecolor));
    set(go[G_GOTOP], MUIA_Disabled, !g->kc);
    set(go[G_ALTR], MUIA_Disabled, !g->kc);
    set(go[G_KEY], MUIA_Disabled, !g->kc);
}

static void show(void)
{
    int k;
    quiet = 1;
    nnset(go[G_PD], MUIA_Selected, gui.pd);
    nnset(go[G_PU], MUIA_Selected, gui.pu);
    for (k = 0; k < 2; k++) {
        nnset(go[G_MODE + k], MUIA_Cycle_Active, gui.mode[k]);
        nnset(go[G_LOOK + k], MUIA_Cycle_Active, gui.look[k]);
        nnset(go[G_CENTER + k], MUIA_Cycle_Active, gui.center[k]);
        nnset(go[G_RECESS + k], MUIA_Cycle_Active, gui.recess[k]);
        nnset(go[G_FRAME + k], MUIA_Cycle_Active, gui.frame[k]);
        nnset(go[G_SHADOW + k], MUIA_Cycle_Active, gui.shadow[k]);
        nnset(go[G_SEP + k], MUIA_Cycle_Active, gui.sep[k]);
        nnset(go[G_MARK + k], MUIA_Cycle_Active, gui.mark[k]);
        nnset(go[G_DELAY + k], MUIA_Numeric_Value, gui.delay[k]);
        nnset(go[G_DIST + k], MUIA_Numeric_Value, gui.dist[k]);
        nnset(go[G_INTEN + k], MUIA_Numeric_Value, gui.inten[k]);
        nnset(go[G_BG + k], MUIA_Cycle_Active, gui.bg[k]);
        nnset(go[G_SELC + k], MUIA_Cycle_Active, gui.selc[k]);
    }
    nnset(go[G_KC], MUIA_Selected, gui.kc);
    nnset(go[G_GOTOP], MUIA_Selected, gui.gotop);
    nnset(go[G_ALTR], MUIA_Selected, gui.altr);
    nnset(go[G_KEY], MUIA_String_Contents, (ULONG)gui.key);
    nnset(go[G_NONBLOCK], MUIA_Selected, gui.nonblock);
    nnset(go[G_VERIFY], MUIA_Selected, gui.verify);
    nnset(go[G_FIX], MUIA_Selected, gui.fix);
    nnset(go[G_BACKFILL], MUIA_String_Contents, (ULONG)gui.backfill);
    nnset(go[G_PREC], MUIA_Cycle_Active, gui.prec);
    nnset(go[G_PREFSCR], MUIA_Selected, gui.prefscr);
    nnset(go[G_PEN], MUIA_Cycle_Active, pen_sel);
    show_pen();
    quiet = 0;
    ghost();
}

/* a structure taken by the page: the gadgets show it and it is what they give back */
static void take(const u8 *p)
{
    memcpy(cur, p, MM_SIZE);
    mm_to_gui(cur, &gui);
    mm_from_gui(&gui, cur);
    if (built) show();
}

HOOK(gad_func)
{
    int i = (int)args[0], k;
    LONG v = 0;
    (void)h;
    if (quiet) return 0;
    if (i == G_KEY || i == G_BACKFILL) {
        get(o, MUIA_String_Contents, &v);
        if (i == G_KEY) snprintf(gui.key, sizeof gui.key, "%s", v ? (char *)v : "");
        else snprintf(gui.backfill, sizeof gui.backfill, "%s", v ? (char *)v : "");
    } else if (i == G_COLOR) {
        ULONG *rgb = NULL;
        u8 *c = pen_ptr(pen_sel);
        get(o, MUIA_Coloradjust_RGB, &rgb);              /* C:0x68c8: straight into the structure */
        if (rgb) { p32(c, rgb[0]); p32(c + 4, rgb[1]); p32(c + 8, rgb[2]); }
        return 0;
    } else if (i == G_PEN) {
        get(o, MUIA_Cycle_Active, &v);                   /* C:0x6864 */
        pen_sel = (int)v;
        show_pen();
    } else if (i <= G_PU || (i >= G_KC && i <= G_ALTR) || (i >= G_NONBLOCK && i <= G_FIX) || i == G_PREFSCR) {
        get(o, MUIA_Selected, &v);
        v = v != 0;
        switch (i) {
        case G_PD: case G_PU:                            /* C:0x8424: one menu type always stays on */
            if (!v && !(i == G_PD ? gui.pu : gui.pd)) { nnset(o, MUIA_Selected, TRUE); v = 1; }
            if (i == G_PD) gui.pd = (int)v; else gui.pu = (int)v;
            break;
        case G_KC: gui.kc = (int)v; break;
        case G_GOTOP: gui.gotop = (int)v; break;
        case G_ALTR: gui.altr = (int)v; break;
        case G_NONBLOCK: gui.nonblock = (int)v; break;
        case G_VERIFY: gui.verify = (int)v; break;
        case G_FIX: gui.fix = (int)v; break;
        default: gui.prefscr = (int)v; break;
        }
    } else if (i >= G_DELAY && i < G_BG) {
        get(o, MUIA_Numeric_Value, &v);
        k = (i - G_DELAY) & 1;
        if (i < G_DIST) gui.delay[k] = (int)v;
        else if (i < G_INTEN) gui.dist[k] = (int)v;
        else gui.inten[k] = (int)v;
    } else {
        get(o, MUIA_Cycle_Active, &v);
        if (i == G_PREC) gui.prec = (int)v;
        else {
            int *t[] = { gui.mode, gui.look, gui.center, gui.recess, gui.frame, gui.shadow, gui.sep, gui.mark,
                         NULL, NULL, NULL, gui.bg, gui.selc };
            int *a = t[(i - G_MODE) / 2];
            if (a) a[(i - G_MODE) & 1] = (int)v;
        }
    }
    mm_from_gui(&gui, cur);
    ghost();
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static Object *watch(Object *o, ULONG attr, int i)
{
    if (!o) return NULL;
    set(o, MUIA_CycleChain, 1);
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, i);
    return go[i] = o;
}

static Object *cyc(int i, const char **e) { return watch(CycleObject, MUIA_Cycle_Entries, e, End, MUIA_Cycle_Active, i); }
static Object *chk(int i) { return watch(MUI_MakeObject(MUIO_Checkmark, NULL), MUIA_Selected, i); }
static Object *sld(int i, int min, int max) { return watch(slider(min, max, 0), MUIA_Numeric_Value, i); }

/* the delay slider (C:0x558c): 0 = "Off", else the value x 100 ms */
static struct MUI_CustomClass *delay_mcc;
static ULONG delay_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                            register Msg msg __asm("a1"))
{
    if (msg->MethodID == MUIM_Numeric_Stringify) {
        static char buf[2][24];
        static int w;
        LONG v = ((struct MUIP_Numeric_Stringify *)msg)->value;
        char *b = buf[w ^= 1];
        if (v <= 0) return (ULONG)TR(128, "Off");
        snprintf(b, sizeof buf[0], "%ld ms", (long)v * 100);
        return (ULONG)b;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static Object *delay_slider(int i)
{
    Object *o;
    if (!delay_mcc) delay_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Slider, NULL, 4, (APTR)delay_dispatch);
    o = delay_mcc ? NewObject(delay_mcc->mcc_Class, NULL, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 10,
                              MUIA_Numeric_Value, 0, TAG_DONE)
                  : slider(0, 10, 0);
    return watch(o, MUIA_Numeric_Value, i);
}

static Object *row_label(LONG id, const char *def) { return Label1(TR(id, def)); }

static Object *bold_label(LONG id, const char *def)
{
    char *t = malloc(64);
    if (!t) return HSpace(0);
    snprintf(t, 64, "\33c\33b%s", TR(id, def));
    return TextObject, MUIA_Text_Contents, (ULONG)t, End;
}

static Object *check_left(int i, LONG id, const char *def)   /* [checkbox][label] as the editor's rows */
{
    char *t = malloc(80), *c;
    if (!t) return NULL;
    snprintf(t, 80, "%s", TR(id, def));
    if ((c = strrchr(t, ':')) != NULL && !c[1]) *c = 0;        /* C:0x5458: the label without its colon */
    return HGroup, MUIA_Group_HorizSpacing, 4, Child, chk(i), Child, LLabel1(t), Child, HSpace(0), End;
}

/* ---- the page ------------------------------------------------------------------------------------------- */

static void load_file(const char *path)
{
    u8 *b = NULL;
    u32 len = 0;
    static u8 p[MM_SIZE];
    int err;
    memcpy(p, cur, MM_SIZE);
    if (!io_load(path, &b, &len)) { show_error(59, "Error reading preferences", IoErr()); return; }
    err = mm_read(b, len, p);
    free(b);
    if (err) { show_error(59, "Error reading preferences", err); return; }
    take(p);
}

static LONG write_file(const char *path)
{
    u8 *b;
    u32 l;
    BPTR f;
    LONG w = -1, err = 0;
    if (!(b = mm_build(cur, &l))) return ERROR_NO_FREE_STORE;
    if (!(f = Open((STRPTR)path, MODE_NEWFILE))) err = IoErr();
    else {
        w = Write(f, b, (LONG)l);
        if (w != (LONG)l) err = IoErr();
        if (!Close(f) && !err) err = IoErr();
        if (w != (LONG)l && !err) err = ERROR_DISK_FULL;
        if (err) DeleteFile((STRPTR)path);               /* StoreData removes a file it could not finish */
    }
    free(b);
    return err;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    static u8 d[MM_SIZE];
    LONG err;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: load_file(path); return 0;                   /* Open... (C:0x6be2) */
    case 1:                                              /* Save As... (C:0x6b9e) */
        if ((err = write_file(path)) != 0) { show_error(58, "Error writing preferences", err); return 1; }
        return 0;
    case 2: mm_defaults(d); take(d); return 0;           /* Reset To Defaults (C:0x9e1c) */
    case 3: load_file(ARCFILE); return 0;                /* Last Saved (C:0x9e40) */
    case 4: take(start); return 0;                       /* Restore (C:0x9e74) */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p) { (void)p; return built && (memcmp(cur + 8, snap + 8, MM_SIZE - 8) || test_valid); }

/* Save (C:0x9d1a): ENVARC, then as Use; Use (C:0x9d4e): ENV, then the commodity */
static const char *write_mm(Page *p, int archive)
{
    static char m[200];
    char f[100];
    LONG err;
    if (!built || (!p->shown && !pending(p))) return NULL;
    if (archive && (err = write_file(ARCFILE)) != 0) {
        Fault(err, NULL, (STRPTR)f, sizeof f);
        snprintf(m, sizeof m, "%s\n%s", TR(58, "Error writing preferences"), f);
        return m;
    }
    if ((err = write_file(ENVFILE)) != 0) {              /* bug 2: the editor goes on silently */
        Fault(err, NULL, (STRPTR)f, sizeof f);
        snprintf(m, sizeof m, "%s\n%s", TR(58, "Error writing preferences"), f);
        return m;
    }
    new_prefs(cur);
    test_valid = 0;
    memcpy(snap, cur, MM_SIZE);
    memcpy(start, cur, MM_SIZE);
    return NULL;
}

/* Test (C:0x6c40): MagicMenu started when it does not run, the settings sent; the first Test keeps what the
 * commodity had, sent back when the window closes without Save or Use */
HOOK(test_func)
{
    struct MsgPort *port;
    (void)h; (void)o; (void)args;
    Forbid();
    port = FindPort((STRPTR)PORTNAME);
    Permit();
    if (!port) {
        BPTR in = Open((STRPTR)"NIL:", MODE_NEWFILE), out;
        if (in) {
            if ((out = Open((STRPTR)"NIL:", MODE_NEWFILE)) != 0) {
                if (SystemTags((STRPTR)"MagicMenu", SYS_Input, (ULONG)in, SYS_Output, (ULONG)out, SYS_Asynch, TRUE,
                               NP_Name, (ULONG)"MagicMenu", TAG_DONE) == -1) {
                    Close(in);                           /* bug 4 */
                    Close(out);
                } else {
                    int n;
                    for (n = 0; n < 50; n++) {           /* bug 3: up to 5 s for its port */
                        Forbid();
                        port = FindPort((STRPTR)PORTNAME);
                        Permit();
                        if (port) break;
                        Delay(5);
                    }
                }
            } else Close(in);
        }
    }
    if (!test_valid) test_valid = ask_prefs(testp, NULL);
    new_prefs(cur);
    return 0;
}
HOOKDEF(test_hook, test_func);

static void closing(Page *p)
{
    (void)p;
    if (test_valid) new_prefs(testp);                    /* C:0x9ed0: a tested configuration is withdrawn */
    test_valid = 0;
}

static Object *page(Page *p)
{
    static const char *regs[4], *e_mode[4], *e_look[4], *e_yesno[3], *e_sep[3], *e_mark[3], *e_bg[5], *e_sel[3],
                      *e_pen[8], *e_prec[5];
    static const LONG i_regs[] = { 1, 148, 2, 0 }, i_mode[] = { 8, 9, 10, 0 }, i_look[] = { 11, 12, 13, 0 },
                      i_yesno[] = { 133, 132, 0 }, i_sep[] = { 81, 82, 0 }, i_mark[] = { 136, 137, 0 },
                      i_bg[] = { 141, 142, 143, 144, 0 }, i_sel[] = { 150, 151, 0 },
                      i_pen[] = { 31, 32, 33, 34, 35, 36, 121, 0 }, i_prec[] = { 70, 71, 72, 73, 0 };
    static char title[48];
    Object *look, *back, *keys, *g, *btest;
    int k;
    static const struct { LONG id; const char *def; int base, kind; } rows[] = {   /* C:0x7224, top to bottom */
        { 15, "Menu style:", G_LOOK, 0 }, { 29, "Recessed look:", G_RECESS, 1 }, { 14, "Menu control:", G_MODE, 2 },
        { 127, "Opening delay:", G_DELAY, 3 }, { 0, NULL, 0, -1 },
        { 76, "Selection frame:", G_FRAME, 1 }, { 80, "Separator bars:", G_SEP, 4 },
        { 28, "Submenu marker:", G_MARK, 5 }, { 131, "Center submenus:", G_CENTER, 1 }, { 0, NULL, 0, -1 },
        { 77, "Drop shadows:", G_SHADOW, 1 }, { 122, "Shadow distance:", G_DIST, 6 },
        { 123, "Shadow intensity:", G_INTEN, 7 } };
    static const LONG hl[][3] = {                        /* help: gadget, pull-down id, pop-up id (C:0x8da4) */
        { G_MODE, 90, 90 }, { G_LOOK, 91, 91 }, { G_CENTER, 134, 93 }, { G_SEP, 94, 94 }, { G_MARK, 96, 96 },
        { G_RECESS, 97, 97 }, { G_DIST, 124, 124 }, { G_INTEN, 125, 125 }, { G_DELAY, 101, 102 },
        { G_FRAME, 103, 103 }, { G_SHADOW, 104, 104 }, { G_BG, 146, 146 }, { G_SELC, 147, 147 } };

    regs[0] = "Look & Feel"; regs[1] = "Background & Colors"; regs[2] = "Keyboard"; regs[3] = NULL;
    e_mode[0] = "Hold and release"; e_mode[1] = "Sticky, open on move"; e_mode[2] = "Sticky, open on click"; e_mode[3] = NULL;
    e_look[0] = "Standard"; e_look[1] = "Old 3D"; e_look[2] = "Multicolor 3D"; e_look[3] = NULL;
    e_yesno[0] = "Yes"; e_yesno[1] = "No"; e_yesno[2] = NULL;
    e_sep[0] = "Lite"; e_sep[1] = "Bold"; e_sep[2] = NULL;
    e_mark[0] = "Text"; e_mark[1] = "Arrow"; e_mark[2] = NULL;
    e_bg[0] = "Solid Color"; e_bg[1] = "Transparent"; e_bg[2] = "Image"; e_bg[3] = "Transparent Image"; e_bg[4] = NULL;
    e_sel[0] = "Highlighted"; e_sel[1] = "'Selected background' pen"; e_sel[2] = NULL;
    e_pen[0] = "Bright edges"; e_pen[1] = "Dark edges"; e_pen[2] = "Background"; e_pen[3] = "Text";
    e_pen[4] = "Selected text"; e_pen[5] = "Selected background"; e_pen[6] = "Shadow"; e_pen[7] = NULL;
    e_prec[0] = "Exact"; e_prec[1] = "Image"; e_prec[2] = "Icon"; e_prec[3] = "GUI"; e_prec[4] = NULL;
    TRL(regs, i_regs); TRL(e_mode, i_mode); TRL(e_look, i_look); TRL(e_yesno, i_yesno); TRL(e_sep, i_sep);
    TRL(e_mark, i_mark); TRL(e_bg, i_bg); TRL(e_sel, i_sel); TRL(e_pen, i_pen); TRL(e_prec, i_prec);
    snprintf(title, sizeof title, TR(0, "MagicMenu %ld.%ld Prefs"), 3L, 1L);
    p->wintitle = title;

    if (!reply) reply = CreateMsgPort();
    {                                                    /* C:0x1d70: a screen of 15 bits or more */
        struct Screen *s = LockPubScreen(NULL);
        truecolor = s && GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH) >= 15;
        if (s) UnlockPubScreen(NULL, s);
    }
    /* start (C:0x19a8): the built-in structure, then the commodity's, else ENV: */
    strcpy(popkey, "control alt space");
    mm_defaults(cur);
    if (!ask_prefs(cur, popkey)) {
        u8 *b = NULL;
        u32 len = 0;
        if (io_load(ENVFILE, &b, &len)) mm_read(b, len, cur);
        free(b);
    }
    pen_sel = 0;
    take(cur);
    memcpy(start, cur, MM_SIZE);
    memcpy(snap, cur, MM_SIZE);
    test_valid = 0;
    for (k = 0; k < 5; k++) {
        fileop_hook[k].h_Entry = (APTR)fileop_func;
        fileop_hook[k].h_Data = (APTR)(LONG)k;
        p->fileop[k] = &fileop_hook[k];
    }
    p->pending = pending;
    p->closing = closing;

    /* Look & Feel: label | pull-down | pop-up */
    look = ColGroup(3), End;
    if (look) {
        DoMethod(look, OM_ADDMEMBER, (ULONG)HSpace(0));
        DoMethod(look, OM_ADDMEMBER, (ULONG)(HGroup, Child, HSpace(0), Child, chk(G_PD), Child, bold_label(20, "Pull-down menu"), Child, HSpace(0), End));
        DoMethod(look, OM_ADDMEMBER, (ULONG)(HGroup, Child, HSpace(0), Child, chk(G_PU), Child, bold_label(21, "Pop-up menu"), Child, HSpace(0), End));
        for (k = 0; k < (int)SIZEOF(rows); k++) {
            int c;
            if (rows[k].kind < 0) {
                for (c = 0; c < 3; c++) DoMethod(look, OM_ADDMEMBER, (ULONG)VSpace(5));
                continue;
            }
            DoMethod(look, OM_ADDMEMBER, (ULONG)row_label(rows[k].id, rows[k].def));
            for (c = 0; c < 2; c++) {
                Object *o;
                int i = rows[k].base + c;
                switch (rows[k].kind) {
                case 0: o = cyc(i, e_look); break;
                case 1: o = cyc(i, e_yesno); break;
                case 2: o = cyc(i, e_mode); break;
                case 3: o = delay_slider(i); break;
                case 4: o = cyc(i, e_sep); break;
                case 5: o = cyc(i, e_mark); break;
                case 6: o = sld(i, 1, 10); break;
                default: o = sld(i, 1, 100); break;
                }
                DoMethod(look, OM_ADDMEMBER, (ULONG)o);
            }
        }
    }

    /* Background & Colors (C:0x7d48, C:0x7928) */
    back = VGroup,
        Child, VSpace(5),
        Child, ColGroup(3),
            Child, HSpace(0), Child, bold_label(20, "Pull-down menu"), Child, bold_label(21, "Pop-up menu"),
            Child, row_label(140, "Menu background:"), Child, cyc(G_BG, e_bg), Child, cyc(G_BG + 1, e_bg),
            Child, row_label(145, "Color for selection:"), Child, cyc(G_SELC, e_sel), Child, cyc(G_SELC + 1, e_sel),
            End,
        Child, VSpace(5),
        Child, ColGroup(2),
            Child, Label2(TR(85, "Backdrop image file:")),
            Child, popasl = PopaslObject,
                MUIA_Popstring_String, watch(StringObject, StringFrame, MUIA_String_MaxLen, BACKFILL_LEN, End,
                                             MUIA_String_Contents, G_BACKFILL),
                MUIA_Popstring_Button, PopButton(MUII_PopFile),
                ASLFR_DoPatterns, TRUE,
                End,
            End,
        Child, VSpace(20),
        Child, ColGroup(2),
            Child, Label1(TR(69, "Color matching precision:")),
            Child, HGroup, Child, cyc(G_PREC, e_prec), Child, HSpace(10), Child, check_left(G_PREFSCR, 74, "Prefer screen colors:"), End,
            End,
        Child, VSpace(10),
        Child, HGroup,
            Child, Label1(TR(152, "Pen for:")), Child, cyc(G_PEN, e_pen), Child, HSpace(0),
            End,
        Child, watch(ColoradjustObject, End, MUIA_Coloradjust_RGB, G_COLOR),
        Child, VSpace(0),
        End;

    /* Keyboard (C:0x8088); then the editor's Settings menu items */
    keys = VGroup,
        Child, VSpace(10),
        Child, check_left(G_KC, 24, "Keyboard control enabled:"),
        Child, check_left(G_GOTOP, 25, "Move mouse pointer to menu bar:"),
        Child, check_left(G_ALTR, 26, "Activate with [Right Amiga]+[Right Alt]:"),
        Child, ColGroup(2),
            Child, Label2(TR(27, "Keyboard shortcut:")),
            Child, watch(StringObject, StringFrame, MUIA_String_MaxLen, KCKEY_LEN, End, MUIA_String_Contents, G_KEY),
            End,
        Child, VSpace(10),
        Child, VGroup, GroupFrameT(TR(53, "Settings")),
            Child, check_left(G_NONBLOCK, 30, "Non-blocking:"),
            Child, check_left(G_VERIFY, 83, "Verify patches:"),
            Child, check_left(G_FIX, 84, "Fix patches:"),
            End,
        Child, VSpace(0),
        Child, TextObject, MUIA_Text_Contents, (ULONG)(help(153) ? help(153) : ""), MUIA_Text_PreParse, "\33c", End,
        End;

    btest = SimpleButton(TR(5, "Test"));
    if (btest) {
        set(btest, MUIA_HorizWeight, 0);
        DoMethod(btest, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&test_hook);
        sethelp(btest, 119);
    }
    g = VGroup,
        Child, RegisterGroup(regs), MUIA_CycleChain, 1,
            Child, VGroup, Child, look, Child, VSpace(0), End, Child, back, Child, keys,
            End,
        Child, HGroup, Child, HSpace(0), Child, btest, Child, HSpace(0), End,
        End;
    built = g != NULL;
    for (k = 0; k < G_N; k++) if (!go[k]) built = 0;
    if (!popasl) built = 0;
    if (!built) return g;
    for (k = 0; k < (int)SIZEOF(hl); k++) { sethelp(go[hl[k][0]], hl[k][1]); sethelp(go[hl[k][0] + 1], hl[k][2]); }
    sethelp(go[G_PD], 129); sethelp(go[G_PU], 130);
    sethelp(go[G_BACKFILL], 95);
    sethelp(go[G_KC], 108); sethelp(go[G_GOTOP], 109); sethelp(go[G_ALTR], 110); sethelp(go[G_KEY], 111);
    sethelp(go[G_COLOR], 113); sethelp(go[G_PREC], 115); sethelp(go[G_PREFSCR], 116);
    sethelp(go[G_VERIFY], 99); sethelp(go[G_FIX], 100);  /* Non-blocking has no help (a menu item) */
    show();
    return g;
}

static void ex(void)
{
    built = 0;
    memset(go, 0, sizeof go);
    popasl = NULL;
    if (delay_mcc) { MUI_DeleteCustomClass(delay_mcc); delay_mcc = NULL; }
    if (reply) { DeleteMsgPort(reply); reply = NULL; }
}

#endif

static const Module mod = {
    .name = "MagicMenu", .title = "MagicMenu", .version = "0.6", .kind = MK_ACTION, .editor = "SYS:Prefs/MagicMenu",
    .categories = AP_CATEGORY_INPUT,
    .page = PAGE(page), .wintitle = "MagicMenu Prefs", .exit = EXIT(ex),
    .write = WRITE(write_mm),
};

AP_INFO("Renaud Schweingruber",
        "MagicMenuPrefs 3.1 (Jan Zahurancik / AmiKit)",
        "Settings of the MagicMenu commodity (ENV:MagicMenu.prefs): menu look, behaviour, keys and colours.")
AP_MODULE(mod, MagicMenu, "0.6 (28.11.2026)")
