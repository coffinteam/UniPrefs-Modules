/* DefaultIcons - the file types of the default icons (ENV:DefIcons.prefs): a
 * tree of types, each with the rules that recognise a file, and the icons
 * ENVARC:sys/def_<type>.info. Page of the AmigaOS 3.2.3 editor
 * Prefs/DefaultIcons 47.21, its texts from Sys/prefs.catalog by its numbers.
 * Every action does what the editor's code does; the addresses in the
 * comments are offsets in its code hunk (docs/defaulticons-os323-spec-2026-11-24.md).
 *
 * The file is an AmigaDOS load file of one data hunk, which the editor reads
 * with LoadSeg (0x57b2) and writes itself (0x5e56):
 *   000003F3 00000000 00000001 00000000 00000000 n 000003EA n  data  000003F2
 *   data   := type tree 0x00                          (padded with 0 to n longs)
 *   tree   := type [0x01 tree 0x02] [tree]           (0x01: children of the type before)
 *   type   := name 0x00 rule* 0x00
 *   rule   := 0x01 off.w len.b data   contains, at the offset  (len < 0: any case)
 *           | 0x02 len.b data         contains, anywhere
 *           | 0x03 len.b data         contains, after spaces
 *           | 0x04 size.l             file size
 *           | 0x05 pattern 0x00       file name
 *           | 0x06 mask.l bits.l      file attributes
 *           | 0x07 or | 0x08 is ASCII | 0x14 container of sub filetypes
 * The first type is the root, "project" in a new file; the page lists its
 * sub-types. Save writes ENVARC: then ENV:, Use writes ENV:, changed or not;
 * the icons are copied, deleted or edited at once (MK_ACTION).
 *
 * CLI (0.2): UniPrefs DefaultIcons_OS323 [FROM=file] USE|SAVE reads FROM (default ENV:DefIcons.prefs) and
 * writes ENV: (USE) or ENVARC: then ENV: (SAVE) without a window, as the editor's CLI (di323_cli below).
 */
#include "kit.h"

#ifndef AP_NO_GUI
#include <workbench/workbench.h>
#include <workbench/icon.h>
#include <dos/dostags.h>
#include <libraries/asl.h>
#define __NOLIBBASE__
#include <proto/icon.h>
#include <proto/wb.h>
#define CATALOG "Sys/prefs.catalog"
#define T(id, s) TR(id, s)
#else
#define T(id, s) (s)
#endif

#define ENVFILE "ENV:DefIcons.prefs"
#define ARCFILE "ENVARC:DefIcons.prefs"

/* ---- the tree (also built into the host tests) ------------------------------------ */

#include "di323.h"

#define ALEN(a) ((a)->len < 0 ? -(int)(a)->len : (int)(a)->len)

static char *sdup(const char *s, int n)
{
    char *d = malloc(n + 1);
    if (d) { memcpy(d, s, n); d[n] = 0; }
    return d;
}

static void act_clear(DiAct *a)
{
    free(a->data);
    free(a->pat);
}

DiNode *di323_node(const char *name)
{
    DiNode *n = calloc(1, sizeof(*n));
    if (n && !(n->name = sdup(name, strlen(name)))) { free(n); n = NULL; }
    return n;
}

/* n, its children and the types after it */
void di323_free(DiNode *n)
{
    while (n) {
        DiNode *nx = n->next;
        int i;
        di323_free(n->child);
        for (i = 0; i < n->nact; i++) act_clear(&n->act[i]);
        free(n->act);
        free(n->name);
        free(n);
        n = nx;
    }
}

static int act_copy(DiAct *d, const DiAct *s)
{
    *d = *s;
    d->data = NULL;
    d->pat = NULL;
    if (s->data && !(d->data = malloc(ALEN(s) + 1))) return 0;
    if (s->data) memcpy(d->data, s->data, ALEN(s));
    if (s->pat && !(d->pat = sdup(s->pat, strlen(s->pat)))) return 0;
    return 1;
}

/* a copy of n, its children and the types after it (0x6292) */
DiNode *di323_dup(const DiNode *n, DiNode *parent)
{
    DiNode *first = NULL, **link = &first;
    for (; n; n = n->next) {
        DiNode *c = di323_node(n->name);
        int i;
        if (!c) goto fail;
        *link = c;
        link = &c->next;
        c->parent = parent;
        if (n->nact && !(c->act = calloc(n->nact, sizeof(DiAct)))) goto fail;
        for (i = 0; i < n->nact; i++, c->nact++)
            if (!act_copy(&c->act[i], &n->act[i])) { c->nact++; goto fail; }
        if (n->child && !(c->child = di323_dup(n->child, c))) goto fail;
    }
    return first;
fail:
    di323_free(first);
    return NULL;
}

/* the default (0x575e): one type, "project", without rules */
DiNode *di323_default(void) { return di323_node("project"); }

