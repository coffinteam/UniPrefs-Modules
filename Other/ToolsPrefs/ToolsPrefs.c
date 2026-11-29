/* ToolsPrefs - S:ToolsDaemon.menu, the Workbench Tools menu of ToolsDaemon 2.2; page like ToolsPrefs 2.1b
 * (Nico François), its catalog toolsprefs.catalog by its numbers. docs/toolsprefs-spec-2026-11-23.md has the
 * editor's behaviour and the memory contract with the running daemon (section 7) with code offsets.
 * Save writes the file, then hands the menus to ToolsDaemon as the editor does: a 152-byte block, 88-byte menu
 * nodes, 150-byte command nodes, 130-byte hotkey buffers, all AllocVec(MEMF_PUBLIC|MEMF_CLEAR), command 1 on
 * port "ToolsDaemon 2.2"; the daemon owns and FreeVecs them. td_parse/td_build are host-tested on the target's file.
 *
 * Original bugs not copied (spec section 6): 1 menus freed before the strip (n/a); 2 Save notifies and quits after a
 * write error (nothing sent then, the error shown); 3 the icon drop area in fixed pixels (UniPrefs' drop opens a
 * file); 4 'M' tests the Sub gadget (n/a: no such keys here); 5 GUI/file length mismatches (the file's lengths:
 * name 32, DESC 17, command 123) and a long name line split into tokens (cut); 6 an attribute line losing its last
 * character without a line end; 7 a DESC kept without HOTKEY (kept in memory, written as the editor: only after a
 * HOTKEY); 8 commands of an ITEM with SUBs / of bars kept but not written (as the editor's file, not in memory);
 * 9 the list tail read as a node. The editor only saves: Use is ghosted (PB_SAVEONLY).
 */
#include "kit.h"

#define TD_MAXN 400

typedef struct { char cmd[124]; u32 stack; u8 wb; } TCmd;
typedef struct {
    char name[33];
    u8 type, bar;                        /* 1 TITLE, 2 ITEM, 3 SUB; bar: ITEMBAR / SUBBAR */
    char key, desc[18], hotkey[130];
    int nc, cap;
    TCmd *cmd;                           /* its commands (malloc'd) */
} TNode;
typedef struct { int n; TNode node[TD_MAXN]; } TMenu;

static void td_free(TMenu *m)
{
    int i;
    for (i = 0; i < m->n; i++) free(m->node[i].cmd);
    m->n = 0;
}

/* a new empty command at index at of node n; NULL when out of memory */
static TCmd *cmd_add(TNode *n, int at)
{
    int k;
    if (n->nc == n->cap) {
        TCmd *c = realloc(n->cmd, (size_t)(n->cap = n->cap ? n->cap * 2 : 4) * sizeof *c);
        if (!c) return NULL;
        n->cmd = c;
    }
    for (k = n->nc; k > at; k--) n->cmd[k] = n->cmd[k - 1];
    memset(&n->cmd[at], 0, sizeof n->cmd[at]);
    n->nc++;
    return &n->cmd[at];
}

void td_default(TMenu *m)                /* 0x42d6: one TITLE "Utils" */
{
    td_free(m);
    memset(m, 0, sizeof *m);
    m->n = 1;
    m->node[0].type = 1;
    strcpy(m->node[0].name, "Utils");
}

/* ---- reader (0x3e32): 0 = fine, else the catalog id of the error (line in *line, word in word) ---- */

typedef struct { const char *p, *end; int line; } TRd;

static int rd_line(TRd *r, char *buf, int max)            /* the rest of the line, its end removed (bug 6) */
{
    int n = 0;
    while (r->p < r->end && *r->p != '\n') { if (n < max - 1) buf[n++] = *r->p; r->p++; }
    if (r->p < r->end) { r->p++; r->line++; }
    while (n && (buf[n - 1] == '\r')) n--;
    buf[n] = 0;
    return n;
}

static int rd_token(TRd *r, char *t)     /* skip spaces (across lines), a word of at most 31 characters */
{
    int n = 0;
    while (r->p < r->end && (u8)*r->p <= 32) { if (*r->p == '\n') r->line++; r->p++; }
    while (r->p < r->end && (u8)*r->p > 32 && !((u8)*r->p & 0x80)) { if (n < 31) t[n++] = *r->p; r->p++; }
    t[n] = 0;
    return n;
}

static int kw(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) if ((*a | 32) != (*b | 32)) return 0;
    return !*a && !*b;
}

