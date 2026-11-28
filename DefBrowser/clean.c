/* clean.c - deletes a browser's cache, cookies, history and passwords (see clean.h).
 *
 * Entries (browsers.db keys Cache, Cookies, History, Passwords, Keep), '|' separated:
 *   name        a file, or a drawer deleted with everything in it
 *   name/       everything inside the drawer, the drawer itself is kept
 *   dir/pat     the objects of dir whose name matches the AmigaDOS pattern
 * Relative names start at the browser's drawer; PROGDIR: is that drawer too.
 * %c = the cache drawer and %k = the cookie file(s), read from the browser's
 * own preferences by the reader named in the Prefs key (CacheDir is the
 * fallback for %c). A drawer is never emptied when it is a volume root or
 * holds the browser itself. */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <string.h>
#include "clean.h"
#include "prefsparse.h"
#include "textfix.h"

extern struct ExecBase *SysBase;

#define PATH_LEN  256
#define ITEM_MAX  48
#define DEPTH_MAX 16
#define PREFS_MAX 32768

enum { IT_EXACT, IT_CONTENTS, IT_PATTERN };

struct Item {
    char path[PATH_LEN];
    UBYTE type, kind;
};

struct Name {
    struct Name *next;
    LONG type;
    ULONG size;
    char name[1];
};

static struct {
    char progdir[PATH_LEN];
    char cdir[PATH_LEN];            /* %c */
    char kvals[2 * PATH_LEN + 2];   /* %k, '|' separated */
    struct Item items[ITEM_MAX];
    int n;
    ULONG mask;
    BOOL dry;
    struct CleanCount *c;
} cx;

static char patbuf[2 * PATH_LEN + 2];

/* ---- small helpers ------------------------------------------------------ */

static BOOL join(const char *dir, const char *name, char *out)
{
    if (strlen(dir) >= PATH_LEN) return FALSE;
    strcpy(out, dir);
    if (!*name) return TRUE;
    return AddPart((STRPTR)out, (STRPTR)name, PATH_LEN) != 0;
}

static void parent_of(const char *path, char *out)
{
    strcpy(out, path);
    *PathPart((STRPTR)out) = 0;
}

static BOOL dir_exists(const char *path)
{
    BOOL ok = FALSE;
    BPTR l = Lock((STRPTR)path, SHARED_LOCK);
    if (l) {
        struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
        if (fib) {
            ok = Examine(l, fib) && fib->fib_DirEntryType > 0;
            FreeDosObject(DOS_FIB, fib);
        }
        UnLock(l);
    }
    return ok;
}

/* Reads a whole file (up to PREFS_MAX) into a new buffer; NULL if absent. */
static char *read_file(const char *path, LONG *len)
{
    BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
    char *buf;
    if (!fh) return NULL;
    buf = AllocVec(PREFS_MAX + 1, MEMF_ANY);
    if (buf) {
        *len = Read(fh, buf, PREFS_MAX);
        if (*len < 0) { FreeVec(buf); buf = NULL; }
        else buf[*len] = 0;
    }
    Close(fh);
    return buf;
}

static BOOL text_value(const char *path, const char *key, char sep, char *out, int size)
{
    LONG len;
    char *buf = read_file(path, &len);
    BOOL ok = FALSE;
    if (buf) {
        ok = pp_text_value(buf, (int)len, key, sep, out, size) && out[0];
        FreeVec(buf);
    }
    return ok;
}

static BOOL prog_value(const char *rel, const char *key, char sep, char *out, int size)
{
    char path[PATH_LEN];
    return join(cx.progdir, rel, path) && text_value(path, key, sep, out, size);
}

/* ---- readers of the browsers' own preferences ---------------------------- */

static void read_ibrowse(void)
{
    char path[PATH_LEN];
    LONG len;
    char *buf;
    if (!join(cx.progdir, "IBrowse.prefs", path)) return;
    buf = read_file(path, &len);
    if (!buf) return;
    pp_ibrowse_string((const unsigned char *)buf, (int)len, PP_IBROWSE_CACHEDIR,
                      cx.cdir, PATH_LEN);
    FreeVec(buf);
}

