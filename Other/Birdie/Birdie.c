/* Birdie - ENV:Birdie.prefs, one line of C:Birdie arguments (Birdie 2000, Trond Werner Hansen); page like
 * Birdie Prefs 1.31 (16/09/99, Maxime Gamboni, Amiga E + MUI; C:bprefs, one hunk of 0x8ba4 bytes), its catalog
 * bprefs.catalog by its numbers. docs/birdie-spec-2026-11-28.md has the editor's behaviour with code offsets
 * (h0+offset of C:bprefs, B: = C:Birdie).
 *
 * The file: no IFF, no newline; bprefs writes it in a fixed order (0x7546), each item starting with a space:
 *   [ lra N][ lga N][ lba N][ dra N][ dga N][ dba N][ Nobitmaps][ NoIconBorder][ FloodMaskMwb][ NoLighting]
 *   [ PubScreens][ Exclude=S][ precision=N][ ActivePattern "S" | ActiveColor=RRGGBB[ ImposeLevel=N]][ "S"]...
 * Birdie reads it with ReadArgs (Startup-Sequence: Run <>NIL: C:Birdie ? <ENV:Birdie.prefs), template at B:h0+0x316.
 * bd_parse reads a line as that ReadArgs does (keywords in any case, KEY=value or KEY value, quotes); bd_build
 * writes bprefs' order and spelling. Both are host-tested.
 *
 * Live effect (0x6686): Birdie is stopped (CTRL-C to the process whose CLI command name ends in "birdie", then
 * polled every 10 ticks until it is gone), the file written, Birdie started again with
 * "Run >NIL: Birdie ? <Env:Birdie.Prefs"; Save then makes the ENVARC: copy. Test starts "Run >NIL: Birdie <line>"
 * without writing a file; closing the window after a Test without Use/Save restarts Birdie from ENV: (0x5b30).
 *
 * Original bugs not copied (spec section 7): 1 the whole line is lowercased before parsing, names included
 * (case kept); 2 words bprefs does not know (MinDepth=6, NoDraw, RedrawLine, RedrawBitmaps, LRA=5 ...) become
 * pattern names (Birdie's keywords read, the four it does not edit kept and written back); 3 an unclosed quote
 * after the first word loops forever adding entries (ends at the end of the line); 4 the Active checkmark is never
 * set from the file, so a file without ActivePattern/ActiveColor gets ActiveColor=... on Save (set from the
 * file); 5 more than 20 patterns overflow the 21-entry table, in the file and with Add (at most 20, Add refused);
 * 6 Delete removes the entry from the list but not from the table: the deleted name (freed memory) is written
 * and the last one dropped (both kept the same); 7 typing a name with no entry selected writes through
 * table[-1] (only into the selected entry); 8 the line is cut at 900 characters, a name in the middle (refused
 * with a message); 9 Exclude is written without quotes (a space breaks it) and "Exclude=" when empty takes the
 * next word as its value (quoted when needed, nothing when empty); 10 empty names are written as "" (Reset to
 * defaults and Add make them; never written); 11 ActivePattern is cut at 83 characters by the 100-byte
 * StringF buffer (the full name, 79 at most as the gadget allows); 12 Reset to defaults and Last saved /
 * Initial values leave Exclude, Impose Level and the colour as they were (reset too), Last saved without
 * ENVARC: file keeps freed pattern names (defaults); 13 the ENV: write error requester loops on Cancel too
 * (reported, Birdie restarted on the old file); 14 the Birdie process is signalled after Permit and only the
 * last match (every match, inside Forbid); 15 the wait for Birdie has no end (10 s, then a message and no new
 * Birdie); 16 a command name shorter than 6 characters is compared with the bytes before it (skipped); 17 quotes
 * and stars inside names are written as they are (ReadArgs escapes *" and **).
 */
#include "kit.h"

#define BD_MAXPAT  20        /* the table: New(21 * 4) at 0x2b48, one LONG for the NIL end */
#define BD_NAMELEN 80        /* String.mui default MaxLen (no MUIA_String_MaxLen at 0x40fe, 0x44e0, 0x4ee0): 79 + NUL */
#define BD_LINEMAX 900       /* the line E-string: 900 bytes (0x23e0), ReadStr and StrAdd stop there */

enum { B_LRA, B_LGA, B_LBA, B_DRA, B_DGA, B_DBA };                     /* bal[] */
enum { O_NOBITMAPS, O_NOICONBORDER, O_FLOODMASK, O_NOLIGHTING, O_PUBSCREENS };   /* opt[], file order */
enum { K_NODRAW, K_REDRAWLINE, K_REDRAWBITMAPS };                      /* keep[]: Birdie keywords bprefs has no gadget for */

typedef struct {
    s32 bal[6];              /* Light Balance R/G/B, Dark Balance R/G/B: -255..255, defaults 60 / -60 (0x33c8, 0x4910) */
    u8 opt[5];
    u8 excl_on;              /* the checkmark before the Exclude string (0x4068) */
    char excl[BD_NAMELEN];
    s32 precision;           /* -1 ("Exact")..31, default -1 (0x41f8) */
    u8 active;               /* "Active" (0x4bd4, default on) */
    u8 page;                 /* register: 0 Colour, 1 Pattern */
    u8 rgb[3];
    s32 impose;              /* 0..100, default 50 (0x4dc6) */
    char apat[BD_NAMELEN];
    int n;
    char pat[BD_MAXPAT][BD_NAMELEN];
    u8 keep[3];
    u8 has_mindepth;
    s32 mindepth;
} BdPrefs;

static const char *const opt_word[5] = { " Nobitmaps", " NoIconBorder", " FloodMaskMwb", " NoLighting", " PubScreens" };
static const char *const bal_word[6] = { " lra", " lga", " lba", " dra", " dga", " dba" };

/* the editor's start without ENV:birdie.prefs: the gadgets' own values (spec 4); the register shows Colour
 * (MUI's first page), Coloradjust untouched by bprefs: white (measured on the V4 28.11.2026: bprefs Use without
 * a file writes " ActiveColor=FFFFFF") */
