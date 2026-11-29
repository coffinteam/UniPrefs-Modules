/* DefIcons - the file types DefIcons recognises (ENV:deficons.prefs): a
 * tree of types, each with its detection rules. Page of the DefIcons 45.13
 * editor, its texts from deficonsprefs.catalog by its numbers. Every action
 * below does what the editor's code does (read from its load file; the
 * addresses in the comments are its code offsets,
 * docs/deficons-os39-spec-2026-11-24.md).
 *
 * The file is a load file whose first hunk the editor reads with LoadSeg
 * (0x532) and writes itself (0xbd4) as one data hunk:
 *   000003F3 00000000 00000001 00000000 00000000 n 000003EA n  data  000003F2
 *   type   := name '\0' action* 0x00          (then 0x01 = one level down,
 *                                              0x02 = one level up)
 *   action := 0x01 offset.w len.b data       MATCH  (len < 0: any case)
 *           | 0x02 len.b data                 SEARCH (len < 0: any case)
 *           | 0x03 len.b data                 SEARCH, skipping spaces
 *           | 0x04 size.l                     FILESIZE
 *           | 0x05 pattern '\0'               PATTERN (of the name)
 *           | 0x06 mask.l bits.l              PROTECTION
 *           | 0x07 OR | 0x08 ISASCII | 0x14 MACROCLASS
 *   and one more 0x00 ends the list.
 *
 * Save and Use write the file only when something was changed (MK_ACTION).
 *
 * CLI (0.6): UniPrefs DefIcons_OS39 [FROM=file] USE|SAVE reads FROM (default env:deficons.prefs) and writes
 * ENV: (USE) or ENVARC: then ENV: (SAVE) without a window, as the editor's CLI (0x284..0x348; di39_cli below).
 * The editor opens its window afterwards too (EDIT/S defaults to TRUE, 0x272): UniPrefs does not.
 */
#include "kit.h"
#include "di39.h"

#ifndef AP_NO_GUI
#include <ctype.h>
#include <libraries/gadtools.h>
#include <dos/dostags.h>
#include <dos/notify.h>
#include <workbench/workbench.h>
#include <workbench/icon.h>
#include <rexx/storage.h>
#include <rexx/rxslib.h>
#include <libraries/asl.h>
#define __NOLIBBASE__
#include <proto/rexxsyslib.h>
#include <proto/wb.h>
#include <proto/icon.h>

#define CATALOG "deficonsprefs.catalog"   /* DefIcons 45.13's, by its numbers */
#define T(id, s) TR(id, s)
#else
#define T(id, s) (s)
#endif

#define ENVFILE    "ENV:deficons.prefs"
#define ARCFILE    "ENVARC:deficons.prefs"
#define NAME_MAX   DI39_NAME_MAX
#define DATA_MAX   DI39_DATA_MAX
#define PAT_MAX    DI39_PAT_MAX
#define LEARN_LEN  488                     /* Learn reads this much of each file */

enum { A_MATCH = 1, A_SEARCH, A_SEARCHSKIP, A_FILESIZE, A_PATTERN, A_PROTECTION, A_OR, A_ISASCII,
       A_MACROCLASS = 0x14 };
enum { F_HAS = 4, F_SHOW = 8 };            /* the listbrowser's HASCHILDREN, SHOWCHILDREN */

#define ALEN(a) ((a)->len < 0 ? -(a)->len : (a)->len)

static struct Di39Type *types;
static int ntypes, cap;

/* ---- the list of types --------------------------------------------------------- */

static void types_free(void)
{
    int i;
    for (i = 0; i < ntypes; i++) free(types[i].act);
    free(types);
    types = NULL;
    ntypes = cap = 0;
}

static struct Di39Type *type_insert(int at)
{
    if (ntypes == cap) {
        int nc = cap ? cap * 2 : 64;
        struct Di39Type *nt = realloc(types, nc * sizeof(*nt));
        if (!nt) return NULL;
        types = nt;
        cap = nc;
    }
    memmove(&types[at + 1], &types[at], (ntypes - at) * sizeof(*types));
    ntypes++;
    memset(&types[at], 0, sizeof(*types));
    return &types[at];
}

static struct Di39Act *act_insert(struct Di39Type *t, int at)
{
    struct Di39Act *na = realloc(t->act, (t->nact + 1) * sizeof(*na));
    if (!na) return NULL;
    t->act = na;
    memmove(&na[at + 1], &na[at], (t->nact - at) * sizeof(*na));
    t->nact++;
    memset(&na[at], 0, sizeof(*na));
    return &na[at];
}