int td_parse(TMenu *m, const u8 *b, u32 len, int *line, char *word)
{
    TRd r;
    char t[32], buf[200];
    TNode *n = NULL;
    td_free(m);
    memset(m, 0, sizeof *m);
    r.p = (const char *)b; r.end = (const char *)b + len; r.line = 1;
    if (!rd_token(&r, t)) return 614;
    for (;;) {
        int type, bar = 0;
        *line = r.line;
        strcpy(word, t);
        if (kw(t, "END")) break;
        if (kw(t, "TITLE")) type = 1;
        else if (kw(t, "ITEM")) type = 2;
        else if (kw(t, "SUB")) type = 3;
        else if (kw(t, "ITEMBAR")) type = 2, bar = 1;
        else if (kw(t, "SUBBAR")) type = 3, bar = 1;
        else return 615;
        if (!m->n && type != 1) return 616;
        if (m->n >= TD_MAXN) return 614;
        n = &m->node[m->n++];
        memset(n, 0, sizeof *n);
        n->type = (u8)type; n->bar = (u8)bar;
        if (bar) {
            rd_line(&r, buf, sizeof buf);
            if (!rd_token(&r, t)) return 617;
            continue;
        }
        while (r.p < r.end && (*r.p == ' ' || *r.p == '\t')) r.p++;
        if (type != 1 && r.p + 2 < r.end && r.p[0] == '[' && r.p[2] == ']') {   /* "[c]" */
            n->key = r.p[1];
            r.p += 3;
            while (r.p < r.end && (*r.p == ' ' || *r.p == '\t')) r.p++;
        }
        if (!rd_line(&r, buf, sizeof buf)) return 618;
        snprintf(n->name, sizeof n->name, "%s", buf);          /* bug 5: cut at 32, not split */
        for (;;) {
            if (!rd_token(&r, t)) return 620;
            if (kw(t, "HOTKEY")) {
                while (r.p < r.end && (*r.p == ' ' || *r.p == '\t')) r.p++;
                rd_line(&r, n->hotkey, sizeof n->hotkey);
            } else if (kw(t, "DESC")) {
                while (r.p < r.end && (*r.p == ' ' || *r.p == '\t')) r.p++;
                rd_line(&r, buf, sizeof buf);
                snprintf(n->desc, sizeof n->desc, "%s", buf);
            } else if (t[0] == '(') {
                TCmd *c;
                int wb = kw(t, "(WB)");
                if (!wb && !kw(t, "(CLI)")) { strcpy(word, t); *line = r.line; return 621; }
                if (!(c = cmd_add(n, n->nc))) return 614;
                c->wb = (u8)wb;
                if (!wb) {
                    char *e;
                    if (!rd_token(&r, t)) return 622;
                    if (t[0] < '0' || t[0] > '9') { strcpy(word, t); return 623; }
                    c->stack = (u32)strtol(t, &e, 10);
                }
                while (r.p < r.end && (*r.p == ' ' || *r.p == '\t')) r.p++;
                if (!rd_line(&r, buf, sizeof buf)) return 624;
                snprintf(c->cmd, sizeof c->cmd, "%s", buf);
            } else break;
        }
    }
    return 0;
}

static int sub_follows(const TMenu *m, int i) { return i + 1 < m->n && m->node[i + 1].type == 3; }

/* writer (0x433c) */
u8 *td_build(const TMenu *m, u32 *len)
{
    u32 cap = 64 + (u32)m->n * 360;
    char *b;
    int i, k, o = 0;
    for (i = 0; i < m->n; i++) cap += (u32)m->node[i].nc * 140;
    if (!(b = malloc(cap))) return NULL;
    for (i = 0; i < m->n; i++) {
        const TNode *n = &m->node[i];
        if (n->bar) { o += sprintf(b + o, n->type == 3 ? "\t\tSUBBAR\n" : "\tITEMBAR\n"); continue; }
        o += sprintf(b + o, "%s", n->type == 1 ? "TITLE " : n->type == 2 ? "\tITEM " : "\t\tSUB ");
        if (n->key && n->type != 1) o += sprintf(b + o, "[%c] ", n->key);
        o += sprintf(b + o, "%s\n", n->name[0] ? n->name : "-- unnamed --");
        if (n->type == 1) continue;
        if (n->hotkey[0]) {
            o += sprintf(b + o, "\tHOTKEY %s\n", n->hotkey);
            if (n->desc[0]) o += sprintf(b + o, "\tDESC %s\n", n->desc);
        }
        if (n->type == 2 && sub_follows(m, i)) continue;
        for (k = 0; k < n->nc; k++) {
            const TCmd *c = &n->cmd[k];
            if (n->type == 3) b[o++] = '\t';
            if (c->wb) o += sprintf(b + o, "\t(WB) ");
            else o += sprintf(b + o, "\t(CLI) %lu ", (unsigned long)(c->stack ? c->stack : 4096));
            o += sprintf(b + o, "%s\n", c->cmd[0] ? c->cmd : "-- no cmd --");
        }
    }
    o += sprintf(b + o, "END\n");
    *len = (u32)o;
    return (u8 *)b;
}