static void bd_defaults(BdPrefs *b)
{
    int i;
    memset(b, 0, sizeof *b);
    for (i = 0; i < 6; i++) b->bal[i] = i < 3 ? 60 : -60;
    b->precision = -1;
    b->active = 1;
    b->impose = 50;
    b->rgb[0] = b->rgb[1] = b->rgb[2] = 0xFF;
}

/* Reset to defaults (ID 10, 0x6014 + 0x7d78): the defaults, the register on Pattern and its name empty */
static void bd_reset(BdPrefs *b)
{
    bd_defaults(b);
    b->page = 1;
}

static s32 clamp(s32 v, s32 lo, s32 hi) { return v < lo ? lo : v > hi ? hi : v; }

/* a name cut to the 79 characters the string gadgets take */
static void name_copy(char *d, const char *s)
{
    size_t n = strlen(s);
    if (n > BD_NAMELEN - 1) n = BD_NAMELEN - 1;
    memcpy(d, s, n);
    d[n] = 0;
}

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static int word_eq(const char *a, const char *b)
{
    while (*a && *b && lower((u8)*a) == lower((u8)*b)) a++, b++;
    return !*a && !*b;
}

/* StrToLong as ReadArgs uses it for /N: optional sign, decimal digits; 0 = no number */
static int to_long(const char *s, s32 *v)
{
    int neg = 0, d = 0;
    s32 x = 0;
    if (*s == '-' || *s == '+') neg = *s++ == '-';
    while (*s >= '0' && *s <= '9') { x = x * 10 + (*s++ - '0'); d++; }
    if (!d) return 0;
    *v = neg ? -x : x;
    return 1;
}

/* the ActiveColor value as bprefs reads it (0x729c): characters 0-1, 2-3, 4-5 each as Val("$xx") (hex digits from
 * the start, none = 0) */
static void hex_rgb(const char *s, u8 *rgb)
{
    int i, k, n = (int)strlen(s);
    for (i = 0; i < 3; i++) {
        int v = 0;
        for (k = 2 * i; k < 2 * i + 2 && k < n; k++) {
            int c = lower((u8)s[k]);
            if (c >= '0' && c <= '9') v = v * 16 + c - '0';
            else if (c >= 'a' && c <= 'f') v = v * 16 + c - 'a' + 10;
            else break;
        }
        rgb[i] = (u8)v;
    }
}

/* one item as ReadArgs' ReadItem reads it: blanks skipped, "quoted" (*" *N *E ** inside) or up to a blank or '=';
 * the text cut to max - 1 characters; 0 = end of the line */
static int read_item(const char *s, int *pos, char *out, int max, int *quoted)
{
    int p = *pos, n = 0;
    while (s[p] == ' ' || s[p] == '\t' || s[p] == '=') p++;
    if (!s[p]) { *pos = p; return 0; }
    *quoted = s[p] == '"';
    if (*quoted) {
        p++;
        while (s[p] && s[p] != '"') {
            int c = (u8)s[p++];
            if (c == '*' && s[p]) {
                c = (u8)s[p++];
                if (c == 'n' || c == 'N') c = '\n';
                else if (c == 'e' || c == 'E') c = 0x1b;
            }
            if (n < max - 1) out[n++] = (char)c;
        }
        if (s[p] == '"') p++;                /* bug 3: an unclosed quote ends with the line */
    } else {
        while (s[p] && s[p] != ' ' && s[p] != '\t' && s[p] != '=') {
            if (n < max - 1) out[n++] = s[p];
            p++;
        }
    }
    out[n] = 0;
    *pos = p;
    return 1;
}

/* C:Birdie's template (B:h0+0x316) */
enum { T_S, T_K, T_N };
static const struct { const char *name; u8 type; } tmpl[] = {
    { "ACTIVEPATTERN", T_S }, { "NODRAW", T_S }, { "NOBITMAPS", T_S }, { "NOICONBORDER", T_S }, { "NOLIGHTING", T_S },
    { "ACTIVECOLOR", T_K }, { "IMPOSELEVEL", T_N }, { "LRA", T_N }, { "LGA", T_N }, { "LBA", T_N }, { "DRA", T_N },
    { "DGA", T_N }, { "DBA", T_N }, { "PRECISION", T_N }, { "FLOODMASKMWB", T_S }, { "PUBSCREENS", T_S },
    { "EXCLUDE", T_K }, { "REDRAWLINE", T_S }, { "REDRAWBITMAPS", T_S }, { "MINDEPTH", T_N },
};
enum { W_ACTIVEPATTERN, W_NODRAW, W_NOBITMAPS, W_NOICONBORDER, W_NOLIGHTING, W_ACTIVECOLOR, W_IMPOSE, W_LRA, W_LGA,
       W_LBA, W_DRA, W_DGA, W_DBA, W_PRECISION, W_FLOODMASK, W_PUBSCREENS, W_EXCLUDE, W_REDRAWLINE, W_REDRAWBITMAPS,
       W_MINDEPTH, W_N };

/* a file read into b, starting from the defaults (bug 12): the first line, as Birdie reads it (bugs 1-5);
 * returns the number of names that did not fit (more than 20 patterns) */