/* AWeb 3.6: CAPA in the network settings; a value with AWebPath: is refused
 * as old and AWeb:Cache is used. When that drawer does not exist, AWeb keeps
 * its cache in the temporary drawer (TEMP, default T:). Measured 2026-11-22. */
static void read_aweb(void)
{
    if (!text_value("ENV:AWeb3/network", "CAPA", ' ', cx.cdir, PATH_LEN) &&
        !text_value("ENVARC:AWeb3/network", "CAPA", ' ', cx.cdir, PATH_LEN))
        cx.cdir[0] = 0;
    if (!cx.cdir[0] || tf_strnicmp(cx.cdir, "AWebPath:", 9) == 0)
        strcpy(cx.cdir, "AWeb:Cache");
    if (!dir_exists(cx.cdir) &&
        !text_value("ENV:AWeb3/program", "TEMP", ' ', cx.cdir, PATH_LEN) &&
        !text_value("ENVARC:AWeb3/program", "TEMP", ' ', cx.cdir, PATH_LEN))
        strcpy(cx.cdir, "T:");
}

static void read_netsurf(void)
{
    char v[PATH_LEN];
    prog_value("Resources/Options", "cache_dir", ':', cx.cdir, PATH_LEN);
    if (prog_value("Resources/Options", "cookie_file", ':', v, sizeof v))
        strcpy(cx.kvals, v);
    if (prog_value("Resources/Options", "cookie_jar", ':', v, sizeof v) &&
        strlen(cx.kvals) + strlen(v) + 2 < sizeof cx.kvals) {
        if (cx.kvals[0]) strcat(cx.kvals, "|");
        strcat(cx.kvals, v);
    }
}

/* Amelinium: cache_dir= in cache/prefs.txt; the cache then lives in a
 * drawer AmeliniumCache inside it. */
static void read_amelinium(void)
{
    char v[PATH_LEN];
    if (prog_value("cache/prefs.txt", "cache_dir", '=', v, sizeof v) ||
        prog_value("prefs.txt", "cache_dir", '=', v, sizeof v)) {
        if (!join(v, "AmeliniumCache", cx.cdir)) cx.cdir[0] = 0;
    }
}

static void read_prefs(const struct BrowserDef *d)
{
    if (!tf_strnicmp(d->prefs, "IBrowse", -1)) read_ibrowse();
    else if (!tf_strnicmp(d->prefs, "AWeb", -1)) read_aweb();
    else if (!tf_strnicmp(d->prefs, "NetSurf", -1)) read_netsurf();
    else if (!tf_strnicmp(d->prefs, "Amelinium", -1)) read_amelinium();
    if (!cx.cdir[0] && d->cachedir[0]) strcpy(cx.cdir, d->cachedir);
}

/* ---- entries -------------------------------------------------------------- */

/* raw with %c / %k replaced; FALSE when a needed value is unknown */
static BOOL expand(const char *raw, int rl, const char *kval, char *out)
{
    int n = 0, i;
    for (i = 0; i < rl; i++) {
        const char *v = NULL;
        if (raw[i] == '%' && i + 1 < rl && (raw[i + 1] == 'c' || raw[i + 1] == 'k')) {
            v = raw[i + 1] == 'c' ? cx.cdir : kval;
            if (!v || !*v) return FALSE;
            if ((int)(n + strlen(v)) >= PATH_LEN) return FALSE;
            strcpy(out + n, v);
            n += (int)strlen(v);
            i++;
            /* "%c/x" with %c = "T:" or "dir/" must not become a parent ref */
            if (i + 1 < rl && raw[i + 1] == '/' && (v[strlen(v) - 1] == ':' || v[strlen(v) - 1] == '/'))
                i++;
            continue;
        }
        if (n >= PATH_LEN - 1) return FALSE;
        out[n++] = raw[i];
    }
    out[n] = 0;
    return n > 0;
}