#ifdef AP_NO_GUI
/* host test: parse, then build (the editor's writer output from the same file) */
u8 *td_rebuild(const u8 *b, u32 len, u32 *olen, int *nodes, int *err)
{
    static TMenu m;
    int line;
    char word[32];
    *err = td_parse(&m, b, len, &line, word);        /* m static: zero at start, td_free before reuse */
    *nodes = m.n;
    return *err ? NULL : td_build(&m, olen);
}
#endif

#ifndef AP_NO_GUI
#define CATALOG "toolsprefs.catalog"
#define MENUFILE "S:ToolsDaemon.menu"

static TMenu *tm;
static u8 *snap;
static u32 snaplen;
static int cur = -1, ccur = -1, built, quiet, adding;
static Object *lst, *s_name, *s_hot, *clst, *c_menu, *c_sub, *b_bar, *s_key, *s_desc, *s_cmd, *s_stack, *cy_mode,
              *b_idel, *b_iins, *b_cdel, *b_cins, *b_iup, *b_idown, *b_cup, *b_cdown;

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(10, "Information"), (STRPTR)TR(8, "_Proceed"), (STRPTR)"%s", (ULONG)t);
}

static void load(const char *path, int report)
{
    u8 *b = NULL;
    u32 len = 0;
    int line = 0, e;
    char word[32], msg[160];
    if (!io_load(path, &b, &len)) {
        if (report) say(TR(613, "Can't open configuration file!"));
        td_default(tm);
        return;
    }
    e = td_parse(tm, b, len, &line, word);
    free(b);
    if (!e) return;
    if (report) {
        switch (e) {
        case 615: snprintf(msg, sizeof msg, TR(615, "Line: %ld\nUnknown keyword: '%s'!"), (long)line, word); break;
        case 621: snprintf(msg, sizeof msg, TR(621, "Line: %ld\nUnknown command mode: '%s'!"), (long)line, word); break;
        default: snprintf(msg, sizeof msg, "Line: %ld\n%s", (long)line, TR(e, e == 614 ? "Invalid config file!" :
                     e == 616 ? "First keyword must be TITLE!" : e == 617 ? "Missing keyword!" : e == 618 ? "Missing name!" :
                     e == 620 ? "Missing command mode!" : e == 622 || e == 623 ? "Missing stack size!" : "Missing command!"));
        }
        say(msg);
    }
    td_default(tm);                      /* any error: the default list */
}

static void remember(void)
{
    free(snap);
    snap = td_build(tm, &snaplen);
}

/* ---- the lists -------------------------------------------------------------------------------------- */

static char rowbuf[TD_MAXN][48];
static char crow[256][132];             /* the commands shown (the first 256 of an item) */

static void fill_items(void)             /* TITLE "<name>", ITEM name, SUB "» name", bars, the shortcut after */
{
    int i;
    int q = quiet;
    quiet = 1;                           /* the Clear's MUIA_List_Active notify must not drop the choice */
    set(lst, MUIA_List_Quiet, TRUE);
    DoMethod(lst, MUIM_List_Clear);
    for (i = 0; i < tm->n; i++) {
        TNode *n = &tm->node[i];
        if (n->bar) snprintf(rowbuf[i], sizeof rowbuf[i], n->type == 3 ? "\273 ------------" : "----------------");
        else if (n->type == 1) snprintf(rowbuf[i], sizeof rowbuf[i], "<%s>", n->name);
        else snprintf(rowbuf[i], sizeof rowbuf[i], "%s%s%s%c", n->type == 3 ? "\273 " : "", n->name,
                      n->key ? "   A-" : "", n->key ? n->key : 0);
        DoMethod(lst, MUIM_List_InsertSingle, (ULONG)rowbuf[i], MUIV_List_Insert_Bottom);
    }
    set(lst, MUIA_List_Quiet, FALSE);
    nnset(lst, MUIA_List_Active, cur >= 0 ? cur : MUIV_List_Active_Off);
    quiet = q;
}

static void fill_cmds(void)
{
    int k;
    int q = quiet;
    quiet = 1;                           /* the Clear's MUIA_List_Active notify must not drop the choice */
    set(clst, MUIA_List_Quiet, TRUE);
    DoMethod(clst, MUIM_List_Clear);
    if (cur >= 0) {
        TNode *n = &tm->node[cur];
        for (k = 0; k < n->nc && k < 256; k++) {
            TCmd *c = &n->cmd[k];
            snprintf(crow[k], sizeof crow[k], "%s%s", c->wb ? "(WB ) " : "(CLI) ", c->cmd);
            DoMethod(clst, MUIM_List_InsertSingle, (ULONG)crow[k], MUIV_List_Insert_Bottom);
        }
    }
    set(clst, MUIA_List_Quiet, FALSE);
    nnset(clst, MUIA_List_Active, ccur >= 0 ? ccur : MUIV_List_Active_Off);
    quiet = q;
}