static unsigned long get32(const unsigned char *p)
{
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | p[3];
}
static void put32(unsigned char *p, unsigned long v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

/* the parser: a type (0x595e) */
static int p_type(const unsigned char *d, long end, long *ip, DiNode **out)
{
    long i = *ip, j;
    DiNode *t;
    for (j = i; j < end && d[j]; j++) ;
    if (j >= end) return 212;
    if (!(t = calloc(1, sizeof(*t))) || !(t->name = sdup((const char *)d + i, j - i))) { free(t); return 103; }
    *out = t;
    i = j + 1;
    for (;;) {
        DiAct *a, *na;
        int c, n;
        if (i >= end) return 212;
        if ((c = d[i++]) == 0) break;
        if (!(na = realloc(t->act, (t->nact + 1) * sizeof(DiAct)))) return 103;
        t->act = na;
        a = &t->act[t->nact++];
        memset(a, 0, sizeof(*a));
        a->type = c;
        switch (c) {
        case 1: case 2: case 3:
            if (c == 1) {
                if (i + 2 > end) return 212;
                a->off = (unsigned short)((d[i] << 8) | d[i + 1]);
                i += 2;
            }
            if (i >= end) return 212;
            a->len = (signed char)d[i++];
            n = ALEN(a);
            if (i + n > end) return 212;
            if (!(a->data = malloc(n + 1))) return 103;
            memcpy(a->data, d + i, n);
            i += n;
            break;
        case 4:
            if (i + 4 > end) return 212;
            a->size = get32(d + i); i += 4;
            break;
        case 5:
            for (j = i; j < end && d[j]; j++) ;
            if (j >= end) return 212;
            if (!(a->pat = sdup((const char *)d + i, j - i))) return 103;
            i = j + 1;
            break;
        case 6:
            if (i + 8 > end) return 212;
            a->mask = get32(d + i); a->bits = get32(d + i + 4); i += 8;
            break;
        case 7: case 8: case 20:
            break;
        default:                           /* 9-19, 21-255 (0x5c1e) */
            return 212;
        }
    }
    *ip = i;
    return 0;
}

/* a level of the tree (0x58a4): 0x00 ends every level (not taken), 0x02 this
 * one; 0x01 opens the children of the type before. *first = its types */
static int p_level(const unsigned char *d, long end, long *ip, DiNode *parent, DiNode **first)
{
    DiNode *last = NULL, **link = first;
    int r;
    *first = NULL;
    for (;;) {
        if (*ip >= end) return 212;
        switch (d[*ip]) {
        case 0: return 0;
        case 2: (*ip)++; return 0;
        case 1:
            if (!last) return 212;
            (*ip)++;
            if ((r = p_level(d, end, ip, last, &last->child)) != 0) return r;
            if (!last->child) return 212;     /* no type inside: the editor fails (0x5900) */
            break;
        default: {
            DiNode *t = NULL;
            r = p_type(d, end, ip, &t);
            if (t) { t->parent = parent; *link = t; link = &t->next; last = t; }
            if (r) return r;
        }
        }
    }
}

/* the file as LoadSeg gives it to the editor: hunk 0, as big as the
 * header says; NULL when it is no load file */
static unsigned char *seg0(const unsigned char *f, unsigned long len, long *size)
{
    unsigned long p = 4, n, first, last, sz, t, c;
    unsigned char *m;
    if (len < 24 || get32(f) != 0x3f3) return NULL;
    while (p + 4 <= len && (n = get32(f + p)) != 0) { if (n > len / 4) return NULL; p += 4 + 4 * n; }
    p += 4;
    if (p + 12 > len) return NULL;
    first = get32(f + p + 4); last = get32(f + p + 8); p += 12;
    if (last < first || last - first >= len / 4 || p + 4 * (last - first + 1) > len) return NULL;
    sz = get32(f + p);
    if ((sz & 0xc0000000UL) == 0xc0000000UL) p += 4;
    p += 4 * (last - first + 1);
    sz = (sz & 0x3fffffffUL) * 4;
    if (sz > len * 4 + 64 || !(m = calloc(1, sz + 1))) return NULL;
    for (;;) {
        if (p + 4 > len) { free(m); return NULL; }
        t = get32(f + p) & 0x3fffffffUL;
        if (t == 0x3e9 || t == 0x3ea || t == 0x3eb) break;
        if (t != 0x3e7 && t != 0x3e8 && t != 0x3f0) { free(m); return NULL; }
        if (p + 8 > len) { free(m); return NULL; }
        c = get32(f + p + 4);
        if (c > len / 4) { free(m); return NULL; }
        p += 8 + 4 * c;
    }
    if (t != 0x3eb) {
        c = get32(f + p + 4) * 4;
        if (p + 8 + c > len) { free(m); return NULL; }
        memcpy(m, f + p + 8, c < sz ? c : sz);
    }
    *size = (long)sz;
    return m;
}

/* the editor's load (0x57b2): a file that is no load file, or whose data
 * starts with 0, gives the default; 0 = *out set, else the DOS error (212,
 * 103) and *out NULL. Several top-level types are kept, one after the other. */
int di323_load(const unsigned char *f, unsigned long len, DiNode **out)
{
    long size = 0, i = 0;
    unsigned char *d = f ? seg0(f, len, &size) : NULL;
    int r;
    *out = NULL;
    if (!d || size <= 0 || !d[0]) {
        free(d);
        return (*out = di323_default()) != NULL ? 0 : 103;
    }
    r = p_level(d, size, &i, NULL, out);
    free(d);
    if (!r && !*out) r = 212;
    if (r) { di323_free(*out); *out = NULL; }
    return r;
}

/* a type as the editor writes it (0x5c82) */
static long w_type(unsigned char *d, const DiNode *t)
{
    long i = 0;
    int k, n;
    if (d) strcpy((char *)d, t->name);
    i += strlen(t->name) + 1;
    for (k = 0; k < t->nact; k++) {
        const DiAct *a = &t->act[k];
        n = ALEN(a);
        switch (a->type) {
        case 1:
            if (d) { d[i] = 1; d[i + 1] = a->off >> 8; d[i + 2] = (unsigned char)a->off; d[i + 3] = a->len;
                     memcpy(d + i + 4, a->data, n); }
            i += 4 + n;
            break;
        case 2: case 3:
            if (d) { d[i] = a->type; d[i + 1] = a->len; memcpy(d + i + 2, a->data, n); }
            i += 2 + n;
            break;
        case 4:
            if (d) { d[i] = 4; put32(d + i + 1, a->size); }
            i += 5;
            break;
        case 5:
            if (d) { d[i] = 5; strcpy((char *)d + i + 1, a->pat); }
            i += 2 + strlen(a->pat);
            break;
        case 6:
            if (d) { d[i] = 6; put32(d + i + 1, a->mask); put32(d + i + 5, a->bits); }
            i += 9;
            break;
        default:
            if (d) d[i] = (unsigned char)a->type;
            i++;
        }
    }
    if (d) d[i] = 0;
    return i + 1;
}

/* the tree in the order the editor walks it (0x5eb6): 0x01 before the
 * children of a type, 0x02 after them, 0x00 at the end */
static long w_tree(unsigned char *d, const DiNode *root)
{
    const DiNode *t = root;
    long i = 0;
    int back = 0;
    while (t) {
        if (!back) i += w_type(d ? d + i : NULL, t);
        if (t->child && !back) {
            if (d) d[i] = 1;
            i++;
            t = t->child;
        } else if (t->next) {
            t = t->next;
            back = 0;
        } else {
            if (t->parent) { if (d) d[i] = 2; i++; }
            t = t->parent;
            back = 1;
        }
    }
    if (d) d[i] = 0;
    return i + 1;
}

/* the whole file (0x5e56): the header of 0x5768, the data padded to longs, HUNK_END */
unsigned char *di323_build(const DiNode *root, unsigned long *len)
{
    long n = w_tree(NULL, root), pad = (n + 3) & ~3L;
    unsigned char *f = calloc(1, 32 + pad + 4);
    if (!f) return NULL;
    put32(f, 0x3f3); put32(f + 8, 1);
    put32(f + 20, pad / 4); put32(f + 24, 0x3ea); put32(f + 28, pad / 4);
    w_tree(f + 32, root);
    put32(f + 32 + pad, 0x3f2);
    *len = 32 + pad + 4;
    return f;
}

/* the text of a contains rule (0x1e06): printable as is, the rest \xhh, room for max - 1 */
void di323_escape(char *dst, const unsigned char *s, int n, int max)
{
    int room = max, k = 0;
    while (n-- > 0) {
        unsigned char c = *s++;
        if (c >= 0x20 && c <= 0x7e) {
            if (room <= 1) break;
            dst[k++] = c;
            room--;
        } else {
            if (room <= 4) break;
            k += sprintf(dst + k, "\\x%02lx", (unsigned long)c);
            room -= 4;
        }
    }
    dst[k] = 0;
}

static int hexdig(int c)
{
    if (c >= 'A' && c <= 'Z') c += 32;
    c -= '0';
    if (c > 9) c -= 39;
    return c >= 0 && c <= 15 ? c : -1;
}

/* the bytes of that text (0x1e82): \xhh is a byte; a \x not followed by a hex
 * digit gives that character. The editor checks the first digit twice, not
 * the second, and reads past the end after a "\x" or "\xh" at the end of
 * the text (bugs 2, 3): here an incomplete \x is taken as it is written. */
int di323_unescape(const char *s, unsigned char *dst)
{
    int n = 0, h1, h2;
    while (*s) {
        if (s[0] == '\\' && s[1] == 'x' && s[2] && (h1 = hexdig((unsigned char)s[2])) >= 0) {
            if (s[3] && (h2 = hexdig((unsigned char)s[3])) >= 0) { dst[n++] = (unsigned char)(h1 * 16 + h2); s += 4; continue; }
            while (*s) dst[n++] = (unsigned char)*s++;   /* "\xh" + something else: as written */
            break;
        }
        if (s[0] == '\\' && s[1] == 'x' && s[2] && hexdig((unsigned char)s[2]) < 0) { dst[n++] = (unsigned char)s[2]; s += 3; continue; }
        dst[n++] = (unsigned char)*s++;
    }
    return n;
}

static int lower(int c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7)) c += 32;
    return c;
}

/* a pattern as the file-name field shows it (0x6060): the tokens of
 * ParsePatternNoCase back to characters, everything in lower case */