static u32 get32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static void put32(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

/* ---- the file ------------------------------------------------------------------- */

static char err_text[200];
static int err_code;                       /* LoadSeg's refusal: a DOS error code (Fault text) */

/* append a type to (*list, *n, *cp) */
static struct Di39Type *list_add(struct Di39Type **list, int *n, int *cp)
{
    struct Di39Type *keep = types, *t;
    int kn = ntypes, kc = cap;
    types = *list; ntypes = *n; cap = *cp;
    t = type_insert(ntypes);
    *list = types; *n = ntypes; *cp = cap;
    types = keep; ntypes = kn; cap = kc;
    return t;
}

/* the editor's parser (0x6c8): recursive; after a type's actions a 0x01
 * opens its children (and marks it HASCHILDREN|SHOWCHILDREN, 0xb2e), a 0x02
 * closes the level (at the top too: the list ends there, 0xb26), a 0x00 ends
 * everything. A 0x02 where a type should start closes the level, except at the
 * top (0x6fa). Returns 0 fault, 1 level closed, 2 end */
static int parse_level(const u8 *d, long len, long *ip, int level, struct Di39Type **list, int *n, int *cp)
{
    long i = *ip, j;
    for (;;) {
        struct Di39Type *t;
        u8 c;
        if (i >= len) goto eof;
        c = d[i];
        if (c == 1) {
            snprintf(err_text, sizeof(err_text), T(11, "Error: Unexpected TYPE_DOWN_LEVEL at $%lx"), (unsigned long)i);
            return 0;
        }
        if (c == 2) {
            if (level == 0) {
                snprintf(err_text, sizeof(err_text), T(10, "Error: Unexpected TYPE_UP_LEVEL at $%lx"), (unsigned long)i);
                return 0;
            }
            *ip = i + 1;
            return 1;
        }
        if (c == 0) { *ip = i + 1; return 2; }     /* the end of the list, at any depth */
        for (j = i; j < len && d[j]; j++) ;
        if (j >= len) goto eof;
        if (!(t = list_add(list, n, cp))) { snprintf(err_text, sizeof(err_text), "%s", T(12, "Out of memory")); return 0; }
        t->level = level;
        snprintf(t->name, NAME_MAX, "%.*s", (int)(j - i), (const char *)d + i);
        i = j + 1;
        for (;;) {
            struct Di39Act *a;
            if (i >= len) goto eof;
            c = d[i++];
            if (c == 0) break;
            if (!(a = act_insert(t, t->nact))) { snprintf(err_text, sizeof(err_text), "%s", T(12, "Out of memory")); return 0; }
            a->type = c;
            switch (c) {
            case A_MATCH:
                if (i + 3 > len) goto eof;
                a->off = (unsigned short)((d[i] << 8) | d[i + 1]);
                a->len = (signed char)d[i + 2];
                i += 3;
                if (i + ALEN(a) > len) goto eof;
                memcpy(a->data, d + i, ALEN(a));
                i += ALEN(a);
                break;
            case A_SEARCH: case A_SEARCHSKIP:
                if (i + 1 > len) goto eof;
                a->len = (signed char)d[i++];
                if (i + ALEN(a) > len) goto eof;
                memcpy(a->data, d + i, ALEN(a));
                i += ALEN(a);
                break;
            case A_FILESIZE:
                if (i + 4 > len) goto eof;
                a->size = get32(d + i); i += 4;
                break;
            case A_PATTERN:
                for (j = i; j < len && d[j]; j++) ;
                if (j >= len) goto eof;
                snprintf(a->pat, PAT_MAX, "%.*s", (int)(j - i), (const char *)d + i);
                i = j + 1;
                break;
            case A_PROTECTION:
                if (i + 8 > len) goto eof;
                a->mask = get32(d + i); a->bits = get32(d + i + 4); i += 8;
                break;
            case A_OR: case A_ISASCII: case A_MACROCLASS:
                break;
            default:                       /* the offset after the action byte (0xa78) */
                snprintf(err_text, sizeof(err_text), T(13, "Error: Unknown action $%02lx at $%lx"),
                         (unsigned long)c, (unsigned long)i);
                return 0;
            }
        }
        if (i >= len) goto eof;
        c = d[i++];
        if (c == 1) {                      /* its children */
            int r;
            (*list)[*n - 1].flags = F_HAS | F_SHOW;
            r = parse_level(d, len, &i, level + 1, list, n, cp);
            if (r != 1) { *ip = i; return r; }
        } else if (c == 2) {               /* the level closed (0xb26) */
            *ip = i;
            return 1;
        } else if (c == 0) {               /* the end */
            *ip = i;
            return 2;
        } else
            i--;                           /* the next type (0xb8c) */
    }
eof:
    snprintf(err_text, sizeof(err_text), "%s", T(9, "Error: Unexpected end of file"));
    return 0;
}

/* a whole file, its types after list[0..n) (0 and err_text or err_code on a
 * fault). As LoadSeg takes it: its first hunk, of the size the header gives
 * (data beyond the hunk's data block are 0), a HUNK_NAME skipped. Only the
 * data hunk the editor writes was seen; which DOS error LoadSeg gives for
 * other files is OPEN (121 not a load file, 122 a bad hunk here). */
static int parse(const u8 *f, long flen, struct Di39Type **list, int *n, int *cp)
{
    long p, first, last, size, dlen = 0, i = 0;
    u32 t;
    const u8 *data = NULL;
    u8 *seg;
    int r;
    err_text[0] = 0;
    err_code = 0;
    if (flen < 4 || get32(f) != 0x3f3) { err_code = 121; return 0; }
    for (p = 4; p + 4 <= flen && get32(f + p); p += 4 + 4 * (long)get32(f + p)) ;
    p += 4;
    if (p + 12 > flen) { err_code = 122; return 0; }
    first = (long)get32(f + p + 4);
    last = (long)get32(f + p + 8);
    p += 12;
    if (last < first || p + 4 * (last - first + 1) > flen) { err_code = 122; return 0; }
    size = (long)(get32(f + p) & 0x3fffffff) * 4;
    p += 4 * (last - first + 1);
    if (p + 4 <= flen && (get32(f + p) & 0x3fffffff) == 0x3e8) p += 8 + 4 * (long)get32(f + p + 4);
    if (p + 4 > flen) { err_code = 122; return 0; }
    t = get32(f + p) & 0x3fffffff;
    if (t == 0x3e9 || t == 0x3ea) {
        if (p + 8 > flen) { err_code = 122; return 0; }
        dlen = (long)(get32(f + p + 4) & 0x3fffffff) * 4;
        data = f + p + 8;
        if (p + 8 + dlen > flen || dlen > size) { err_code = 122; return 0; }
    } else if (t != 0x3eb) { err_code = 122; return 0; }
    if (!(seg = calloc(1, size + 1))) { snprintf(err_text, sizeof(err_text), "%s", T(12, "Out of memory")); return 0; }
    if (dlen) memcpy(seg, data, dlen);
    r = parse_level(seg, size, &i, 0, list, n, cp) != 0;
    free(seg);
    return r;
}

static void list_free(struct Di39Type *l, int n)
{
    int i;
    for (i = 0; i < n; i++) free(l[i].act);
    free(l);
}

/* the file of the list, as the editor writes it (0xbd4): as many 0x01 or 0x02
 * as the level changes (0xccc), the name, the actions (a match, search or
 * pattern without text left out, 0xd82, 0xddc, 0xe48), 0x00; one more 0x00 */
static u8 *serialise(long *outlen)
{
    long sz = 0, i = 0, k;
    int t, a, prev = 0;
    u8 *f, *d;
    for (t = 0; t < ntypes; t++) {
        int lv = types[t].level;
        sz += 1 + (lv > prev ? lv - prev : prev - lv) + strlen(types[t].name) + 1;
        for (a = 0; a < types[t].nact; a++) sz += 10 + ALEN(&types[t].act[a]) + strlen(types[t].act[a].pat);
        prev = lv;
    }
    sz = (sz + 1 + 3) & ~3;
    if (!(f = calloc(1, 0x20 + sz + 4))) return NULL;
    d = f + 0x20;
    prev = 0;
    for (t = 0; t < ntypes; t++) {
        struct Di39Type *ty = &types[t];
        for (k = prev; k < ty->level; k++) d[i++] = 1;
        for (k = ty->level; k < prev; k++) d[i++] = 2;
        prev = ty->level;
        strcpy((char *)d + i, ty->name); i += strlen(ty->name) + 1;
        for (a = 0; a < ty->nact; a++) {
            struct Di39Act *ac = &ty->act[a];
            if (ac->nodata && (ac->type == A_MATCH || ac->type == A_SEARCH || ac->type == A_SEARCHSKIP
                               || ac->type == A_PATTERN)) continue;
            d[i++] = ac->type;
            switch (ac->type) {
            case A_MATCH:
                d[i++] = (u8)(ac->off >> 8); d[i++] = (u8)ac->off;
                d[i++] = (u8)ac->len;
                memcpy(d + i, ac->data, ALEN(ac)); i += ALEN(ac);
                break;
            case A_SEARCH: case A_SEARCHSKIP:
                d[i++] = (u8)ac->len;
                memcpy(d + i, ac->data, ALEN(ac)); i += ALEN(ac);
                break;
            case A_FILESIZE: put32(d + i, ac->size); i += 4; break;
            case A_PATTERN: strcpy((char *)d + i, ac->pat); i += strlen(ac->pat) + 1; break;
            case A_PROTECTION: put32(d + i, ac->mask); put32(d + i + 4, ac->bits); i += 8; break;
            }
        }
        d[i++] = 0;
    }
    d[i++] = 0;                            /* the end of the list */
    i = (i + 3) & ~3;
    put32(f, 0x3f3); put32(f + 8, 1); put32(f + 0x14, i / 4);
    put32(f + 0x18, 0x3ea); put32(f + 0x1c, i / 4);
    put32(d + i, 0x3f2);
    *outlen = 0x20 + i + 4;
    return f;
}

/* the file's list in place of the list (0 and the list kept on a fault) */
static int read_mem(const u8 *b, long len, int merge)
{
    struct Di39Type *nl = NULL;
    int nn = 0, nc = 0, i;
    if (merge && ntypes) {
        if (!(nl = malloc(ntypes * sizeof(*nl)))) return 0;
        memcpy(nl, types, ntypes * sizeof(*nl));
        for (i = 0; i < ntypes; i++) {
            nl[i].act = NULL;
            if (types[i].nact && (nl[i].act = malloc(types[i].nact * sizeof(struct Di39Act))) != NULL)
                memcpy(nl[i].act, types[i].act, types[i].nact * sizeof(struct Di39Act));
            else nl[i].nact = 0;
        }
        nn = nc = ntypes;
    }
    if (!parse(b, len, &nl, &nn, &nc)) {
        list_free(nl, nn);
        return 0;
    }
    types_free();
    types = nl; ntypes = nn; cap = nc;
    return 1;
}

/* Reset To Defaults (0x5a4a): one type "project", at the top */
static void defaults(void)
{
    struct Di39Type *t;
    types_free();
    if ((t = type_insert(0)) != NULL) snprintf(t->name, NAME_MAX, "project");
}

/* Add ... (0x46f8): all fields 0, no text yet; MACROCLASS always first */
static struct Di39Act *new_action(int t, int at, int type)
{
    struct Di39Act *a;
    if (t < 0 || t >= ntypes) return NULL;
    if (type == A_MACROCLASS) at = 0;
    if (at < 0 || at > types[t].nact || !(a = act_insert(&types[t], at))) return NULL;
    a->type = type;
    a->nodata = 1;
    return a;
}

/* ---- match/search text: printable as is, the rest \xhh (0x5dd8, 0x5e3c) ---------- */

static void escape(char *dst, int len, const u8 *s, int n)
{
    int i, k = 0;
    for (i = 0; i < n; i++) {
        if (s[i] >= 0x20 && s[i] <= 0x7e) {
            if (k + 1 >= len) break;
            dst[k++] = s[i];
        } else {
            if (k + 4 >= len) break;
            k += sprintf(dst + k, "\\x%02lx", (unsigned long)s[i]);   /* lower case (0x5dd0) */
        }
    }
    dst[k] = 0;
}

static int hexval(int c)
{
    if (c >= 'A' && c <= 'Z') c |= 32;
    c -= '0';
    if (c > 9) c -= 39;
    return c >= 0 && c <= 15 ? c : -1;
}

static void beep(void)
{
#ifndef AP_NO_GUI
    DisplayBeep(NULL);
#endif
}

/* the count of bytes; a '\' not starting \xhh stops it with a beep unless
 * another '\' follows (that one is kept); the stopping position is counted,
 * as the editor counts it (its byte there is whatever its buffer held: 0 here).
 * More than 127 bytes would not fit the length byte (bug 6): cut there, a beep */
static int unescape(u8 *dst, const char *s)
{
    int n = 0;
    char c;
    while ((c = *s++) != 0) {
        if (n == 127) { beep(); break; }
        n++;
        if (c == '\\') {
            if (*s == 'x') {
                int h1 = -1, h2 = -1;
                s++;
                if (*s && (h1 = hexval((u8)*s)) >= 0) {
                    s++;
                    if (*s && (h2 = hexval((u8)*s)) >= 0) {
                        s++;
                        dst[n - 1] = (u8)((h1 << 4) + h2);
                        continue;
                    }
                    if (*s) s++;
                } else if (*s) s++;
            }
            if (*s == '\\') { dst[n - 1] = (u8)c; continue; }
            dst[n - 1] = 0;
            beep();
            break;
        }
        dst[n - 1] = (u8)c;
    }
    return n;
}

/* ---- for the host tests -------------------------------------------------------- */

struct Di39Type *di39_list(int *n) { *n = ntypes; return types; }
int di39_read(const u8 *f, long len) { return read_mem(f, len, 0); }
int di39_fault(char *buf, int len) { snprintf(buf, len, "%s", err_text); return err_code; }
u8 *di39_write(long *len) { return serialise(len); }
void di39_default(void) { defaults(); }
struct Di39Act *di39_newact(int t, int at, int type) { return new_action(t, at, type); }
void di39_escape(char *dst, int len, const u8 *s, int n) { escape(dst, len, s, n); }
int di39_unescape(u8 *dst, const char *s) { return unescape(dst, s); }

/* ---- the CLI (0x284..0x348) --------------------------------------------------------- */

#define CLI_ENV "env:deficons.prefs"       /* FROM's default (0x262 -> 0xd7), and the file Use writes */
#define CLI_ARC "envarc:deficons.prefs"    /* 0x13d */

/* a DOS error as the editor's requester shows it (0x30f6, 0xfd6): Fault(code, file) = "<file>: <text>" */
static void cli_fault(char *msg, int msglen, const char *path, long code)
{
    int n = (int)strlen(msg);
    if (n && n + 1 < msglen) msg[n++] = '\n';
#ifndef AP_NO_GUI
    if (code && Fault(code, (STRPTR)path, (STRPTR)msg + n, msglen - n)) return;
    snprintf(msg + n, msglen - n, "%s: error %ld", path, code);
#else
    {
        char f[100];
        io_fault(f, sizeof(f));
        snprintf(msg + n, msglen - n, "%s: %s", path, code ? f : "error");
    }
#endif
}

/* the writer's file (0xbd4): Open MODE_NEWFILE (the protection bits of a new file), one Write; 0 = failed */
static int cli_save(const char *path, const u8 *b, long len, long *err)
{
#ifndef AP_NO_GUI
    BPTR fh = Open((STRPTR)path, MODE_NEWFILE);
    int ok;
    LONG e;
    if (!fh) { *err = IoErr(); return 0; }
    ok = Write(fh, (APTR)b, len) == len;
    e = IoErr();
    if (!Close(fh) && ok) { ok = 0; e = IoErr(); }
    *err = e;
    return ok;
#else
    *err = 0;
    return io_save(path, b, (u32)len);
#endif
}

/* UniPrefs DefIcons_OS39 [FROM=file] USE|SAVE (the descriptor's cli, MF_EXT), as the editor's CLI: FROM (default
 * env:deficons.prefs) read (0x2f0); read: SAVE writes envarc:, then env: unless FROM is env:deficons.prefs (Stricmp
 * 0x326), a failure stops it (0x314); else USE writes env: (0x33c). Not read: nothing is written. The original then
 * opens its window (EDIT defaults to TRUE, 0x272); UniPrefs opens none (EDIT does). Its RC is always 0 (the
 * start-up code clears d0 after main, 0x92); here a file not read gives 10, a file not written 20. FROM alone
 * (save 2): the original writes nothing and opens its window; UniPrefs opens the page. */
static int di39_cli(const char *from, int save, char *msg, int msglen)
{
    if (save == 2) return -1;                   /* FROM alone: the editor opens its window, nothing written */
    const char *src = from ? from : CLI_ENV;
    u8 *b = NULL;
    u32 len = 0;
    long l, err = 0;
    int rc = 0;
    msg[0] = 0;
    if (!io_load(src, &b, &len)) {          /* LoadSeg failed (0x5ae): Fault(IoErr(), file) */
#ifndef AP_NO_GUI
        cli_fault(msg, msglen, src, IoErr());
#else
        cli_fault(msg, msglen, src, 205);
#endif
        return 10;
    }
    if (!read_mem(b, (long)len, 0)) {      /* a parse fault: its text (0x598), or LoadSeg's refusal */
        free(b);
        if (err_code) cli_fault(msg, msglen, src, err_code);
        else snprintf(msg, msglen, "%s", err_text);
        return 10;
    }
    free(b);
    if (!(b = serialise(&l))) { snprintf(msg, msglen, "%s", T(12, "Out of memory")); types_free(); return 20; }
    if (save) {
        if (!cli_save(CLI_ARC, b, l, &err)) { cli_fault(msg, msglen, CLI_ARC, err); rc = 20; }
        else if (!str_ieq(src, CLI_ENV) && !cli_save(CLI_ENV, b, l, &err)) { cli_fault(msg, msglen, CLI_ENV, err); rc = 20; }
    } else if (!cli_save(CLI_ENV, b, l, &err)) { cli_fault(msg, msglen, CLI_ENV, err); rc = 20; }
    free(b);
    types_free();
    return rc;
}

#ifndef AP_NO_GUI

static void type_remove(int at, int n)     /* without freeing */
{
    memmove(&types[at], &types[at + n], (ntypes - at - n) * sizeof(*types));
    ntypes -= n;
}

static u8 *snap;                           /* the file as read: Save/Use only when it differs */
static long snaplen;
static Page *pg;
#define DISPATCH(name) static ULONG name(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"), \
                                         register Msg msg __asm("a1"))