static int may_sub(int i) { return i > 0 && tm->node[i - 1].type != 1 && !(tm->node[i - 1].type == 2 && tm->node[i - 1].bar); }
static int may_title(int i) { return i == 0 || (!tm->node[i].bar && !sub_follows(tm, i) && tm->node[i - 1].type != 1); }

static void normalise(void)              /* 0x1678 */
{
    int i;
    for (i = 0; i < tm->n; i++) {
        TNode *n = &tm->node[i];
        if (n->type == 3 && !may_sub(i)) n->type = 2;
        if (n->type == 1 && i && !may_title(i)) n->type = 2;
    }
    if (tm->n) tm->node[0].type = 1, tm->node[0].bar = 0;
}

static void show_cmd(void);

static void show_item(void)              /* gadgets and ghosting (0x16b4, 0x1848) */
{
    TNode *n = cur >= 0 ? &tm->node[cur] : NULL;
    int plain = n && !n->bar && n->type != 1 && !(n->type == 2 && sub_follows(tm, cur));
    char k[2];
    quiet = 1;
    nnset(s_name, MUIA_String_Contents, (ULONG)(n && !n->bar ? n->name : ""));
    nnset(s_hot, MUIA_String_Contents, (ULONG)(n ? n->hotkey : ""));
    nnset(s_desc, MUIA_String_Contents, (ULONG)(n ? n->desc : ""));
    k[0] = n ? n->key : 0; k[1] = 0;
    nnset(s_key, MUIA_String_Contents, (ULONG)k);
    nnset(c_menu, MUIA_Selected, n && n->type == 1);
    nnset(c_sub, MUIA_Selected, n && n->type == 3);
    set(b_idel, MUIA_Disabled, cur <= 0);
    set(b_iins, MUIA_Disabled, cur <= 0);
    set(c_sub, MUIA_Disabled, !n || !may_sub(cur) || n->bar);
    set(c_menu, MUIA_Disabled, !n || cur == 0 || n->bar || sub_follows(tm, cur) || tm->node[cur - 1].type == 1);
    set(b_bar, MUIA_Disabled, n && n->type == 1);
    set(s_key, MUIA_Disabled, !plain);
    set(s_hot, MUIA_Disabled, !plain);
    set(s_desc, MUIA_Disabled, !plain || !n->hotkey[0]);
    set(s_cmd, MUIA_Disabled, !plain);
    set(clst, MUIA_Disabled, !plain);
    set(b_cdel, MUIA_Disabled, !plain);
    set(b_cins, MUIA_Disabled, !plain);
    set(b_iup, MUIA_Disabled, cur < 2);                           /* the first TITLE stays (Move Up) */
    set(b_idown, MUIA_Disabled, cur < 1 || cur >= tm->n - 1);
    quiet = 0;
    ccur = -1;
    fill_cmds();
    show_cmd();
}

static void show_cmd(void)
{
    LONG wb = 0;
    TCmd *c = (cur >= 0 && ccur >= 0 && ccur < tm->node[cur].nc) ? &tm->node[cur].cmd[ccur] : NULL;
    quiet = 1;
    nnset(s_cmd, MUIA_String_Contents, (ULONG)(c ? c->cmd : ""));
    if (c) { nnset(cy_mode, MUIA_Cycle_Active, c->wb); nnset(s_stack, MUIA_String_Integer, c->stack ? c->stack : 4096); }
    get(cy_mode, MUIA_Cycle_Active, &wb);
    set(s_stack, MUIA_Disabled, wb != 0);
    set(b_cup, MUIA_Disabled, !c || ccur < 1);
    set(b_cdown, MUIA_Disabled, !c || ccur >= tm->node[cur].nc - 1);
    quiet = 0;
}

static void refresh(void) { normalise(); fill_items(); show_item(); }

/* a node inserted at index at */
static int node_insert(int at, int type)
{
    int k;
    if (tm->n >= TD_MAXN) { DisplayBeep(NULL); return -1; }
    for (k = tm->n; k > at; k--) tm->node[k] = tm->node[k - 1];
    memset(&tm->node[at], 0, sizeof tm->node[at]);
    tm->node[at].type = (u8)type;
    tm->n++;
    return at;
}

static void node_delete(int i)
{
    int k;
    free(tm->node[i].cmd);
    for (k = i; k < tm->n - 1; k++) tm->node[k] = tm->node[k + 1];
    tm->n--;
}

static int cmd_insert(int at)            /* a command at index at of the current node */
{
    if (!cmd_add(&tm->node[cur], at)) { DisplayBeep(NULL); return -1; }
    return at;
}

static void cmd_delete(int at)
{
    TNode *n = &tm->node[cur];
    int k;
    for (k = at; k < n->nc - 1; k++) n->cmd[k] = n->cmd[k + 1];
    n->nc--;
}