void di323_patshow(const char *pat, char *dst, int max)
{
    static const char *const tok[11] = { "#?", "?", "(", "|", ")", "~", " ", "^", "[]", "[", "]" };
    int k = 0;
    const unsigned char *p = (const unsigned char *)pat;
    for (; *p && *p != 0x8b; p++) {
        const char *s;
        char one[2];
        if (*p >= 0x80 && *p <= 0x8a) s = tok[*p - 0x80];
        else { one[0] = (char)lower(*p); one[1] = 0; s = one; }
        while (*s && k < max - 1) dst[k++] = (char)lower((unsigned char)*s++);
    }
    dst[k] = 0;
}

/* a line of the rule list (0x204c) */
void di323_ruletext(const DiAct *a, char *buf, int max)
{
    char esc[130];
    switch (a->type) {
    case 1: case 2: case 3:
        di323_escape(esc, a->data, ALEN(a), 125);
        snprintf(buf, max, "%s \"%s\" ", T(53014, "Contains"), esc);
        if (a->type == 1)
            snprintf(buf + strlen(buf), max - strlen(buf), "%s %ld", T(53008, "At Offset:"), (long)a->off);
        else {
            if (a->type == 3) snprintf(buf + strlen(buf), max - strlen(buf), "%s ", T(53010, "After spaces"));
            if (a->len > 0) snprintf(buf + strlen(buf), max - strlen(buf), "%s", T(53050, "Case Sensitive"));
        }
        break;
    case 4: snprintf(buf, max, "%s %ld", T(53015, "File size"), (long)a->size); break;
    case 5: snprintf(buf, max, "%s %s", T(53016, "Filename"), a->pat); break;
    case 6: snprintf(buf, max, "%s", T(53017, "File attributes")); break;
    case 7: snprintf(buf, max, "%s", T(53018, "       Or")); break;
    case 8: snprintf(buf, max, "%s", T(53019, "Is ASCII")); break;
    case 20: snprintf(buf, max, "%s", T(53020, "Container of sub filetypes")); break;
    default: snprintf(buf, max, "Unknown"); break;
    }
}

/* the types the page lists (0x1c34): the root's sub-types, depth first (arr NULL: counted) */
int di323_flat(DiNode *root, DiNode **arr, int *depth, int max)
{
    DiNode *t = root ? root->child : NULL;
    int n = 0, dp = 0;
    while (t && (!arr || n < max)) {
        if (arr) { arr[n] = t; if (depth) depth[n] = dp; }
        n++;
        if (t->child) { t = t->child; dp++; continue; }
        while (t && !t->next) { t = t->parent; dp--; if (t == root) t = NULL; }
        if (t) t = t->next;
    }
    return n;
}

/* a type out of the tree (0x61ae), where it was into *pos */
void di323_unlink(DiNode *n, DiPos *pos)
{
    DiNode *p = n->parent, *s;
    if (p->child == n) { pos->ref = p; pos->after = 0; p->child = n->next; }
    else {
        for (s = p->child; s->next != n; s = s->next) ;
        pos->ref = s; pos->after = 1; s->next = n->next;
    }
    n->next = NULL;
}

/* and back (0x61e8) */
void di323_link(DiNode *n, const DiPos *pos)
{
    if (pos->after) { n->next = pos->ref->next; n->parent = pos->ref->parent; pos->ref->next = n; }
    else { n->next = pos->ref->child; n->parent = pos->ref; pos->ref->child = n; }
}

/* the arrows: where an unlinked type goes; returns how far its list line
 * moves (0, 1), or -1 = not moved. Up (0x60ee): into the type above (after
 * its last sub-type), or out before its parent. Down (0x6158): into the type
 * below, or out after its parent; the editor also moves the last type out of
 * the root, where it is lost (bug 7): refused here. */
int di323_up(DiPos *pos)
{
    DiNode *a, *g, *s;
    if (pos->after) {
        a = pos->ref;
        while (a->child) for (a = a->child; a->next; a = a->next) ;
        pos->after = a != pos->ref;
        pos->ref = a;
        return 0;
    }
    if (!(g = pos->ref->parent)) return -1;
    if (g->child == pos->ref) { pos->ref = g; pos->after = 0; return 1; }
    for (s = g->child; s->next != pos->ref; s = s->next) ;
    pos->ref = s; pos->after = 1;
    return 1;
}

int di323_down(DiPos *pos)
{
    DiNode *y = pos->after ? pos->ref->next : pos->ref->child, *p = pos->after ? pos->ref->parent : pos->ref;
    if (y) { pos->ref = y; pos->after = 0; return 1; }
    if (!p || !p->parent) return -1;
    pos->ref = p; pos->after = 1;
    return 0;
}

/* a new rule (0x6542): a contains rule is "at offset 0", empty, any case */
int di323_addrule(DiNode *t, int at, int type)
{
    DiAct *na = realloc(t->act, (t->nact + 1) * sizeof(DiAct)), *a;
    if (!na) return 0;
    t->act = na;
    if (at < 0) at = 0;
    if (at > t->nact) at = t->nact;
    memmove(&na[at + 1], &na[at], (t->nact - at) * sizeof(DiAct));
    t->nact++;
    a = &na[at];
    memset(a, 0, sizeof(*a));
    a->type = (unsigned short)type;
    if (type >= 1 && type <= 3) a->data = calloc(1, 1);
    if (type == 5) a->pat = calloc(1, 1);
    return 1;
}

void di323_delrule(DiNode *t, int at)
{
    if (at < 0 || at >= t->nact) return;
    act_clear(&t->act[at]);
    memmove(&t->act[at], &t->act[at + 1], (t->nact - at - 1) * sizeof(DiAct));
    t->nact--;
}

/* the kinds the "Select which rule" list offers (0x3dea) */
const unsigned short di323_kinds[7] = { 1, 4, 5, 6, 7, 8, 20 };

/* ---- the CLI (the 3.2.3 frame: ReadArgs 0x324, start 0x3c8..0x43c) ---------------------------------- */

#define CLI_LOADFAIL "DefIcons: Cannot load preferences because"   /* 0x5788, PrintFault's header (0x585e) */

/* the file as 0x5e56 writes it: Open MODE_NEWFILE, no protection change; 0 = failed */
static int cli_save(const char *path, const unsigned char *b, unsigned long len)
{
#ifndef AP_NO_GUI
    BPTR fh = Open((STRPTR)path, MODE_NEWFILE);
    int ok;
    if (!fh) return 0;
    ok = Write(fh, (APTR)b, (LONG)len) == (LONG)len;
    return Close(fh) && ok;
#else
    return io_save(path, b, (u32)len);
#endif
}

static void cli_line(char *msg, int msglen, const char *text)
{
    int n = (int)strlen(msg);
    snprintf(msg + n, msglen - n, "%s%s", n ? "\n" : "", text);
}

/* UniPrefs DefaultIcons_OS323 [FROM=file] USE|SAVE (the descriptor's cli, MF_EXT), as the editor's CLI: the
 * tree = the defaults (0x3c8), then FROM or ENV:DefIcons.prefs is read (0x3d4..0x3ec, load 0x24f0 -> 0x57b2): a
 * file LoadSeg cannot load gives the default tree, its DOS error other than 205 printed to the CLI after "DefIcons:
 * Cannot load preferences because" (0x583a..0x585e); a parse fault (0x24f0 returns 4) shows "Error processing IFF
 * file" (catalog 27, 0x54a8; for ENV: too: 1408(a4), tested at 0x3f4, is never set) and the tree is the defaults
 * again (0x400). Then SAVE (command 2, 0xbbc): ENVARC:DefIcons.prefs, and only when that worked ENV:DefIcons.prefs;
 * USE (command 8, 0xbe2): ENV:DefIcons.prefs; a failed write shows the same message (0xca0). The original's RC is
 * 0 then (d7 = 0 at 0x426/0x43a; 1408(a4) is never set): here a file not written gives 20. FROM alone (save 2):
 * the original opens its window for it (mode 0), so does UniPrefs (the page). */