static void add_item(const char *e, int kind)
{
    char rel[PATH_LEN];
    struct Item *it;
    int l = (int)strlen(e), type = IT_EXACT, i;
    const char *p;

    if (cx.n >= ITEM_MAX) return;
    strcpy(rel, e);
    if (l > 1 && rel[l - 1] == '/') {
        rel[--l] = 0;
        type = IT_CONTENTS;
    }
    it = &cx.items[cx.n];
    if (!tf_strnicmp(rel, "PROGDIR:", 8)) {
        if (!join(cx.progdir, rel + 8, it->path)) return;
    } else if (strchr(rel, ':')) {
        strcpy(it->path, rel);
    } else if (!join(cx.progdir, rel, it->path)) {
        return;
    }
    /* no parent references: leading '/', "//", ":/" */
    p = it->path;
    if (p[0] == '/' || strstr(p, "//") || strstr(p, ":/")) return;
    if (type == IT_EXACT &&
        ParsePatternNoCase(FilePart((STRPTR)it->path), (STRPTR)patbuf, sizeof patbuf) == 1)
        type = IT_PATTERN;
    for (i = 0; i < cx.n; i++)
        if (cx.items[i].type == type && !tf_strnicmp(cx.items[i].path, it->path, -1)) return;
    it->type = (UBYTE)type;
    it->kind = (UBYTE)kind;
    cx.n++;
}

static BOOL has_k(const char *s, int l)
{
    int i;
    for (i = 0; i + 1 < l; i++)
        if (s[i] == '%' && s[i + 1] == 'k') return TRUE;
    return FALSE;
}

static void add_list(const char *list, int kind)
{
    const char *p = list;
    char e[PATH_LEN];
    while (*p) {
        const char *s = p, *t;
        int l;
        while (*p && *p != '|') p++;
        t = p;
        if (*p) p++;
        while (s < t && (*s == ' ' || *s == '\t')) s++;
        while (t > s && (t[-1] == ' ' || t[-1] == '\t')) t--;
        l = (int)(t - s);
        if (l <= 0 || l >= PATH_LEN) continue;
        if (has_k(s, l)) {
            const char *k = cx.kvals;
            char kv[PATH_LEN];
            while (*k) {
                const char *ks = k;
                int kl;
                while (*k && *k != '|') k++;
                kl = (int)(k - ks);
                if (*k) k++;
                if (kl <= 0 || kl >= PATH_LEN) continue;
                memcpy(kv, ks, kl);
                kv[kl] = 0;
                if (expand(s, l, kv, e)) add_item(e, kind);
            }
        } else if (expand(s, l, NULL, e)) {
            add_item(e, kind);
        }
    }
}

/* is path (or a drawer above it) under p? */
static BOOL under(const char *path, const char *p)
{
    int l = (int)strlen(p);
    if (tf_strnicmp(path, p, l) != 0) return FALSE;
    if (path[l] == '/') return TRUE;
    return l > 0 && p[l - 1] == ':' && path[l] != 0;
}

/* top: path is named by a selected entry itself (not found while emptying
 * a drawer); a drawer emptied by an unselected kind does not protect it. */
static BOOL is_protected(const char *path, BOOL top)
{
    int i;
    for (i = 0; i < cx.n; i++) {
        const struct Item *it = &cx.items[i];
        if (it->kind != CLEAN_KEEP && (cx.mask & (1UL << it->kind))) continue;
        if (it->type == IT_EXACT) {
            if (!tf_strnicmp(path, it->path, -1) || under(path, it->path)) return TRUE;
        } else if (it->type == IT_CONTENTS) {
            if (!top && under(path, it->path)) return TRUE;
        } else {
            char par[PATH_LEN], comp[PATH_LEN];
            const char *rest;
            int pl, n = 0;
            parent_of(it->path, par);
            pl = (int)strlen(par);
            if (tf_strnicmp(path, par, pl) != 0) continue;
            rest = path + pl;
            if (pl > 0 && par[pl - 1] != ':') {
                if (*rest != '/') continue;
                rest++;
            }
            while (rest[n] && rest[n] != '/') { comp[n] = rest[n]; n++; }
            comp[n] = 0;
            if (n && ParsePatternNoCase(FilePart((STRPTR)it->path), (STRPTR)patbuf, sizeof patbuf) >= 0 &&
                MatchPatternNoCase((STRPTR)patbuf, (STRPTR)comp))
                return TRUE;
        }
    }
    return FALSE;
}