enum { G_LIST, G_NAME, G_HOT, G_CLIST, G_MENU, G_SUB, G_BAR, G_KEY, G_DESC, G_CMD, G_STACK, G_MODE, G_NEW, G_IDEL,
       G_IINS, G_CADD, G_CDEL, G_CINS, G_PREV, G_NEXT, G_UP, G_DOWN, G_EDIT,
       G_CUP, G_CDOWN };

HOOK(gad_func)
{
    int g = (int)args[0], k;
    LONG v = 0;
    TNode *n = cur >= 0 ? &tm->node[cur] : NULL;
    (void)h;
    if (quiet) return 0;
    switch (g) {
    case G_LIST: get(o, MUIA_List_Active, &v); cur = (int)v; adding = 0; show_item(); break;
    case G_NAME: {                       /* empty: the first node "Utils", another deleted; none chosen: new ITEM */
        char *t = NULL;
        get(o, MUIA_String_Contents, &t);
        while (t && *t == ' ') t++;
        if (!t || !*t) {
            if (cur == 0) strcpy(tm->node[0].name, "Utils");
            else if (cur > 0) { node_delete(cur); if (cur >= tm->n) cur = tm->n - 1; }
        } else {
            if (cur < 0 && (cur = node_insert(tm->n, 2)) < 0) break;
            tm->node[cur].bar = 0;
            snprintf(tm->node[cur].name, sizeof tm->node[cur].name, "%s", t);
        }
        refresh();
        break;
    }
    case G_HOT:
        if (!n) break;
        get(o, MUIA_String_Contents, &v);
        snprintf(n->hotkey, sizeof n->hotkey, "%s", v ? (char *)v : "");
        set(s_desc, MUIA_Disabled, !n->hotkey[0]);
        break;
    case G_DESC: if (n) { get(o, MUIA_String_Contents, &v); snprintf(n->desc, sizeof n->desc, "%s", v ? (char *)v : ""); } break;
    case G_KEY: if (n) { get(o, MUIA_String_Contents, &v); n->key = v ? ((char *)v)[0] : 0; fill_items(); } break;
    case G_MENU: if (n) { get(o, MUIA_Selected, &v); n->type = v ? 1 : 2; refresh(); } break;
    case G_SUB: if (n) { get(o, MUIA_Selected, &v); n->type = v ? 3 : 2; refresh(); } break;
    case G_BAR:                          /* the node becomes a bar; none chosen: a new ITEMBAR at the end */
        if (!n) { if ((cur = node_insert(tm->n, 2)) < 0) break; n = &tm->node[cur]; }
        n->bar = 1;
        refresh();
        break;
    case G_NEW:                          /* a new ITEM at the end (SUB after a SUB), its name to type */
        k = tm->n && tm->node[tm->n - 1].type == 3 ? 3 : 2;
        if ((cur = node_insert(tm->n, k)) < 0) break;
        refresh();
        set(win, MUIA_Window_ActiveObject, (ULONG)s_name);
        break;
    case G_IDEL: if (cur > 0) { node_delete(cur); if (cur >= tm->n) cur = tm->n - 1; refresh(); } break;
    case G_IINS:
        if (cur <= 0) break;
        k = tm->node[cur - 1].type == 3 ? 3 : 2;
        if (node_insert(cur, k) < 0) break;
        refresh();
        set(win, MUIA_Window_ActiveObject, (ULONG)s_name);
        break;
    case G_CLIST: get(o, MUIA_List_Active, &v); ccur = (int)v; adding = 0; show_cmd(); break;
    case G_CADD: adding = 1; ccur = -1; nnset(clst, MUIA_List_Active, MUIV_List_Active_Off); nnset(s_cmd, MUIA_String_Contents, (ULONG)"");
        set(win, MUIA_Window_ActiveObject, (ULONG)s_cmd); break;
    case G_CDEL: if (n && ccur >= 0) { cmd_delete(ccur); ccur = -1; fill_cmds(); show_cmd(); } break;
    case G_CINS: if (n && ccur >= 0 && cmd_insert(ccur) >= 0) { n->cmd[ccur].stack = 4096; fill_cmds(); show_cmd(); } break;
    case G_CMD: {                        /* empty: the command deleted; else made or replaced, mode and stack */
        char *t = NULL;
        LONG wb = 0, st = 4096;
        TCmd *c;
        if (!n) break;
        get(o, MUIA_String_Contents, &t);
        get(cy_mode, MUIA_Cycle_Active, &wb);
        get(s_stack, MUIA_String_Integer, &st);
        if (!t || !*t) { if (ccur >= 0) { cmd_delete(ccur); ccur = -1; fill_cmds(); } break; }
        if (ccur < 0 || adding) { if ((ccur = cmd_insert(n->nc)) < 0) break; adding = 0; }
        c = &n->cmd[ccur];
        snprintf(c->cmd, sizeof c->cmd, "%s", t);
        c->wb = (u8)(wb != 0);
        c->stack = st > 0 ? (u32)st : 4096;
        fill_cmds();
        break;
    }
    case G_MODE:
        get(o, MUIA_Cycle_Active, &v);
        set(s_stack, MUIA_Disabled, v != 0);
        if (n && ccur >= 0) { n->cmd[ccur].wb = (u8)(v != 0); fill_cmds(); }
        break;
    case G_STACK:                        /* below 2048: 2048 (0xc6e) */
        get(o, MUIA_String_Integer, &v);
        if (v < 2048) { v = 2048; nnset(o, MUIA_String_Integer, v); }
        if (n && ccur >= 0) n->cmd[ccur].stack = (u32)v;
        break;
    case G_PREV: cur = cur > 0 ? cur - 1 : tm->n - 1; fill_items(); show_item(); break;
    case G_NEXT: cur = cur < 0 ? 0 : cur < tm->n - 1 ? cur + 1 : cur; fill_items(); show_item(); break;
    case G_UP:                           /* from index 2: the first TITLE stays */
        if (cur >= 2) {
            TNode a = tm->node[cur]; tm->node[cur] = tm->node[cur - 1]; tm->node[cur - 1] = a;
            cur--; refresh();
        }
        break;
    case G_DOWN:
        if (cur >= 1 && cur < tm->n - 1) {
            TNode a = tm->node[cur]; tm->node[cur] = tm->node[cur + 1]; tm->node[cur + 1] = a;
            cur++; refresh();
        }
        break;
    case G_EDIT: set(win, MUIA_Window_ActiveObject, (ULONG)s_name); break;
    case G_CUP:                          /* not in the editor (user 24.11): a command one place up or down */
    case G_CDOWN:
        if (n && ccur >= 0 && ccur < n->nc) {
            int to = g == G_CUP ? ccur - 1 : ccur + 1;
            if (to >= 0 && to < n->nc) {
                TCmd a = n->cmd[ccur]; n->cmd[ccur] = n->cmd[to]; n->cmd[to] = a;
                ccur = to;
                fill_cmds();
                nnset(clst, MUIA_List_Active, ccur);
                show_cmd();
            }
        }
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
    Object *b = SimpleButton(t);
    DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
    return b;
}

static Object *arrow(ULONG img, int g)    /* Move Up / Move Down as arrow buttons (user 24.11) */
{
    Object *b = ImageObject, ImageButtonFrame, MUIA_Image_Spec, img, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Background, MUII_ButtonBack, MUIA_CycleChain, 1, End;
    DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
    return b;
}

static Object *str(int maxc, int g)
{
    Object *s = StringObject, StringFrame, MUIA_String_MaxLen, maxc + 1, MUIA_CycleChain, 1, End;
    watch(s, MUIA_String_Acknowledge, g);
    return s;
}

static Object *check(const char *t, int g, Object **out)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    *out = c;
    watch(c, MUIA_Selected, g);
    return HGroup, Child, c, Child, LLabel1(t), End;
}