static int di323_cli(const char *from, int save, char *msg, int msglen)
{
    if (save == 2) return -1;                   /* FROM alone: the editor opens its window, nothing written */
    const char *src = from ? from : ENVFILE;
    char line[200];
    unsigned char *b = NULL, *out;
    u32 len = 0;
    unsigned long olen;
    long sz;
    DiNode *n = NULL;
    int rc = 0;
    msg[0] = 0;
    if (!io_load(src, &b, &len)) {
#ifndef AP_NO_GUI
        LONG e = IoErr();
        if (e != ERROR_OBJECT_NOT_FOUND && Fault(e, (STRPTR)CLI_LOADFAIL, (STRPTR)line, sizeof(line))) cli_line(msg, msglen, line);
#endif
        b = NULL;
    } else {
        unsigned char *d = seg0(b, len, &sz);
        if (!d) {                          /* LoadSeg refuses it: the default tree; its error (121 assumed: OPEN) */
#ifndef AP_NO_GUI
            if (Fault(ERROR_FILE_NOT_OBJECT, (STRPTR)CLI_LOADFAIL, (STRPTR)line, sizeof(line))) cli_line(msg, msglen, line);
#else
            snprintf(line, sizeof(line), "%s: file is not executable", CLI_LOADFAIL);
            cli_line(msg, msglen, line);
#endif
            free(b);
            b = NULL;
        }
        free(d);
    }
    if (di323_load(b, len, &n)) {          /* a parse fault: the message (bug 1: the original prints no name) */
        snprintf(line, sizeof(line), T(27, "Error processing IFF file\n%s"), src);
        cli_line(msg, msglen, line);
        n = di323_default();
    }
    free(b);
    if (!n || !(out = di323_build(n, &olen))) {
        di323_free(n);
        cli_line(msg, msglen, T(24, "Not enough memory"));
        return 20;
    }
    if (save && !cli_save(ARCFILE, out, olen)) {
        snprintf(line, sizeof(line), T(27, "Error processing IFF file\n%s"), ARCFILE);
        cli_line(msg, msglen, line);
        rc = 20;
    } else if (!cli_save(ENVFILE, out, olen)) {
        snprintf(line, sizeof(line), T(27, "Error processing IFF file\n%s"), ENVFILE);
        cli_line(msg, msglen, line);
        rc = 20;
    }
    free(out);
    di323_free(n);
    return rc;
}

#ifndef AP_NO_GUI

/* ---- the page ---------------------------------------------------------------------- */

static struct Library *IconBase, *WorkbenchBase;
static DiNode *root, *start;
static unsigned char *snap;
static unsigned long snaplen;
static Object *tlist, *tname, *tdel, *tup, *tdown, *iconbtn, *ichange, *inote, *advpage, *rlist, *rnew, *rdel,
              *rup, *rdown, *panel, *c_case, *c_str, *c_where, *c_off, *f_pat, *f_size, *f_prot[7];
static DiNode **flat;
static int *depth;                         /* of each line of flat */
static int nflat, tsel = -1, rsel = -1, adv, quiet;
static struct DiskObject *dob;
static int own_icon = 1;                   /* 22(a4): the type's own icon (else its parent's, or none) */
static struct MUI_CustomClass *icon_mcc;
#define DISPATCH(name) static ULONG name(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"), \
                                         register Msg msg __asm("a1"))

static DiNode *cur(void) { return tsel >= 0 && tsel < nflat ? flat[tsel] : NULL; }

static void report(const char *fmt, const char *arg)
{
    MUI_Request(app, win, 0, (STRPTR)T(53000, "Default Icons Preferences"), (STRPTR)T(22, "OK"), (STRPTR)fmt, (ULONG)arg);
}

static unsigned char *file_read(const char *path, unsigned long *len)
{
    u8 *b = NULL;
    u32 l = 0;
    if (!io_load(path, &b, &l)) return NULL;
    *len = l;
    return b;
}

static int file_write(const char *path, const unsigned char *b, unsigned long len)
{
    BPTR fh = Open((STRPTR)path, MODE_NEWFILE);
    int ok;
    if (!fh) return 0;
    ok = Write(fh, (APTR)b, len) == (LONG)len;
    Close(fh);
    return ok;
}

/* a file into the tree (0x24f0): a missing file is the default; on an error the
 * tree stays as it was (the editor kept none, bug 5) and 0 is returned */
static int load(const char *path, int tell)
{
    unsigned long len = 0;
    unsigned char *b = file_read(path, &len);
    DiNode *n = NULL;
    int r = di323_load(b, len, &n);
    free(b);
    if (r) {
        if (tell) report(T(27, "Error processing IFF file\n%s"), path);
        return 0;
    }
    di323_free(root);
    root = n;
    return 1;
}

static int changed(void)
{
    unsigned long l;
    unsigned char *now = di323_build(root, &l);
    int d = !now || !snap || l != snaplen || memcmp(now, snap, l);
    free(now);
    return d;
}

static void snapshot(void)
{
    free(snap);
    snap = di323_build(root, &snaplen);
}

/* ---- the icon ---------------------------------------------------------------------- */

static void icon_load(void)                /* 0x2474: the type's icon, else its parent's... */
{
    DiNode *t = cur();
    char path[300];
    if (dob) { FreeDiskObject(dob); dob = NULL; }
    own_icon = 1;
    for (; t && IconBase; t = t->parent) {
        snprintf(path, sizeof(path), "ENVARC:sys/def_%s", t->name);
        if ((dob = GetIconTagList((STRPTR)path, NULL)) != NULL) break;
        own_icon = 0;
    }
    set(inote, MUIA_Text_Contents, (ULONG)(own_icon ? "" : T(53047, "Icon doesn't exist. Will show parent icon.")));
    if (iconbtn) MUI_Redraw(iconbtn, MADF_DRAWOBJECT);
}