/* A drawer that may be emptied: not a volume root, not holding the browser. */
static BOOL safe_drawer(const char *path)
{
    BPTR d = Lock((STRPTR)path, SHARED_LOCK), p, l;
    BOOL ok;
    if (!d) return FALSE;
    p = ParentDir(d);
    ok = p != 0;
    if (p) UnLock(p);
    l = ok ? Lock((STRPTR)cx.progdir, SHARED_LOCK) : 0;
    while (l) {
        if (SameLock(l, d) == LOCK_SAME) {
            ok = FALSE;
            UnLock(l);
            break;
        }
        p = ParentDir(l);
        UnLock(l);
        l = p;
    }
    UnLock(d);
    return ok;
}

/* ---- deleting --------------------------------------------------------------- */

static struct Name *list_dir(const char *path)
{
    struct Name *head = NULL, *nn;
    struct FileInfoBlock *fib;
    BPTR l = Lock((STRPTR)path, SHARED_LOCK);
    if (!l) return NULL;
    fib = AllocDosObject(DOS_FIB, NULL);
    if (fib && Examine(l, fib) && fib->fib_DirEntryType > 0) {
        while (ExNext(l, fib)) {
            int nl = (int)strlen((char *)fib->fib_FileName);
            nn = AllocVec(sizeof *nn + nl, MEMF_ANY);
            if (!nn) break;
            nn->type = fib->fib_DirEntryType;
            nn->size = (ULONG)fib->fib_Size;
            strcpy(nn->name, (char *)fib->fib_FileName);
            nn->next = head;
            head = nn;
        }
    }
    if (fib) FreeDosObject(DOS_FIB, fib);
    UnLock(l);
    return head;
}

static void free_names(struct Name *n)
{
    while (n) {
        struct Name *x = n->next;
        FreeVec(n);
        n = x;
    }
}

static void remove_file(const char *path, ULONG size)
{
    if (!cx.dry) {
        if (!DeleteFile((STRPTR)path)) {
            if (IoErr() != ERROR_DELETE_PROTECTED ||
                !SetProtection((STRPTR)path, 0) || !DeleteFile((STRPTR)path)) {
                if (IoErr() != ERROR_OBJECT_NOT_FOUND) cx.c->failed++;
                return;
            }
        }
    }
    cx.c->files++;
    cx.c->bytes += size;
}

static void remove_dir(const char *path)
{
    if (cx.dry) return;
    if (!DeleteFile((STRPTR)path)) {
        LONG e = IoErr();
        /* not empty: something protected (or failed, counted) is inside */
        if (e != ERROR_DIRECTORY_NOT_EMPTY && e != ERROR_OBJECT_NOT_FOUND) cx.c->failed++;
    }
}

static void del_tree(const char *path, int depth);

static void del_object(const char *path, LONG type, ULONG size, int depth, BOOL top)
{
    if (is_protected(path, top)) return;
    if (type > 0) {
        del_tree(path, depth + 1);
        remove_dir(path);
    } else {
        remove_file(path, size);
    }
}

/* everything inside the drawer path */
static void del_tree(const char *path, int depth)
{
    struct Name *list, *n;
    char child[PATH_LEN];
    if (depth > DEPTH_MAX) { cx.c->failed++; return; }
    list = list_dir(path);
    for (n = list; n; n = n->next) {
        if (!join(path, n->name, child)) { cx.c->failed++; continue; }
        del_object(child, n->type, n->size, depth, FALSE);
    }
    free_names(list);
}