static int bd_parse(BdPrefs *b, const u8 *buf, u32 len)
{
    char *s, item[256];
    int pos = 0, quoted, w, dropped = 0, ap = 0, ac_at = -1, first_at = -1, at = 0, npos = 0;
    u32 l;
    bd_defaults(b);
    b->active = 0;                           /* bug 4 */
    for (l = 0; l < len && buf[l] != '\n'; l++) ;
    if (!(s = malloc(l + 1))) return 0;
    memcpy(s, buf, l);
    s[l] = 0;
    while (read_item(s, &pos, item, sizeof item, &quoted)) {
        at++;
        w = W_N;
        if (!quoted) for (w = 0; w < W_N && !word_eq(item, tmpl[w].name); w++) ;
        if (w == W_N) {                      /* a pattern name (PATTERNS/M) */
            if (!npos++) first_at = at;
            if (npos == 1) { name_copy(b->apat, item); continue; }   /* sorted out below */
            if (b->n < BD_MAXPAT) name_copy(b->pat[b->n++], item);
            else dropped++;
            continue;
        }
        if (tmpl[w].type == T_S) {
            switch (w) {
            case W_ACTIVEPATTERN: ap = 1; break;
            case W_NODRAW: b->keep[K_NODRAW] = 1; break;
            case W_NOBITMAPS: b->opt[O_NOBITMAPS] = 1; break;
            case W_NOICONBORDER: b->opt[O_NOICONBORDER] = 1; break;
            case W_NOLIGHTING: b->opt[O_NOLIGHTING] = 1; break;
            case W_FLOODMASK: b->opt[O_FLOODMASK] = 1; break;
            case W_PUBSCREENS: b->opt[O_PUBSCREENS] = 1; break;
            case W_REDRAWLINE: b->keep[K_REDRAWLINE] = 1; break;
            case W_REDRAWBITMAPS: b->keep[K_REDRAWBITMAPS] = 1; break;
            }
            continue;
        }
        if (!read_item(s, &pos, item, sizeof item, &quoted)) break;   /* a keyword without its value */
        at++;
        if (tmpl[w].type == T_K) {
            if (w == W_ACTIVECOLOR) { hex_rgb(item, b->rgb); ac_at = at; }
            else if (item[0]) { b->excl_on = 1; name_copy(b->excl, item); }
            continue;
        } else {
            s32 v;
            if (!to_long(item, &v)) continue;   /* ReadArgs: bad number; the value stays as it was */
            switch (w) {
            case W_IMPOSE: b->impose = clamp(v, 0, 100); break;
            case W_PRECISION: b->precision = clamp(v, -1, 31); break;
            case W_MINDEPTH: b->has_mindepth = 1; b->mindepth = v; break;
            default: b->bal[w - W_LRA] = clamp(v, -255, 255); break;
            }
        }
    }
    free(s);
    /* the first name is the active window's pattern when ActivePattern is given (0x7428, the order bprefs writes
     * and the themes use: "A B ActivePattern"), else the first of the list */
    if (npos && !ap) {
        if (b->n == BD_MAXPAT) { dropped++; b->n--; }      /* the 21st name goes, not the first */
        memmove(b->pat[1], b->pat[0], (size_t)b->n * BD_NAMELEN);
        b->n++;
        name_copy(b->pat[0], b->apat);
        b->apat[0] = 0;
    }
    if (ap || ac_at >= 0) {
        b->active = 1;
        /* the later of ActiveColor and the first name sets the register (0x73da page 0, 0x7452 page 1); ActivePattern
         * without any name leaves the register as it is (Colour) unless ActiveColor is absent */
        if (ac_at < 0) b->page = 1;
        else b->page = ap && npos && first_at > ac_at;
    }
    return dropped;
}

/* a name between quotes, ReadArgs' escapes (bug 17) */
static int put_quoted(char *o, int at, int max, const char *s)
{
    if (at < max) o[at] = '"';
    at++;
    for (; *s; s++) {
        if (*s == '"' || *s == '*') { if (at < max) o[at] = '*'; at++; }
        if (*s == '\n') { if (at + 1 < max) { o[at] = '*'; o[at + 1] = 'N'; } at += 2; continue; }
        if (at < max) o[at] = *s;
        at++;
    }
    if (at < max) o[at] = '"';
    return at + 1;
}

static int put(char *o, int at, int max, const char *fmt, ...)
{
    char t[64];
    va_list ap;
    int n, i;
    va_start(ap, fmt);
    n = vsnprintf(t, sizeof t, fmt, ap);
    va_end(ap);
    for (i = 0; i < n; i++, at++) if (at < max) o[at] = t[i];
    return at;
}

/* the line as bprefs writes it (0x7546); its length, or -1 when longer than 900 characters (bug 8); o gets at
 * most max - 1 characters and a NUL */
static int bd_build(const BdPrefs *b, char *o, int max)
{
    int i, at = 0;
    for (i = 0; i < 6; i++)
        if (b->bal[i] != (i < 3 ? 60 : -60)) at = put(o, at, max, "%s %ld", bal_word[i], (long)b->bal[i]);
    for (i = 0; i < 5; i++) if (b->opt[i]) at = put(o, at, max, "%s", opt_word[i]);
    if (b->excl_on && b->excl[0]) {          /* bug 9 */
        const char *c;
        for (c = b->excl; *c && *c != ' ' && *c != '\t' && *c != '=' && *c != '"'; c++) ;
        at = put(o, at, max, " Exclude=");
        if (*c) at = put_quoted(o, at, max, b->excl);
        else for (c = b->excl; *c; c++, at++) if (at < max) o[at] = *c;
    }
    if (b->precision != -1) at = put(o, at, max, " precision=%ld", (long)b->precision);
    /* Birdie 2000 keywords without a gadget, as read (bug 2) */
    if (b->keep[K_NODRAW]) at = put(o, at, max, " NoDraw");
    if (b->keep[K_REDRAWLINE]) at = put(o, at, max, " RedrawLine");
    if (b->keep[K_REDRAWBITMAPS]) at = put(o, at, max, " RedrawBitmaps");
    if (b->has_mindepth) at = put(o, at, max, " MinDepth=%ld", (long)b->mindepth);
    if (b->active) {
        if (b->page == 1) {
            if (b->apat[0]) { at = put(o, at, max, " ActivePattern "); at = put_quoted(o, at, max, b->apat); }   /* bugs 10, 11 */
        } else {
            /* "%02.2lx" through exec's RawDoFmt: upper-case hex digits (spec 5) */
            at = put(o, at, max, " ActiveColor=%02X%02X%02X", b->rgb[0], b->rgb[1], b->rgb[2]);
            if (b->impose != 50) at = put(o, at, max, " ImposeLevel=%ld", (long)b->impose);
        }
    }
    for (i = 0; i < b->n; i++)
        if (b->pat[i][0]) { at = put(o, at, max, " "); at = put_quoted(o, at, max, b->pat[i]); }   /* bug 10 */
    if (max > 0) o[at < max ? at : max - 1] = 0;
    return at > BD_LINEMAX ? -1 : at;
}