DISPATCH(icon_dispatch)
{
    if (msg->MethodID == MUIM_AskMinMax) {
        struct MUI_MinMax *mm;
        ULONG r = DoSuperMethodA(cl, obj, msg);
        int w = 54 * 2, h = 24 * 2;            /* the gadget: 54 x 24 design units (0x178e) */
        mm = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
        mm->MinWidth += w; mm->DefWidth += w; mm->MaxWidth += MUI_MAXMAX;
        mm->MinHeight += h; mm->DefHeight += h; mm->MaxHeight += MUI_MAXMAX;
        return r;
    }
    if (msg->MethodID == MUIM_Draw) {
        ULONG r = DoSuperMethodA(cl, obj, msg);
        if ((((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) && dob && IconBase) {
            struct Rectangle rc;
            APTR clip;
            LONG x = _mleft(obj), y = _mtop(obj);
            if (GetIconRectangleA(NULL, dob, NULL, &rc, NULL)) {
                int iw = rc.MaxX - rc.MinX + 1, ih = rc.MaxY - rc.MinY + 1;
                if (iw < _mwidth(obj)) x += (_mwidth(obj) - iw) / 2;    /* centred (bug 9) */
                if (ih < _mheight(obj)) y += (_mheight(obj) - ih) / 2;
                x -= rc.MinX; y -= rc.MinY;
            }
            clip = MUI_AddClipping(muiRenderInfo(obj), _mleft(obj), _mtop(obj), _mwidth(obj), _mheight(obj));
            DrawIconState(_rp(obj), dob, NULL, x, y, IDS_NORMAL, ICONDRAWA_Borderless, TRUE, TAG_DONE);
            MUI_RemoveClipping(muiRenderInfo(obj), clip);
        }
        return r;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static void sleep_app(int on) { set(app, MUIA_Application_Sleep, on ? TRUE : FALSE); }

static void run(const char *cmd)           /* SystemTagList, as the editor runs it */
{
    sleep_app(1);
    SystemTagList((STRPTR)cmd, NULL);
    sleep_app(0);
}

/* a click on the icon (0x3bb4): its Information window. The editor opens it
 * also for a parent's icon, on a file that does not exist (bug 10) */
static void icon_info(void)
{
    char name[300];
    BPTR lock;
    struct Screen *scr = NULL;
    if (!cur() || !dob || !own_icon || !WorkbenchBase) return;
    if (!(lock = Lock((STRPTR)"ENVARC:sys/", ACCESS_READ))) return;
    snprintf(name, sizeof(name), "def_%s", cur()->name);
    get(win, MUIA_Window_Screen, &scr);
    sleep_app(1);
    WBInfo(lock, (STRPTR)name, scr);
    sleep_app(0);
    UnLock(lock);
}

static int exists(const char *path)
{
    BPTR l = Lock((STRPTR)path, ACCESS_READ);
    if (l) UnLock(l);
    return l != 0;
}

/* Copy From Parent (0x36c4): the nearest parent that has an icon; without
 * one the editor reads a NULL pointer (bug 11): nothing here */
static void icon_from_parent(void)
{
    DiNode *t = cur(), *p;
    char path[300], cmd[700];
    if (!t) return;
    for (p = t->parent; p; p = p->parent) {
        snprintf(path, sizeof(path), "ENVARC:sys/def_%s.info", p->name);
        if (exists(path)) break;
    }
    if (!p) { DisplayBeep(NULL); return; }
    snprintf(cmd, sizeof(cmd), "c:copy \"ENVARC:sys/def_%s.info\" \"ENVARC:sys/def_%s.info\"", p->name, t->name);
    run(cmd);
    icon_load();
}

static void icon_edit(void)                /* 0x3752 */
{
    char cmd[400];
    if (!cur()) return;
    snprintf(cmd, sizeof(cmd), "SYS:Tools/IconEdit \"ENVARC:sys/def_%s.info\"", cur()->name);
    run(cmd);
    icon_load();
}

static void icon_delete(void)              /* 0x379a */
{
    char path[300];
    if (!cur()) return;
    snprintf(path, sizeof(path), "ENVARC:sys/def_%s.info", cur()->name);
    if (DeleteFile((STRPTR)path)) icon_load();
}

/* Import (0x37e4): a file requester for #?.info, the file copied. The editor
 * puts a '/' after a drawer that ends in ':' (bug 12): AddPart here */
static void icon_import(void)
{
    struct FileRequester *fr;
    char pat[20], src[400], cmd[800];
    if (!cur()) return;
    ParsePatternNoCase((STRPTR)"#?.info", (STRPTR)pat, sizeof(pat));
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return;
    sleep_app(1);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), ASLFR_AcceptPattern, (ULONG)pat, TAG_DONE)) {
        snprintf(src, sizeof(src), "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)src, fr->fr_File, sizeof(src));
        snprintf(cmd, sizeof(cmd), "c:copy \"%s\" \"ENVARC:sys/def_%s.info\"", src, cur()->name);
        sleep_app(0);
        run(cmd);
        icon_load();
    } else sleep_app(0);
    MUI_FreeAslRequest(fr);
}

/* Change Icon... (0x41cc) */
static void icon_change(void)
{
    LONG r;
    if (!cur()) return;
    if (own_icon && dob) {
        r = MUI_Request(app, win, 0, (STRPTR)T(53000, "Default Icons Preferences"),
                        (STRPTR)T(53052, "Delete it|Import another...|Open it in IconEdit|Cancel"), (STRPTR)"%s",
                        (ULONG)T(53051, "Please note that you can change the icon properties\nby clicking on the icon.\n\n"
                                        "But here you can:"));
        if (r == 1) icon_delete();
        else if (r == 2) icon_import();
        else if (r == 3) icon_edit();
    } else {
        r = MUI_Request(app, win, 0, (STRPTR)T(53000, "Default Icons Preferences"),
                        (STRPTR)T(53054, "Copy From Parent|Import...|Cancel"), (STRPTR)"%s",
                        (ULONG)T(53053, "The filetype currently doesn't have an icon\nWhat do you want to do?"));
        if (r == 1) icon_from_parent();
        else if (r == 2) icon_import();
    }
}

/* ---- the rules ---------------------------------------------------------------------- */

static const char *wherelab[4], *protlab[7][4];

static void panel_show(void)               /* 0x2cf6: the settings of the rule chosen */
{
    DiNode *t = cur();
    DiAct *a = t && rsel >= 0 && rsel < t->nact ? &t->act[rsel] : NULL;
    int pg = 0, i;
    static const int bit[7] = { 3, 2, 1, 0, 6, 4, 5 };
    char buf[300];
    quiet++;
    if (a) switch (a->type) {
    case 1: case 2: case 3:
        pg = 1;
        set(c_case, MUIA_Selected, a->len > 0);
        di323_escape(buf, a->data, ALEN(a), 125);
        set(c_str, MUIA_String_Contents, (ULONG)buf);
        set(c_where, MUIA_Cycle_Active, a->type == 1 ? 2 : a->type == 3 ? 1 : 0);
        set(c_off, MUIA_String_Integer, a->type == 1 ? (LONG)a->off : 0);
        set(c_off, MUIA_Disabled, a->type != 1);
        break;
    case 5:
        pg = 2;
        di323_patshow(a->pat, buf, sizeof(buf));
        set(f_pat, MUIA_String_Contents, (ULONG)buf);
        break;
    case 4:
        pg = 3;
        set(f_size, MUIA_String_Integer, (LONG)a->size);
        break;
    case 6:
        pg = 4;
        for (i = 0; i < 7; i++) {
            unsigned long m = 1UL << bit[i];
            set(f_prot[i], MUIA_Cycle_Active, !(a->mask & m) ? 0 : (a->bits & m) ? 2 : 1);
        }
        break;
    }
    set(panel, MUIA_Group_ActivePage, pg);
    quiet--;
}

static void rules_fill(int sel)            /* 0x204c */
{
    DiNode *t = cur();
    int i, n = t ? t->nact : 0;
    char line[300];
    if (!adv) return;
    quiet++;
    set(rlist, MUIA_List_Quiet, TRUE);
    DoMethod(rlist, MUIM_List_Clear);
    for (i = 0; i < n; i++) {
        di323_ruletext(&t->act[i], line, sizeof(line));
        DoMethod(rlist, MUIM_List_InsertSingle, (ULONG)line, MUIV_List_Insert_Bottom);
    }
    set(rlist, MUIA_List_Quiet, FALSE);
    if (sel >= n) sel = n - 1;
    rsel = sel;
    set(rlist, MUIA_List_Active, sel >= 0 ? sel : MUIV_List_Active_Off);
    set(rnew, MUIA_Disabled, t == NULL);
    set(rdel, MUIA_Disabled, n == 0);
    set(rup, MUIA_Disabled, n == 0 || sel <= 0);
    set(rdown, MUIA_Disabled, n == 0 || sel == n - 1);
    quiet--;
    panel_show();
}

static DiAct *cur_act(void)
{
    DiNode *t = cur();
    return t && rsel >= 0 && rsel < t->nact ? &t->act[rsel] : NULL;
}

/* the contains settings (0x3590): kind from the cycle, case from the box,
 * bytes from the text. The editor reads the text back each time, so a
 * longer text than the field holds is cut by any change (bug 4): the text
 * is read only when it is the field that changed */
static void contains_set(int from_text)
{
    DiAct *a = cur_act();
    LONG where = 0, cs = 0, off = 0;
    unsigned char buf[300];
    int n;
    if (!a) return;
    get(c_where, MUIA_Cycle_Active, &where);
    get(c_case, MUIA_Selected, &cs);
    get(c_off, MUIA_String_Integer, &off);
    if (where == 2 && (off < 0 || off > 65535)) {   /* kept as a word: bug 6 */
        DisplayBeep(NULL);
        off = a->type == 1 ? a->off : 0;
    }
    if (from_text) {
        char *s = NULL;
        unsigned char *d;
        get(c_str, MUIA_String_Contents, &s);
        n = di323_unescape(s ? s : "", buf);
        if (n > 127) n = 127;
        if (!(d = malloc(n + 1))) return;
        memcpy(d, buf, n);
        free(a->data);
        a->data = d;
    } else n = ALEN(a);
    a->type = where == 2 ? 1 : where == 1 ? 3 : 2;
    a->off = a->type == 1 ? (unsigned short)off : 0;
    a->len = (signed char)(cs ? n : -n);
    rules_fill(rsel);
}

HOOK(field_func)
{
    int f = (int)args[0];
    DiAct *a = cur_act();
    (void)h; (void)o;
    if (quiet || !a) return 0;
    if (f <= 3) { contains_set(f == 1); return 0; }
    if (f == 4) {                          /* file name (0x3f48): the text as typed */
        char *s = NULL, *d;
        get(f_pat, MUIA_String_Contents, &s);
        if ((d = malloc(strlen(s ? s : "") + 1)) != NULL) { strcpy(d, s ? s : ""); free(a->pat); a->pat = d; }
        rules_fill(rsel);
    } else if (f == 5) {                   /* file size (0x3ff0) */
        LONG v = 0;
        get(f_size, MUIA_String_Integer, &v);
        a->size = (unsigned long)v;
        rules_fill(rsel);
    } else {                               /* an attribute (0x38bc) */
        static const unsigned long bit[7] = { 8, 4, 2, 1, 64, 16, 32 };
        LONG v = 0;
        get(f_prot[f - 6], MUIA_Cycle_Active, &v);
        if (v) a->mask |= bit[f - 6]; else a->mask &= ~bit[f - 6];
        if (v == 2) a->bits |= bit[f - 6]; else if (v == 1) a->bits &= ~bit[f - 6];
    }
    return 0;
}
HOOKDEF(field_hook, field_func);

HOOK(rsel_func)                            /* 0x3d66 */
{
    LONG v = -1;
    DiNode *t = cur();
    (void)h; (void)o; (void)args;
    if (quiet || !t) return 0;
    get(rlist, MUIA_List_Active, &v);
    rsel = v;
    set(rup, MUIA_Disabled, v <= 0);
    set(rdown, MUIA_Disabled, v < 0 || v >= t->nact - 1);
    panel_show();
    return 0;
}
HOOKDEF(rsel_hook, rsel_func);

HOOK(rbtn_func)                            /* Delete 0x3e76, arrows 0x3ec6 */
{
    int b = (int)args[0], at = rsel;
    DiNode *t = cur();
    DiAct keep;
    (void)h; (void)o;
    if (!t || rsel < 0 || rsel >= t->nact) return 0;
    if (b == 0) { di323_delrule(t, rsel); rules_fill(at); return 0; }
    if (b == 1 ? at == 0 : at >= t->nact - 1) return 0;
    keep = t->act[at];
    memmove(&t->act[at], &t->act[at + 1], (t->nact - at - 1) * sizeof(DiAct));
    at += b == 1 ? -1 : 1;
    memmove(&t->act[at + 1], &t->act[at], (t->nact - at - 1) * sizeof(DiAct));
    t->act[at] = keep;
    rules_fill(at);
    return 0;
}
HOOKDEF(rbtn_hook, rbtn_func);

/* "Select which rule" (0x2aca, 0x3dea): the new rule before the one chosen */
static Object *kpop, *klist;
HOOK(kopen_func) { (void)h; (void)o; (void)args; set(klist, MUIA_List_Active, MUIV_List_Active_Off); return TRUE; }
HOOKDEF(kopen_hook, kopen_func);
HOOK(kclose_func)
{
    LONG k = -1;
    DiNode *t = cur();
    (void)h; (void)o; (void)args;
    get(klist, MUIA_List_Active, &k);
    if (k < 0 || k > 6 || !t) return 0;
    if (di323_addrule(t, rsel < 0 ? 0 : rsel, di323_kinds[k])) rules_fill(rsel < 0 ? 0 : rsel);
    return 0;
}
HOOKDEF(kclose_hook, kclose_func);

/* ---- the types ---------------------------------------------------------------------- */

static void types_fill(int sel)            /* 0x1cae */
{
    char line[300];
    int i, n = di323_flat(root, NULL, NULL, 0);
    DiNode **a;
    int *d;
    if (!(a = realloc(flat, (n + 1) * sizeof(*a)))) return;
    flat = a;
    if (!(d = realloc(depth, (n + 1) * sizeof(*d)))) return;
    depth = d;
    nflat = di323_flat(root, flat, depth, n);
    quiet++;
    set(tlist, MUIA_List_Quiet, TRUE);
    DoMethod(tlist, MUIM_List_Clear);
    for (i = 0; i < nflat; i++) {
        int sp = 2 * depth[i], room = 64 - sp;    /* the editor's line: 64 characters (bug 8) */
        if (room < 0) room = 0;
        if (sp > 64) sp = 64;
        snprintf(line, sizeof(line), "%*s%.*s", sp, "", room, flat[i]->name);
        DoMethod(tlist, MUIM_List_InsertSingle, (ULONG)line, MUIV_List_Insert_Bottom);
    }
    set(tlist, MUIA_List_Quiet, FALSE);
    if (sel >= nflat) sel = nflat - 1;
    tsel = sel;
    set(tlist, MUIA_List_Active, sel >= 0 ? sel : MUIV_List_Active_Off);
    set(tdel, MUIA_Disabled, sel < 0);
    set(tup, MUIA_Disabled, sel <= 0);
    set(tdown, MUIA_Disabled, sel < 0 || sel == nflat - 1);
    quiet--;
}

/* a type chosen (0x39ae): its rules from the first, its name, its icon. The
 * editor leaves the name field as it was after Delete Filetype (bug 13) */
static void type_shown(void)
{
    DiNode *t = cur();
    quiet++;
    set(tname, MUIA_String_Contents, (ULONG)(t ? t->name : ""));
    set(tname, MUIA_Disabled, t == NULL);
    set(ichange, MUIA_Disabled, t == NULL);
    set(tdel, MUIA_Disabled, t == NULL);
    quiet--;
    rules_fill(0);
    icon_load();
}

static void refill(int sel)
{
    types_fill(sel);
    type_shown();
}

HOOK(tsel_func)
{
    LONG v = -1;
    (void)h; (void)o; (void)args;
    if (quiet) return 0;
    get(tlist, MUIA_List_Active, &v);
    tsel = v;
    set(tup, MUIA_Disabled, v <= 0);
    set(tdown, MUIA_Disabled, v < 0 || v >= nflat - 1);
    type_shown();
    return 0;
}
HOOKDEF(tsel_hook, tsel_func);

HOOK(tname_func)                           /* 0x3c12: renamed, the icon looked up again */
{
    char *s = NULL, *d;
    DiNode *t = cur();
    (void)h; (void)o; (void)args;
    if (quiet || !t) return 0;
    get(tname, MUIA_String_Contents, &s);
    if (!(d = malloc(strlen(s ? s : "") + 1))) return 0;
    strcpy(d, s ? s : "");
    free(t->name);
    t->name = d;
    refill(tsel);
    return 0;
}
HOOKDEF(tname_hook, tname_func);

/* New Filetype (0x3ace): "<New Filetype>", the first sub-type of the type
 * chosen (of the root when none). The editor looks the icon up through the
 * list line it has just freed (bug 14) */
static void type_new(void)
{
    DiNode *n = di323_node(T(53013, "<New Filetype>")), *t = cur();
    DiPos pos;
    if (!n || !root) { free(n); return; }
    pos.ref = t ? t : root;
    pos.after = 0;
    di323_link(n, &pos);
    refill(tsel + 1);
}

static void type_delete(void)              /* 0x3c72: out of the tree with its sub-types */
{
    DiNode *t = cur();
    DiPos pos;
    if (!t) return;
    di323_unlink(t, &pos);
    di323_free(t);
    refill(tsel);
}

static void type_move(int down)            /* 0x3cd0 */
{
    DiNode *t = cur();
    DiPos pos, was;
    int d;
    if (!t) return;
    di323_unlink(t, &pos);
    was = pos;
    d = down ? di323_down(&pos) : di323_up(&pos);
    if (d < 0) { di323_link(t, &was); return; }
    di323_link(t, &pos);
    refill(down ? tsel + d : tsel - d);
}

HOOK(tbtn_func)
{
    (void)h; (void)o;
    switch ((int)args[0]) {
    case 0: type_new(); break;
    case 1: type_delete(); break;
    case 2: type_move(0); break;
    case 3: type_move(1); break;
    case 4: icon_info(); break;
    case 5: icon_change(); break;
    case 6:                                /* Advanced Settings (0x40b2): the rules, for good */
        adv = 1;
        set(advpage, MUIA_Group_ActivePage, 1);
        rules_fill(0);
        break;
    }
    return 0;
}
HOOKDEF(tbtn_hook, tbtn_func);

/* ---- the menus ------------------------------------------------------------------------ */

static void all_shown(void)
{
    tsel = rsel = -1;
    refill(-1);
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    int op = (int)(LONG)h->h_Data;
    (void)p;
    switch (op) {
    case 0:                                /* Open... (0xb9e) */
        if (!load(path, 1)) return 1;
        break;
    case 1: {                              /* Save As... (0xbfa) */
        unsigned long l;
        unsigned char *b = di323_build(root, &l);
        int ok = b && file_write(path, b, l);
        free(b);
        if (!ok) { report(T(27, "Error processing IFF file\n%s"), path); return 1; }
        return 0;                          /* Create Icons?: UniPrefs makes the icon */
    }
    case 2: {                              /* Reset To Defaults (0xc26) */
        DiNode *n = di323_default();
        if (!n) return 1;
        di323_free(root);
        root = n;
        break;
    }
    case 3:                                /* Last Saved (0xc38) */
        if (!load(ARCFILE, 1)) return 1;
        break;
    case 4: {                              /* Restore (0xc48): the types as the page opened */
        DiNode *n = di323_dup(start, NULL);
        if (!n) return 1;
        di323_free(root);
        root = n;
        break;
    }
    }
    all_shown();
    return 0;
}
static struct Hook fileop_hook[5];

static int pending(Page *p) { (void)p; return tlist && changed(); }

static Object *lab(LONG id, const char *def) { return MUI_MakeObject(MUIO_Label, (ULONG)T(id, def), 0); }

static Object *button(LONG id, const char *def, int arg)
{
    Object *b = MUI_MakeObject(MUIO_Button, (ULONG)T(id, def));
    if (b) DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tbtn_hook, arg);
    return b;
}

static Object *arrow(ULONG img, struct Hook *hk, int arg)
{
    Object *b = ImageObject, ImageButtonFrame, MUIA_Image_Spec, img, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Background, MUII_ButtonBack, MUIA_CycleChain, 1, End;
    if (b) DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)hk, arg);
    return b;
}

