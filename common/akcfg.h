/* akcfg.h - the shared frame of Andreas Kleinert's akDatatypes 45.x prefs editors (akPNGPrefs 45.95,
 * akNAILPrefs 45.75; StormWizard GUIs, not the akGIF/akSVG 43.2 MUI editors of akdt.h, whose reader and
 * writer differ). docs/akpng-spec-2026-11-24.md has the editors' behaviour with code offsets
 * (akPNGPrefs hunk 2 unless named).
 *
 * The file is a list of lines kept whole, as the editors keep it (reader 0xd2c, writer 0xe6e): a gadget
 * change only replaces the value of the first line with its key, unknown lines and comments go back as
 * they came. Pure part (akc_*) built also under AP_NO_GUI and host-tested; the GUI part (process chooser,
 * task files, Load Task) only for the Amiga.
 *
 * Original bugs not copied (spec section 6): 1 a line "KEY=" written back as "KEY" and "=x" as "x" (written
 * as read); 2 lines over 254 characters split in two (kept whole); 3 a missing or empty file makes the
 * editor write the default file at once, even when the user then cancels (defaults only in memory, written
 * by Save/Use); 6 write failures silent (reported, the page stays); 7 the process chooser's Use without a
 * choice writes the editor's own process file (Use needs a choice).
 */

typedef struct { char *k, *v; int c; } AkLn;   /* key, value (NULL: no '='), c: comment line kept in v */
typedef struct { AkLn *l; int n, cap; } AkCfg;

/* 0x1c38: ASCII a-z folded only */
static int akc_icmp(const char *a, const char *b)
{
    for (;; a++, b++) {
        int x = (unsigned char)*a, y = (unsigned char)*b;
        if (x >= 'a' && x <= 'z') x -= 32;
        if (y >= 'a' && y <= 'z') y -= 32;
        if (x != y) return x - y;
        if (!y) return 0;
    }
}

static char *akc_dup(const char *s, int n)
{
    char *d = malloc((size_t)n + 1);
    if (d) { memcpy(d, s, (size_t)n); d[n] = 0; }
    return d;
}

static void akc_free(AkCfg *c)
{
    int i;
    for (i = 0; i < c->n; i++) { free(c->l[i].k); free(c->l[i].v); }
    free(c->l);
    c->l = NULL; c->n = c->cap = 0;
}

/* 0x111a: one line appended */
static int akc_add(AkCfg *c, const char *k, int kl, const char *v, int vl, int comment)
{
    AkLn *x;
    if (c->n == c->cap) {
        int nc = c->cap ? c->cap * 2 : 16;
        AkLn *nl = realloc(c->l, sizeof(AkLn) * (size_t)nc);
        if (!nl) return 0;
        c->l = nl; c->cap = nc;
    }
    x = &c->l[c->n];
    x->c = comment;
    if (!(x->k = akc_dup(k, kl))) return 0;
    x->v = NULL;
    if (v && !(x->v = akc_dup(v, vl))) { free(x->k); return 0; }
    c->n++;
    return 1;
}

/* the reader (0xd2c): per line one trailing LF or CR cut; '/' or ';' first = comment; else KEY=VALUE at the
 * first '=', or KEY alone. Returns the number of lines (0: the editor takes the file as missing, 0x60a) */
static int akc_parse(AkCfg *c, const u8 *b, u32 len)
{
    u32 i = 0;
    akc_free(c);
    while (i < len) {
        u32 s = i, e;
        const char *t = (const char *)b + s, *eq;
        int n;
        while (i < len && b[i] != '\n') i++;
        if (i < len) i++;                    /* the LF read with the line */
        e = i;
        n = (int)(e - s);
        if (n && (t[n - 1] == '\n' || t[n - 1] == '\r')) n--;
        if (n && (t[0] == '/' || t[0] == ';')) { if (!akc_add(c, "", 0, t, n, 1)) return c->n; continue; }
        eq = memchr(t, '=', (size_t)n);
        if (eq) { if (!akc_add(c, t, (int)(eq - t), eq + 1, (int)(t + n - eq - 1), 0)) return c->n; }
        else if (!akc_add(c, t, n, NULL, 0, 0)) return c->n;
    }
    return c->n;
}

/* the writer (0xe6e): one line each, LF after every line (bug 1: "KEY=" and "=x" kept) */
static u8 *akc_build(const AkCfg *c, u32 *len)
{
    size_t sz = 1;
    int i;
    char *b, *o;
    for (i = 0; i < c->n; i++) sz += strlen(c->l[i].k) + (c->l[i].v ? strlen(c->l[i].v) : 0) + 2;
    if (!(b = malloc(sz))) return NULL;
    o = b;
    for (i = 0; i < c->n; i++) {
        const AkLn *x = &c->l[i];
        if (x->c) o += sprintf(o, "%s\n", x->v);
        else if (x->v) o += sprintf(o, "%s=%s\n", x->k, x->v);
        else o += sprintf(o, "%s\n", x->k);
    }
    *len = (u32)(o - b);
    return (u8 *)b;
}

