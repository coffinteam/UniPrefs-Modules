/* Executive - the settings of the Executive scheduler (Petri Nordlund): Executive.prefs, a text file of keyword lines;
 * page like ExecutivePrefs 2.10 (22.2.97), its texts from Executive.catalog by its numbers.
 * docs/executive-spec-2026-11-24.md has the editor's behaviour with its code offsets (hunk 0).
 * ex_parse/ex_build are pure and host-tested: the target's file reads and writes back byte-identical, and the
 * defaults are written as the editor writes them.
 *
 * The file: the first "Executive.prefs" found in the editor's drawer (its CD and PROGDIR:), ENV:, S:, else
 * SYS:Prefs/Executive.prefs (0x6e2a). Save writes that file, and ENVARC:Executive.prefs too when it is in ENV:
 * (0x48ea); Open... and Save As... change the file Save writes (0x47e8, 0x48dc). No Use (the editor has none).
 * Save/Restart (0x4952) also runs "Executive QUIT", waits up to 7 s for the port "Executive_server" to go, then
 * "run <NIL: >NIL: Executive" - as the editor, also when Executive was not running.
 * The Magic Wand list is copied from the editor (wand[], hunk 1 0..988 with the strings it points to in hunk 0);
 * the help texts and notes are UniPrefs' own words with the editor's information, a catalog text replacing them.
 *
 * Original bugs not copied (spec section 7): 1 Reset To Defaults leaves the gadgets and the list (freed entries)
 * as they were (refreshed here); 2 Copy loses the type (kept); 3 Scan runs while an entry is edited (not then);
 * 4 an empty name accepted by Ok (refused); 5 Ok stores an unclamped priority as a byte (clamped); 6 RELATIVE
 * leaves the priority string active (ghosted); 7 the "Unknown timer" and "Syntax error" messages get the wrong
 * arguments (right ones); 8 an unknown SCHEDULER value stored as -1, then written as a broken line (the value
 * stays); 9 SCHEDULER/TIMER/BASEDIR without a value read address 0 or crash (an unknown/empty value); 10 a
 * priority or nice-value like "x5" read as 0 (a syntax error); 11 ENVARC written after a failed ENV: write (not
 * then); 12 a quoted name of 30-31 characters cut to 28 + '*' (written whole); 13 the startup TIMER default
 * CIA-A when the file has no TIMER line, DEVICE after Reset (DEVICE on 68020+ always). Parse errors offer
 * Continue only (the editor's Quit would end UniPrefs).
 */
#include "kit.h"
#ifndef AP_NO_GUI
#include <dos/dostags.h>
#endif

#define EX_NAMELEN 31

/* a task-list entry, the editor's node bytes +12..+16 (0x6ab2) */
typedef struct {
    char name[EX_NAMELEN + 1];
    u8 f12;              /* 0x20 RELATIVE, 0x08 nice-value set */
    u8 f13;              /* 0x08 SCHEDULE, 0x10 NOSCHEDULE, 0x20 priority given as a number */
    u8 type;             /* 0 TASK, 1 CHILDTASKS, 2 TASK+CHILDTASKS, 3 IGNORE */
    u8 mode;             /* NOSCHEDULE: 0 leave alone, 1 BELOW, 2 ABOVE, 3 the value */
    signed char val;     /* priority or nice-value */
} ETask;

typedef struct {
    signed char rng[4];  /* 0x490: CATCHMAX, CATCHMIN, DYNAMICMAX, DYNAMICMIN */
    short nofocus, schedwb, fixwb, led, sched, timer;   /* 0x498..0x4a6; fixwb 1 = "#DONTFIXOPENWB" */
    int hasbase;
    char basedir[256];
    int n, cap;
    ETask *t;
} EPrefs;

enum { R_CMAX, R_CMIN, R_DMAX, R_DMIN };
static const char *const rkw[4] = { "CATCHMAX", "CATCHMIN", "DYNAMICMAX", "DYNAMICMIN" };
static const char *const typekw[4] = { "TASK", "CHILDTASKS", "TASK+CHILDTASKS", "IGNORE" };
/* SCHEDULER words and their values (0x776 table, 0x796 values): SIMPLE = FEEDBACK */
static const char *const schedkw[8] = { "NONE", "STANDARD", "SIMPLE", "MARKET", "REMEMBER", "QUEUES", "SUPER", "FEEDBACK" };
static const short schedval[8] = { 0, 1, 6, 2, 3, 4, 5, 6 };
static const char *const schedname[7] = { "NONE", "STANDARD", "MARKET", "REMEMBER", "QUEUES", "SUPER", "FEEDBACK" };
static const char *const timerkw[3] = { "CIA-A", "CIA-B", "DEVICE" };

/* the texts of messages: the catalog when there is a GUI, else the English ones */
static const char *tr_def(long id, const char *def) { (void)id; return def; }
static const char *(*ex_tr)(long id, const char *def) = tr_def;

typedef void (*ExErr)(void *ctx, const char *msg);

static void ex_free(EPrefs *e) { free(e->t); e->t = NULL; e->n = e->cap = 0; }

/* Reset To Defaults (0x5b96); TIMER DEVICE when AttnFlags has 68020, 68030 or 68040, else CIA-A. The BASEDIR
 * ("install directory (please don't delete this)") is not touched: it stays through Reset and Open */
void ex_defaults(EPrefs *e, int cpu020)
{
    int hb = e->hasbase;
    char bd[sizeof e->basedir];
    memcpy(bd, e->basedir, sizeof bd);
    ex_free(e);
    memset(e, 0, sizeof *e);
    e->hasbase = hb;
    memcpy(e->basedir, bd, sizeof bd);
    e->rng[R_CMAX] = 1; e->rng[R_CMIN] = -105; e->rng[R_DMAX] = -50; e->rng[R_DMIN] = -70;
    e->fixwb = 1;
    e->sched = 1;
    e->timer = cpu020 ? 2 : 0;
}

static ETask *ex_add(EPrefs *e)
{
    if (e->n == e->cap) {
        ETask *t = realloc(e->t, (size_t)(e->cap = e->cap ? e->cap * 2 : 16) * sizeof *t);
        if (!t) return NULL;
        e->t = t;
    }
    memset(&e->t[e->n], 0, sizeof e->t[0]);
    return &e->t[e->n++];
}

/* ---- reader (0x5f40) -------------------------------------------------------------------------------------- */