static Object *istring(void)               /* an integer gadget: 10 characters (GadTools' default) */
{
    return StringObject, StringFrame, MUIA_String_Accept, "-0123456789", MUIA_String_MaxLen, 11,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
}

static Object *sstring(void)               /* a string gadget: 63 characters (GadTools' default) */
{
    return StringObject, StringFrame, MUIA_String_MaxLen, 64, MUIA_CycleChain, 1, End;
}

static void note(Object *g, int f, ULONG attr)
{
    DoMethod(g, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&field_hook, f);
}

static Object *page(Page *p)
{
    static const LONG protid[7][3] = { { 53037, 53030, 53023 }, { 53038, 53031, 53024 }, { 53039, 53032, 53025 },
        { 53040, 53033, 53026 }, { 53041, 53034, 53027 }, { 53042, 53035, 53028 }, { 53043, 53036, 53029 } };
    static const char *const protdef[7][3] = {
        { "Ignore Readability", "Not Readable", "Readable" }, { "Ignore Writability", "Not Writable", "Writable" },
        { "Ignore Executability", "Not Executable", "Executable" }, { "Ignore Deletability", "Not Deletable", "Deletable" },
        { "Ignore Script or Not", "Not Script", "Script" }, { "Ignore Archived or Not", "Not Archived", "Archived" },
        { "Ignore Purity", "Not Pure", "Pure" } };
    static const LONG kid[7] = { 53014, 53015, 53016, 53017, 53018, 53019, 53020 };
    static const char *const kdef[7] = { "Contains", "File size", "Filename", "File attributes", "       Or", "Is ASCII",
                                         "Container of sub filetypes" };
    static const char *klab[8];
    Object *g, *left, *right, *nameicon, *rules, *cpage, *fpage, *spage, *ppage, *knew, *advbtn;
    int i, j;
    p->wintitle = T(53000, "Default Icons Preferences");
    if (!IconBase) IconBase = OpenLibrary((STRPTR)"icon.library", 44);
    if (!WorkbenchBase) WorkbenchBase = OpenLibrary((STRPTR)"workbench.library", 39);
    if (!icon_mcc && !(icon_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, 0, (APTR)icon_dispatch)))
        return NULL;
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    wherelab[0] = T(53009, "Anywhere"); wherelab[1] = T(53010, "After spaces"); wherelab[2] = T(53008, "At Offset:");
    wherelab[3] = NULL;
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 3; j++) protlab[i][j] = T(protid[i][j], protdef[i][j]);
        protlab[i][3] = NULL;
        klab[i] = T(kid[i], kdef[i]);
    }
    klab[7] = NULL;

    /* the types (0x175e and the buttons under it) */
    tup = arrow(MUII_ArrowUp, &tbtn_hook, 2);
    tdown = arrow(MUII_ArrowDown, &tbtn_hook, 3);
    tdel = button(53005, "Delete Filetype", 1);
    left = VGroup, MUIA_HorizWeight, 82,
        Child, ListviewObject, MUIA_Listview_Input, TRUE, MUIA_CycleChain, 1,
            MUIA_Listview_List, tlist = ListObject, InputListFrame,
                MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
                MUIA_List_DestructHook, MUIV_List_DestructHook_String, End,
            End,
        Child, ColGroup(2),
            Child, button(53003, "New Filetype", 0), Child, tup,
            Child, tdel, Child, tdown,
            End,
        End;

    /* Name and Icon (0x178e, 0x17ee, 0x19b6) */
    iconbtn = NewObject(icon_mcc->mcc_Class, NULL, ButtonFrame, MUIA_Background, MUII_ButtonBack,
                        MUIA_InputMode, MUIV_InputMode_RelVerify, TAG_DONE);
    if (iconbtn) DoMethod(iconbtn, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tbtn_hook, 4);
    tname = StringObject, StringFrame, MUIA_String_MaxLen, 64, MUIA_CycleChain, 1, MUIA_Disabled, TRUE, End;
    ichange = button(53049, "Change Icon...", 5);
    nameicon = VGroup, GroupFrameT(T(53045, "Name and Icon")),
        Child, HGroup,
            Child, iconbtn,
            Child, VGroup, Child, VSpace(0),
                Child, HGroup, Child, tname, Child, ichange, End,
                Child, VSpace(0), End,
            End,
        Child, inote = TextObject, MUIA_Text_Contents, "", End,
        End;

    /* the settings of a rule (0x2cf6): a page per kind */
    c_case = MUI_MakeObject(MUIO_Checkmark, (ULONG)T(53011, "Case sensitive or Binary:"));
    c_str = sstring();
    c_where = MUI_MakeObject(MUIO_Cycle, NULL, (ULONG)wherelab);
    c_off = istring();
    cpage = VGroup,
        Child, lab(53007, "Contains (Byte values possible eg \\x7F):"),
        Child, c_str,
        Child, HGroup, Child, c_where, Child, c_off, Child, HSpace(0),
            Child, lab(53011, "Case sensitive or Binary:"), Child, c_case, End,
        End;
    f_pat = sstring();
    fpage = VGroup, Child, lab(53012, "Filename (Wildcards possible eg #?):"), Child, f_pat, End;
    f_size = istring();
    spage = VGroup, Child, HGroup, Child, lab(53044, "File size:"), Child, f_size, Child, HSpace(0), End, End;
    for (i = 0; i < 7; i++) f_prot[i] = MUI_MakeObject(MUIO_Cycle, NULL, (ULONG)protlab[i]);
    ppage = ColGroup(2),
        Child, f_prot[0], Child, f_prot[3],
        Child, f_prot[1], Child, f_prot[4],
        Child, f_prot[2], Child, f_prot[5],
        Child, HSpace(0), Child, f_prot[6],
        End;
    panel = VGroup, MUIA_Group_PageMode, TRUE, Child, VSpace(0), Child, cpage, Child, fpage, Child, spage, Child, ppage, End;
    note(c_where, 0, MUIA_Cycle_Active);
    note(c_str, 1, MUIA_String_Acknowledge);
    note(c_off, 2, MUIA_String_Acknowledge);
    note(c_case, 3, MUIA_Selected);
    note(f_pat, 4, MUIA_String_Acknowledge);
    note(f_size, 5, MUIA_String_Acknowledge);
    for (i = 0; i < 7; i++) note(f_prot[i], 6 + i, MUIA_Cycle_Active);

    /* New: the list of kinds (0x19e6) */
    knew = MUI_MakeObject(MUIO_Button, (ULONG)T(53021, "New"));
    klist = ListObject, InputListFrame, MUIA_List_AdjustWidth, TRUE, MUIA_List_AdjustHeight, TRUE,
        MUIA_List_SourceArray, klab, End;
    kpop = PopobjectObject, MUIA_Popstring_Button, knew,
        MUIA_Popobject_StrObjHook, &kopen_hook, MUIA_Popobject_ObjStrHook, &kclose_hook,
        MUIA_Popobject_Object, ListviewObject, MUIA_Listview_List, klist, End,
        End;
    DoMethod(klist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, (ULONG)kpop, 2, MUIM_Popstring_Close, TRUE);
    rnew = knew;
    rdel = MUI_MakeObject(MUIO_Button, (ULONG)T(53022, "Delete"));
    if (rdel) DoMethod(rdel, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&rbtn_hook, 0);
    rup = arrow(MUII_ArrowUp, &rbtn_hook, 1);
    rdown = arrow(MUII_ArrowDown, &rbtn_hook, 2);
    rules = VGroup,
        Child, VGroup, GroupFrameT(T(53006, "Matching Rules (When is the Icon Used?)")),
            Child, HGroup,
                Child, ListviewObject, MUIA_Listview_Input, TRUE, MUIA_CycleChain, 1,
                    MUIA_Listview_List, rlist = ListObject, InputListFrame,
                        MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
                        MUIA_List_DestructHook, MUIV_List_DestructHook_String, End,
                    End,
                Child, VGroup, MUIA_HorizWeight, 0,
                    Child, kpop, Child, rdel, Child, HGroup, Child, rup, Child, rdown, End, Child, VSpace(0),
                    End,
                End,
            End,
        Child, VGroup, GroupFrameT(T(53046, "Settings of the Selected Rule")), Child, panel, End,
        End;
    advbtn = button(53048, "Advanced Settings (When is the icon shown?)...", 6);
    advpage = VGroup, MUIA_Group_PageMode, TRUE,
        Child, VGroup, Child, VSpace(0), Child, advbtn, Child, VSpace(0), End,
        Child, rules,
        End;
    right = VGroup, MUIA_HorizWeight, 230, Child, nameicon, Child, advpage, End;
    g = HGroup, Child, left, Child, right, End;
    if (!g) return NULL;
    DoMethod(tlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&tsel_hook);
    DoMethod(rlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&rsel_hook);
    DoMethod(tname, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&tname_hook);
    return g;
}