#ifdef AP_NO_GUI
/* host tests: a file read and written as Save writes it (NULL: no file = the defaults; reset: Reset to defaults);
 * the line, or NULL when too long */
char *bd_rebuild(const char *in, int reset, int *dropped)
{
    static BdPrefs b;
    static char o[4096];
    *dropped = 0;
    if (reset) bd_reset(&b);
    else if (in) *dropped = bd_parse(&b, (const u8 *)in, (u32)strlen(in));
    else bd_defaults(&b);
    return bd_build(&b, o, sizeof o) < 0 ? NULL : o;
}

/* host tests: the values read from a line: v[0..5] balances, v[6..10] options, v[11] Exclude on, v[12] precision,
 * v[13] active, v[14] page, v[15] 0xRRGGBB, v[16] impose, v[17] patterns, v[18] MinDepth (or -9999), v[19] NoDraw +
 * 2 RedrawLine + 4 RedrawBitmaps; text: "apat|pat0|excl" */
void bd_values(const char *in, s32 *v, char *text, int tlen)
{
    static BdPrefs b;
    int i;
    bd_parse(&b, (const u8 *)in, (u32)strlen(in));
    for (i = 0; i < 6; i++) v[i] = b.bal[i];
    for (i = 0; i < 5; i++) v[6 + i] = b.opt[i];
    v[11] = b.excl_on; v[12] = b.precision; v[13] = b.active; v[14] = b.page;
    v[15] = (s32)((u32)b.rgb[0] << 16 | (u32)b.rgb[1] << 8 | b.rgb[2]);
    v[16] = b.impose; v[17] = b.n; v[18] = b.has_mindepth ? b.mindepth : -9999;
    v[19] = b.keep[0] | b.keep[1] << 1 | b.keep[2] << 2;
    snprintf(text, tlen, "%s|%s|%s", b.apat, b.n ? b.pat[0] : "", b.excl);
}
#endif

/* ---- files and Birdie ---- */

#define ENVREAD  "env:birdie.prefs"          /* the start (0x59e4) */
#define ENVFILE  "env:Birdie.Prefs"          /* written (0x66ac), Initial values (0x609e) */
#define ARCREAD  "envarc:Birdie.Prefs"       /* Last saved (0x60fc) */
#define ARCFILE  "envarc:Birdie.prefs"       /* Save: "Copy >NIL: env:Birdie.prefs envarc:" (0x68f4) names the copy */
#define RUN_ENV  "Run >NIL: Birdie ? <Env:Birdie.Prefs"   /* 0x67f6 (Use, Save), 0x5b48 (window closed after Test) */
#define RUN_TEST "Run >NIL: Birdie %s"       /* 0x685a: Test, the line as arguments */

/* a file into b: 0 read, 1 missing (b untouched) */
static int load(const char *path, BdPrefs *b)
{
    u8 *buf = NULL;
    u32 len = 0;
    if (!io_load(path, &buf, &len)) return 1;
    bd_parse(b, buf, len);
    free(buf);
    return 0;
}

static int put_file(const char *path, const char *t, int len)
{
#ifdef AP_NO_GUI
    return io_save(path, (const u8 *)t, (u32)len);
#else
    BPTR f = Open((STRPTR)path, MODE_NEWFILE);
    LONG w = -1;
    if (f) { w = Write(f, (APTR)t, len); Close(f); }
    return w == len;
#endif
}

#ifndef AP_NO_GUI
#include <dos/dostags.h>
#define CATALOG "bprefs.catalog"

static BdPrefs *cur;

static Object *status;

static void say_status(LONG id, const char *def)
{
    if (status) set(status, MUIA_Text_Contents, (ULONG)TR(id, def));
}

static void tell(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(16, "Birdie Prefs message"), (STRPTR)TR(15, "Ok"), (STRPTR)"%s", (ULONG)t);
}

/* the processes whose CLI command name ends in "birdie", any case (0x654e: exec's TaskReady and TaskWait lists);
 * signal: CTRL-C to each, inside Forbid (bugs 14, 16); returns how many */
static int birdie_find(int signal)
{
    struct List *lists[2];
    struct Node *n;
    int i, found = 0;
    Forbid();
    lists[0] = &SysBase->TaskReady;
    lists[1] = &SysBase->TaskWait;
    for (i = 0; i < 2; i++)
        for (n = lists[i]->lh_Head; n->ln_Succ; n = n->ln_Succ) {
            struct CommandLineInterface *cli;
            const u8 *name;
            if (n->ln_Type != NT_PROCESS || !((struct Process *)n)->pr_CLI) continue;
            cli = (struct CommandLineInterface *)BADDR(((struct Process *)n)->pr_CLI);
            if (!cli->cli_CommandName) continue;
            name = (const u8 *)BADDR(cli->cli_CommandName);
            if (name[0] < 6) continue;
            {
                int k, same = 1;
                for (k = 0; k < 6; k++) if (lower(name[1 + name[0] - 6 + k]) != "birdie"[k]) same = 0;
                if (!same) continue;
            }
            found++;
            if (signal) Signal((struct Task *)n, SIGBREAKF_CTRL_C);
        }
    Permit();
    return found;
}

/* 0x63ce + 0x64a8: CTRL-C, "No Birdie process found!" when none, then every 10 ticks until it is gone (bug 15:
 * 10 s at most); 0 = no Birdie runs now */