/* the editor's requester (0x3066): its title, its Okay */
static void report(const char *text)
{
    MUI_Request(app, win, 0, (STRPTR)"DefIconsPrefs", (STRPTR)TR(55, "Okay"), (STRPTR)"%s", (ULONG)text);
}

/* a DOS error as the editor shows it (0x30f6): "<file>: <Fault text>" */
static void report_dos(const char *path, LONG code)
{
    char buf[220];
    if (code && Fault(code, (STRPTR)path, (STRPTR)buf, sizeof(buf))) report(buf);
}

static u8 *file_read(const char *path, long *len)
{
    BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
    u8 *b = NULL;
    LONG n;
    if (!fh) return NULL;
    Seek(fh, 0, OFFSET_END);
    n = Seek(fh, 0, OFFSET_BEGINNING);
    if (n > 0 && (b = malloc(n)) != NULL && Read(fh, b, n) != n) { free(b); b = NULL; }
    if (!b) SetIoErr(n > 0 ? IoErr() : ERROR_FILE_NOT_OBJECT);
    Close(fh);
    *len = n;
    return b;
}

static int file_write(const char *path, const u8 *b, long len)
{
    BPTR fh = Open((STRPTR)path, MODE_NEWFILE);
    int ok;
    if (!fh) return 0;
    LONG e;
    ok = Write(fh, (APTR)b, len) == len;
    e = IoErr();
    if (!Close(fh) && ok) { ok = 0; e = IoErr(); }
    if (!ok) SetIoErr(e);
    return ok;
}

/* the editor's load (0x50c): merge = the file's types after the list; a
 * fault shows its message (an unreadable file its DOS error, 0x5ae) and
 * leaves the list as it was */
static int load(const char *path, int merge)
{
    long len = 0;
    u8 *b = file_read(path, &len);
    int ok;
    if (!b) { report_dos(path, IoErr()); return 0; }
    ok = read_mem(b, len, merge);
    free(b);
    if (!ok) {
        if (err_code) report_dos(path, err_code);
        else report(err_text);
    }
    return ok;
}

static void snapshot(void)
{
    free(snap);
    snap = serialise(&snaplen);
}

static int changed(void)
{
    long l;
    u8 *now = serialise(&l);
    int d = !now || !snap || l != snaplen || memcmp(now, snap, l);
    free(now);
    return d;
}

/* ---- the tree ------------------------------------------------------------------- */

static Object *tlist, *tname, *alist, *panel, *f_off, *f_mcs, *f_match, *f_skip, *f_scs, *f_search,
              *f_size, *f_pat, *f_prot[8], *tbtn[4], *abtn[4], *orimg;
static int cur = -1;                       /* the type chosen (0x1e4) */
static int acur = -1;                      /* the action chosen (0x1e8) */
static APTR orhandle;
static struct MUI_CustomClass *tree_mcc;
static int quiet_sel;                      /* list changes made here, not by the user */

static int subtree_end(int i)              /* the first index after i's children */
{
    int j = i + 1;
    while (j < ntypes && types[j].level > types[i].level) j++;
    return j;
}

static int hidden(int i)                   /* under a closed parent */
{
    int lv = types[i].level, j;
    for (j = i - 1; j >= 0 && lv > 0; j--)
        if (types[j].level < lv) {
            if ((types[j].flags & (F_HAS | F_SHOW)) == F_HAS) return 1;
            lv = types[j].level;
        }
    return 0;
}

/* the tree line: indented by level, an open/closed mark before a parent */
static char tline[NAME_MAX + 100];
#define INDENT "   "

static void tree_prefix(int i, char *buf, int len, int upto_mark)
{
    int k, n = 0;
    buf[0] = 0;
    for (k = 0; k < types[i].level - 1 && n < len - 4; k++) n += sprintf(buf + n, INDENT);
    if (upto_mark) return;
    if (types[i].level > 0 && n < len - 4) {
        if (types[i].flags & F_HAS) n += sprintf(buf + n, (types[i].flags & F_SHOW) ? "v " : "> ");
        else n += sprintf(buf + n, INDENT);
    }
}

static LONG tdisp_func(register struct Hook *h __asm("a0"), register char **array __asm("a2"),
                       register LONG *e __asm("a1"))
{
    int i = (int)(e ? *e : -1), n;
    (void)h;
    if (i < 0 || i >= ntypes) { array[0] = ""; return 0; }
    tree_prefix(i, tline, sizeof(tline), 0);
    n = strlen(tline);
    snprintf(tline + n, sizeof(tline) - n, "%s", types[i].name);
    array[0] = tline;
    return 0;
}
static struct Hook tdisp_hook = { { NULL, NULL }, (APTR)tdisp_func, NULL, NULL };

static LONG cons_func(register struct Hook *h __asm("a0"), register APTR pool __asm("a2"),
                      register LONG *e __asm("a1"))
{
    LONG *n = AllocPooled(pool, sizeof(LONG));
    (void)h;
    if (n) *n = *e;
    return (LONG)n;
}
static LONG dest_func(register struct Hook *h __asm("a0"), register APTR pool __asm("a2"),
                      register LONG *e __asm("a1"))
{
    (void)h;
    FreePooled(pool, e, sizeof(LONG));
    return 0;
}
static struct Hook cons_hook = { { NULL, NULL }, (APTR)cons_func, NULL, NULL };
static struct Hook dest_hook = { { NULL, NULL }, (APTR)dest_func, NULL, NULL };

/* the visible types into the list, sel chosen (-1: none) */
static void tree_fill(int sel)
{
    int i, pos = -1, k = 0;
    LONG v;
    quiet_sel++;
    set(tlist, MUIA_List_Quiet, TRUE);
    DoMethod(tlist, MUIM_List_Clear);
    for (i = 0; i < ntypes; i++) {
        if (hidden(i)) continue;
        v = i;
        DoMethod(tlist, MUIM_List_InsertSingle, (ULONG)&v, MUIV_List_Insert_Bottom);
        if (i == sel) pos = k;
        k++;
    }
    set(tlist, MUIA_List_Quiet, FALSE);
    set(tlist, MUIA_List_Active, pos >= 0 ? pos : MUIV_List_Active_Off);
    quiet_sel--;
}

/* ---- the actions ------------------------------------------------------------------ */

static const char *kw[8];
static char aline[520];