/* the page opens as the editor starts (0x3e4): ENV:, nothing chosen, the rules hidden */
static void after(Page *p)
{
    (void)p;
    if (!tlist) return;
    if (!root) {
        if (!load(ENVFILE, 1)) root = di323_default();
        di323_free(start);
        start = di323_dup(root, NULL);
        snapshot();
    }
    all_shown();
}

/* Save (0xbbc): ENVARC:, then ENV:; Use (0xbe2): ENV:. Written as the editor
 * writes, changed or not, when the page shows */
static const char *write_di(Page *p, int archive)
{
    static char msg[160];
    unsigned long l;
    unsigned char *b;
    if (!tlist || !root || (!p->shown && !changed())) return NULL;
    if (!(b = di323_build(root, &l))) return T(24, "Not enough memory");
    if ((archive && !file_write(ARCFILE, b, l)) || !file_write(ENVFILE, b, l)) {
        free(b);
        snprintf(msg, sizeof(msg), T(27, "Error processing IFF file\n%s"), archive ? ARCFILE " / " ENVFILE : ENVFILE);
        return msg;
    }
    free(snap);
    snap = b;
    snaplen = l;
    return NULL;
}

static void ex(void)
{
    kpop = klist = NULL;
    tlist = NULL;
    if (dob) { FreeDiskObject(dob); dob = NULL; }
    di323_free(root); root = NULL;
    di323_free(start); start = NULL;
    free(snap); snap = NULL;
    free(flat); flat = NULL;
    free(depth); depth = NULL;
    nflat = 0; tsel = rsel = -1; adv = 0;
    iconbtn = NULL;
    if (icon_mcc) { MUI_DeleteCustomClass(icon_mcc); icon_mcc = NULL; }
    if (IconBase) { CloseLibrary(IconBase); IconBase = NULL; }
    if (WorkbenchBase) { CloseLibrary(WorkbenchBase); WorkbenchBase = NULL; }
}

#endif

static const Module mod = {
    .name = "DefaultIcons_OS323", .title = "DefaultIcons", .version = "0.2", .kind = MK_ACTION,
    .editor = "SYS:Prefs/DefaultIcons", .categories = AP_CATEGORY_OS323,
    .page = PAGE(page), .wintitle = "Default Icons Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_di),
    .mflags = MF_EXT, .cli = di323_cli,  /* UniPrefs DefaultIcons_OS323 [FROM=file] USE|SAVE, the editor's CLI */
};

AP_INFO_OS("Renaud Schweingruber", "AmigaOS 3.2.3 DefaultIcons 47.21",
           "The file types of the default icons (ENV:DefIcons.prefs), a tree of types with the rules that recognise "
           "a file, and their icons ENVARC:sys/def_<type>.info.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, DefaultIcons_OS323, "0.2 (25.11.2026)")