static int birdie_stop(void)
{
    int i;
    if (!birdie_find(1)) {    /* no gadgets given (0x646c): MUI's own "OK", measured on the V4 */
        MUI_Request(app, win, 0, (STRPTR)TR(16, "Birdie Prefs message"), (STRPTR)"OK", (STRPTR)"%s",
                    (ULONG)TR(21, "No Birdie process found!"));
        return 0;
    }
    say_status(71, "Waiting for Birdie to exit");
    for (i = 0; i < 50; i++) {
        Delay(10);
        if (!birdie_find(0)) return 0;
    }
    say_status(70, "Ready");
    return 1;
}

static void run(const char *cmd)
{
    BPTR in = Open((STRPTR)"NIL:", MODE_OLDFILE), out;
    if (!in) return;
    if (!(out = Open((STRPTR)"NIL:", MODE_NEWFILE))) { Close(in); return; }
    SystemTags((STRPTR)cmd, SYS_Input, (ULONG)in, SYS_Output, (ULONG)out, TAG_DONE);
    Close(out);
    Close(in);
}
#endif

/* arc 0: ENV:, the editor's file and its error text (0x66ac, 0x6748); arc 1: the ENVARC: copy Save makes (0x68f4) */
static int write_files(const char *line, int len, int arc, char *msg, int msglen)
{
    if (arc) {
        if (put_file(ARCFILE, line, len)) return 0;
        snprintf(msg, msglen, "%s could not be written.", ARCFILE);
        return 1;
    }
    if (put_file(ENVFILE, line, len)) return 0;
#ifndef AP_NO_GUI
    snprintf(msg, msglen, "%s", TR(22, "Sorry, I was unable to overwrite env:birdie.prefs!"));
#else
    snprintf(msg, msglen, "%s", "Sorry, I was unable to overwrite env:birdie.prefs!");
#endif
    return 1;
}

/* UniPrefs Birdie [FROM=file] USE|SAVE (bprefs itself has no arguments: no ReadArgs call): the file (default the
 * editor's start file) written as Save/Use write it, Birdie restarted as they restart it */
static int bd_cli(const char *from, int save, char *msg, int msglen)
{
    static BdPrefs b;
    static char line[BD_LINEMAX + 1];
    int len;
    msg[0] = 0;
    if (save == 2) return -1;
    bd_defaults(&b);
    if (load(from ? from : ENVREAD, &b) && from) { snprintf(msg, msglen, "%s could not be read.", from); return 20; }
    if ((len = bd_build(&b, line, sizeof line)) < 0) {
        snprintf(msg, msglen, "The line is longer than %d characters.", BD_LINEMAX);
        return 20;
    }
#ifndef AP_NO_GUI
    if (birdie_find(1)) { int i; for (i = 0; i < 50 && birdie_find(0); i++) Delay(10); }
    if (birdie_find(0)) { snprintf(msg, msglen, "%s", "Aborted while waiting for Birdie to exit.."); return 20; }
#endif
    len = write_files(line, len, 0, msg, msglen) ? -1 : len;
#ifndef AP_NO_GUI
    run(RUN_ENV);                            /* also after a failed write: Birdie back on the old file (bug 13) */
#endif
    if (len < 0 || (save == 1 && write_files(line, len, 1, msg, msglen))) return 20;
    return 0;
}

#ifndef AP_NO_GUI

static char snap[BD_LINEMAX + 64];           /* the line as last read or written */
static int tested, missing, told, remembered;
static Object *g_bal[6], *g_opt[5], *g_exon, *g_excl, *g_prec, *g_list, *g_name, *g_active, *g_reg, *g_color,
              *g_impose, *g_apat;
static ULONG c_read[3];        /* the Coloradjust values just after they were set (bug 18) */
static struct MUI_CustomClass *prec_mcc;
static int quiet;