static const char *kwof(const struct Di39Act *a)
{
    switch (a->type) {
    case A_MATCH: return kw[0];
    case A_SEARCH: case A_SEARCHSKIP: return kw[1];
    case A_FILESIZE: return kw[2];
    case A_PATTERN: return kw[3];
    case A_PROTECTION: return kw[4];
    case A_OR: return kw[5];
    case A_ISASCII: return kw[6];
    case A_MACROCLASS: return kw[7];
    }
    return "";
}

/* the second column, as the editor's render hook (0x6480) draws it */
static LONG adisp_func(register struct Hook *h __asm("a0"), register char **array __asm("a2"),
                       register LONG *e __asm("a1"))
{
    int i = (int)(e ? *e : -1), n;
    struct Di39Act *a;
    char esc[0x200];
    (void)h;
    if (cur < 0 || i < 0 || i >= types[cur].nact) { array[0] = array[1] = ""; return 0; }
    a = &types[cur].act[i];
    aline[0] = 0;
    switch (a->type) {
    case A_MATCH:
        n = ALEN(a) > 127 ? 127 : ALEN(a);
        escape(esc, sizeof(esc), a->data, n);
        snprintf(aline, sizeof(aline), "%lu \"%.400s\"%s", (unsigned long)a->off, esc,
                 a->len >= 0 ? TR(21, " Case sensitive") : "");
        break;
    case A_SEARCH: case A_SEARCHSKIP:
        n = ALEN(a) > 127 ? 127 : ALEN(a);
        escape(esc, sizeof(esc), a->data, n);
        snprintf(aline, sizeof(aline), "\"%.400s\"%s%s", esc, a->len >= 0 ? TR(21, " Case sensitive") : "",
                 a->type != A_SEARCH ? TR(20, " Skip spaces") : "");
        break;
    case A_FILESIZE: {                     /* "%lD bytes": a decimal long */
        const char *fmt = TR(19, "%lD bytes"), *p = strstr(fmt, "%lD");
        if (p) snprintf(aline, sizeof(aline), "%.*s%ld%s", (int)(p - fmt), fmt, (long)a->size, p + 3);
        else snprintf(aline, sizeof(aline), "%s", fmt);
        break;
    }
    case A_PATTERN:
        snprintf(aline, sizeof(aline), "%s", a->pat);
        break;
    case A_PROTECTION: {
        static const char bitch[] = "DEWRAPSH";   /* bit 0 to 7 (data 0x2aa) */
        int b;
        for (b = 0; b < 8; b++)
            aline[b] = !(a->mask & (1UL << b)) ? '-' : (a->bits & (1UL << b)) ? bitch[b] : (char)(bitch[b] | 32);
        aline[8] = 0;
        break;
    }
    case A_OR:                             /* an etched line across the column */
        if (orhandle) snprintf(aline, sizeof(aline), "\33O[%08lx]", (unsigned long)orhandle);
        break;
    }
    array[0] = (char *)kwof(a);
    array[1] = aline;
    return 0;
}
static struct Hook adisp_hook = { { NULL, NULL }, (APTR)adisp_func, NULL, NULL };

static void actions_fill(int sel)
{
    int i;
    LONG v;
    quiet_sel++;
    set(alist, MUIA_List_Quiet, TRUE);
    DoMethod(alist, MUIM_List_Clear);
    if (cur >= 0)
        for (i = 0; i < types[cur].nact; i++) {
            v = i;
            DoMethod(alist, MUIM_List_InsertSingle, (ULONG)&v, MUIV_List_Insert_Bottom);
        }
    set(alist, MUIA_List_Quiet, FALSE);
    set(alist, MUIA_List_Active, sel >= 0 ? sel : MUIV_List_Active_Off);
    quiet_sel--;
    acur = sel;
}

static const UBYTE pbit[8] = { 3, 2, 0, 7, 1, 6, 5, 4 };   /* R W D H | E S P A */

/* the chosen action into its panel (gadget 14, 0x4482); none: the panel stays */
static void show_panel(void)
{
    struct Di39Act *a = cur >= 0 && acur >= 0 && acur < types[cur].nact ? &types[cur].act[acur] : NULL;
    char esc[0x200];
    int pageno = 0, b;
    if (!a) return;
    switch (a->type) {
    case A_MATCH:
        pageno = 1;
        snprintf(esc, sizeof(esc), "%lu", (unsigned long)a->off);
        nnset(f_off, MUIA_String_Contents, (ULONG)esc);
        nnset(f_mcs, MUIA_Selected, a->len >= 0);
        escape(esc, sizeof(esc), a->data, ALEN(a));
        nnset(f_match, MUIA_String_Contents, (ULONG)esc);
        break;
    case A_SEARCH: case A_SEARCHSKIP:
        pageno = 2;
        nnset(f_skip, MUIA_Selected, a->type == A_SEARCHSKIP);
        nnset(f_scs, MUIA_Selected, a->len >= 0);
        escape(esc, sizeof(esc), a->data, ALEN(a));
        nnset(f_search, MUIA_String_Contents, (ULONG)esc);
        break;
    case A_FILESIZE:
        pageno = 3;
        snprintf(esc, sizeof(esc), "%ld", (long)a->size);
        nnset(f_size, MUIA_String_Contents, (ULONG)esc);
        break;
    case A_PATTERN:
        pageno = 4;
        nnset(f_pat, MUIA_String_Contents, (ULONG)a->pat);
        break;
    case A_PROTECTION:                     /* chooser: 0 Set, 1 Unset, 2 Ignore */
        pageno = 5;
        for (b = 0; b < 8; b++) {
            ULONG m = 1UL << pbit[b];
            nnset(f_prot[b], MUIA_Cycle_Active, !(a->mask & m) ? 2 : (a->bits & m) ? 0 : 1);
        }
        break;
    }
    set(panel, MUIA_Group_ActivePage, pageno);
}

/* a type chosen (gadget 8, 0x3b1a): its actions, none chosen, its name in the
 * Name gadget (activated); the panel stays as it was */
static void type_chosen(int activate)
{
    actions_fill(-1);
    set(tname, MUIA_Disabled, cur < 0);
    nnset(tname, MUIA_String_Contents, (ULONG)(cur >= 0 ? types[cur].name : ""));
    if (cur >= 0 && activate) set(win, MUIA_Window_ActiveObject, (ULONG)tname);
}

static void choose(int i, int activate)    /* choose type i, as a click does */
{
    cur = i;
    tree_fill(i);
    type_chosen(activate);
}