/* 0xf60: the first line with that key (case ignored); *found 1 even when it has no value */
static const char *akc_get(const AkCfg *c, const char *k, int *found)
{
    int i;
    *found = 0;
    for (i = 0; i < c->n; i++)
        if (!c->l[i].c && !akc_icmp(c->l[i].k, k)) { *found = 1; return c->l[i].v; }
    return NULL;
}

/* 0x104e: the first line with that key gets the value, else "KEY=value" appended */
static int akc_set(AkCfg *c, const char *k, const char *v)
{
    int i;
    for (i = 0; i < c->n; i++)
        if (!c->l[i].c && !akc_icmp(c->l[i].k, k)) {
            char *d = akc_dup(v, (int)strlen(v));
            if (!d) return 0;
            free(c->l[i].v);
            c->l[i].v = d;
            return 1;
        }
    return akc_add(c, k, (int)strlen(k), v, (int)strlen(v), 0);
}

/* the editors' load (PNG 0x5e2, NAIL 0x56a): the file, or (missing / no line) the default text; then each
 * key not found appended with its default (PNG 0x6da..0x764). keys/defs NULL-ended. */
static void akc_load(AkCfg *c, const u8 *b, u32 len, const char *deftext, const char *const *keys,
                     const char *const *defs)
{
    int i, f;
    if (!b || !akc_parse(c, b, len)) akc_parse(c, (const u8 *)deftext, (u32)strlen(deftext));
    for (i = 0; keys && keys[i]; i++) {
        akc_get(c, keys[i], &f);
        if (!f) akc_set(c, keys[i], defs[i]);
    }
}

/* the two-state gadgets (0xa76): "ON" -> 1, "OFF", no value, other text -> 0 (case ignored) */
static int akc_onoff(const AkCfg *c, const char *k)
{
    int f;
    const char *v = akc_get(c, k, &f);
    return v && !akc_icmp(v, "ON");
}

#ifndef AP_NO_GUI
#include <exec/execbase.h>

/* a file written whole, its drawer made first (bug 3: the editor makes ENV:Datatypes and ENVARC:Datatypes
 * only when it writes the default file at start, 0x612) */
static int akc_write(const char *path, const AkCfg *c)
{
    char dir[300], *e;
    u8 *b;
    u32 l;
    LONG w = -1;
    BPTR f;
    if (!(b = akc_build(c, &l))) return 0;
    snprintf(dir, sizeof dir, "%s", path);
    if ((e = (char *)PathPart((STRPTR)dir)) != NULL && e > dir && e[-1] != ':') {
        BPTR k;
        *e = 0;
        if ((k = Lock((STRPTR)dir, SHARED_LOCK)) != 0) UnLock(k);
        else if ((k = CreateDir((STRPTR)dir)) != 0) UnLock(k);
    }
    if ((f = Open((STRPTR)path, MODE_NEWFILE)) != 0) { w = Write(f, b, (LONG)l); if (!Close(f)) w = -1; }
    free(b);
    return w == (LONG)l;
}

static void akc_dir(const char *path)          /* 0x988 / 0x9ec: CreateDir, result only unlocked */
{
    BPTR l = CreateDir((STRPTR)path);
    if (l) UnLock(l);
}

/* ---- the process chooser of Task Save / Task Use (0x12b0): window "Process Selection", list of the
 * processes (ThisTask, TaskReady, TaskWait; NT_PROCESS only, 0x15da), _Use / _Cancel ---- */
static Object *akc_pw, *akc_plist;
static int akc_parch;                            /* 1 = Task Save (ENV and ENVARC), 0 = Task Use (ENV) */
static const char *akc_base;                     /* "akPNG" */
static AkCfg *akc_cur;

static void akc_say(const char *t, const char *a)
{
    MUI_Request(app, win, 0, NULL, (STRPTR)"OK", (STRPTR)t, (ULONG)a);
}

static void akc_pclose(void)
{
    if (!akc_pw) return;
    set(akc_pw, MUIA_Window_Open, FALSE);
    DoMethod(app, OM_REMMEMBER, (ULONG)akc_pw);
    MUI_DisposeObject(akc_pw);
    akc_pw = akc_plist = NULL;
}
HOOK(akc_pclose_func) { (void)h; (void)o; (void)args; akc_pclose(); return 0; }
HOOKDEF(akc_pclose_hook, akc_pclose_func);

/* Use (CPM_USE 11): the task file(s) written (ENV:Datatypes/<base>.prefs_Tasks/<process>, 0x988 / 0x9a2;
 * Task Save also ENVARC, 0x9ec..0xa30). The editor quits after; the page stays. */