static void do_item(const struct Item *it)
{
    if (it->type == IT_CONTENTS) {
        if (dir_exists(it->path) && safe_drawer(it->path)) del_tree(it->path, 0);
    } else if (it->type == IT_EXACT) {
        BPTR l = Lock((STRPTR)it->path, SHARED_LOCK);
        struct FileInfoBlock *fib;
        LONG type = 0;
        ULONG size = 0;
        if (!l) return;
        fib = AllocDosObject(DOS_FIB, NULL);
        if (fib && Examine(l, fib)) {
            type = fib->fib_DirEntryType;
            size = (ULONG)fib->fib_Size;
        }
        if (fib) FreeDosObject(DOS_FIB, fib);
        UnLock(l);
        if (type > 0 && !safe_drawer(it->path)) return;
        if (type) del_object(it->path, type, size, 0, TRUE);
    } else {
        char par[PATH_LEN], child[PATH_LEN];
        struct Name *list, *n;
        parent_of(it->path, par);
        if (ParsePatternNoCase(FilePart((STRPTR)it->path), (STRPTR)patbuf, sizeof patbuf) != 1) return;
        list = list_dir(par);
        for (n = list; n; n = n->next) {
            if (!MatchPatternNoCase((STRPTR)patbuf, (STRPTR)n->name)) continue;
            if (!join(par, n->name, child)) { cx.c->failed++; continue; }
            if (n->type > 0 && !safe_drawer(child)) continue;
            del_object(child, n->type, n->size, 0, TRUE);
            /* del_object may have parsed other patterns into patbuf */
            ParsePatternNoCase(FilePart((STRPTR)it->path), (STRPTR)patbuf, sizeof patbuf);
        }
        free_names(list);
    }
}

/* ---- public ------------------------------------------------------------------ */

BOOL clean_known(const struct BrowserDef *d, int kind)
{
    return d && d->clean[kind][0] != 0;
}

static BOOL name_is(const char *name, const char *fp)
{
    return name && *name && tf_strnicmp(tf_filepart(name), fp, -1) == 0;
}

BOOL clean_running(const struct BrowserDef *d, const char *exe)
{
    const char *fp = tf_filepart(exe);
    struct Task *me = FindTask(NULL);
    struct List *lists[2];
    struct Node *n;
    BOOL found = FALSE;
    int i;

    lists[0] = &SysBase->TaskReady;
    lists[1] = &SysBase->TaskWait;
    Forbid();
    if (d && d->port[0] && FindPort((STRPTR)d->port)) found = TRUE;
    for (i = 0; i < 2 && !found; i++) {
        for (n = lists[i]->lh_Head; n->ln_Succ && !found; n = n->ln_Succ) {
            if ((struct Task *)n == me) continue;
            if (name_is(n->ln_Name, fp)) found = TRUE;
            else if (n->ln_Type == NT_PROCESS) {
                struct CommandLineInterface *cli =
                    (struct CommandLineInterface *)BADDR(((struct Process *)n)->pr_CLI);
                if (cli && cli->cli_Module && cli->cli_CommandName) {
                    UBYTE *b = (UBYTE *)BADDR(cli->cli_CommandName);
                    char name[PATH_LEN];
                    int l = b[0];
                    memcpy(name, b + 1, l);
                    name[l] = 0;
                    if (name_is(name, fp)) found = TRUE;
                }
            }
        }
    }
    Permit();
    return found;
}

void clean_run(const struct BrowserDef *d, const char *exe, ULONG mask, BOOL dry,
               struct CleanCount *c)
{
    struct Process *pr = (struct Process *)FindTask(NULL);
    APTR oldwin = pr->pr_WindowPtr;
    int k, i;

    if (!d || strlen(exe) >= PATH_LEN) return;
    memset(&cx, 0, sizeof cx);
    cx.mask = mask;
    cx.dry = dry;
    cx.c = c;
    strcpy(cx.progdir, exe);
    *PathPart((STRPTR)cx.progdir) = 0;

    pr->pr_WindowPtr = (APTR)-1;            /* no "insert volume" requesters */
    read_prefs(d);
    for (k = 0; k < CLEAN_KINDS; k++) add_list(d->clean[k], k);
    for (i = 0; i < cx.n; i++)
        if (cx.items[i].kind != CLEAN_KEEP && (mask & (1UL << cx.items[i].kind)))
            do_item(&cx.items[i]);
    pr->pr_WindowPtr = oldwin;
}