HOOK(tsel_func)
{
    LONG *e = NULL;
    (void)h; (void)o; (void)args;
    if (quiet_sel) return 0;
    DoMethod(tlist, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    cur = e ? (int)*e : -1;
    type_chosen(1);
    return 0;
}
HOOKDEF(tsel_hook, tsel_func);

HOOK(asel_func)
{
    LONG *e = NULL;
    (void)h; (void)o; (void)args;
    if (quiet_sel) return 0;
    DoMethod(alist, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    acur = e ? (int)*e : -1;
    show_panel();
    return 0;
}
HOOKDEF(asel_hook, asel_func);

/* the open/closed mark: a click on it opens or closes the parent */
struct TreeData { struct MUI_EventHandlerNode ehn; int added; };

static void toggle(int i)
{
    if (!(types[i].flags & F_HAS)) return;
    types[i].flags ^= F_SHOW;
    tree_fill(cur >= 0 && !hidden(cur) ? cur : -1);
}

DISPATCH(tree_dispatch)
{
    struct TreeData *d = INST_DATA(cl, obj);
    switch (msg->MethodID) {
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        d->ehn.ehn_Object = obj;
        d->ehn.ehn_Class = cl;
        d->ehn.ehn_Events = IDCMP_MOUSEBUTTONS;
        d->ehn.ehn_Priority = 1;           /* before the list's own */
        DoMethod(_win(obj), MUIM_Window_AddEventHandler, (ULONG)&d->ehn);
        d->added = 1;
        return TRUE;
    case MUIM_Cleanup:
        if (d->added) { DoMethod(_win(obj), MUIM_Window_RemEventHandler, (ULONG)&d->ehn); d->added = 0; }
        break;
    case MUIM_HandleEvent: {
        struct IntuiMessage *im = ((struct MUIP_HandleEvent *)msg)->imsg;
        struct MUI_List_TestPos_Result r;
        if (!im || im->Class != IDCMP_MOUSEBUTTONS || im->Code != SELECTDOWN) return 0;
        if (im->MouseX < _mleft(obj) || im->MouseX > _mright(obj) || im->MouseY < _mtop(obj) || im->MouseY > _mbottom(obj))
            return 0;
        memset(&r, 0, sizeof(r));
        DoMethod(obj, MUIM_List_TestPos, (LONG)im->MouseX, (LONG)im->MouseY, (ULONG)&r);
        if (r.entry >= 0) {
            LONG *e = NULL;
            DoMethod(obj, MUIM_List_GetEntry, r.entry, (ULONG)&e);
            if (e && types[*e].level > 0 && (types[*e].flags & F_HAS)) {
                char pre[NAME_MAX];
                struct RastPort *rp = _rp(obj);
                int x0, x1;
                tree_prefix((int)*e, pre, sizeof(pre), 1);
                x0 = TextLength(rp, (STRPTR)pre, strlen(pre));
                x1 = x0 + TextLength(rp, (STRPTR)"v ", 2);
                if (r.xoffset >= x0 && r.xoffset < x1) {
                    toggle((int)*e);
                    return MUI_EventHandlerRC_Eat;
                }
            }
        }
        return 0;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* the OR line, as the editor's render hook draws it (0x6652): a shadow line
 * then a shine line in the middle of the cell, to the right of the list */
static struct MUI_CustomClass *orl_mcc;

DISPATCH(orl_dispatch)
{
    switch (msg->MethodID) {
    case MUIM_AskMinMax: {
        struct MUI_MinMax *mm;
        DoSuperMethodA(cl, obj, msg);
        mm = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
        mm->MinWidth = mm->DefWidth = mm->MaxWidth = 8;
        mm->MinHeight = mm->DefHeight = mm->MaxHeight = _font(obj) ? _font(obj)->tf_YSize : 8;
        return 0;
    }
    case MUIM_Draw: {
        struct RastPort *rp = _rp(obj);
        struct DrawInfo *dri = _dri(obj);
        int y, x0 = _mleft(obj), x1 = alist ? _mright(alist) : _mright(obj);
        DoSuperMethodA(cl, obj, msg);
        if (!(((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) || !dri || _mheight(obj) <= 1) return 0;
        y = _mtop(obj) + (_mheight(obj) - 2) / 2;
        SetAPen(rp, dri->dri_Pens[SHADOWPEN]); Move(rp, x0, y); Draw(rp, x1, y);
        SetAPen(rp, dri->dri_Pens[SHINEPEN]); Move(rp, x0, y + 1); Draw(rp, x1, y + 1);
        return 0;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* the action list: the OR line image exists between its Setup and Cleanup */
static struct MUI_CustomClass *act_mcc;

DISPATCH(act_dispatch)
{
    switch (msg->MethodID) {
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        if (orimg) orhandle = (APTR)DoMethod(obj, MUIM_List_CreateImage, (ULONG)orimg, 0);
        return TRUE;
    case MUIM_Cleanup:
        if (orhandle) { DoMethod(obj, MUIM_List_DeleteImage, (ULONG)orhandle); orhandle = NULL; }
        break;
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* ---- the tree buttons --------------------------------------------------------- */

/* Add (gadget 10, 0x3c74): a first child of the chosen type (opened), or a
 * first type */
static void tree_add(void)
{
    int at = cur >= 0 ? cur + 1 : 0, lv = cur >= 0 ? types[cur].level + 1 : 0;
    struct Di39Type *t = type_insert(at);
    if (!t) return;
    t->level = lv;
    snprintf(t->name, NAME_MAX, "%s", TR(15, "\xabnew\xbb"));
    if (at > 0) types[at - 1].flags = F_HAS | F_SHOW;
    choose(at, 1);
}

/* Remove (gadget 11, 0x3dd6): the type and its children; the type before it
 * loses its children mark when none follow it; nothing chosen after */
static void tree_remove(void)
{
    int s = cur, e, k, glast, p;
    if (s < 0) return;
    e = subtree_end(s);
    glast = e < ntypes ? types[e].level : types[e - 1].level;
    for (k = s; k < e; k++) free(types[k].act);
    type_remove(s, e - s);
    p = s - 1;
    if (p >= 0 && !(types[p].level > glast)) {
        int gn = p + 1 < ntypes ? types[p + 1].level : types[p].level;
        if (gn <= types[p].level) types[p].flags = 0;
    }
    cur = -1;
    tree_fill(-1);
    type_chosen(0);
}

/* the type at s with its children, put back at 'to' with level 'newlv'
 * (children shifted by the same) */
static void tree_place(int s, int to, int newlv)
{
    int e = subtree_end(s), n = e - s, k, d = newlv - types[s].level;
    struct Di39Type *tmp = malloc(n * sizeof(*tmp));
    if (!tmp) return;
    memcpy(tmp, &types[s], n * sizeof(*tmp));
    type_remove(s, n);
    if (to > s) to -= n;
    for (k = 0; k < n; k++) tmp[k].level += d;
    memmove(&types[to + n], &types[to], (ntypes - to) * sizeof(*types));
    memcpy(&types[to], tmp, n * sizeof(*tmp));
    ntypes += n;
    free(tmp);
    cur = to;
}

/* up arrow (gadget 12, 0x3f1a) */
static void tree_up(void)
{
    int s = cur, g, p, gp, newlv, to;
    if (s <= 0) return;
    g = types[s].level;
    p = s - 1;
    gp = types[p].level;
    newlv = gp;
    to = s;
    if (gp > g) {                          /* after a deeper type: to its level, or before a closed sibling */
        int q = p;
        while (q >= 0 && types[q].level > g) q--;
        if (q >= 0 && (types[q].flags & (F_HAS | F_SHOW)) == F_HAS) { to = q; newlv = g; }
    } else if (gp == g) {                  /* after a sibling: its child */
        newlv = g + 1;
        types[p].flags = F_HAS | F_SHOW;
    } else {                               /* a first child: before its parent */
        int e = subtree_end(s), gn = e < ntypes ? types[e].level : gp;
        if (gn <= gp) types[p].flags = 0;
        to = p;
    }
    tree_place(s, to, newlv);
    tree_fill(cur);
}

/* down arrow (gadget 13, 0x41b6) */
static void tree_down(void)
{
    int s = cur, g, e, gn, newlv;
    if (s < 0) return;
    g = types[s].level;
    e = subtree_end(s);
    if (e >= ntypes) {                     /* the last: one level up */
        newlv = g - 1 < 0 ? 0 : g - 1;
        if (newlv < g && s > 0) types[s - 1].flags = 0;
        tree_place(s, s, newlv);
        tree_fill(cur);
        return;
    }
    gn = types[e].level;                   /* the type after s's children */
    newlv = gn == g ? g + 1 : gn;
    if (g > newlv) {                       /* followed by a shallower type: up to its level */
        if (s > 0) types[s - 1].flags = 0;
        tree_place(s, s, newlv);
    } else if ((types[e].flags & (F_HAS | F_SHOW)) == F_HAS) {   /* a closed sibling: after it */
        tree_place(s, subtree_end(e), gn);
    } else {                               /* a sibling: its first child */
        types[e].flags = F_HAS | F_SHOW;
        tree_place(s, e + 1, newlv);
    }
    tree_fill(cur);
}

HOOK(tbtn_func)
{
    (void)h; (void)o;
    switch ((int)args[0]) {
    case 0: tree_add(); break;
    case 1: tree_remove(); break;
    case 2: tree_up(); break;
    case 3: tree_down(); break;
    }
    return 0;
}
HOOKDEF(tbtn_hook, tbtn_func);

/* the Name gadget, when the text is entered (gadget 9, 0x442a) */
HOOK(tname_func)
{
    char *s = NULL;
    (void)h; (void)o; (void)args;
    if (cur < 0) return 0;
    get(tname, MUIA_String_Contents, &s);
    snprintf(types[cur].name, NAME_MAX, "%s", s ? s : "");
    DoMethod(tlist, MUIM_List_Redraw, MUIV_List_Redraw_Active);
    return 0;
}
HOOKDEF(tname_hook, tname_func);

/* ---- the action buttons --------------------------------------------------------- */

/* Add ... (gadget 15, 0x46f8): after the chosen action, or first; MACROCLASS
 * always first; all fields zero; it becomes the chosen one */
static const UBYTE addtype[8] = { A_MATCH, A_SEARCH, A_FILESIZE, A_PATTERN, A_PROTECTION, A_OR, A_ISASCII, A_MACROCLASS };

static void add_action(int k)
{
    int at;
    if (cur < 0 || k < 0 || k > 7) return;
    at = addtype[k] == A_MACROCLASS ? 0 : acur >= 0 ? acur + 1 : 0;
    if (!new_action(cur, at, addtype[k])) return;
    actions_fill(at);
    show_panel();
}

HOOK(abtn_func)                          /* Remove (16), up (17), down (18) */
{
    int b = (int)args[0], i = acur;
    struct Di39Type *t;
    struct Di39Act tmp;
    (void)h; (void)o;
    if (cur < 0 || i < 0) return 0;
    t = &types[cur];
    switch (b) {
    case 1:                              /* none chosen after; the panel stays */
        memmove(&t->act[i], &t->act[i + 1], (t->nact - i - 1) * sizeof(tmp));
        t->nact--;
        actions_fill(-1);
        break;
    case 2:
        if (i > 0) { tmp = t->act[i - 1]; t->act[i - 1] = t->act[i]; t->act[i] = tmp; actions_fill(i - 1); }
        break;
    case 3:
        if (i < t->nact - 1) { tmp = t->act[i + 1]; t->act[i + 1] = t->act[i]; t->act[i] = tmp; actions_fill(i + 1); }
        break;
    }
    return 0;
}
HOOKDEF(abtn_hook, abtn_func);

static LONG addopen_func(register struct Hook *h __asm("a0"), register Object *lvo __asm("a2"),
                         register Object *str __asm("a1"))
{
    Object *l = NULL;
    (void)h; (void)str;
    get(lvo, MUIA_Listview_List, &l);
    if (l) set(l, MUIA_List_Active, MUIV_List_Active_Off);
    return TRUE;
}
static LONG addclose_func(register struct Hook *h __asm("a0"), register Object *lvo __asm("a2"),
                          register Object *str __asm("a1"))
{
    Object *l = NULL;
    LONG a = -1;
    (void)h; (void)str;
    get(lvo, MUIA_Listview_List, &l);
    if (l) get(l, MUIA_List_Active, &a);
    if (a >= 0) add_action((int)a);
    return 0;
}
static struct Hook addopen_hook = { { NULL, NULL }, (APTR)addopen_func, NULL, NULL };
static struct Hook addclose_hook = { { NULL, NULL }, (APTR)addclose_func, NULL, NULL };

/* the panel's gadgets into the chosen action (gadgets 0-7, 19-25, 27) */
HOOK(field_func)
{
    int f = (int)args[0], b;
    struct Di39Act *a;
    char *s = NULL, esc[0x200];
    LONG v = 0;
    (void)h; (void)o;
    if (cur < 0 || acur < 0 || acur >= types[cur].nact) return 0;
    a = &types[cur].act[acur];
    switch (f) {
    case 0:                              /* the integer gadget: 0 to 479 (0x2668) */
        get(f_off, MUIA_String_Contents, &s);
        v = s ? atol(s) : 0;
        a->off = (UWORD)(v < 0 ? 0 : v > 479 ? 479 : v);
        break;
    case 1: get(f_mcs, MUIA_Selected, &v); a->len = (BYTE)(v ? ALEN(a) : -ALEN(a)); break;
    case 2: case 5: {                    /* match or search text: decoded, then shown again */
        UBYTE buf[DATA_MAX];
        int n;
        get(f == 2 ? f_match : f_search, MUIA_String_Contents, &s);
        n = unescape(buf, s ? s : "");
        if (n) {
            BYTE l = (BYTE)n;
            if (a->len < 0) l = (BYTE)-l;
            a->len = l;
            memcpy(a->data, buf, n);
            a->nodata = 0;
        } else {                         /* no text: none kept, not written (0x4d6c) */
            a->len = 0;
            a->nodata = 1;
        }
        escape(esc, sizeof(esc), a->data, ALEN(a));
        nnset(f == 2 ? f_match : f_search, MUIA_String_Contents, (ULONG)esc);
        break;
    }
    case 3: get(f_skip, MUIA_Selected, &v); a->type = v ? A_SEARCHSKIP : A_SEARCH; break;
    case 4: get(f_scs, MUIA_Selected, &v); a->len = (BYTE)(v ? ALEN(a) : -ALEN(a)); break;
    case 6:                              /* the integer gadget: from 0 (0x2364) */
        get(f_size, MUIA_String_Contents, &s);
        v = s ? atol(s) : 0;
        a->size = (ULONG)(v < 0 ? 0 : v);
        break;
    case 7:                              /* any text, even empty, is written (0x4ec4) */
        get(f_pat, MUIA_String_Contents, &s);
        snprintf(a->pat, PAT_MAX, "%s", s ? s : "");
        a->nodata = 0;
        break;
    default:                             /* 8..15: a protection chooser: 0 Set, 1 Unset, 2 Ignore */
        b = f - 8;
        get(f_prot[b], MUIA_Cycle_Active, &v);
        if (v == 0) { a->mask |= 1UL << pbit[b]; a->bits |= 1UL << pbit[b]; }
        else if (v == 1) { a->mask |= 1UL << pbit[b]; a->bits &= ~(1UL << pbit[b]); }
        else { a->mask &= ~(1UL << pbit[b]); a->bits &= ~(1UL << pbit[b]); }
        break;
    }
    DoMethod(alist, MUIM_List_Redraw, MUIV_List_Redraw_Active);
    return 0;
}
HOOKDEF(field_hook, field_func);

/* Learn ... (0x6076): the files are read in turn into two buffers (488 bytes,
 * the shortest read bounds them) and each new one compared with the one
 * before; each run of equal bytes of the last comparison that ends before
 * the bound becomes a MATCH, added after the actions */
HOOK(learn_func)
{
    struct FileRequester *fr;
    (void)h; (void)o; (void)args;
    if (cur < 0) return 0;
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), ASLFR_DoMultiSelect, TRUE,
                           ASLFR_RejectIcons, TRUE, TAG_DONE)) {
        if (fr->fr_NumArgs <= 1)
            report(TR(59, "You need to select at least 2 files!"));
        else {
            UBYTE *buf = AllocVec(4 * LEARN_LEN, MEMF_CLEAR);
            if (buf) {
                UBYTE *bp[2];
                WORD *w = (WORD *)(buf + 2 * LEARN_LEN);
                LONG lim = LEARN_LEN, k, d3, d2;
                int f, which = 0, first = 1;
                bp[0] = buf; bp[1] = buf + LEARN_LEN;
                for (k = 0; k < LEARN_LEN; k++) w[k] = -1;
                for (f = 0; f < fr->fr_NumArgs; f++) {
                    BPTR old = CurrentDir(fr->fr_ArgList[f].wa_Lock);
                    BPTR fh = Open(fr->fr_ArgList[f].wa_Name, MODE_OLDFILE);
                    if (fh) {
                        LONG n = Read(fh, bp[which], LEARN_LEN);
                        if (n > 0) {
                            if (n < lim) lim = n;
                            if (first) first = 0;
                            else
                                for (k = 0; k < lim; k++) w[k] = bp[0][k] == bp[1][k] ? bp[0][k] : -1;
                            which = !which;
                        }
                        Close(fh);
                    }
                    CurrentDir(old);
                }
                for (d3 = 0; d3 < lim; d3++) {
                    if (w[d3] == -1) continue;
                    for (d2 = 0; d3 + d2 < lim && w[d3 + d2] != -1; d2++) ;
                    if (d3 + d2 < lim) {     /* ended by a difference: a MATCH */
                        struct Di39Act *a = act_insert(&types[cur], types[cur].nact);
                        if (a) {
                            int m;
                            a->type = A_MATCH;
                            a->off = (UWORD)d3;
                            a->len = (BYTE)d2;   /* the editor keeps the low byte */
                            for (m = 0; m < ALEN(a); m++) a->data[m] = (UBYTE)w[d3 + m];
                        }
                    }
                    d3 += d2;
                }
                FreeVec(buf);
                actions_fill(-1);
            }
        }
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(learn_hook, learn_func);

/* ---- the menus ------------------------------------------------------------------- */

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    int op = (int)(LONG)h->h_Data;
    switch (op) {
    case 0:                              /* Open...: the list replaced; kept when the file is bad */
        if (!load(path, 0)) return 1;
        cur = -1; tree_fill(-1); type_chosen(0);
        return 0;
    case 1: {                            /* Save as...: with Create Icons?, a project icon (0xfe2) */
        long l;
        u8 *b = serialise(&l);
        int ok = b && file_write(path, b, l);
        free(b);
        if (!ok) { report_dos(path, IoErr()); return 1; }   /* 0xfd6 */
        if (p->icons) {
            struct Library *IconBase = OpenLibrary((STRPTR)"icon.library", 44);
            if (IconBase) {
                struct DiskObject *dob = GetIconTags(NULL, ICONGETA_GetDefaultName, (ULONG)"PREF",
                                                     ICONGETA_GetDefaultType, WBPROJECT,
                                                     ICONGETA_RemapIcon, FALSE, TAG_DONE);
                if (dob) {
                    STRPTR old = dob->do_DefaultTool;
                    dob->do_DefaultTool = (STRPTR)"SYS:Prefs/DefIcons";
                    PutIconTags((STRPTR)path, dob, ICONPUTA_NotifyWorkbench, TRUE, TAG_DONE);
                    dob->do_DefaultTool = old;
                    FreeDiskObject(dob);
                }
                CloseLibrary(IconBase);
            }
        }
        return 2;
    }
    case 2:                              /* Reset To Defaults (0x5a4a): one type, chosen */
        defaults();
        choose(ntypes ? 0 : -1, 1);
        return 0;
    case 3: case 4:                      /* Last Saved, Restore (0x5b10): the list freed, the file read;
                                          * the editor swaps the two files (bug 1) */
        types_free();
        load(op == 3 ? ARCFILE : ENVFILE, 0);
        cur = -1; tree_fill(-1); type_chosen(0);
        return 0;
    }
    return 1;
}
static struct Hook fileop_hook[5];

/* Merge... (0x57b2): the file's types added after the list */
HOOK(merge_func)
{
    struct FileRequester *fr;
    (void)h; (void)o; (void)args;
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win),
                           ASLFR_TitleText, (ULONG)cat_menu(CATALOG, 17, "Merge...", NULL), TAG_DONE) && fr->fr_File[0]) {
        char path[300];
        snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)path, fr->fr_File, sizeof(path));
        if (load(path, 1)) { cur = -1; tree_fill(-1); type_chosen(0); }
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(merge_hook, merge_func);

/* Search... (0x5880): a requester (31 characters, the text kept); the types
 * whose name matches it as a pattern (any case), from the first; Next
 * (0x59de): from the type after the chosen one */
static char search_buf[0x1f0];
static Object *sw, *sw_str;

static void search_from(int start)
{
    char pat[66];
    int i;
    if (ParsePatternNoCase((STRPTR)search_buf, (STRPTR)pat, sizeof(pat)) == -1) { DisplayBeep(NULL); return; }
    for (i = start; i < ntypes; i++)
        if (MatchPatternNoCase((STRPTR)pat, (STRPTR)types[i].name)) {
            choose(i, 0);
            if (i == ntypes - 1) DisplayBeep(NULL);   /* the editor beeps when it is the last type */
            return;
        }
    DisplayBeep(NULL);
}

static void search_close(void)
{
    if (!sw) return;
    set(sw, MUIA_Window_Open, FALSE);
    DoMethod(app, OM_REMMEMBER, (ULONG)sw);
    MUI_DisposeObject(sw);
    sw = NULL;
}
HOOK(sclose_func) { (void)h; (void)o; (void)args; search_close(); return 0; }
HOOKDEF(sclose_hook, sclose_func);

HOOK(sdone_func)
{
    (void)h; (void)o;
    if (args[0] && sw_str) {
        char *s = NULL;
        get(sw_str, MUIA_String_Contents, &s);
        snprintf(search_buf, sizeof(search_buf), "%s", s ? s : "");
        search_from(0);
    }
    DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 2, MUIM_CallHook, (ULONG)&sclose_hook);
    return 0;
}
HOOKDEF(sdone_hook, sdone_func);

HOOK(search_func)
{
    Object *ok, *cancel;
    static char lab[2][32];
    const char *pair = TR(61, "_Okay|_Cancel"), *bar = strchr(pair, '|');
    (void)h; (void)o; (void)args;
    if (sw) return 0;
    snprintf(lab[0], sizeof(lab[0]), "%.*s", bar ? (int)(bar - pair) : 5, pair);
    snprintf(lab[1], sizeof(lab[1]), "%s", bar ? bar + 1 : "_Cancel");
    sw = WindowObject, MUIA_Window_Title, cat_menu(CATALOG, 56, "Search...", NULL),
        MUIA_Window_RefWindow, win, MUIA_Window_LeftEdge, MUIV_Window_LeftEdge_Centered,
        MUIA_Window_TopEdge, MUIV_Window_TopEdge_Centered, MUIA_Window_Width, 208,   /* the editor's */
        WindowContents, VGroup,
            Child, sw_str = StringObject, StringFrame, MUIA_String_MaxLen, 32,
                MUIA_String_Contents, search_buf, End,
            Child, HGroup,
                Child, ok = MUI_MakeObject(MUIO_Button, (ULONG)lab[0]),
                Child, HSpace(0),
                Child, cancel = MUI_MakeObject(MUIO_Button, (ULONG)lab[1]),
                End,
            End,
        End;
    if (!sw) return 0;
    DoMethod(app, OM_ADDMEMBER, (ULONG)sw);
    DoMethod(sw, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&sdone_hook, 0);
    DoMethod(cancel, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&sdone_hook, 0);
    DoMethod(ok, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&sdone_hook, 1);
    DoMethod(sw_str, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, (ULONG)app, 3, MUIM_CallHook,
             (ULONG)&sdone_hook, 1);
    set(sw, MUIA_Window_ActiveObject, (ULONG)sw_str);
    set(sw, MUIA_Window_Open, TRUE);
    return 0;
}
HOOKDEF(search_hook, search_func);

HOOK(next_func)
{
    (void)h; (void)o; (void)args;
    if (cur < 0 || cur + 1 >= ntypes) { DisplayBeep(NULL); return 0; }
    search_from(cur + 1);
    return 0;
}
HOOKDEF(next_hook, next_func);

/* Icon menu (0x5194, 0x539a): ENVARC:Sys/def_<type>.info; Information...
 * watches the file during WBInfo, Edit... compares its date around IconEdit
 * (an icon that did not exist is not copied); a changed icon is copied to
 * ENV:Sys and DefIcons told (ARexx FLUSH to its port) */
static void icon_flush(const char *name)
{
    char cmd[300];
    struct Library *RexxSysBase;
    snprintf(cmd, sizeof(cmd), "C:Copy <>NIL: \"%s\" TO ENV:Sys", name);
    Execute((STRPTR)cmd, 0, 0);
    if ((RexxSysBase = OpenLibrary((STRPTR)"rexxsyslib.library", 36)) != NULL) {
        struct MsgPort *reply = CreateMsgPort(), *port;
        struct RexxMsg *rm;
        if (reply && (rm = CreateRexxMsg(reply, NULL, NULL)) != NULL) {
            rm->rm_Args[0] = (STRPTR)CreateArgstring((STRPTR)"FLUSH", 5);
            rm->rm_Action = RXCOMM | RXFF_RESULT;
            Forbid();
            if ((port = FindPort((STRPTR)"DEFICONS")) != NULL) PutMsg(port, &rm->rm_Node);
            Permit();
            if (port) {
                WaitPort(reply);
                GetMsg(reply);
                if (rm->rm_Result1 == 0 && rm->rm_Result2) DeleteArgstring((STRPTR)rm->rm_Result2);
            }
            DeleteArgstring(rm->rm_Args[0]);
            DeleteRexxMsg(rm);
        }
        if (reply) DeleteMsgPort(reply);
        CloseLibrary(RexxSysBase);
    }
}

static int file_date(const char *name, struct DateStamp *ds)
{
    BPTR l = Lock((STRPTR)name, ACCESS_READ);
    struct FileInfoBlock *fib;
    int ok = 0;
    if (!l) return 0;
    if ((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
        if (Examine(l, fib)) { *ds = fib->fib_Date; ok = 1; }
        FreeDosObject(DOS_FIB, fib);
    }
    UnLock(l);
    return ok;
}

static void icon_info(void)
{
    char name[NAME_MAX + 8], info[NAME_MAX + 16];
    BPTR lock, old;
    struct Library *WorkbenchBase;
    BYTE sig;
    if (cur < 0) return;
    set(app, MUIA_Application_Sleep, TRUE);
    if ((lock = Lock((STRPTR)"ENVARC:Sys/", ACCESS_READ)) != 0) {
        if ((sig = AllocSignal(-1)) != -1) {
            struct NotifyRequest nr;
            old = CurrentDir(lock);
            snprintf(name, sizeof(name), "def_%s", types[cur].name);
            snprintf(info, sizeof(info), "%s.info", name);
            memset(&nr, 0, sizeof(nr));
            nr.nr_Name = (STRPTR)info;
            nr.nr_Flags = NRF_SEND_SIGNAL;
            nr.nr_stuff.nr_Signal.nr_Task = FindTask(NULL);
            nr.nr_stuff.nr_Signal.nr_SignalNum = sig;
            StartNotify(&nr);
            if ((WorkbenchBase = OpenLibrary((STRPTR)"workbench.library", 39)) != NULL) {
                struct Screen *scr = NULL;
                get(win, MUIA_Window_Screen, &scr);
                if (!WBInfo(lock, (STRPTR)name, scr)) report(types[cur].name);
                else if (CheckSignal(1UL << sig)) icon_flush(info);
                CloseLibrary(WorkbenchBase);
            }
            CurrentDir(old);
            EndNotify(&nr);
            FreeSignal(sig);
        }
        UnLock(lock);
    }
    set(app, MUIA_Application_Sleep, FALSE);
}

static void icon_edit(void)
{
    char name[NAME_MAX + 8], info[NAME_MAX + 16], cmd[NAME_MAX + 64];
    BPTR lock, old;
    struct DateStamp before, after;
    int existed;
    if (cur < 0) return;
    set(app, MUIA_Application_Sleep, TRUE);
    snprintf(name, sizeof(name), "def_%s", types[cur].name);
    if ((lock = Lock((STRPTR)"ENVARC:Sys/", ACCESS_READ)) != 0) {
        old = CurrentDir(lock);
        snprintf(info, sizeof(info), "%s.info", name);
        existed = file_date(info, &before);
        snprintf(cmd, sizeof(cmd), "SYS:Tools/IconEdit <>NIL: \"%s\"", name);
        if (Execute((STRPTR)cmd, 0, 0) && existed && file_date(info, &after) && CompareDates(&before, &after) > 0)
            icon_flush(info);
        CurrentDir(old);
        UnLock(lock);
    }
    set(app, MUIA_Application_Sleep, FALSE);
}

HOOK(icon_func) { (void)o; (void)args; if ((LONG)h->h_Data == 0) icon_info(); else icon_edit(); return 0; }
static struct Hook icon_hook[2];

HOOK(dclick_func) { (void)h; (void)o; (void)args; icon_info(); return 0; }   /* a double click on a type */
HOOKDEF(dclick_hook, dclick_func);

/* ---- the page ------------------------------------------------------------------ */

static Object *lab(LONG id, const char *def) { return MUI_MakeObject(MUIO_Label, (ULONG)TR(id, def), 0); }
static Object *cbox(LONG id, const char *def) { return MUI_MakeObject(MUIO_Checkmark, (ULONG)TR(id, def)); }

static Object *istr(int len)
{
    return StringObject, StringFrame, MUIA_String_Accept, "-0123456789", MUIA_String_MaxLen, len,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
}

static Object *sstr(int len)
{
    return StringObject, StringFrame, MUIA_String_MaxLen, len, MUIA_CycleChain, 1, End;
}

static Object *arrowbtn(ULONG img)
{
    return ImageObject, ImageButtonFrame, MUIA_Image_Spec, img, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Background, MUII_ButtonBack, MUIA_CycleChain, 1, End;
}

static void note(Object *g, int f, ULONG attr)
{
    DoMethod(g, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, (ULONG)&field_hook, f, 0);
}

/* changes not written yet: asked about when the window closes */
static int pending(Page *p) { (void)p; return tlist && changed(); }

static Object *page(Page *p)
{
    static const char *cyc[4];
    static const char *const kwd[8] = { "MATCH", "SEARCH", "FILESIZE", "PATTERN", "PROTECTION", "OR", "ISASCII",
                                        "MACROCLASS" };
    static const LONG kwid[8] = { 0, 1, 2, 7, 3, 4, 6, 5 };
    static const char *const plab[8] = { "R", "W", "D", "H", "E", "S", "P", "A" };
    static char mkey[5][2];
    Object *addpop, *addlist, *learn, *g, *ftree, *factions, *mp, *sp, *fp, *pp, *prp, *ug, *dg, *tlv;
    int i;
    pg = p;
    p->wintitle = TR(64, "DefIcons preferences");
    for (i = 0; i < 8; i++) kw[i] = TR(kwid[i], kwd[i]);   /* MATCH is number 0 (0x8c8) */
    cyc[0] = TR(33, "Set"); cyc[1] = TR(34, "Unset"); cyc[2] = TR(35, "Ignore"); cyc[3] = NULL;
    if (!tree_mcc)
        tree_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_List, NULL, sizeof(struct TreeData), (APTR)tree_dispatch);
    if (!act_mcc)
        act_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_List, NULL, 0, (APTR)act_dispatch);
    if (!orl_mcc)
        orl_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, 0, (APTR)orl_dispatch);
    if (!tree_mcc || !act_mcc || !orl_mcc) return NULL;

    /* the Project menu's Merge..., Search..., Next and the Icon menu */
    {
        static const LONG id[5] = { 17, 56, 57, 30, 31 };
        static const char *const d[5] = { "M\0Merge...", "F\0Search...", "C\0Next", "I\0Information...", "E\0Edit..." };
        static struct Hook *hk[5];
        int m = 0, k;
        hk[0] = &merge_hook; hk[1] = &search_hook; hk[2] = &next_hook;
        icon_hook[0].h_Entry = icon_hook[1].h_Entry = (APTR)icon_func;
        icon_hook[0].h_Data = (APTR)0; icon_hook[1].h_Data = (APTR)1;
        hk[3] = &icon_hook[0]; hk[4] = &icon_hook[1];
        for (k = 0; k < 5; k++) {
            if (k == 1 || k == 3) { p->menu[m].label = (const char *)NM_BARLABEL; p->menu[m].key = NULL; p->menu[m++].hook = NULL; }
            p->menu[m].label = cat_menu(CATALOG, id[k], d[k] + 2, &mkey[k][0]);
            if (!mkey[k][0]) mkey[k][0] = d[k][0];
            /* UniPrefs' Create Icons? (I) keeps its key */
            p->menu[m].key = k >= 3 ? NULL : mkey[k];
            p->menu[m++].hook = hk[k];
        }
    }
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;

    for (i = 0; i < 4; i++) {
        static const LONG tid[2] = { 38, 39 };
        static const char *const td[2] = { "_Add", "_Remove" };
        tbtn[i] = i < 2 ? MUI_MakeObject(MUIO_Button, (ULONG)TR(tid[i], td[i])) : arrowbtn(i == 2 ? MUII_ArrowUp : MUII_ArrowDown);
        DoMethod(tbtn[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tbtn_hook, i);
    }
    abtn[1] = MUI_MakeObject(MUIO_Button, (ULONG)TR(42, "R_emove"));
    abtn[2] = arrowbtn(MUII_ArrowUp);
    abtn[3] = arrowbtn(MUII_ArrowDown);
    for (i = 1; i < 4; i++)
        DoMethod(abtn[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&abtn_hook, i);
    learn = MUI_MakeObject(MUIO_Button, (ULONG)TR(58, "Learn ..."));
    DoMethod(learn, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&learn_hook);

    /* Add ...: a button that pops the kinds */
    {
        static char addlab[64];
        snprintf(addlab, sizeof(addlab), "%s  \33I[6:%ld]", TR(41, "Add ..."), (long)MUII_ArrowDown);
        abtn[0] = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
            MUIA_Text_Contents, addlab, MUIA_Text_PreParse, "\33c", MUIA_CycleChain, 1, End;
        addlist = ListObject, InputListFrame, MUIA_List_AdjustWidth, TRUE, MUIA_List_AdjustHeight, TRUE,
            MUIA_List_SourceArray, kw, End;
        addpop = PopobjectObject, MUIA_Popstring_Button, abtn[0],
            MUIA_Popobject_StrObjHook, &addopen_hook, MUIA_Popobject_ObjStrHook, &addclose_hook,
            MUIA_Popobject_Object, ListviewObject, MUIA_Listview_List, addlist, End,
            End;
        DoMethod(addlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, (ULONG)addpop, 2, MUIM_Popstring_Close, TRUE);
    }

    /* the panels */
    f_off = istr(7);
    f_mcs = cbox(44, "Case sensiti_ve:");
    f_match = sstr(480);                 /* STRINGA_MaxChars (0x259e) */
    mp = VGroup,
        Child, HGroup,
            Child, lab(43, "_Offset:"), Child, HGroup, MUIA_HorizWeight, 100, Child, stepper(f_off), End,
            Child, HSpace(8), Child, lab(44, "Case sensiti_ve:"), Child, f_mcs,
            End,
        Child, HGroup, Child, lab(45, "_Match:"), Child, f_match, End,
        End;
    f_skip = cbox(46, "S_kip spaces:");
    f_scs = cbox(44, "Case sensiti_ve:");
    f_search = sstr(480);                /* (0x23fa) */
    sp = VGroup,
        Child, HGroup,
            Child, lab(46, "S_kip spaces:"), Child, f_skip,
            Child, HSpace(0), Child, lab(44, "Case sensiti_ve:"), Child, f_scs,
            End,
        Child, HGroup, Child, lab(47, "Searc_h:"), Child, f_search, End,
        End;
    f_size = istr(11);
    fp = VGroup, Child, VSpace(0), Child, HGroup, Child, lab(48, "_Filesize:"), Child, stepper(f_size), End, End;
    f_pat = sstr(80);                    /* (0x22c8) */
    pp = VGroup, Child, VSpace(0), Child, HGroup, Child, lab(49, "_Pattern:"), Child, f_pat, End, End;
    for (i = 0; i < 8; i++) f_prot[i] = MUI_MakeObject(MUIO_Cycle, NULL, (ULONG)cyc);
    ug = ColGroup(2), Child, Label1(plab[0]), Child, f_prot[0], Child, Label1(plab[1]), Child, f_prot[1],
        Child, Label1(plab[2]), Child, f_prot[2], Child, Label1(plab[3]), Child, f_prot[3], End;
    dg = ColGroup(2), Child, Label1(plab[4]), Child, f_prot[4], Child, Label1(plab[5]), Child, f_prot[5],
        Child, Label1(plab[6]), Child, f_prot[6], Child, Label1(plab[7]), Child, f_prot[7], End;
    prp = HGroup, Child, ug, Child, dg, End;
    panel = VGroup, MUIA_Group_PageMode, TRUE,
        Child, VSpace(0), Child, mp, Child, sp, Child, fp, Child, pp, Child, prp, End;

    note(f_off, 0, MUIA_String_Contents);
    note(f_mcs, 1, MUIA_Selected);
    note(f_match, 2, MUIA_String_Acknowledge);
    note(f_skip, 3, MUIA_Selected);
    note(f_scs, 4, MUIA_Selected);
    note(f_search, 5, MUIA_String_Acknowledge);
    note(f_size, 6, MUIA_String_Contents);
    note(f_pat, 7, MUIA_String_Contents);
    for (i = 0; i < 8; i++) note(f_prot[i], 8 + i, MUIA_Cycle_Active);

    /* the OR line: an etched bar, an image in the list */
    orimg = NewObject(orl_mcc->mcc_Class, NULL, TAG_DONE);

    tname = StringObject, StringFrame, MUIA_String_MaxLen, 32,   /* (0x2b8a) */ MUIA_CycleChain, 1, MUIA_Disabled, TRUE, End;
    ftree = VGroup, GroupFrameT(TR(36, "Filetypes")),
        Child, tlv = ListviewObject, MUIA_Listview_Input, TRUE, MUIA_CycleChain, 1,
            MUIA_Listview_List, tlist = NewObject(tree_mcc->mcc_Class, NULL, InputListFrame,
                MUIA_List_DisplayHook, (ULONG)&tdisp_hook,
                MUIA_List_ConstructHook, (ULONG)&cons_hook, MUIA_List_DestructHook, (ULONG)&dest_hook, TAG_DONE),
            End,
        Child, HGroup, Child, lab(37, "_Name:"), Child, tname, End,
        Child, HGroup, Child, tbtn[0], Child, tbtn[1], Child, tbtn[2], Child, tbtn[3], End,
        End;
    factions = VGroup, GroupFrameT(TR(40, "Actions")),
        Child, ListviewObject, MUIA_Listview_Input, TRUE, MUIA_CycleChain, 1,
            MUIA_Listview_List, alist = NewObject(act_mcc->mcc_Class, NULL, InputListFrame, MUIA_List_Format, (ULONG)"BAR,",
                MUIA_List_DisplayHook, (ULONG)&adisp_hook,
                MUIA_List_ConstructHook, (ULONG)&cons_hook, MUIA_List_DestructHook, (ULONG)&dest_hook, TAG_DONE),
            End,
        Child, HGroup, Child, addpop, Child, abtn[1], Child, learn, Child, abtn[2], Child, abtn[3], End,
        Child, panel,
        End;
    g = HGroup, Child, ftree, Child, BalanceObject, End, Child, factions, End;
    DoMethod(tlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&tsel_hook);
    DoMethod(tlv, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&dclick_hook);
    DoMethod(alist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&asel_hook);
    DoMethod(tname, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&tname_hook);
    return g;
}

/* the settings in use, as the editor opens with them: nothing chosen */
static void after(Page *p)
{
    (void)p;
    if (!tlist) return;
    load(ENVFILE, 0);                    /* FROM's default, nothing else (0x262, 0x2f0) */
    snapshot();
    cur = -1;
    tree_fill(-1);
    type_chosen(0);
}

static const char *write_di(Page *p, int archive)
{
    long l;
    u8 *b;
    const char *fail = NULL;
    /* the page shown writes as the editor writes, changed or not; another page only when changed */
    if (!tlist || (!p->shown && !changed())) return NULL;
    if (!(b = serialise(&l))) return TR(12, "Out of memory");
    /* Save: ENVARC: then ENV: (0x4fda), Use: ENV: (0x4f8e); a fault shown as the editor shows it (0xfd6) */
    if (archive && !file_write(ARCFILE, b, l)) fail = ARCFILE;
    else if (!file_write(ENVFILE, b, l)) fail = ENVFILE;
    if (fail) {
        report_dos(fail, IoErr());
        free(b);
        return "";
    }
    free(snap);
    snap = b;
    snaplen = l;
    return NULL;
}

static void ex(void)
{
    sw = NULL;                             /* gone with the application, before exit() */
    orhandle = NULL;
    if (orimg) { MUI_DisposeObject(orimg); orimg = NULL; }   /* never a child: ours */
    types_free();
    free(snap);
    snap = NULL;
    tlist = NULL;
    cur = acur = -1;
    if (tree_mcc) { MUI_DeleteCustomClass(tree_mcc); tree_mcc = NULL; }
    if (act_mcc) { MUI_DeleteCustomClass(act_mcc); act_mcc = NULL; }
    if (orl_mcc) { MUI_DeleteCustomClass(orl_mcc); orl_mcc = NULL; }
}

#endif

static const Module mod = {
    .name = "DefIcons_OS39", .title = "DefIcons", .version = "0.6", .kind = MK_ACTION, .editor = "SYS:Prefs/DefIcons",
    .categories = AP_CATEGORY_OS39,
    .page = PAGE(page), .wintitle = "DefIcons preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_di),
    .mflags = MF_EXT, .cli = di39_cli,   /* UniPrefs DefIcons_OS39 [FROM=file] USE|SAVE, the editor's CLI */
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 DefIcons 45.13",
        "The file types DefIcons recognises (ENV:deficons.prefs): a tree of types, each with its detection rules.",
           "AmigaOS 3.9")
AP_MODULE(mod, DefIcons_OS39, "0.6 (25.11.2026)")