/* ---- the daemon (section 7): the block, nodes and commands as the editor allocates them ---------------- */

static UBYTE *mk_block(void)
{
    UBYTE *blk = AllocVec(152, MEMF_PUBLIC | MEMF_CLEAR);
    struct List *l;
    int i, k;
    if (!blk) return NULL;
    l = (struct List *)blk;
    NewList(l);
    for (i = 0; i < tm->n; i++) {
        const TNode *n = &tm->node[i];
        UBYTE *nd = AllocVec(88, MEMF_PUBLIC | MEMF_CLEAR);
        if (!nd) break;
        ((struct Node *)nd)->ln_Type = 0xfe;
        NewList((struct List *)(nd + 14));
        strncpy((char *)nd + 28, n->name, 32);
        *(APTR *)(nd + 10) = n->bar ? (APTR)-1 : (APTR)(nd + 28);
        nd[62] = n->type;
        nd[63] = (UBYTE)n->key;
        strncpy((char *)nd + 65, n->desc, 17);
        if (n->hotkey[0] && (*(UBYTE **)(nd + 84) = AllocVec(130, MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
            strncpy(*(char **)(nd + 84), n->hotkey, 129);
        if (!n->bar && n->type != 1 && !(n->type == 2 && sub_follows(tm, i)))
            for (k = 0; k < n->nc; k++) {
                const TCmd *c = &n->cmd[k];
                UBYTE *cd = AllocVec(150, MEMF_PUBLIC | MEMF_CLEAR);
                if (!cd) break;
                *(APTR *)(cd + 10) = cd + 19;
                *(ULONG *)(cd + 14) = c->stack ? c->stack : 4096;
                cd[18] = c->wb;
                memcpy(cd + 19, c->wb ? "(WB ) " : "(CLI) ", 6);
                strncpy((char *)cd + 25, c->cmd, 123);
                AddTail((struct List *)(nd + 14), (struct Node *)cd);
            }
        AddTail(l, (struct Node *)nd);
    }
    return blk;
}

static void free_block(UBYTE *blk)       /* when no daemon took it */
{
    struct Node *nd, *cd;
    while ((nd = RemHead((struct List *)blk)) != NULL) {
        while ((cd = RemHead((struct List *)((UBYTE *)nd + 14))) != NULL) FreeVec(cd);
        FreeVec(*(APTR *)((UBYTE *)nd + 84));
        FreeVec(nd);
    }
    FreeVec(blk);
}

/* command 1 to "ToolsDaemon 2.2" (0x260): 1 = the daemon took the menus */
static int notify(void)
{
    struct MsgPort *port, *rp;
    struct { struct Message m; UWORD appmsg; UWORD cmd; APTR blk; } msg;    /* 28 bytes: +20 0, +22 command, +24 */
    UBYTE *blk;
    if (!(rp = CreateMsgPort())) return 0;
    if (!(blk = mk_block())) { DeleteMsgPort(rp); return 0; }
    memset(&msg, 0, sizeof msg);
    msg.m.mn_ReplyPort = rp;
    msg.m.mn_Length = 28;
    msg.cmd = 1;
    msg.blk = blk;
    Forbid();
    if (!(port = FindPort((STRPTR)"ToolsDaemon 2.2"))) {
        Permit();
        free_block(blk);
        DeleteMsgPort(rp);
        return 0;
    }
    PutMsg(port, &msg.m);
    Permit();
    WaitPort(rp);
    GetMsg(rp);
    DeleteMsgPort(rp);
    return 1;
}

static const char *write_to(const char *path)
{
    static char m[120];
    u8 *b;
    u32 len;
    BPTR f;
    LONG w = -1;
    if (!(b = td_build(tm, &len))) return "Out of memory";
    if ((f = Open((STRPTR)path, MODE_NEWFILE)) != 0) { w = Write(f, b, (LONG)len); Close(f); }
    free(b);
    if (!f) { snprintf(m, sizeof m, "%s", TR(626, "Can't create configuration file!")); return m; }
    if (w != (LONG)len) { snprintf(m, sizeof m, "%s", TR(612, "Write error!")); return m; }
    return NULL;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    const char *e;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: load(path, 1); cur = -1; refresh(); return 0;                 /* Open... */
    case 1: if ((e = write_to(path)) != NULL) { say(e); return 1; } return 0;   /* Save As: the file only */
    case 2: td_default(tm); cur = -1; refresh(); return 0;               /* Reset: the editor's default list */
    case 3: case 4: load(MENUFILE, 1); cur = -1; refresh(); return 0;    /* Last Saved / Restore */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p)
{
    u8 *b;
    u32 l;
    int d;
    (void)p;
    if (!built || !(b = td_build(tm, &l))) return 0;
    d = !snap || l != snaplen || memcmp(b, snap, l);
    free(b);
    return d;
}

/* Save (gadget 1): the file, then the daemon (bug 2: not after a write error) */
static const char *write_td(Page *p, int archive)
{
    const char *e;
    (void)archive;
    if (!built || (!p->shown && !pending(p))) return NULL;
    if ((e = write_to(MENUFILE)) != NULL) return e;
    remember();
    if (!notify())
        MUI_Request(app, win, 0, (STRPTR)TR(10, "Information"), (STRPTR)TR(9, " _Ok "), (STRPTR)"%s",
                    (ULONG)TR(611, "ToolsDaemon is not running yet!\nTo install drag it into WbStartup."));
    return NULL;
}

static Object *page(Page *p)
{
    static const char *modes[3] = { "CLI", "WB", NULL };
    static char mk[7][2];
    static const LONG mid[7] = { 107, 108, 109, 110, 111, 0, 0 };
    static const char *const md[5] = { "P\0Previous Item", "N\0Next Item", "U\0Move Up", "D\0Move Down", "E\0Edit Name" };
    static struct Hook mh[5];
    int i;
    p->wintitle = "ToolsDaemon Preferences 2.1b";
    if (!tm && !(tm = calloc(1, sizeof *tm))) return NULL;
    load(MENUFILE, 0);                   /* start: errors not reported (0x2144) */
    remember();
    p->buttons = PB_SAVEONLY;
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->edit_after = 1;                   /* Edit: Previous/Next Item, Move Up/Down, Edit Name (#107-#111) */
    for (i = 0; i < 5; i++) {
        mh[i].h_Entry = (APTR)gad_func;
        mh[i].h_Data = NULL;
        p->edit[i].label = cat_menu(CATALOG, mid[i], md[i] + 2, mk[i]);
        if (!mk[i][0]) mk[i][0] = md[i][0];
        p->edit[i].key = mk[i];
        p->edit[i].hook = &mh[i];
    }
    lst = ListObject, InputListFrame, End;
    watch(lst, MUIA_List_Active, G_LIST);
    clst = ListObject, InputListFrame, End;
    watch(clst, MUIA_List_Active, G_CLIST);
    s_name = str(32, G_NAME);
    s_hot = str(129, G_HOT);
    s_key = str(1, G_KEY);
    set(s_key, MUIA_FixWidthTxt, (ULONG)"MM");
    s_desc = str(17, G_DESC);
    s_cmd = str(123, G_CMD);
    s_stack = StringObject, StringFrame, MUIA_String_MaxLen, 9, MUIA_String_Accept, "0123456789", MUIA_String_Integer, 4096,
        MUIA_CycleChain, 1, End;
    watch(s_stack, MUIA_String_Acknowledge, G_STACK);
    cy_mode = CycleObject, MUIA_Cycle_Entries, modes, MUIA_Cycle_Active, 1, MUIA_CycleChain, 1, End;
    watch(cy_mode, MUIA_Cycle_Active, G_MODE);
    b_bar = button(TR(210, "_Bar"), G_BAR);
    b_idel = button(TR(201, "Delete"), G_IDEL);
    b_iins = button(TR(202, "Insert"), G_IINS);
    b_cdel = button(TR(204, "Delete"), G_CDEL);
    b_cins = button(TR(205, "Insert"), G_CINS);
    b_iup = arrow(MUII_ArrowUp, G_UP);
    b_idown = arrow(MUII_ArrowDown, G_DOWN);
    b_cup = arrow(MUII_ArrowUp, G_CUP);
    b_cdown = arrow(MUII_ArrowDown, G_CDOWN);
    built = 1;
    return HGroup,
        Child, VGroup,
            Child, TextObject, MUIA_Text_Contents, (ULONG)TR(11, "Menu Items"), MUIA_Text_PreParse, "\33c", End,
            Child, ListviewObject, MUIA_Listview_List, lst, MUIA_CycleChain, 1, End,
            Child, s_name,
            Child, HGroup, MUIA_Group_SameSize, TRUE, Child, button(TR(200, "_New"), G_NEW), Child, b_idel, Child, b_iins,
                Child, HGroup, MUIA_Group_Spacing, 0, MUIA_HorizWeight, 0, Child, b_iup, Child, b_idown, End, End,
            End,
        Child, VGroup,
            Child, HGroup, Child, Label2(TR(207, "_Hot Key")), Child, s_hot, End,
            Child, HGroup,
                Child, check(TR(208, "_Menu"), G_MENU, &c_menu),
                Child, check(TR(209, "_Sub"), G_SUB, &c_sub),
                Child, b_bar,
                Child, Label2(TR(211, "_Key")), Child, s_key,
                Child, s_desc,
                End,
            Child, TextObject, MUIA_Text_Contents, (ULONG)TR(12, "Commands"), MUIA_Text_PreParse, "\33c", End,
            Child, ListviewObject, MUIA_Listview_List, clst, MUIA_CycleChain, 1, End,
            Child, s_cmd,
            Child, HGroup, Child, cy_mode, Child, s_stack, End,
            Child, HGroup, MUIA_Group_SameSize, TRUE, Child, button(TR(203, "_Add"), G_CADD), Child, b_cdel, Child, b_cins,
                Child, HGroup, MUIA_Group_Spacing, 0, MUIA_HorizWeight, 0, Child, b_cup, Child, b_cdown, End, End,
            End,
        End;
}

/* the Edit menu items: their hook data = the gadget code */
static void fix_menu_hooks(Page *p)
{
    static const int g[5] = { G_PREV, G_NEXT, G_UP, G_DOWN, G_EDIT };
    int i;
    for (i = 0; i < 5; i++) p->edit[i].hook->h_Data = (APTR)(LONG)g[i];
}

HOOK(menu_func) { (void)o; (void)args; { ULONG a[1]; a[0] = (ULONG)h->h_Data; gad_func(h, lst, a); } return 0; }

static void after(Page *p)
{
    int i;
    fix_menu_hooks(p);
    for (i = 0; i < 5; i++) p->edit[i].hook->h_Entry = (APTR)menu_func;
    if (built) { cur = -1; refresh(); }
}

static void ex(void)
{
    built = 0;
    if (tm) td_free(tm);
    free(tm); tm = NULL;
    free(snap); snap = NULL;
}

#endif

static const Module mod = {
    .name = "ToolsPrefs", .title = "ToolsDaemon", .version = "0.5", .kind = MK_ACTION, .editor = "SYS:Prefs/ToolsPrefs",
    .categories = AP_CATEGORY_INPUT,
    .page = PAGE(page), .wintitle = "ToolsDaemon Preferences 2.1b", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_td),
};

AP_INFO("Renaud Schweingruber",
        "ToolsPrefs 45.000, ToolsDaemon 2.2 editor (Nico Francois)",
        "The Workbench Tools menu of ToolsDaemon (S:ToolsDaemon.menu): menus, commands and hotkeys.")
AP_MODULE(mod, ToolsPrefs, "0.5 (25.11.2026)")