static int sp(int c) { return c == ' ' || (c >= 9 && c <= 13); }
static int up(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static const char *skip(const char *s) { while (*s && sp((u8)*s)) s++; return s; }
static int dig(int c) { return c >= '0' && c <= '9'; }

/* 0x6e08: the line starts with the word, case ignored (a prefix: "LEDX" is LED) */
static int pfx(const char *s, const char *kw)
{
    for (; *kw; s++, kw++) if (up((u8)*s) != up((u8)*kw)) return 0;
    return 1;
}

static long ex_atol(const char *s)       /* 0x94b0: spaces, a sign, digits */
{
    long v = 0;
    int neg = 0;
    s = skip(s);
    if (*s == '+' || *s == '-') neg = *s++ == '-';
    while (dig((u8)*s)) v = v * 10 + (*s++ - '0');
    return neg ? -v : v;
}

typedef struct { ExErr err; void *ctx; } ExRd;

static void say(ExRd *r, long id, const char *def, ...)
{
    char m[400];
    va_list a;
    if (!r->err) return;
    va_start(a, def);
    vsnprintf(m, sizeof m, ex_tr(id, def), a);
    va_end(a);
    r->err(r->ctx, m);
}

#define EPF "Error in preferences file:\n"

/* 0x634a: a name, maybe quoted, cut at 31 characters; NULL after an error (told) */
static const char *rd_name(ExRd *r, const char *s, long line, char *out)
{
    const char *a;
    int q = 0, n;
    while (*s && sp((u8)*s)) s++;
    if (*s == '"') { s++; q = 1; }
    a = s;
    while (*s && (q ? *s != '"' : !sp((u8)*s))) s++;
    if (q && *s != '"') { say(r, 308, EPF "Quotation mark missing from line %ld.", line); return NULL; }
    if (!(n = (int)(s - a))) { say(r, 301, EPF "No name given on line %ld.", line); return NULL; }
    if (n > EX_NAMELEN) n = EX_NAMELEN;
    memcpy(out, a, (size_t)n);
    out[n] = 0;
    return *s == '"' ? s + 1 : s;
}

/* 0x6ab2: TASK, CHILDTASKS, TASK+CHILDTASKS, IGNORE lines; 0 = not this keyword */
static int rd_task(ExRd *r, EPrefs *e, const char *s, int type, long line)
{
    ETask t;
    const char *p;
    memset(&t, 0, sizeof t);
    if (!pfx(s, typekw[type])) return 0;
    if (!(p = rd_name(r, s + strlen(typekw[type]), line, t.name))) return 1;
    t.type = (u8)type;
    t.mode = 2;
    if (type != 3) {
        p = skip(p);
        if (pfx(p, "SCHEDULE")) { t.f13 |= 0x08; p += 8; }
        else if (pfx(p, "NOSCHEDULE")) { t.f13 |= 0x10; p += 10; }
        else if (pfx(p, "RELATIVE")) { t.f12 |= 0x20; p += 8; }
        else { say(r, 302, EPF "Must specify %s, %s or %s on line %ld.", "SCHEDULE", "NOSCHEDULE", "RELATIVE", line); return 1; }
        p = skip(p);
        if (!*p) t.mode = 0;
        else if (t.f13 & 0x10) {
            if (pfx(p, "BELOW")) t.mode = 1;
            else if (pfx(p, "ABOVE")) t.mode = 2;
            else if (dig((u8)p[0]) || ((p[0] == '-' || p[0] == '+') && dig((u8)p[1]))) {   /* bug 10 */
                long v = ex_atol(p);
                if (v < -128 || v > 127) { say(r, 303, EPF "Priority must be between -128 and +127 on line %ld.", line); return 1; }
                t.mode = 3; t.f13 |= 0x20; t.val = (signed char)v;
            } else {
                say(r, 305, EPF "Syntax error on line %ld.\nPlease specify priority, %s, %s or nothing.", line, "BELOW", "ABOVE");
                return 1;
            }
        } else if (t.f13 & 0x08) {
            if (dig((u8)p[0]) || ((p[0] == '-' || p[0] == '+') && dig((u8)p[1]))) {
                long v = ex_atol(p);
                if (v < -20 || v > 20) {
                    say(r, 304, EPF "Nice-value must be between %ld and %ld on line %ld.", -20L, 20L, line);
                    return 1;
                }
                t.f12 |= 0x08; t.val = (signed char)v;
            } else {
                say(r, 306, EPF "Syntax error on line %ld.\nPlease specify nice-value or nothing.", line);
                return 1;
            }
        } else {
            say(r, 2314, EPF "Syntax error on line %ld.\nAdditional options with %s-keyword are not allowed.", line, "RELATIVE");
            return 1;
        }
    }
    {
        ETask *n = ex_add(e);
        if (n) *n = t;
    }
    return 1;
}

/* the value after the keyword: after the first space or tab (bug 9: none = an empty value) */
static const char *rd_value(const char *s)
{
    const char *a = s;
    while (*a && *a != ' ' && *a != '\t') a++;
    return skip(a);
}

/* the file into e, on top of what e holds (the editor resets first: ex_defaults); errors told one by one */
void ex_parse(EPrefs *e, const u8 *b, u32 len, ExErr err, void *ctx)
{
    ExRd r;
    u32 o = 0;
    long line = 0;
    int i, bad = 0;
    char buf[256];
    r.err = err; r.ctx = ctx;
    while (o < len) {                    /* fgets(buf, 256): at most 255 characters a line */
        int n = 0;
        const char *s;
        char *nl;
        while (o < len && n < 255) { buf[n++] = (char)b[o]; if (b[o++] == '\n') break; }
        buf[n] = 0;
        line++;
        s = skip(buf);
        if (!*s || *s == '#' || *s == '\n') continue;
        if ((nl = strchr(buf, '\n')) != NULL) *nl = 0;
        for (i = 0; i < 4; i++)          /* 0x6a4a */
            if (pfx(s, rkw[i])) {
                long v = ex_atol(s + strlen(rkw[i]));
                if (v < -125 || v > 125) say(&r, 300, EPF "%s must be between %ld and %ld.", rkw[i], -125L, 125L);
                else e->rng[i] = (signed char)v;
                break;
            }
        if (i < 4) continue;
        if (rd_task(&r, e, s, 2, line) || rd_task(&r, e, s, 0, line) || rd_task(&r, e, s, 1, line) ||
            rd_task(&r, e, s, 3, line))
            continue;
        if (pfx(s, "BASEDIR")) {         /* bug 9: no name = no BASEDIR read */
            char nm[EX_NAMELEN + 1];
            if (rd_name(&r, s + 7, line, nm)) {
                size_t l = strlen(nm);
                if (l && nm[l - 1] == '/') nm[l - 1] = 0;
                strcpy(e->basedir, nm);
                e->hasbase = 1;
            }
            continue;
        }
        if (pfx(s, "NOFOCUS")) { e->nofocus = 1; continue; }
        if (pfx(s, "SCHEDWB")) { e->schedwb = 1; continue; }
        if (pfx(s, "DONTFIXOPENWB")) { e->fixwb = 0; continue; }
        if (pfx(s, "LED")) { e->led = 1; continue; }
        if (pfx(s, "SCHEDULER")) {
            const char *v = rd_value(s);
            for (i = 0; i < 8 && !pfx(v, schedkw[i]); i++) ;
            if (i < 8) e->sched = schedval[i];
            else say(&r, 309, EPF "Unknown scheduler: %s.", v);       /* bug 8: the value stays */
            continue;
        }
        if (pfx(s, "TIMER")) {
            const char *v = rd_value(s);
            for (i = 0; i < 3 && !pfx(v, timerkw[i]); i++) ;
            if (i < 3) e->timer = (short)i;
            else say(&r, 2224, EPF "Unknown timer: %s.", v);           /* bug 7 */
            continue;
        }
        say(&r, 307, EPF "Syntax error on line %ld:\n\"%s\".", line, buf);   /* bug 7 */
    }
    /* the ranges checked (0x6234); any fault: the four default ranges */
#define EP "Error in preferences:\n"
    if (e->rng[R_CMAX] < e->rng[R_CMIN]) { say(&r, 201, EP "%s must be greater than %s.", rkw[0], rkw[1]); bad = 1; }
    if (e->rng[R_DMAX] < e->rng[R_DMIN]) { say(&r, 201, EP "%s must be greater than %s.", rkw[2], rkw[3]); bad = 1; }
    if (e->rng[R_DMAX] - e->rng[R_DMIN] < 2) { say(&r, 200, EP "Dynamic range must be at least %ld units in size.", 2L); bad = 1; }
    if (e->rng[R_CMAX] < e->rng[R_DMAX]) { say(&r, 202, EP "%s must be greater or equal than %s.", rkw[0], rkw[2]); bad = 1; }
    if (e->rng[R_CMIN] > e->rng[R_DMIN]) { say(&r, 203, EP "%s must be less or equal than %s.", rkw[1], rkw[3]); bad = 1; }
    if (bad) { e->rng[R_CMAX] = 1; e->rng[R_CMIN] = -105; e->rng[R_DMAX] = -50; e->rng[R_DMIN] = -70; }
}

/* ---- writer (0x6510); the BASEDIR given as the editor resolved it ------------------------------------------ */

static int cat(char *b, int o, int cap, const char *fmt, ...)
{
    va_list a;
    int n;
    va_start(a, fmt);
    n = vsnprintf(b + o, (size_t)(cap - o), fmt, a);
    va_end(a);
    return n < 0 ? o : (o + n < cap ? o + n : cap - 1);
}

u8 *ex_build(const EPrefs *e, u32 *len)
{
    int cap = 1024 + (int)strlen(e->basedir) + e->n * 96, o = 0, i;
    char *b = malloc((size_t)cap);
    if (!b) return NULL;
    b[0] = 0;
    if (e->hasbase && e->basedir[0])
        o = cat(b, o, cap, "#### install directory (please don't delete this) ####\n%s\t\t\"%s\"\n\n", "BASEDIR", e->basedir);
    o = cat(b, o, cap, "#### catch- and dynamic ranges ####\n");
    for (i = 0; i < 4; i++) o = cat(b, o, cap, "%s\t%d\n", rkw[i], e->rng[i]);
    o = cat(b, o, cap, "\n#### options ####\n");
    o = cat(b, o, cap, e->nofocus ? "%s\n" : "#%s\n", "NOFOCUS");
    o = cat(b, o, cap, e->schedwb ? "%s\n" : "#%s\n", "SCHEDWB");
    o = cat(b, o, cap, e->fixwb ? "#%s\n" : "%s\n", "DONTFIXOPENWB");
    o = cat(b, o, cap, e->led ? "%s\n" : "#%s\n", "LED");
    o = cat(b, o, cap, "%s\t", "SCHEDULER");
    if (e->sched >= 0 && e->sched < 7) o = cat(b, o, cap, "%s\n", schedname[e->sched]);
    o = cat(b, o, cap, "%s\t\t", "TIMER");
    if (e->timer >= 0 && e->timer < 3) o = cat(b, o, cap, "%s\n", timerkw[e->timer]);
    if (e->n) o = cat(b, o, cap, "\n#### tasks ####\n");
    for (i = 0; i < e->n; i++) {
        const ETask *t = &e->t[i];
        char f[36], arg[20];
        const char *kw;
        int q = strpbrk(t->name, " \t") != NULL, k = 0, l = (int)strlen(t->name);
        memset(f, ' ', 34);              /* the name in 34 columns, quoted when it has a space (bug 12) */
        f[34] = 0;
        if (q) f[k++] = '"';
        memcpy(f + k, t->name, (size_t)l);
        k += l;
        if (q) f[k] = '"';
        arg[0] = 0;
        if (t->f13 & 0x10) {
            kw = "NOSCHEDULE";
            if (t->mode == 1) strcpy(arg, "BELOW");
            else if (t->mode == 2) strcpy(arg, "ABOVE");
            else if (t->mode == 3) snprintf(arg, sizeof arg, "%d", t->val);
        } else if (t->f13 & 0x08) {
            kw = "SCHEDULE";
            if (t->f12 & 0x08) snprintf(arg, sizeof arg, "%d", t->val);
        } else kw = "RELATIVE";
        switch (t->type) {
        case 0: o = cat(b, o, cap, "%s\t\t%s%s\t%s\n", typekw[0], f, kw, arg); break;
        case 1: case 2: o = cat(b, o, cap, "%s\t%s%s\t%s\n", typekw[t->type], f, kw, arg); break;
        case 3: o = cat(b, o, cap, "%s\t\t%s\n", typekw[3], f); break;
        }
    }
    *len = (u32)o;
    return (u8 *)b;
}

#ifdef AP_NO_GUI
/* host tests: the file read and written again; the defaults written (68020+) */
static void cnt(void *ctx, const char *m) { (void)m; (*(int *)ctx)++; }
u8 *ex_rebuild(const u8 *b, u32 len, u32 *olen, int *tasks, int *errs)
{
    EPrefs e;
    u8 *o;
    memset(&e, 0, sizeof e);
    ex_defaults(&e, 1);
    *errs = 0;
    ex_parse(&e, b, len, cnt, errs);
    *tasks = e.n;
    o = ex_build(&e, olen);
    ex_free(&e);
    return o;
}
u8 *ex_default_file(u32 *olen)
{
    EPrefs e;
    u8 *o;
    memset(&e, 0, sizeof e);
    ex_defaults(&e, 1);
    o = ex_build(&e, olen);
    ex_free(&e);
    return o;
}
#endif

#ifndef AP_NO_GUI
#define CATALOG "Executive.catalog"
#define TITLE "ExecutivePrefs 2.10"
#define WANDN 38                         /* hunk 1: 38 entries of 26 bytes (0x35a6) */

static const char *tr_cat(long id, const char *def) { return TR(id, def); }

static void ex_del(EPrefs *e, int i)
{
    if (i < 0 || i >= e->n) return;
    memmove(&e->t[i], &e->t[i + 1], (size_t)(e->n - i - 1) * sizeof e->t[0]);
    e->n--;
}

static EPrefs *ep;
static u8 *snap;
static u32 snaplen;
static char savepath[256], startpath[256];
static int built, keyed, editing, wanding, cur_idx = -1, cur_new, gr_shown;
static ETask cur;
static Object *lst, *c_opt[4], *cy_timer, *s_rng[4], *sl_rng[4], *graph, *radio_s;
static Object *ew, *s_name, *pop, *poplist, *b_wand, *ft, *cy_type, *cy_act, *c_nice, *sl_nice, *cy_prio, *s_prio;
static Object *mw, *mw_list;
static struct MUI_CustomClass *gr_mcc;
static signed char gv[4];                /* the graph: CATCHMIN, CATCHMAX, DYNAMICMIN, DYNAMICMAX (0x80001100..03) */

/* ---- the Magic Wand: the editor's table, copied from ExecutivePrefs 2.10 (SYS:Prefs/Executive, DATA hunk 1,
 *      38 entries of 26 bytes at 0..988). In the file each entry holds pointers into hunk 0: names +0 and +4, a
 *      header's catalog string +8 (its number in the 2 bytes before the text), a title +12, a scan pattern +16;
 *      then the 6 setting bytes +20..+25 (the node's +12..+16). Here the strings themselves. ------------------ */

typedef struct {
    const char *n0, *n4;                 /* the task name given to the entry; another name it may already have */
    long tid;                            /* a header: its catalog number (title = its built-in text) */
    const char *title;                   /* the list line */
    const char *scan;                    /* the pattern Scan looks for (NULL: n0) */
    u8 set[6];                           /* f12, f13, type, mode, val, 0 */
} Wand;

static const Wand wand[WANDN] = {
    { NULL, NULL, 2325, "\33b----- MISCELLANEOUS -----", NULL, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { "*Brilliance*", "Brilliance*", 0, "Brilliance", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "DMusic", NULL, 0, "Deluxe Music", NULL, { 0x00, 0x10, 0x02, 0x02, 0x00, 0x00 } },
    { "dopus_*", NULL, 0, "DirectoryOpus", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "printer.device", NULL, 0, "FinalWriter", "FinalWriter", { 0x00, 0x10, 0x00, 0x01, 0x00, 0x00 } },
    { "JAM*", NULL, 0, "JamMail", "JAMMAIL*", { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "MagiC64", NULL, 0, "MagiC64", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "BackGround_Process", NULL, 0, "MagicMenu (CLI)", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "MagicMenu", NULL, 0, "MagicMenu (Workbench)", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "MCX", NULL, 0, "MagicCX", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "MCP*", "MCP", 0, "MCP", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "MultiCX", NULL, 0, "MultiCX", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "ShapeShifter", NULL, 0, "ShapeShifter", NULL, { 0x00, 0x10, 0x01, 0x02, 0x00, 0x00 } },
    { "ToolManager Handler", NULL, 0, "ToolManager", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "ToolsDaemon", NULL, 0, "ToolsDaemon", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "WBStart*Handler", "WBStart-Handler", 0, "WBStart Handler", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "XiPaint*", NULL, 0, "XiPaint", NULL, { 0x20, 0x00, 0x01, 0x00, 0x00, 0x00 } },
    { NULL, NULL, 2324, "\33b----- COMMUNICATION PROGRAMS -----", NULL, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { "??????????", NULL, 624, "Communication program", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "DreamTerm", NULL, 0, "DreamTerm", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "NComm*", NULL, 0, "NComm", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "term*", NULL, 0, "term (Olaf Barthel)", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "term*", NULL, 0, "Terminus", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "Termite*", NULL, 0, "Termite", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "TrapDoor", NULL, 0, "TrapDoor", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "VLT*", NULL, 0, "VLT/VLTjr", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { "X-Comm*", NULL, 0, "X-Comm", NULL, { 0x00, 0x10, 0x00, 0x02, 0x00, 0x00 } },
    { NULL, NULL, 2323, "\33b----- SCREEN BLANKERS -----", NULL, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { "ASwarm", NULL, 0, "ASwarm", NULL, { 0x00, 0x10, 0x01, 0x01, 0x00, 0x00 } },
    { "BB.Module", NULL, 0, "BlitzBlank", "BlitzBlank", { 0x08, 0x08, 0x00, 0x00, 0x14, 0x00 } },
    { "BServer", NULL, 0, "BServer", NULL, { 0x08, 0x08, 0x01, 0x00, 0x14, 0x00 } },
    { "DesktopMAGIC", NULL, 0, "DesktopMAGIC", NULL, { 0x08, 0x08, 0x00, 0x00, 0x14, 0x00 } },
    { "FracBlank Blanker Task", NULL, 0, "FracBlank (Olaf Barthel)", NULL, { 0x00, 0x10, 0x00, 0x01, 0x00, 0x00 } },
    { "Garshneblanker", NULL, 0, "Garshneblanker", NULL, { 0x08, 0x08, 0x01, 0x00, 0x14, 0x00 } },
    { "GarshnePing", NULL, 0, "Garshneblanker (GarshnePing)", NULL, { 0x00, 0x10, 0x00, 0x03, 0x80, 0x00 } },
    { "MultiCX Blanker", NULL, 0, "MultiCX Blanker", NULL, { 0x08, 0x08, 0x00, 0x00, 0x14, 0x00 } },
    { "SuperDark", NULL, 0, "SuperDark", NULL, { 0x00, 0x10, 0x01, 0x01, 0x00, 0x00 } },
    { "SwazBlanker", NULL, 0, "SwazBlanker", NULL, { 0x08, 0x08, 0x01, 0x00, 0x14, 0x00 } },
};

static const char *wand_title(int i) { return wand[i].tid ? TR(wand[i].tid, wand[i].title) : wand[i].title; }

/* ---- the help texts of the edit window and the notes (the editor's catalog numbers): UniPrefs' own words ---- */

#define H_IGNORE  TR(625, "The task is left out completely: no CPU time is counted for it. Only a handful of tasks " \
                          "that break the programming rules and standards need this; you will most likely never use it.")
#define H_RELONLY TR(2316, "RELATIVE only works together with CHILDTASKS.")
#define H_TASK    TR(626, "Task")
#define H_CHILD   TR(627, "Tasks launched by this task")
#define H_BOTH    TR(2280, "This task and tasks launched by this task")
#define H_DYN     TR(628, "will get dynamic priority.")
#define H_NICE    TR(2307, "Its nice-value is set to the value of the slider.")
#define H_INHERIT TR(2308, "It takes over the nice-value of its parent task.")
#define H_NODYN   TR(629, "won't get dynamic priority.")
#define H_LEAVE   TR(630, "Its priority is not changed.")
#define H_BELOW   TR(631, "Its priority stays under the dynamic range, which suits tasks that use a lot of CPU time.")
#define H_ABOVE   TR(632, "Its priority stays over the dynamic range.")
#define H_FIXED   TR(633, "Its priority stays at the value given.")
#define H_REL     TR(2315, "will get a priority relative to this task while this task is scheduled.")
#define N_IGNORE  TR(2311, "Use the NOSCHEDULE type rather than IGNORE: IGNORE\nis meant for a very few special cases.")
#define N_WAND    TR(623, "Choose an entry: its settings are\nset for that program. Change the\ntask name afterwards when it\nneeds to be different.")

static int cpu020(void) { return (SysBase->AttnFlags & (AFF_68020 | AFF_68030 | AFF_68040)) != 0; }

static void tell(const char *m)
{
    MUI_Request(app, win, 0, (STRPTR)TITLE, (STRPTR)TR(2218, "*_Continue"), (STRPTR)"%s", (ULONG)m);
}
/* the errors of the file read at start-up: told once the page shows (after) */
static char *later;
static u32 laterlen;
static void parse_err(void *ctx, const char *m)
{
    char *n;
    size_t l = strlen(m) + 1;
    if (!ctx) { tell(m); return; }
    if ((n = realloc(later, laterlen + l)) != NULL) { memcpy(n + laterlen, m, l); later = n; laterlen += (u32)l; }
}

/* 0x6448: the file read, or "Can't open file" and nothing changed */
static int load(const char *path)
{
    u8 *b = NULL;
    u32 len = 0;
    char m[300];
    if (!io_load(path, &b, &len)) {
        snprintf(m, sizeof m, TR(912, "Can't open file `%s'."), path);
        tell(m);
        return 0;
    }
    ex_defaults(ep, cpu020());
    ex_parse(ep, b, len, parse_err, NULL);
    free(b);
    return 1;
}

/* 0x6e2a: the first Executive.prefs of the editor's drawer (its CD and PROGDIR:), ENV:, S: */
static void find_file(void)
{
    static const char *const dirs[3] = { "SYS:Prefs/", "ENV:", "S:" };
    int i;
    for (i = 0; i < 3; i++) {
        snprintf(startpath, sizeof startpath, "%sExecutive.prefs", dirs[i]);
        if (io_exists(startpath)) return;
    }
    strcpy(startpath, "SYS:Prefs/Executive.prefs");
}

/* 0x7484: Executive.key in $KEYPATH, the drawer (CD, PROGDIR:), ENV:, S: - else None and Standard only */
static int find_key(void)
{
    char p[260];
    LONG n = GetVar((STRPTR)"KEYPATH", (STRPTR)p, 256 - 13, GVF_GLOBAL_ONLY);
    static const char *const dirs[3] = { "SYS:Prefs/", "ENV:", "S:" };
    BPTR l;
    int i;
    if (n > 0) {
        if (p[n - 1] != '/' && p[n - 1] != ':') strcat(p, "/");
        strcat(p, "Executive.key");
        if ((l = Lock((STRPTR)p, ACCESS_READ)) != 0) { UnLock(l); return 1; }
    }
    for (i = 0; i < 3; i++) {
        snprintf(p, sizeof p, "%sExecutive.key", dirs[i]);
        if ((l = Lock((STRPTR)p, ACCESS_READ)) != 0) { UnLock(l); return 1; }
    }
    return 0;
}

static void remember(void)
{
    free(snap);
    snap = ex_build(ep, &snaplen);
}

/* ---- the range graph (dispatcher 0x5486: AskMinMax 0x4c52, Show 0x4c98, Draw 0x4e18) ------------------------ */

static LONG gx(LONG left, LONG w, int v) { return left + (LONG)(v + 128) * w / 255; }

static ULONG gr_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                         register Msg msg __asm("a1"))
{
    switch (msg->MethodID) {
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        DoSuperMethodA(cl, obj, msg);
        m->MinMaxInfo->MinWidth += 50; m->MinMaxInfo->DefWidth += 150; m->MinMaxInfo->MaxWidth += 2048;
        m->MinMaxInfo->MinHeight += 15; m->MinMaxInfo->DefHeight += 50; m->MinMaxInfo->MaxHeight += 2048;
        return 0;
    }
    case MUIM_Show: gr_shown = 1; break;
    case MUIM_Hide: gr_shown = 0; break;
    case MUIM_Draw: {
        struct RastPort *rp;
        UWORD *pens;
        LONG l, t, w, h, mid, v;
        DoSuperMethodA(cl, obj, msg);
        if (!(((struct MUIP_Draw *)msg)->flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE))) return 0;
        rp = _rp(obj);
        pens = _dri(obj)->dri_Pens;
        l = _mleft(obj); t = _mtop(obj); w = _mwidth(obj) - 1; h = _mheight(obj) - 1;
        mid = t + h / 2;
        SetAPen(rp, pens[BACKGROUNDPEN]);
        RectFill(rp, l, t, l + w, t + h);
        SetAPen(rp, pens[FILLPEN]);      /* catch range above, dynamic range below */
        if (mid - 1 >= t) RectFill(rp, gx(l, w, gv[0]), t, gx(l, w, gv[1]), mid - 1);
        if (t + h >= mid + 1) RectFill(rp, gx(l, w, gv[2]), mid + 1, gx(l, w, gv[3]), t + h);
        SetAPen(rp, pens[TEXTPEN]);      /* priorities -120..120, every 10; 50s longer, 0 the whole height */
        for (v = -120; v <= 120; v += 10) {
            LONG x = gx(l, w, (int)v), d = (v == -100 || v == -50 || v == 50 || v == 100) ? h * 20 / 100 : h * 10 / 100;
            if (v == 0) { Move(rp, x, t); Draw(rp, x, t + h); }
            else { Move(rp, x, t + h / 2 - d); Draw(rp, x, t + h / 2 + d); }
        }
        return 0;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

static void graph_set(void)
{
    gv[0] = ep->rng[R_CMIN]; gv[1] = ep->rng[R_CMAX]; gv[2] = ep->rng[R_DMIN]; gv[3] = ep->rng[R_DMAX];
    if (graph && gr_shown) MUI_Redraw(graph, MADF_DRAWOBJECT);
}

/* ---- the task list (display hook 0x55a0) ----------------------------------------------------------------- */

static char numbuf[2][8];
HOOK(disp_func)
{
    char **col = (char **)o;
    LONG i = (LONG)args - 1;
    ETask *t;
    (void)h;
    if ((LONG)args == 0 || !ep || i >= ep->n) {   /* the titles */
        col[0] = (char *)TR(605, "\0338TYPE"); col[1] = (char *)TR(606, "\0338NAME"); col[2] = (char *)TR(607, "\0338ACTION");
        col[3] = (char *)TR(608, "\0338PRIORITY"); col[4] = (char *)TR(609, "\0338NICE");
        return 0;
    }
    t = &ep->t[i];
    col[0] = (char *)(t->type < 4 ? typekw[t->type] : "");
    col[1] = t->name;
    col[2] = col[3] = col[4] = (char *)"";
    if (t->type == 3) return 0;
    if (t->f13 & 0x08) {
        col[2] = (char *)"SCHEDULE";
        if (t->f12 & 0x08) { snprintf(numbuf[0], 8, "%d", t->val); col[4] = numbuf[0]; }
    } else if (t->f13 & 0x10) {
        col[2] = (char *)"NOSCHEDULE";
        if (t->mode == 1) col[3] = (char *)"BELOW";
        else if (t->mode == 2) col[3] = (char *)"ABOVE";
        else if (t->mode == 3) { snprintf(numbuf[1], 8, "%d", t->val); col[3] = numbuf[1]; }
    } else col[2] = (char *)"RELATIVE";
    return 0;
}
HOOKDEF(disp_hook, disp_func);

static void fill(int active)
{
    int i;
    set(lst, MUIA_List_Quiet, TRUE);
    DoMethod(lst, MUIM_List_Clear);
    for (i = 0; i < ep->n; i++) DoMethod(lst, MUIM_List_InsertSingle, (ULONG)(i + 1), MUIV_List_Insert_Bottom);
    set(lst, MUIA_List_Quiet, FALSE);
    if (active >= 0 && active < ep->n) set(lst, MUIA_List_Active, active);
}

static int active(void)
{
    LONG a = MUIV_List_Active_Off;
    get(lst, MUIA_List_Active, &a);
    return a >= 0 && a < ep->n ? (int)a : -1;
}

/* 0x5bfa: every gadget from ep */
static void show(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        nnset(sl_rng[i], MUIA_Numeric_Value, ep->rng[i]);
        nnset(s_rng[i], MUIA_String_Integer, ep->rng[i]);
    }
    nnset(c_opt[0], MUIA_Selected, ep->nofocus != 0);
    nnset(c_opt[1], MUIA_Selected, ep->schedwb != 0);
    nnset(c_opt[2], MUIA_Selected, ep->fixwb == 0);
    nnset(c_opt[3], MUIA_Selected, ep->led != 0);
    nnset(cy_timer, MUIA_Cycle_Active, ep->timer);
    if (ep->sched >= 0 && ep->sched < 7) nnset(radio_s, MUIA_Radio_Active, ep->sched);
    graph_set();
    fill(-1);
}

/* ---- the edit window (0x56e4 shows the entry being edited) ---------------------------------------------- */

static char ftbuf[1024];
static void show_edit(void)
{
    ETask *t = &cur;
    int ign = t->type == 3, sch = (t->f13 & 0x08) != 0, nos = !sch && (t->f13 & 0x10);
    nnset(cy_type, MUIA_Cycle_Active, t->type);
    set(cy_act, MUIA_Disabled, ign);
    if (!ign) nnset(cy_act, MUIA_Cycle_Active, sch ? 0 : nos ? 1 : 2);
    set(cy_prio, MUIA_Disabled, ign || !nos);
    set(c_nice, MUIA_Disabled, ign || !sch);
    set(sl_nice, MUIA_Disabled, ign || !sch || !(t->f12 & 0x08));
    if (sch) { nnset(c_nice, MUIA_Selected, (t->f12 & 0x08) != 0); nnset(sl_nice, MUIA_Numeric_Value, t->val); }
    if (nos) {
        nnset(cy_prio, MUIA_Cycle_Active, t->mode < 4 ? t->mode : 0);
        if (t->mode == 3) nnset(s_prio, MUIA_String_Integer, t->val);
    }
    set(s_prio, MUIA_Disabled, ign || !nos || t->mode != 3);   /* bug 6: also ghosted for RELATIVE */
    /* the help text (0x5a46) */
    if (ign) snprintf(ftbuf, sizeof ftbuf, "%s", H_IGNORE);
    else if (!sch && !nos && t->type != 1) snprintf(ftbuf, sizeof ftbuf, "%s", H_RELONLY);
    else {
        const char *who[3], *prio[4], *what, *how;
        who[0] = H_TASK; who[1] = H_CHILD; who[2] = H_BOTH;
        prio[0] = H_LEAVE; prio[1] = H_BELOW; prio[2] = H_ABOVE; prio[3] = H_FIXED;
        if (sch) { what = H_DYN; how = t->f12 & 0x08 ? H_NICE : H_INHERIT; }
        else if (nos) { what = H_NODYN; how = t->mode < 4 ? prio[t->mode] : ""; }
        else { what = H_REL; how = NULL; }
        if (how) snprintf(ftbuf, sizeof ftbuf, "%s %s %s", who[t->type < 3 ? t->type : 0], what, how);
        else snprintf(ftbuf, sizeof ftbuf, "%s %s", who[t->type < 3 ? t->type : 0], what);
    }
    set(ft, MUIA_Floattext_Text, (ULONG)ftbuf);
}

static void edit_open(int idx, int isnew)
{
    if (!ew || idx < 0 || idx >= ep->n) return;
    cur_idx = idx;
    cur_new = isnew;
    cur = ep->t[idx];
    nnset(s_name, MUIA_String_Contents, (ULONG)cur.name);
    show_edit();
    set(ew, MUIA_Window_Open, TRUE);
    editing = 1;
}

static void edit_close(int ok)
{
    if (!editing) return;
    set(ew, MUIA_Window_Open, FALSE);
    editing = 0;
    if (!ok && cur_new && cur_idx >= 0) ex_del(ep, cur_idx);     /* Cancel on a new entry (0x43f2) */
    cur_idx = -1;
    cur_new = 0;
    fill(-1);
}

/* Ok (0x4280) */
static void edit_ok(void)
{
    char *nm = NULL;
    LONG v = 0;
    if (wanding) return;
    if (cur.type == 3 &&
        !MUI_Request(app, ew, 0, (STRPTR)TITLE, (STRPTR)TR(2305, "*_Continue|_Cancel"), (STRPTR)"%s", (ULONG)N_IGNORE))
        return;
    if ((cur.f12 & 0x20) && cur.type != 1 && cur.type != 3) {
        MUI_Request(app, ew, 0, (STRPTR)TITLE, (STRPTR)TR(2211, "_Cancel"), (STRPTR)"%s",
                    (ULONG)TR(2316, "RELATIVE only works together with CHILDTASKS."));
        return;
    }
    get(s_name, MUIA_String_Contents, &nm);
    if (!nm || !*nm) { DisplayBeep(NULL); set(ew, MUIA_Window_ActiveObject, (ULONG)s_name); return; }   /* bug 4 */
    snprintf(cur.name, sizeof cur.name, "%s", nm);
    if (cur.f13 & 0x08) get(sl_nice, MUIA_Numeric_Value, &v);
    else get(s_prio, MUIA_String_Integer, &v);
    if (v < -128) v = -128;              /* bug 5 */
    if (v > 127) v = 127;
    cur.val = (signed char)v;
    if (cur_idx >= 0 && cur_idx < ep->n) ep->t[cur_idx] = cur;
    {
        int a = cur_idx;
        cur_new = 0;
        edit_close(1);
        set(lst, MUIA_List_Active, a);
    }
}

/* ---- the Magic Wand (hunk 1 table, entries of 26 bytes: names +0 +4, title +8 (catalog) / +12, scan +16,
 *      settings +20..+25 = the node's +12..+16) ------------------------------------------------------------ */

static void wand_close(void)
{
    if (!wanding) return;
    set(mw, MUIA_Window_Open, FALSE);
    wanding = 0;
}

static void wand_take(void)              /* 0x45de */
{
    LONG a = -1;
    get(mw_list, MUIA_List_Active, &a);
    if (a >= 0 && a < WANDN && wand[a].n0) {
        const u8 *s = wand[a].set;
        nnset(s_name, MUIA_String_Contents, (ULONG)wand[a].n0);
        cur.f12 = s[0]; cur.f13 = s[1]; cur.type = s[2]; cur.mode = s[3]; cur.val = (signed char)s[4];
        show_edit();
    }
    wand_close();
}

/* 0x707c: '*' only, the task name's A-Z lowered, the pattern lower case (0x875c); at most 10 stars */
static int wmatch(const char *s, const char *p)
{
    const char *ss[10], *sp_[10];
    int d = 0;
    for (;;) {
        int c = (u8)*s, pc = (u8)*p;
        if (!c && !pc) return 1;
        if (pc == '*') {
            if (d == 10) return 0;
            ss[d] = s; sp_[d] = p; d++; p++;
            continue;
        }
        if (c >= 'A' && c <= 'Z') c += 32;
        if (c == pc) { s++; p++; continue; }
        while (d > 0 && !*ss[d - 1]) d--;
        if (!d) return 0;
        s = ++ss[d - 1];
        p = sp_[d - 1] + 1;
    }
}

/* 0x6f24: the wand entry into the list: an entry named as its +0 or +4 takes its name and settings, else new */
static void wand_add(int w)
{
    const char *n0 = wand[w].n0, *n4 = wand[w].n4;
    const u8 *s = wand[w].set;
    ETask *t = NULL;
    int i;
    for (i = 0; i < ep->n && !t; i++)
        if (!Stricmp((STRPTR)n0, (STRPTR)ep->t[i].name) || (n4 && !Stricmp((STRPTR)n4, (STRPTR)ep->t[i].name))) t = &ep->t[i];
    if (!t && !(t = ex_add(ep))) return;
    snprintf(t->name, sizeof t->name, "%s", n0);
    t->f12 = s[0]; t->f13 = s[1]; t->type = s[2]; t->mode = s[3]; t->val = (signed char)s[4];
}

/* the names of the ready and waiting tasks (Disable, 0x6dbe), and this one when self */
static int task_names(char ***out, int self)
{
    struct List *ls[2];
    struct Node *nd;
    char **v;
    int n = 0, k, cap = 0;
    ls[0] = &SysBase->TaskReady; ls[1] = &SysBase->TaskWait;
    Disable();
    for (k = 0; k < 2; k++) for (nd = ls[k]->lh_Head; nd->ln_Succ; nd = nd->ln_Succ) cap++;
    Enable();
    if (!(v = calloc((size_t)cap + 40, sizeof *v))) return 0;
    Disable();                           /* names copied while the lists hold still */
    for (k = 0; k < 2; k++)
        for (nd = ls[k]->lh_Head; nd->ln_Succ && n < cap + 39; nd = nd->ln_Succ)
            if (nd->ln_Name) {
                char *c = AllocVec(strlen(nd->ln_Name) + 1, MEMF_ANY);   /* AllocVec under Disable: no Wait */
                if (c) { strcpy(c, nd->ln_Name); v[n++] = c; }
            }
    if (self) {
        struct Task *me = FindTask(NULL);
        char *c = me->tc_Node.ln_Name ? AllocVec(strlen(me->tc_Node.ln_Name) + 1, MEMF_ANY) : NULL;
        if (c) { strcpy(c, me->tc_Node.ln_Name); v[n++] = c; }
    }
    Enable();
    *out = v;
    return n;
}

static void names_free(char **v, int n) { while (n--) FreeVec(v[n]); free(v); }

static void scan(void)                   /* 0x4028 */
{
    char **v = NULL, pat[64];
    int n = task_names(&v, 0), i, w;
    for (i = 0; i < n; i++)
        for (w = 0; w < WANDN; w++) {
            const char *po = wand[w].scan ? wand[w].scan : wand[w].n0;
            char *c;
            if (!po) continue;
            snprintf(pat, sizeof pat, "%s", po);
            for (c = pat; *c; c++) if (*c >= 'A' && *c <= 'Z') *c += 32;
            if (wmatch(v[i], pat)) wand_add(w);
        }
    if (v) names_free(v, n);
    fill(-1);
}

/* the name pop-up: the running tasks, sorted (0x5d88) */
static char **popv;
static int popn;
static int cmpn(const void *a, const void *b) { return Stricmp(*(STRPTR const *)a, *(STRPTR const *)b); }
HOOK(strobj_func)
{
    int i;
    (void)h; (void)o; (void)args;
    if (popv) names_free(popv, popn);
    popv = NULL;
    popn = task_names(&popv, 1);
    if (popv) qsort(popv, (size_t)popn, sizeof *popv, cmpn);
    DoMethod(poplist, MUIM_List_Clear);
    for (i = 0; i < popn; i++) DoMethod(poplist, MUIM_List_InsertSingle, (ULONG)popv[i], MUIV_List_Insert_Bottom);
    return TRUE;
}
HOOKDEF(strobj_hook, strobj_func);
HOOK(objstr_func)                        /* 0x5ec2 */
{
    char *e = NULL;
    (void)h; (void)o;
    DoMethod(poplist, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    if (e) set((Object *)args, MUIA_String_Contents, (ULONG)e);
    return 0;
}
HOOKDEF(objstr_hook, objstr_func);

/* ---- the gadgets ------------------------------------------------------------------------------------------ */

enum { G_NEW, G_COPY, G_DEL, G_EDIT, G_SCAN, G_OK, G_CANCEL, G_TYPE, G_ACT, G_NICE, G_PRIO, G_PRIOSTR, G_WAND,
       G_WOK, G_WCANCEL, G_RSTR = 20, G_RSL = 24, G_OPT = 30, G_TIMER = 34, G_SCHED, G_RESTART };

static const char *do_write(int restart);

HOOK(gad_func)
{
    int g = (int)args[0], a, i;
    LONG v = 0;
    (void)h; (void)o;
    if (!built) return 0;
    switch (g) {
    case G_NEW:                          /* 0x3e14: "New", NOSCHEDULE ABOVE, at the bottom, edited */
        if (editing) break;
        {
            ETask *t = ex_add(ep);
            if (!t) break;
            snprintf(t->name, sizeof t->name, "%s", TR(613, "New"));
            t->f13 = 0x10; t->mode = 2;
            fill(ep->n - 1);
            edit_open(ep->n - 1, 1);
        }
        break;
    case G_COPY:                         /* 0x3ec8: a copy at the bottom (bug 2: with its type) */
        if (editing || (a = active()) < 0) break;
        { ETask c = ep->t[a], *t = ex_add(ep); if (t) *t = c; }
        fill(-1);
        break;
    case G_DEL:                          /* 0x3f78 */
        if (editing || (a = active()) < 0) break;
        if (!MUI_Request(app, win, 0, (STRPTR)TR(617, "Delete?"), (STRPTR)TR(2220, "_Yes|_No"), (STRPTR)"%s",
                         (ULONG)TR(616, "Are you sure?")))
            break;
        ex_del(ep, a);
        fill(-1);
        break;
    case G_EDIT:                         /* 0x3d50, also a double-click */
        if (!editing && (a = active()) >= 0) edit_open(a, 0);
        break;
    case G_SCAN: if (!editing) scan(); break;                    /* bug 3 */
    case G_OK: edit_ok(); break;
    case G_CANCEL: if (!wanding) edit_close(0); break;
    case G_TYPE: get(cy_type, MUIA_Cycle_Active, &v); cur.type = (u8)v; show_edit(); break;
    case G_ACT: {                        /* 0x4110: the value taken from the gadget of the new action */
        int bit;
        get(cy_act, MUIA_Cycle_Active, &v);
        if (v == 0) { bit = 0x0008; if (!(cur.f13 & 0x08)) { LONG n = 0; get(sl_nice, MUIA_Numeric_Value, &n); cur.val = (signed char)n; } }
        else if (v == 1) { bit = 0x0010; if (!(cur.f13 & 0x10)) { LONG n = 0; get(s_prio, MUIA_String_Integer, &n); cur.val = (signed char)n; } }
        else bit = 0x2000;
        cur.f12 = (u8)((cur.f12 & ~0x20) | (bit >> 8));
        cur.f13 = (u8)((cur.f13 & ~0x18) | (bit & 0xff));
        show_edit();
        break;
    }
    case G_NICE:                         /* 0x419e */
        get(c_nice, MUIA_Selected, &v);
        cur.f12 = (u8)(v ? cur.f12 | 0x08 : cur.f12 & ~0x08);
        show_edit();
        break;
    case G_PRIO: get(cy_prio, MUIA_Cycle_Active, &v); cur.mode = (u8)v; show_edit(); break;
    case G_PRIOSTR:                      /* 0x4224: -128..127 */
        get(s_prio, MUIA_String_Integer, &v);
        if (v < -128) v = -128;
        if (v > 127) v = 127;
        nnset(s_prio, MUIA_String_Integer, v);
        cur.val = (signed char)v;
        break;
    case G_WAND:                         /* 0x4594 */
        if (wanding) break;
        set(mw_list, MUIA_List_Active, MUIV_List_Active_Off);
        set(mw, MUIA_Window_Open, TRUE);
        get(mw, MUIA_Window_Open, &v);
        wanding = v != 0;
        break;
    case G_WOK: wand_take(); break;
    case G_WCANCEL: wand_close(); break;
    case G_OPT: case G_OPT + 1: case G_OPT + 2: case G_OPT + 3:   /* 0x4466.. */
        get(c_opt[g - G_OPT], MUIA_Selected, &v);
        if (g == G_OPT) ep->nofocus = v != 0;
        else if (g == G_OPT + 1) ep->schedwb = v != 0;
        else if (g == G_OPT + 2) ep->fixwb = v == 0;
        else ep->led = v != 0;
        break;
    case G_TIMER: get(cy_timer, MUIA_Cycle_Active, &v); ep->timer = (short)v; break;
    case G_SCHED: get(radio_s, MUIA_Radio_Active, &v); if (v >= 0 && v < 7) ep->sched = (short)v; break;
    case G_RESTART: {
        const char *e = do_write(1);
        if (e && *e) tell(e);
        break;
    }
    default:
        if (g >= G_RSTR && g < G_RSTR + 4) {      /* the strings (0x3aa8..): out of -125..125 = unchanged */
            i = g - G_RSTR;
            get(s_rng[i], MUIA_String_Integer, &v);
            if (v < -125 || v > 125) v = ep->rng[i];
            else switch (i) {
            case R_CMIN: if (v > ep->rng[R_DMIN]) v = ep->rng[R_DMIN]; break;
            case R_CMAX: if (v < ep->rng[R_DMAX]) v = ep->rng[R_DMAX]; break;
            case R_DMIN: if (ep->rng[R_DMAX] - v < 2) v = ep->rng[R_DMAX] - 2; if (v < ep->rng[R_CMIN]) v = ep->rng[R_CMIN]; break;
            case R_DMAX: if (v - ep->rng[R_DMIN] < 2) v = ep->rng[R_DMIN] + 2; if (v > ep->rng[R_CMAX]) v = ep->rng[R_CMAX]; break;
            }
        } else if (g >= G_RSL && g < G_RSL + 4) { /* the sliders (0x37f6..) */
            i = g - G_RSL;
            get(sl_rng[i], MUIA_Numeric_Value, &v);
            switch (i) {
            case R_CMIN: if (v > ep->rng[R_DMIN]) v = ep->rng[R_DMIN]; break;
            case R_CMAX: if (v < ep->rng[R_DMAX]) v = ep->rng[R_DMAX]; break;
            case R_DMIN: if (ep->rng[R_DMAX] - v < 2) v = ep->rng[R_DMAX] - 2; if (v < ep->rng[R_CMIN]) v = ep->rng[R_CMIN]; break;
            case R_DMAX: if (v - ep->rng[R_DMIN] < 2) v = ep->rng[R_DMIN] + 2; if (v > ep->rng[R_CMAX]) v = ep->rng[R_CMAX]; break;
            }
        } else break;
        ep->rng[i] = (signed char)v;
        nnset(sl_rng[i], MUIA_Numeric_Value, v);
        nnset(s_rng[i], MUIA_String_Integer, v);
        graph_set();
        break;
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static void watch(Object *o, ULONG attr, int g)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
}

static Object *button(const char *t, int g)
{
    Object *b = MUI_MakeObject(MUIO_Button, (ULONG)t);
    if (b) DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
    return b;
}

static Object *checkmark(int sel)        /* 0x1d5e: the editor's checkmark image */
{
    return ImageObject, ImageButtonFrame, MUIA_InputMode, MUIV_InputMode_Toggle, MUIA_Image_Spec, MUII_CheckMark,
        MUIA_Image_FreeVert, TRUE, MUIA_Selected, sel, MUIA_Background, MUII_ButtonBack, MUIA_ShowSelState, FALSE,
        MUIA_CycleChain, 1, End;
}

/* ---- writing ---------------------------------------------------------------------------------------------- */

/* 0x69be: two entries of the same name (case ignored) and type: Save or Cancel; 1 = go on */
static int dup_ok(void)
{
    int i, k;
    char m[200];
    for (i = 0; i < ep->n; i++)
        for (k = 0; k < ep->n; k++)
            if (i != k && ep->t[i].type == ep->t[k].type && !Stricmp((STRPTR)ep->t[i].name, (STRPTR)ep->t[k].name)) {
                snprintf(m, sizeof m, TR(2235, "There are two similar entries in the task-list for\n\"%s\"."), ep->t[i].name);
                return (int)MUI_Request(app, win, 0, (STRPTR)TR(619, "Save preferences"), (STRPTR)TR(2234, "Save|Cancel"),
                                        (STRPTR)"%s", (ULONG)m) != 0;
            }
    return 1;
}

/* 0x6510: a BASEDIR without Executive.guide becomes the editor's drawer */
static void fix_basedir(void)
{
    char p[300];
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR old = me->pr_WindowPtr;
    BPTR l;
    size_t n;
    if (!ep->hasbase || !ep->basedir[0]) return;
    me->pr_WindowPtr = (APTR)-1;
    n = strlen(ep->basedir);
    snprintf(p, sizeof p, "%s%sExecutive.guide", ep->basedir, ep->basedir[n - 1] == ':' || ep->basedir[n - 1] == '/' ? "" : "/");
    if ((l = Lock((STRPTR)p, ACCESS_READ)) != 0) UnLock(l);
    else if ((l = Lock((STRPTR)"SYS:Prefs", ACCESS_READ)) != 0) {
        if (NameFromLock(l, (STRPTR)p, 256)) snprintf(ep->basedir, sizeof ep->basedir, "%s", p);
        UnLock(l);
    }
    me->pr_WindowPtr = old;
}

static int write_file(const char *path)  /* 0x6486 (no overwrite question) */
{
    u8 *b;
    u32 l;
    BPTR f;
    LONG w = -1;
    char m[300];
    fix_basedir();
    if (!(b = ex_build(ep, &l))) return 0;
    if ((f = Open((STRPTR)path, MODE_NEWFILE)) != 0) { w = Write(f, b, (LONG)l); Close(f); }
    free(b);
    if (!f || w != (LONG)l) {
        snprintf(m, sizeof m, TR(912, "Can't open file `%s'."), path);
        tell(m);
        return 0;
    }
    return 1;
}

/* Save (0x48ea) and Save/Restart (0x4952) */
static const char *do_write(int restart)
{
    int i;
    if (editing) return "";              /* the editor ignores Save while an entry is edited */
    if (!dup_ok()) return "";
    if (!write_file(savepath)) return "";
    if (!Strnicmp((STRPTR)savepath, (STRPTR)"ENV:", 4) && !write_file("ENVARC:Executive.prefs")) return "";   /* bug 11 */
    remember();
    if (restart) {                       /* "Executive QUIT", the port gone (7 looks, 1 s apart), then run it */
        BPTR in = Open((STRPTR)"NIL:", MODE_OLDFILE), out = Open((STRPTR)"NIL:", MODE_NEWFILE);
        int gone = 0;
        SystemTags((STRPTR)"Executive QUIT", SYS_Input, (ULONG)in, SYS_Output, (ULONG)out, TAG_END);
        for (i = 1; i < 8; i++) {
            Forbid();
            gone = FindPort((STRPTR)"Executive_server") == NULL;
            Permit();
            if (gone) break;
            Delay(50);
        }
        if (in) Close(in);
        if (out) Close(out);
        if (gone) {
            in = Open((STRPTR)"NIL:", MODE_OLDFILE); out = Open((STRPTR)"NIL:", MODE_NEWFILE);
            SystemTags((STRPTR)"run <NIL: >NIL: Executive", SYS_Input, (ULONG)in, SYS_Output, (ULONG)out, TAG_END);
            if (in) Close(in);
            if (out) Close(out);
        }
    }
    return NULL;
}

static int pending(Page *p)
{
    u8 *b;
    u32 l;
    int d;
    (void)p;
    if (!built || !(b = ex_build(ep, &l))) return 0;
    d = !snap || l != snaplen || memcmp(b, snap, l);
    free(b);
    return d;
}

static const char *write_ex(Page *p, int archive)
{
    (void)archive;
    if (!built || (!p->shown && !pending(p))) return NULL;
    return do_write(0);
}

static int reload(const char *path)
{
    int ok;
    wand_close();
    if (editing) { editing = 0; cur_new = 0; cur_idx = -1; set(ew, MUIA_Window_Open, FALSE); }
    ok = load(path);
    show();
    return ok;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0:                              /* Open... (0x471a): that file, and Save writes it from now on */
        if (editing || !reload(path)) return 1;
        snprintf(savepath, sizeof savepath, "%s", path);
        return 0;
    case 1: {                            /* Save As... (0x47fe) */
        BPTR l;
        if (editing || !dup_ok()) return 1;
        if ((l = Lock((STRPTR)path, ACCESS_READ)) != 0) {
            UnLock(l);
            if (!MUI_Request(app, win, 0, (STRPTR)TR(619, "Save preferences"), (STRPTR)TR(2220, "_Yes|_No"), (STRPTR)"%s",
                             (ULONG)TR(620, "File already exists.\nDo you want to overwrite it?")))
                return 1;
        }
        if (!write_file(path)) return 1;
        snprintf(savepath, sizeof savepath, "%s", path);
        return 0;
    }
    case 2:                              /* Reset To Defaults (0x46a4, bug 1) */
        if (editing) return 1;
        ex_defaults(ep, cpu020());
        show();
        return 0;
    case 3: if (editing) return 1; reload(savepath); return 0;   /* Last Saved (0x46ea): the file Save writes */
    case 4: reload(startpath); return 0;                         /* Restore (0x46b4): the file of start-up */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static void closing(Page *p)
{
    (void)p;
    if (wanding) wand_close();
    if (editing) { editing = 0; set(ew, MUIA_Window_Open, FALSE); }
}

static Object *range_group(const char *title, int lo, int hi)
{
    int i, k[2];
    k[0] = lo; k[1] = hi;
    for (i = 0; i < 2; i++) {
        s_rng[k[i]] = StringObject, StringFrame, MUIA_HorizWeight, 35, MUIA_String_Accept, (ULONG)"-0123456789",
            MUIA_String_MaxLen, 5, MUIA_String_Integer, ep->rng[k[i]], MUIA_CycleChain, 1, End;
        sl_rng[k[i]] = SliderObject, MUIA_Numeric_Min, -125, MUIA_Numeric_Max, 125, MUIA_Slider_Quiet, TRUE,
            MUIA_Numeric_Value, ep->rng[k[i]], MUIA_CycleChain, 1, End;
        watch(s_rng[k[i]], MUIA_String_Acknowledge, G_RSTR + k[i]);
        watch(sl_rng[k[i]], MUIA_Numeric_Value, G_RSL + k[i]);
    }
    return HGroup, GroupFrameT(title),
        Child, s_rng[lo], Child, sl_rng[lo], Child, sl_rng[hi], Child, s_rng[hi], End;
}

static void make_windows(void)
{
    static const char *types[5], *acts[4], *prios[5];
    Object *ok, *cancel, *wok, *wcancel, *lv, *plv;
    int i;
    types[0] = typekw[0]; types[1] = typekw[1]; types[2] = typekw[2]; types[3] = typekw[3]; types[4] = NULL;
    acts[0] = "SCHEDULE"; acts[1] = "NOSCHEDULE"; acts[2] = "RELATIVE"; acts[3] = NULL;
    prios[0] = TR(611, "Leave it alone"); prios[1] = "BELOW"; prios[2] = "ABOVE"; prios[3] = TR(612, "Set to "); prios[4] = NULL;
    s_name = StringObject, StringFrame, MUIA_String_MaxLen, 32, MUIA_CycleChain, 1, End;
    poplist = ListObject, InputListFrame, MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String, End;
    plv = ListviewObject, MUIA_Listview_List, poplist, End;
    pop = PopobjectObject, MUIA_Popstring_String, s_name, MUIA_Popstring_Button, PopButton(MUII_PopUp),
        MUIA_Popobject_StrObjHook, (ULONG)&strobj_hook, MUIA_Popobject_ObjStrHook, (ULONG)&objstr_hook,
        MUIA_Popobject_Object, plv, End;
    if (plv) DoMethod(plv, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, (ULONG)pop, 2, MUIM_Popstring_Close, TRUE);
    b_wand = button(TR(622, "* MAGIC WAND *"), G_WAND);
    ft = FloattextObject, ReadListFrame, MUIA_Floattext_TabSize, 4, MUIA_Floattext_Justify, TRUE, End;
    cy_type = CycleObject, MUIA_Cycle_Entries, types, MUIA_CycleChain, 1, End;
    cy_act = CycleObject, MUIA_Cycle_Entries, acts, MUIA_CycleChain, 1, End;
    c_nice = checkmark(0);
    sl_nice = SliderObject, MUIA_Numeric_Min, -20, MUIA_Numeric_Max, 20, MUIA_CycleChain, 1, End;
    cy_prio = CycleObject, MUIA_Cycle_Entries, prios, MUIA_CycleChain, 1, End;
    s_prio = StringObject, StringFrame, MUIA_HorizWeight, 35, MUIA_String_Accept, (ULONG)"0123456789-", MUIA_String_MaxLen, 5,
        MUIA_CycleChain, 1, End;
    ok = button(TR(2210, "_Ok"), G_OK);
    cancel = button(TR(2211, "_Cancel"), G_CANCEL);
    ew = WindowObject, MUIA_Window_Title, (ULONG)TR(602, "Edit"), MUIA_Window_ID, MAKE_ID('M','P','E','D'),
        MUIA_Window_RefWindow, (ULONG)win,
        WindowContents, VGroup,
            Child, VGroup,
                Child, VGroup, GroupFrameT(TR(621, "Name (* allowed as wildcard)")), Child, pop, End,
                Child, HGroup, MUIA_Group_Spacing, 0, Child, HSpace(0), Child, b_wand, Child, HSpace(0), End,
                Child, ListviewObject, MUIA_Listview_Input, FALSE, MUIA_Listview_List, ft, End,
                Child, cy_type,
                End,
            Child, VGroup, GroupFrame,
                Child, cy_act,
                Child, HGroup, GroupFrameT("SCHEDULE"), Child, Label1(TR(615, "Nice")), Child, c_nice, Child, sl_nice, End,
                Child, HGroup, GroupFrameT("NOSCHEDULE"), Child, Label1(TR(614, "Priority")), Child, cy_prio, Child, s_prio, End,
                End,
            Child, HGroup, MUIA_Group_SameSize, TRUE, Child, ok, Child, cancel, End,
            End,
        End;
    if (ew) {
        DoMethod(app, OM_ADDMEMBER, (ULONG)ew);
        DoMethod(ew, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&gad_hook, G_CANCEL);
        watch(cy_type, MUIA_Cycle_Active, G_TYPE);
        watch(cy_act, MUIA_Cycle_Active, G_ACT);
        watch(c_nice, MUIA_Selected, G_NICE);
        watch(cy_prio, MUIA_Cycle_Active, G_PRIO);
        watch(s_prio, MUIA_String_Acknowledge, G_PRIOSTR);
    }
    /* the Magic Wand window ('MPMW') */
    mw_list = ListObject, InputListFrame, End;
    lv = ListviewObject, MUIA_Listview_List, mw_list, MUIA_CycleChain, 1, End;
    wok = button(TR(2210, "_Ok"), G_WOK);
    wcancel = button(TR(2211, "_Cancel"), G_WCANCEL);
    mw = WindowObject, MUIA_Window_Title, (ULONG)TR(622, "* MAGIC WAND *"), MUIA_Window_ID, MAKE_ID('M','P','M','W'),
        WindowContents, VGroup,
            Child, VGroup,
                Child, TextObject, GroupFrame, MUIA_Background, MUII_GroupBack, MUIA_Text_PreParse, (ULONG)"\33c\0338",
                    MUIA_Text_Contents, (ULONG)N_WAND, End,
                Child, lv,
                End,
            Child, HGroup, MUIA_Group_SameSize, TRUE, Child, wok, Child, wcancel, End,
            End,
        End;
    if (mw) {
        DoMethod(app, OM_ADDMEMBER, (ULONG)mw);
        DoMethod(mw, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&gad_hook, G_WCANCEL);
        DoMethod(lv, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&gad_hook, G_WOK);
        for (i = 0; i < WANDN; i++)                             /* 0x35a6: the title, from the catalog for headers */
            DoMethod(mw_list, MUIM_List_InsertSingle, (ULONG)wand_title(i), MUIV_List_Insert_Bottom);
    }
}

static Object *page(Page *p)
{
    static const char *regs[5], *timers[4], *scheds[8];
    static const char *const sdef[7] = { "None", "Standard", "Market", "Remember", "Queues", "Super", "Feedback" };
    static const char *const olab[4] = { "No focus on active window", "Schedule Workbench",
                                         "Don't fix OpenWorkbench bug (OS 3.x)", "Power LED shows CPU usage" };
    static const LONG oid[4] = { 603, 604, 2288, 2310 };
    Object *opts, *lv, *root, *tl;
    ULONG tkey;
    int i;
    p->wintitle = TITLE;
    ex_tr = tr_cat;
    if (!gr_mcc && !(gr_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, 4, (APTR)gr_dispatch))) return NULL;
    if (!ep && !(ep = calloc(1, sizeof *ep))) return NULL;
    find_file();
    snprintf(savepath, sizeof savepath, "%s", startpath);
    ex_defaults(ep, cpu020());            /* bug 13 */
    {
        u8 *b = NULL;
        u32 l = 0;
        if (io_load(startpath, &b, &l)) ex_parse(ep, b, l, parse_err, (void *)1);
        free(b);
    }
    keyed = find_key();
    if (!keyed && ep->sched > 1) ep->sched = 1;   /* 0x1b0e: without a key only None and Standard */
    remember();
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->closing = closing;
    p->buttons = PB_SAVEONLY;
    regs[0] = TR(634, "Tasks"); regs[1] = TR(635, "Options"); regs[2] = TR(636, "Ranges"); regs[3] = TR(637, "Scheduler"); regs[4] = NULL;
    timers[0] = TR(2230, "CIA-A"); timers[1] = "CIA-B"; timers[2] = "timer.device"; timers[3] = NULL;
    for (i = 0; i < 7; i++) scheds[i] = TR(104 + i, sdef[i]);
    scheds[keyed ? 7 : 2] = NULL;

    lst = ListObject, InputListFrame, MUIA_List_Title, TRUE, MUIA_List_DisplayHook, (ULONG)&disp_hook,
        MUIA_List_Format, (ULONG)"D=12 P=\33l,D=12 P=\33l,D=12 P=\33l,D=12 P=\33l,P=\33r", End;
    lv = ListviewObject, MUIA_Listview_List, lst, MUIA_CycleChain, 1, End;
    tl = VGroup,
        Child, lv,
        Child, HGroup, MUIA_Group_SameSize, TRUE,
            Child, button(TR(2213, "_New"), G_NEW), Child, button(TR(2214, "Co_py"), G_COPY),
            Child, button(TR(2215, "_Delete"), G_DEL), Child, button(TR(2216, "_Edit"), G_EDIT),
            Child, button(TR(2303, "Scan"), G_SCAN),
            End,
        End;
    if (lv) DoMethod(lv, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, G_EDIT);

    opts = ColGroup(2), End;
    for (i = 0; i < 4; i++) {
        c_opt[i] = checkmark(0);
        watch(c_opt[i], MUIA_Selected, G_OPT + i);
        DoMethod(opts, OM_ADDMEMBER, (ULONG)c_opt[i]);
        DoMethod(opts, OM_ADDMEMBER, (ULONG)MUI_MakeObject(MUIO_Label, (ULONG)TR(oid[i], olab[i]),
                                                           MUIO_Label_SingleFrame | MUIO_Label_LeftAligned));
    }
    tkey = (u8)TR(2233, "t")[0];        /* the Timer key (0x1fda) */
    cy_timer = CycleObject, MUIA_Cycle_Entries, timers, MUIA_ControlChar, tkey, MUIA_CycleChain, 1, End;
    watch(cy_timer, MUIA_Cycle_Active, G_TIMER);
    graph = NewObject(gr_mcc->mcc_Class, NULL, TextFrame, MUIA_Background, MUII_BACKGROUND, MUIA_VertWeight, 250, TAG_END);
    radio_s = RadioObject, MUIA_Radio_Entries, scheds, MUIA_Radio_Active, ep->sched >= 0 && ep->sched < 7 ? ep->sched : 0,
        MUIA_CycleChain, 1, End;
    watch(radio_s, MUIA_Radio_Active, G_SCHED);

    root = VGroup,
        Child, TextObject, GroupFrame, MUIA_Background, MUII_SHADOWFILL, MUIA_Text_PreParse, (ULONG)"\33c\0338",
            MUIA_Text_Contents, (ULONG)TR(601, "\nExecutive preferences\n"), End,
        Child, RegisterGroup(regs), MUIA_Register_Frame, TRUE,
            Child, tl,
            Child, HGroup,
                Child, HSpace(0),
                Child, VGroup,
                    Child, VSpace(0), Child, opts, Child, VSpace(0),
                    Child, HGroup, Child, MUI_MakeObject(MUIO_Label, (ULONG)TR(2228, "Timer:"), tkey), Child, cy_timer, End,
                    Child, VSpace(0),
                    End,
                Child, HSpace(0),
                End,
            Child, VGroup,
                Child, VSpace(0),
                Child, range_group(TR(642, "Catch range"), R_CMIN, R_CMAX),
                Child, graph,
                Child, range_group(TR(643, "Dynamic range"), R_DMIN, R_DMAX),
                Child, VSpace(0),
                End,
            Child, HGroup, Child, HSpace(0), Child, radio_s, Child, HSpace(0), End,
            End,
        Child, HGroup, Child, HSpace(0), Child, button(TR(2221, "Save/Restart"), G_RESTART), End,
        End;
    if (!root) return NULL;
    make_windows();
    built = 1;
    show();
    return root;
}

static void after(Page *p)
{
    u32 o = 0;
    (void)p;
    while (later && o < laterlen) { tell(later + o); o += (u32)strlen(later + o) + 1; }
    free(later);
    later = NULL;
    laterlen = 0;
}

static void ex(void)
{
    built = 0;
    editing = wanding = 0;
    ew = mw = NULL;                      /* the windows went with the application */
    if (popv) names_free(popv, popn);
    popv = NULL; popn = 0;
    if (ep) { ex_free(ep); free(ep); ep = NULL; }
    free(snap); snap = NULL;
    free(later); later = NULL; laterlen = 0;
    if (gr_mcc) { MUI_DeleteCustomClass(gr_mcc); gr_mcc = NULL; }
}

#endif

static const Module mod = {
    .name = "Executive", .title = "Executive", .version = "0.4", .kind = MK_ACTION, .editor = "SYS:Prefs/Executive",
    .categories = AP_CATEGORY_SYSTEM, .mflags = MF_NOICON,
    .page = PAGE(page), .wintitle = "ExecutivePrefs 2.10", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_ex),
};

AP_INFO("Renaud Schweingruber",
        "ExecutivePrefs 2.10 (Petri Nordlund)",
        "Settings of the Executive task scheduler (Executive.prefs): priority ranges, options and the lists of programs scheduled or not.")
AP_MODULE(mod, Executive, "0.4 (28.11.2026)")