/* the Precision slider shows "Exact" at -1 (0x29ee) */
static ULONG prec_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                           register Msg msg __asm("a1"))
{
    if (msg->MethodID == MUIM_Numeric_Stringify) {
        static char t[12];
        LONG v = ((struct MUIP_Numeric_Stringify *)msg)->value;
        if (v == -1) return (ULONG)TR(45, "Exact");
        snprintf(t, sizeof t, "%ld", (long)v);
        return (ULONG)t;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static LONG getv(Object *o, ULONG attr)
{
    LONG v = 0;
    if (o) get(o, attr, &v);
    return v;
}

static void gets_(Object *o, char *buf)
{
    char *s = NULL;
    if (o) get(o, MUIA_String_Contents, &s);
    snprintf(buf, BD_NAMELEN, "%s", s ? s : "");
}

static void fill_list(void)
{
    int i;
    set(g_list, MUIA_List_Quiet, TRUE);
    DoMethod(g_list, MUIM_List_Clear);
    for (i = 0; i < cur->n; i++) DoMethod(g_list, MUIM_List_InsertSingle, (ULONG)cur->pat[i], MUIV_List_Insert_Bottom);
    set(g_list, MUIA_List_Quiet, FALSE);
}

/* the values into the gadgets */
static void show(void)
{
    int i;
    ULONG c[3];
    quiet = 1;
    for (i = 0; i < 6; i++) nnset(g_bal[i], MUIA_Numeric_Value, cur->bal[i]);
    for (i = 0; i < 5; i++) nnset(g_opt[i], MUIA_Selected, cur->opt[i]);
    nnset(g_exon, MUIA_Selected, cur->excl_on);
    nnset(g_excl, MUIA_String_Contents, (ULONG)cur->excl);
    nnset(g_prec, MUIA_Numeric_Value, cur->precision);
    nnset(g_active, MUIA_Selected, cur->active);
    nnset(g_reg, MUIA_Group_ActivePage, cur->page);
    for (i = 0; i < 3; i++) c[i] = (ULONG)cur->rgb[i] << 24 | (ULONG)cur->rgb[i] << 16 | (ULONG)cur->rgb[i] << 8 | cur->rgb[i];
    nnset(g_color, MUIA_Coloradjust_Red, c[0]);
    nnset(g_color, MUIA_Coloradjust_Green, c[1]);
    nnset(g_color, MUIA_Coloradjust_Blue, c[2]);
    /* bug 18: Coloradjust gives back a rounded colour (0A80FF set, 097FFF read: bprefs' Save drifts each time);
     * what it gives back now stands for "not changed" */
    c_read[0] = (ULONG)getv(g_color, MUIA_Coloradjust_Red);
    c_read[1] = (ULONG)getv(g_color, MUIA_Coloradjust_Green);
    c_read[2] = (ULONG)getv(g_color, MUIA_Coloradjust_Blue);
    nnset(g_impose, MUIA_Numeric_Value, cur->impose);
    nnset(g_apat, MUIA_String_Contents, (ULONG)cur->apat);
    fill_list();
    nnset(g_list, MUIA_List_Active, MUIV_List_Active_Top);   /* 0x752e */
    nnset(g_name, MUIA_String_Contents, (ULONG)(cur->n ? cur->pat[0] : ""));   /* 0x74dc: the first entry */
    quiet = 0;
}

/* the gadgets into the values (the patterns are kept as they change) */
static void collect(void)
{
    int i;
    if (!g_list) return;
    for (i = 0; i < 6; i++) cur->bal[i] = clamp(getv(g_bal[i], MUIA_Numeric_Value), -255, 255);
    for (i = 0; i < 5; i++) cur->opt[i] = getv(g_opt[i], MUIA_Selected) != 0;
    cur->excl_on = getv(g_exon, MUIA_Selected) != 0;
    gets_(g_excl, cur->excl);
    cur->precision = clamp(getv(g_prec, MUIA_Numeric_Value), -1, 31);
    cur->active = getv(g_active, MUIA_Selected) != 0;
    cur->page = getv(g_reg, MUIA_Group_ActivePage) == 1;
    {   /* 0x7b68: Shr(v, 24); only a colour the user changed (bug 18) */
        static const ULONG tag[3] = { MUIA_Coloradjust_Red, MUIA_Coloradjust_Green, MUIA_Coloradjust_Blue };
        for (i = 0; i < 3; i++) {
            ULONG v = (ULONG)getv(g_color, tag[i]);
            if (v != c_read[i]) cur->rgb[i] = (u8)(v >> 24);
        }
    }
    cur->impose = clamp(getv(g_impose, MUIA_Numeric_Value), 0, 100);
    gets_(g_apat, cur->apat);
}

static int line_of(char *o, int max)
{
    collect();
    return bd_build(cur, o, max);
}

static void remember(void)
{
    if (line_of(snap, sizeof snap) < 0) snap[0] = 0;
}

static int pending(Page *p)
{
    char t[sizeof snap];
    (void)p;
    if (!cur) return 0;
    line_of(t, sizeof t);
    return strcmp(t, snap) != 0;
}

static const char *too_long(void)
{
    static char m[80];
    snprintf(m, sizeof m, "The settings make a line longer than %d characters.", BD_LINEMAX);
    return m;
}

/* Use (ID 2: write(1)) and Save (ID 4: write(3)), 0x6686: stop Birdie, write ENV:, start it again, Save: ENVARC: */
static const char *write_bd(Page *p, int archive)
{
    static char line[sizeof snap], m[160];
    int len;
    if (!cur || (!p->shown && !pending(p))) return NULL;
    if ((len = line_of(line, sizeof line)) < 0) return too_long();
    if (birdie_stop()) return "Aborted while waiting for Birdie to exit..";
    say_status(73, "Writing configuration file");
    if (write_files(line, len, 0, m, sizeof m)) {
        run(RUN_ENV);                        /* bug 13: Birdie back on the old file */
        say_status(70, "Ready");
        return m;
    }
    run(RUN_ENV);
    tested = 0;
    if (archive && write_files(line, len, 1, m, sizeof m)) { say_status(70, "Ready"); return m; }
    remember();
    say_status(70, "Ready");
    return NULL;
}

/* Test (ID 3: write(0)): Birdie started with the line as its arguments, no file written */
HOOK(test_func)
{
    char line[sizeof snap], cmd[sizeof snap + 32];
    (void)h; (void)o; (void)args;
    if (!cur) return 0;
    if (line_of(line, sizeof line) < 0) { tell(too_long()); return 0; }
    if (birdie_stop()) { tell("Aborted while waiting for Birdie to exit.."); return 0; }
    say_status(74, "Running Birdie");
    snprintf(cmd, sizeof cmd, RUN_TEST, line);
    run(cmd);
    tested = 1;
    say_status(70, "Ready");
    return 0;
}
HOOKDEF(test_hook, test_func);

/* the window closed after a Test without Use or Save (0x5b30): Birdie again from ENV: */
static void closing(Page *p)
{
    (void)p;
    if (!tested) return;
    tested = 0;
    if (!birdie_stop()) run(RUN_ENV);
}

/* ---- the pattern list ---- */

enum { G_LIST, G_NAME, G_ADD, G_DEL, G_VIEWLIST, G_VIEWACTIVE };

static void view(const char *name)           /* 0x5d2e, 0x5fc8 */
{
    char cmd[BD_NAMELEN + 40];
    snprintf(cmd, sizeof cmd, "run >NIL: multiview \"%s\"", name);
    run(cmd);
}

HOOK(gad_func)
{
    LONG a;
    char t[BD_NAMELEN];
    (void)h; (void)o;
    if (quiet || !cur) return 0;
    switch ((int)args[0]) {
    case G_LIST:                             /* ID 16: the entry into the name string */
        a = getv(g_list, MUIA_List_Active);
        quiet = 1;
        nnset(g_name, MUIA_String_Contents, (ULONG)(a >= 0 && a < cur->n ? cur->pat[a] : ""));
        quiet = 0;
        break;
    case G_NAME:                             /* ID 17: the name string into the entry (bug 7) */
        a = getv(g_list, MUIA_List_Active);
        if (a < 0 || a >= cur->n) break;
        gets_(g_name, cur->pat[a]);
        DoMethod(g_list, MUIM_List_Redraw, a);
        break;
    case G_ADD:                              /* ID 14: an empty entry at the end, selected (bug 5) */
        if (cur->n >= BD_MAXPAT) { DisplayBeep(NULL); break; }
        cur->pat[cur->n][0] = 0;
        DoMethod(g_list, MUIM_List_InsertSingle, (ULONG)cur->pat[cur->n], MUIV_List_Insert_Bottom);
        cur->n++;
        set(g_list, MUIA_List_Active, cur->n - 1);
        break;
    case G_DEL:                              /* ID 15: the selected entry (bug 6) */
        a = getv(g_list, MUIA_List_Active);
        if (a < 0 || a >= cur->n) break;
        memmove(cur->pat[a], cur->pat[a + 1], (size_t)(cur->n - a - 1) * BD_NAMELEN);
        cur->n--;
        quiet = 1;
        fill_list();
        quiet = 0;
        set(g_list, MUIA_List_Active, a < cur->n ? a : cur->n - 1);
        if (!cur->n) nnset(g_name, MUIA_String_Contents, (ULONG)"");
        break;
    case G_VIEWLIST: gets_(g_name, t); view(t); break;    /* ID 1 */
    case G_VIEWACTIVE: gets_(g_apat, t); view(t); break;  /* ID 5 */
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

/* ---- Edit menu: Reset to defaults (W), Last saved (O), Initial values (I) ---- */

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p; (void)path;
    switch ((int)(LONG)h->h_Data) {
    case 2: bd_reset(cur); break;                                  /* ID 10 */
    case 3: bd_reset(cur); load(ARCREAD, cur); break;              /* ID 11: missing = the reset values (bug 12) */
    case 4: bd_reset(cur); load(ENVFILE, cur); break;              /* ID 12 */
    default: return 1;
    }
    show();
    return 0;
}
static struct Hook fileop_hook[5];

/* ---- the page ---- */

static Object *button(LONG id, const char *def, LONG hid, const char *hdef, int g)
{
    Object *b = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Text_PreParse, (ULONG)"\33c", MUIA_Text_Contents, (ULONG)TR(id, def), MUIA_ShortHelp, (ULONG)TR(hid, hdef),
        MUIA_CycleChain, 1, End;
    if (b) DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
    return b;
}

static Object *popname(Object **str, LONG hid, const char *hdef)
{
    *str = StringObject, StringFrame, MUIA_CycleChain, 1, End;
    return PopaslObject, MUIA_Popstring_String, *str, MUIA_Popstring_Button, PopButton(MUII_PopFile),
        MUIA_ShortHelp, (ULONG)TR(hid, hdef), End;
}

static Object *bal_slider(int i, LONG id, const char *def)
{
    return g_bal[i] = SliderObject, MUIA_FrameTitle, (ULONG)TR(id, def), MUIA_Numeric_Min, -255, MUIA_Numeric_Max, 255,
        MUIA_Numeric_Value, i < 3 ? 60 : -60, MUIA_CycleChain, 1, End;
}

static Object *check_line(Object **c, LONG id, const char *def, LONG hid, const char *hdef)
{
    *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    if (*c) set(*c, MUIA_CycleChain, 1);
    return HGroup, MUIA_ShortHelp, (ULONG)TR(hid, hdef), Child, *c, Child, LLabel1(TR(id, def)), Child, HSpace(0), End;
}

static Object *balance(int base, LONG id, const char *def, LONG hid, const char *hdef)
{
    return VGroup, GroupFrameT(TR(id, def)), MUIA_ShortHelp, (ULONG)TR(hid, hdef),
        Child, bal_slider(base, 27, "Red"), Child, bal_slider(base + 1, 28, "Green"), Child, bal_slider(base + 2, 29, "Blue"),
        End;
}

static void on_show(Page *p)
{
    (void)p;
    if (missing && !told) {                  /* 0x5a04 */
        told = 1;
        MUI_Request(app, win, 0, NULL, (STRPTR)TR(15, "Ok"), (STRPTR)"%s",
                    (ULONG)TR(18, "I did not find Birdie.prefs in ENV!\nUsing Default Settings."));
    }
}

static Object *page(Page *p)
{
    static const char *regs[3];
    static const LONG regids[] = { 60, 61, 0 };
    Object *left, *mid, *right, *b_test, *lv, *dark;
    int i;
    p->wintitle = TR(19, "Birdie Preferences");               /* the window's screen title (0x5584) */
    if (!cur && !(cur = malloc(sizeof *cur))) return NULL;
    bd_defaults(cur);
    missing = load(ENVREAD, cur) != 0;
    tested = remembered = 0;
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = i >= 2 ? &fileop_hook[i] : NULL;      /* no Open/Save As in the original */
    }
    p->pending = pending;
    p->closing = closing;
    p->on_show = on_show;
    if (!prec_mcc) prec_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Slider, NULL, 4, (APTR)prec_dispatch);
    if (!prec_mcc) return NULL;
    regs[0] = "Colour"; regs[1] = "Pattern"; regs[2] = NULL;
    TRL(regs, regids);

    left = VGroup,
        Child, VSpace(0),
        Child, balance(0, 25, "Light Balance", 26, "These sliders are used with\n15bit modes or more.\n"
                "They let you change the\nbalance for the shine part\nof the gadgets."),
        Child, VSpace(0),
        Child, VGroup, GroupFrameT(TR(30, "Options")),
            Child, check_line(&g_opt[O_NOBITMAPS], 31, "No Bitmaps", 32, "No bitmaps rendered to the window\n"
                "border will be patched.\nThis usually means that system\ngadgets will be left alone."),
            Child, check_line(&g_opt[O_NOICONBORDER], 33, "No Icon Border", 34, "Icons will be rendered without border\n"
                "and have pen0 transparent.\nReplaces similar patches.\n(See Birdie.doc for more info.)"),
            Child, check_line(&g_opt[O_FLOODMASK], 35, "Flood Mask MWb", 36, "This switch makes NoIconBorder\n"
                "more complete. If enabled, <16col icons\nwill have only the pen0 reachable\nfrom the border transparent."),
            Child, check_line(&g_opt[O_NOLIGHTING], 37, "No Lightning", 38, "(Only for 15Bit or more)\n"
                "Disables the shine/shadow\neffect of the gadgets and put\nthe old black/white lines."),
            Child, check_line(&g_opt[O_PUBSCREENS], 39, "Public Screens", 40, "Do you want Birdie to\nact on all Pubscreens?"),
            Child, HGroup, Child, HSpace(0), Child, Label1(TR(41, "Exclude")), Child, HSpace(0), End,
            Child, HGroup, MUIA_ShortHelp, (ULONG)TR(42, "Public screens matching\nthis pattern won't be patched"),
                Child, g_exon = MUI_MakeObject(MUIO_Checkmark, NULL),
                Child, g_excl = StringObject, StringFrame, MUIA_CycleChain, 1, End,
                End,
            Child, g_prec = NewObject(prec_mcc->mcc_Class, NULL, MUIA_FrameTitle, (ULONG)TR(43, "Precision"),
                MUIA_Numeric_Min, -1, MUIA_Numeric_Max, 31, MUIA_Numeric_Value, -1, MUIA_CycleChain, 1,
                MUIA_ShortHelp, (ULONG)TR(44, "This is meant for AGA users to\nspecify the remap precision.\n32 is the worst."),
                TAG_DONE),
            End,
        Child, VSpace(0),
        End;

    g_list = ListObject, InputListFrame, End;
    lv = ListviewObject, MUIA_Listview_List, g_list, MUIA_Listview_Input, TRUE, MUIA_CycleChain, 1,
        MUIA_ShortHelp, (ULONG)TR(47, "This is the list of the patterns put\nin the border of the windows.\n"
                                      "When a window is opened, one pattern\nis selected randomly."), End;
    mid = VGroup, GroupFrameT(TR(46, "Pattern list")),
        Child, lv,
        Child, popname(&g_name, 48, "This is the name of the selected pattern\nin the above list."),
        Child, HGroup,
            Child, button(49, "Add", 50, "Inserts an entry in\nthe Pattern list", G_ADD),
            Child, button(51, "Delete", 52, "Deletes the current entry\nof the pattern list", G_DEL),
            Child, button(53, "View", 54, "Shows the picture\nwith Multiview", G_VIEWLIST),
            End,
        End;

    dark = balance(3, 55, "Dark Balance", 56, "These sliders are used with\n15bit modes or more.\n"
                   "They let you change the\nbalance for the dark part\nof the gadgets.");
    right = VGroup,
        Child, VSpace(0),
        Child, dark,
        Child, VSpace(0),
        Child, VGroup, GroupFrameT(TR(57, "Active Window")),
            Child, check_line(&g_active, 58, "Active", 59, "Do you want Birdie to display\nsomething different for selected\n"
                "windows?"),
            Child, g_reg = RegisterGroup(regs), MUIA_CycleChain, 1,
                Child, VGroup,
                    Child, g_color = ColoradjustObject, End,
                    Child, g_impose = SliderObject, MUIA_FrameTitle, (ULONG)TR(62, "Impose Level"), MUIA_Numeric_Min, 0,
                        MUIA_Numeric_Max, 100, MUIA_Numeric_Value, 50, MUIA_CycleChain, 1, End,
                    End,
                Child, HGroup,
                    Child, popname(&g_apat, 63, "Filename of the pattern displayed\nin the selected window."),
                    Child, button(53, "View", 54, "Shows the picture\nwith Multiview", G_VIEWACTIVE),
                    End,
                End,
            End,
        Child, VSpace(0),
        End;

    b_test = SimpleButton(TR(66, "_Test"));
    status = TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_PreParse, (ULONG)"\33c",
        MUIA_Text_Contents, (ULONG)TR(70, "Ready"), End;
    if (!left || !mid || !right || !b_test || !status) return NULL;
    set(g_exon, MUIA_CycleChain, 1);
    set(b_test, MUIA_HorizWeight, 0);
    DoMethod(b_test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&test_hook);
    DoMethod(g_list, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, G_LIST);
    DoMethod(g_name, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&gad_hook, G_NAME);
    return VGroup,
        Child, HGroup, Child, left, Child, mid, Child, right, End,
        Child, HGroup, Child, status, Child, b_test, End,
        End;
}

static void after(Page *p)
{
    (void)p;
    if (!cur || !g_list) return;
    show();
    if (!remembered) { remember(); remembered = 1; }   /* again after Reset/Last saved/Initial values: no new snapshot */
}

static void ex(void)
{
    int i;
    for (i = 0; i < 6; i++) g_bal[i] = NULL;
    for (i = 0; i < 5; i++) g_opt[i] = NULL;
    g_exon = g_excl = g_prec = g_list = g_name = g_active = g_reg = g_color = g_impose = g_apat = status = NULL;
    free(cur);
    cur = NULL;
    if (prec_mcc) { MUI_DeleteCustomClass(prec_mcc); prec_mcc = NULL; }
}

#endif

static const Module mod = {
    .name = "Birdie", .title = "Birdie", .version = "0.1", .kind = MK_ACTION, .editor = "SYS:Prefs/Birdie",
    .categories = AP_CATEGORY_LOOK, .mflags = MF_EXT, .cli = bd_cli,
    .page = PAGE(page), .wintitle = "Birdie Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_bd),
};

AP_INFO("Renaud Schweingruber",
        "Birdie Prefs 1.31 (Trond Werner Hansen)",
        "Settings of the Birdie 2000 window border patch (ENV:Birdie.prefs): balances, options, pattern list and the "
        "active window's colour or pattern; Birdie is restarted.")
AP_MODULE(mod, Birdie, "0.1 (28.11.2026)")