HOOK(akc_pdone_func)
{
    (void)h; (void)o;
    if (args[0] && akc_plist) {
        char *name = NULL, env[300], arc[300], dir[300];
        DoMethod(akc_plist, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&name);
        if (!name) { DisplayBeep(NULL); return 0; }      /* bug 7 */
        snprintf(env, sizeof env, "ENV:Datatypes/%s.prefs_Tasks/%s", akc_base, name);
        snprintf(arc, sizeof arc, "ENVARC:Datatypes/%s.prefs_Tasks/%s", akc_base, name);
        snprintf(dir, sizeof dir, "ENV:Datatypes/%s.prefs_Tasks", akc_base);
        akc_dir(dir);
        if (akc_parch) { snprintf(dir, sizeof dir, "ENVARC:Datatypes/%s.prefs_Tasks", akc_base); akc_dir(dir); }
        if (!akc_write(env, akc_cur)) akc_say("Cannot write %s.", env);
        else if (akc_parch && !akc_write(arc, akc_cur)) akc_say("Cannot write %s.", arc);
    }
    DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 2, MUIM_CallHook, (ULONG)&akc_pclose_hook);
    return 0;
}
HOOKDEF(akc_pdone_hook, akc_pdone_func);

static void akc_procs(Object *l)
{
    struct ExecBase *eb = SysBase;
    char names[64][80];
    struct Node *nd;
    int n = 0, i, k;
    Forbid();
    for (k = 0; k < 3; k++) {
        nd = k == 0 ? (struct Node *)eb->ThisTask : k == 1 ? eb->TaskReady.lh_Head : eb->TaskWait.lh_Head;
        for (; nd && n < 64; nd = k ? nd->ln_Succ : NULL) {
            if (k && !nd->ln_Succ) break;
            if (nd->ln_Type == NT_PROCESS && nd->ln_Name) snprintf(names[n++], 80, "%s", nd->ln_Name);
        }
    }
    Permit();
    for (i = 0; i < n; i++) DoMethod(l, MUIM_List_InsertSingle, (ULONG)names[i], MUIV_List_Insert_Bottom);
}

static void akc_task(int archive)
{
    Object *use, *cancel;
    if (akc_pw) return;
    akc_parch = archive;
    akc_pw = WindowObject, MUIA_Window_Title, "Process Selection", MUIA_Window_ScreenTitle, "akPNG Preferences",
        MUIA_Window_RefWindow, win, MUIA_Window_LeftEdge, MUIV_Window_LeftEdge_Centered,
        MUIA_Window_TopEdge, MUIV_Window_TopEdge_Centered,
        WindowContents, VGroup,
            Child, ListviewObject, MUIA_CycleChain, 1, MUIA_Listview_List, akc_plist = ListObject, InputListFrame,
                MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
                MUIA_List_DestructHook, MUIV_List_DestructHook_String, End, End,
            Child, HGroup,
                Child, use = MUI_MakeObject(MUIO_Button, (ULONG)"_Use"),
                Child, HSpace(0),
                Child, cancel = MUI_MakeObject(MUIO_Button, (ULONG)"_Cancel"),
                End,
            End,
        End;
    if (!akc_pw) { akc_plist = NULL; return; }
    akc_procs(akc_plist);
    DoMethod(app, OM_ADDMEMBER, (ULONG)akc_pw);
    DoMethod(akc_pw, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&akc_pdone_hook, 0);
    DoMethod(cancel, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&akc_pdone_hook, 0);
    DoMethod(use, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&akc_pdone_hook, 1);
    set(akc_pw, MUIA_Window_Open, TRUE);
}
HOOK(akc_tsave_func) { (void)h; (void)o; (void)args; akc_task(1); return 0; }
HOOKDEF(akc_tsave_hook, akc_tsave_func);
HOOK(akc_tuse_func) { (void)h; (void)o; (void)args; akc_task(0); return 0; }
HOOKDEF(akc_tuse_hook, akc_tuse_func);

/* Load Task (menu, 0x11c6): ASL requester in ENV:Datatypes/<base>.prefs_Tasks, pattern #?; the chosen file
 * loaded as at start. Returns the path in out, 1 = chosen. */
static int akc_pick_task(char *out, int len)
{
    struct FileRequester *fr;
    char dir[300];
    int ok = 0;
    snprintf(dir, sizeof dir, "ENV:Datatypes/%s.prefs_Tasks", akc_base);
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)"Select task-specific configuration",
                                       ASLFR_PositiveText, (ULONG)"OK", ASLFR_NegativeText, (ULONG)"Cancel",
                                       ASLFR_InitialFile, (ULONG)"", ASLFR_InitialDrawer, (ULONG)dir,
                                       ASLFR_InitialPattern, (ULONG)"#?", ASLFR_Flags1, FRF_DOPATTERNS, TAG_DONE)))
        return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE) && fr->fr_File[0]) {
        snprintf(out, (size_t)len, "%s", (char *)fr->fr_Drawer);
        ok = AddPart((STRPTR)out, fr->fr_File, (ULONG)len) != 0;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return ok;
}
#endif
