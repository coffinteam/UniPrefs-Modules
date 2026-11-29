/* PictureDatatype - picture.datatype settings, as PictDT 45.3 (17.2.2002) edits them:
 *   ENV[ARC]:classes/datatypes/picture/ForceV43        program names, one per line ("%s\n" each)
 *   ENV[ARC]:classes/datatypes/picture/DitherHiColour  one byte, '1' or '0' (SetVar, GVF_GLOBAL_ONLY)
 * docs/pictdt-os39-spec-2026-11-24.md has the editor's behaviour with its code offsets (audited 25.11 against
 * the binary: no behaviour difference found).
 * pd_parse/pd_build are host-tested (the user's files read and written back byte for byte, the defaults).
 *
 * Original bugs not copied (spec section 6): 1 write errors never reported, the window closes anyway (reported
 * here, the page stays); 2 lines over 255 characters read as several entries (kept whole); 3 Last Saved / Restore
 * keep the current list when the file is missing (the list is emptied, as at start); 4 Add file inserts at the
 * top, Add task at the bottom (both at the bottom); 5 Add file: a file that cannot be opened or is shorter than
 * 4 bytes is silently ignored (reported like a non-executable file); 7 a line starting with NUL makes the reader
 * test and clear buf[-1] (none here); 8 a task without a name gives a NULL list text ("" here).
 * The original has no Open... and no Save As... (its menu table, data 0x08): ghosted here as well.
 */
#include "kit.h"

#define CATALOG "Sys/prefs.catalog"

typedef struct { int n, cap; char **s; int dither; } PDPrefs;

void pd_clear(PDPrefs *p)
{
    int i;
    for (i = 0; i < p->n; i++) free(p->s[i]);
    free(p->s);
    p->s = NULL;
    p->n = p->cap = 0;
}

/* append a copy of t (len bytes); 0 = out of memory */
static int pd_add(PDPrefs *p, const char *t, int len)
{
    char *c;
    if (p->n == p->cap) {
        int nc = p->cap ? p->cap * 2 : 16;
        char **ns = realloc(p->s, (size_t)nc * sizeof *ns);
        if (!ns) return 0;
        p->s = ns;
        p->cap = nc;
    }
    if (!(c = malloc((size_t)len + 1))) return 0;
    memcpy(c, t, (size_t)len);
    c[len] = 0;
    p->s[p->n++] = c;
    return 1;
}

/* Reset To Defaults (0x27d2): these five names (text 0x2782-0x27b8), Dither HiColour on */
void pd_defaults(PDPrefs *p)
{
    static const char *const def[] = { "MultiView", "\xab IPrefs \xbb", "AmigaGuide", "WBStartup++", "AmigaWriter" };
    int i;
    pd_clear(p);
    for (i = 0; i < 5; i++) pd_add(p, def[i], (int)strlen(def[i]));
    p->dither = 1;
}

/* ForceV43 (reader 0x260c): FGets lines, one trailing '\n' removed, each line one entry (also an empty one);
 * the text ends at a NUL byte (strlen); bug 2: no cut at 255 characters */
void pd_parse_list(PDPrefs *p, const u8 *b, u32 len)
{
    u32 i = 0;
    pd_clear(p);
    while (i < len) {
        u32 s = i, e;
        while (i < len && b[i] != '\n') i++;
        e = i;
        if (i < len) i++;                /* the '\n' */
        {
            u32 k = s;
            while (k < e && b[k]) k++;
            pd_add(p, (const char *)b + s, (int)(k - s));
        }
    }
}

/* the writer (0x24f8): FPrintf "%s\n" per entry, in list order */
u8 *pd_build_list(const PDPrefs *p, u32 *len)
{
    u32 n = 0, o = 0;
    int i;
    u8 *b;
    for (i = 0; i < p->n; i++) n += (u32)strlen(p->s[i]) + 1;
    if (!(b = malloc(n ? n : 1))) return NULL;
    for (i = 0; i < p->n; i++) {
        u32 l = (u32)strlen(p->s[i]);
        memcpy(b + o, p->s[i], l);
        o += l;
        b[o++] = '\n';
    }
    *len = o;
    return b;
}

/* DitherHiColour (0x2738): GetVar(name, buf, 80, GVF_GLOBAL_ONLY) > 0 -> buf[0] != '0'; missing, empty or a
 * first line that is empty (GetVar stops at '\n') -> on */
int pd_parse_dither(const u8 *b, u32 len, int exists)
{
    if (!exists || !len || b[0] == '\n') return 1;
    return b[0] != '0';
}

/* written (0x259a): SetVar(name, "1" or "0", 1, GVF_GLOBAL_ONLY): exactly one byte */
char pd_build_dither(int on) { return on ? '1' : '0'; }

#ifdef AP_NO_GUI
/* host test: the list file read and built again; the defaults as the editor writes them */
u8 *pd_rebuild_list(const u8 *b, u32 len, u32 *olen, int *n)
{
    PDPrefs p = { 0, 0, NULL, 1 };
    u8 *o;
    pd_parse_list(&p, b, len);
    *n = p.n;
    o = pd_build_list(&p, olen);
    pd_clear(&p);
    return o;
}

u8 *pd_default_list(u32 *olen, char *dither)
{
    PDPrefs p = { 0, 0, NULL, 0 };
    u8 *o;
    pd_defaults(&p);
    o = pd_build_list(&p, olen);
    *dither = pd_build_dither(p.dither);
    pd_clear(&p);
    return o;
}
#endif

#ifndef AP_NO_GUI
#include <exec/execbase.h>
#include <dos/dosextens.h>

/* list helpers of the page */
static void pd_remove(PDPrefs *p, int i)
{
    if (i < 0 || i >= p->n) return;
    free(p->s[i]);
    memmove(&p->s[i], &p->s[i + 1], (size_t)(p->n - i - 1) * sizeof p->s[0]);
    p->n--;
}

/* exact (case-sensitive) compare, as the editor's duplicate check (0x1bec, strcmp 0x37f0) */
static int pd_find(const PDPrefs *p, const char *t)
{
    int i;
    for (i = 0; i < p->n; i++) if (!strcmp(p->s[i], t)) return i;
    return -1;
}

static int pd_copy(PDPrefs *d, const PDPrefs *s)
{
    int i;
    pd_clear(d);
    d->dither = s->dither;
    for (i = 0; i < s->n; i++) if (!pd_add(d, s->s[i], (int)strlen(s->s[i]))) return 0;
    return 1;
}

static int pd_equal(const PDPrefs *a, const PDPrefs *b)
{
    int i;
    if (a->n != b->n || (a->dither != 0) != (b->dither != 0)) return 0;
    for (i = 0; i < a->n; i++) if (strcmp(a->s[i], b->s[i])) return 0;
    return 1;
}

#define DIR_ENV    "Env:classes/datatypes/picture"
#define DIR_ARC    "Envarc:classes/datatypes/picture"
#define LIST_ENV   "ENV:classes/datatypes/picture/ForceV43"
#define LIST_ARC   "ENVARC:classes/datatypes/picture/ForceV43"
#define DITH_ENV   "ENV:classes/datatypes/picture/DitherHiColour"
#define DITH_ARC   "ENVARC:classes/datatypes/picture/DitherHiColour"

static PDPrefs cur, snap;
static int built, quiet;
static Object *lst, *c_dither, *tw, *tlst;

/* ---- files ----------------------------------------------------------------------------------------------- */

/* load (0x260c): ENV (arc 0) or ENVARC (arc 1); bug 3: a missing list file gives an empty list */
static void load(int arc)
{
    u8 *b = NULL;
    u32 len = 0;
    int ok, d;
    ok = io_load(arc ? LIST_ARC : LIST_ENV, &b, &len);
    if (ok) pd_parse_list(&cur, b, len); else pd_clear(&cur);
    free(b);
    b = NULL; len = 0;
    ok = io_load(arc ? DITH_ARC : DITH_ENV, &b, &len);
    d = pd_parse_dither(b, len, ok);
    free(b);
    cur.dither = d;
}

/* the drawers (0x23a8): CreateDir of every level, "already there" (202, 203) taken as done */
static void make_dirs(const char *path)
{
    char t[64];
    int i, l = (int)strlen(path);
    if (l >= (int)sizeof t) return;
    strcpy(t, path);
    for (i = 1; i <= l; i++) {
        if (i < l && t[i] != '/') continue;
        if (i < l) t[i] = 0;
        {
            BPTR k = CreateDir((STRPTR)t);
            if (k) UnLock(k);
            else if (IoErr() != ERROR_OBJECT_IN_USE && IoErr() != ERROR_OBJECT_EXISTS) return;
        }
        if (i < l) t[i] = '/';
    }
}

/* one destination (0x24f8): drawers, ForceV43, then (only when it was written) DitherHiColour */
static const char *write_one(int arc)
{
    static char m[160];
    const char *path = arc ? LIST_ARC : LIST_ENV;
    char v[2];
    u8 *b;
    u32 l;
    BPTR f;
    LONG w = -1;
    make_dirs(arc ? DIR_ARC : DIR_ENV);
    if (!(b = pd_build_list(&cur, &l))) return "Out of memory";
    if ((f = Open((STRPTR)path, MODE_NEWFILE)) != 0) {
        w = l ? Write(f, b, (LONG)l) : 0;
        Close(f);
    }
    free(b);
    if (w != (LONG)l) { snprintf(m, sizeof m, "%s could not be written.", path); return m; }   /* bug 1 */
    v[0] = pd_build_dither(cur.dither);
    v[1] = 0;
    if (!SetVar((STRPTR)(arc ? DITH_ARC : DITH_ENV), (STRPTR)v, 1, GVF_GLOBAL_ONLY)) {
        snprintf(m, sizeof m, "%s could not be written.", arc ? DITH_ARC : DITH_ENV);
        return m;
    }
    return NULL;
}

/* the running datatype (0x1b74): open and revision > 12 -> its function at -36 reads the settings again */
static void reload_datatype(void)
{
    struct Library *l;
    int go = 0;
    Forbid();
    l = (struct Library *)FindName(&SysBase->LibList, (STRPTR)"picture.datatype");
    if (l && l->lib_OpenCnt && l->lib_Revision > 12) go = 1;
    Permit();
    if (go && (l = OpenLibrary((STRPTR)"datatypes/picture.datatype", 45)) != NULL) {
        register struct Library *a6 __asm("a6") = l;
        __asm volatile("jsr -36(a6)" : "+r"(a6) : : "d0", "d1", "a0", "a1", "cc", "memory");
        CloseLibrary(l);
    }
}

/* ---- the page ---------------------------------------------------------------------------------------------- */

static void show(void)
{
    int i;
    quiet = 1;
    set(lst, MUIA_List_Quiet, TRUE);
    DoMethod(lst, MUIM_List_Clear);
    for (i = 0; i < cur.n; i++) DoMethod(lst, MUIM_List_InsertSingle, (ULONG)cur.s[i], MUIV_List_Insert_Bottom);
    set(lst, MUIA_List_Quiet, FALSE);
    nnset(c_dither, MUIA_Selected, cur.dither != 0);
    quiet = 0;
}

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)TR(28, "OK"), (STRPTR)"%s", (ULONG)t);
}

/* append (bug 4: Add file and Add task both add at the bottom); an entry already there is not added again */
static void add_name(const char *t)
{
    if (pd_find(&cur, t) >= 0) return;
    if (pd_add(&cur, t, (int)strlen(t))) DoMethod(lst, MUIM_List_InsertSingle, (ULONG)t, MUIV_List_Insert_Bottom);
}

/* Add file (gadget 14, 0x2174): the chosen file's name when it starts with HUNK_HEADER */
static void add_file(void)
{
    struct FileRequester *fr;
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return;
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), ASLFR_SleepWindow, TRUE, ASLFR_RejectIcons, TRUE,
                           TAG_DONE) && fr->fr_File && fr->fr_File[0] && pd_find(&cur, (char *)fr->fr_File) < 0) {
        BPTR dir = Lock(fr->fr_Drawer, SHARED_LOCK), old, f = 0;
        ULONG id = 0;
        LONG err = 0, r = 0;
        if (dir) {
            old = CurrentDir(dir);
            if ((f = Open(fr->fr_File, MODE_OLDFILE)) != 0) { r = Read(f, &id, 4); Close(f); }
            else err = IoErr();
            CurrentDir(old);
            UnLock(dir);
        } else err = IoErr();
        if (f && r == 4 && id == 0x3F3) add_name((char *)fr->fr_File);
        else {                           /* 0xd34: "Error in file\n%s" + "\n" + Fault(121) (bug 5: all cases) */
            char m[400], ft[120];
            int n;
            snprintf(m, sizeof m, TR(4, "Error in file\n%s"), (char *)fr->fr_File);
            n = (int)strlen(m);
            if (!Fault(err ? err : ERROR_FILE_NOT_OBJECT, NULL, (STRPTR)ft, sizeof ft)) ft[0] = 0;
            snprintf(m + n, sizeof m - n, "\n%s", ft);
            say(m);
        }
    }
    MUI_FreeAslRequest(fr);
}

/* ---- the task chooser (0x1e12 list, 0x1f4a window) ---- */

static char **tnames;
static int tn;

static void tnames_free(void)
{
    int i;
    for (i = 0; i < tn; i++) FreeVec(tnames[i]);
    FreeVec(tnames);
    tnames = NULL;
    tn = 0;
}

static int cmp_name(const void *a, const void *b) { return (int)Stricmp(*(char **)a, *(char **)b); }

/* every task in TaskReady and TaskWait: a CLI process by FilePart of its command name (when not empty),
 * the others by their node name; sorted ignoring case (Stricmp) */
static void tasks_collect(void)
{
    struct List *ls[2];
    struct Node *nd;
    char buf[260];
    int k, max = 0;
    tnames_free();
    Forbid();
    ls[0] = &SysBase->TaskReady;
    ls[1] = &SysBase->TaskWait;
    for (k = 0; k < 2; k++) for (nd = ls[k]->lh_Head; nd->ln_Succ; nd = nd->ln_Succ) max++;
    tnames = AllocVec((ULONG)(max ? max : 1) * sizeof(char *), MEMF_PUBLIC | MEMF_CLEAR);
    for (k = 0; tnames && k < 2; k++)
        for (nd = ls[k]->lh_Head; nd->ln_Succ && tn < max; nd = nd->ln_Succ) {
            const char *t = nd->ln_Name ? nd->ln_Name : "";
            if (nd->ln_Type == NT_PROCESS && ((struct Process *)nd)->pr_CLI) {
                struct CommandLineInterface *cli = BADDR(((struct Process *)nd)->pr_CLI);
                UBYTE *bs = BADDR(cli->cli_CommandName);
                if (bs) {
                    int l = bs[0];
                    memcpy(buf, bs + 1, (size_t)l);
                    buf[l] = 0;
                    if (*FilePart((STRPTR)buf)) t = (const char *)FilePart((STRPTR)buf);
                }
            }
            if ((tnames[tn] = AllocVec((ULONG)strlen(t) + 1, MEMF_PUBLIC)) != NULL) strcpy(tnames[tn++], t);
        }
    Permit();
    if (tn > 1) qsort(tnames, (size_t)tn, sizeof *tnames, cmp_name);
}

static void chooser_close(void)
{
    if (!tw) return;
    set(tw, MUIA_Window_Open, FALSE);
    DoMethod(app, OM_REMMEMBER, (ULONG)tw);
    MUI_DisposeObject(tw);
    tw = tlst = NULL;
    tnames_free();
    set(win, MUIA_Window_Sleep, FALSE);
}

HOOK(tclose_func) { (void)h; (void)o; (void)args; chooser_close(); return 0; }
HOOKDEF(tclose_hook, tclose_func);

/* 1: Use or a double click, 0: Cancel or the close gadget (0x2016) */
HOOK(tdo_func)
{
    (void)h; (void)o;
    if (!tw) return 0;
    if (args[0] == 1) {
        char *t = NULL;
        DoMethod(tlst, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&t);
        if (!t) { DisplayBeep(NULL); return 0; }            /* nothing chosen: beep, the window stays */
        add_name(t);
    }
    DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 2, MUIM_CallHook, (ULONG)&tclose_hook);
    return 0;
}
HOOKDEF(tdo_hook, tdo_func);

static void add_task(void)
{
    Object *b_use, *b_cancel;
    int i;
    if (tw) return;
    tasks_collect();
    tlst = str_list();
    tw = WindowObject, MUIA_Window_Title, (ULONG)TR(28005, "Choose a task"), MUIA_Window_ID, MAKE_ID('P','D','T','K'),
        MUIA_Window_RefWindow, win,
        WindowContents, VGroup,
            Child, ListviewObject, MUIA_Listview_List, tlst, MUIA_CycleChain, 1, End,
            Child, HGroup,
                Child, b_use = MUI_MakeObject(MUIO_Button, (ULONG)TR(26, "_Use")),
                Child, HSpace(0),
                Child, b_cancel = MUI_MakeObject(MUIO_Button, (ULONG)TR(27, "_Cancel")),
                End,
            End,
        End;
    if (!tw) { tlst = NULL; tnames_free(); return; }
    for (i = 0; i < tn; i++) DoMethod(tlst, MUIM_List_InsertSingle, (ULONG)tnames[i], MUIV_List_Insert_Bottom);
    DoMethod(app, OM_ADDMEMBER, (ULONG)tw);
    DoMethod(tw, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&tdo_hook, 0);
    DoMethod(b_use, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&tdo_hook, 1);
    DoMethod(b_cancel, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&tdo_hook, 0);
    DoMethod(tlst, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&tdo_hook, 1);
    set(win, MUIA_Window_Sleep, TRUE);     /* the editor puts a busy pointer on its window meanwhile (0x1f4a) */
    set(tw, MUIA_Window_Open, TRUE);
}

enum { G_ADDTASK = 7, G_REMOVE = 8, G_DITHER = 9, G_ADDFILE = 14 };   /* the editor's gadget numbers */

HOOK(gad_func)
{
    LONG v = 0;
    (void)h; (void)o;
    if (quiet) return 0;
    switch ((int)args[0]) {
    case G_ADDTASK: add_task(); break;
    case G_ADDFILE: add_file(); break;
    case G_REMOVE:                       /* 0x22e6: the selected entry, nothing when none */
        get(lst, MUIA_List_Active, &v);
        if (v >= 0 && v < cur.n) { pd_remove(&cur, (int)v); DoMethod(lst, MUIM_List_Remove, (ULONG)v); }
        break;
    case G_DITHER: get(c_dither, MUIA_Selected, &v); cur.dither = v != 0; break;
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static Object *button(const char *t, int g)
{
    Object *b = SimpleButton(t);
    DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
    return b;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p; (void)path;
    switch ((int)(LONG)h->h_Data) {
    case 2: pd_defaults(&cur); show(); return 0;   /* Reset To Defaults (0x27d2) */
    case 3: load(1); show(); return 0;             /* Last Saved: ENVARC (0x2898) */
    case 4: load(0); show(); return 0;             /* Restore: ENV (0x2920) */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p) { (void)p; return built && !pd_equal(&cur, &snap); }

/* Save (gadget 11, 0x25e0): ENVARC then ENV, then the datatype; Use (gadget 12, 0x25f2): ENV, then the datatype */
static const char *write_pd(Page *p, int archive)
{
    const char *e = NULL;
    if (!built || (!p->shown && !pending(p))) return NULL;
    if (archive) e = write_one(1);
    {
        const char *e2 = write_one(0);
        if (!e) e = e2;
    }
    reload_datatype();
    if (!e) pd_copy(&snap, &cur);
    return e;
}

static Object *page(Page *p)
{
    int i;
    p->wintitle = TR(28000, "Picture.datatype");
    load(0);                             /* start (0x11e6): ENV only, the FROM argument is not read */
    pd_copy(&snap, &cur);
    for (i = 2; i < 5; i++) {            /* no Open... / Save As... in the editor: [0] and [1] stay ghosted */
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    lst = str_list();
    c_dither = MUI_MakeObject(MUIO_Checkmark, NULL);
    DoMethod(c_dither, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&gad_hook, G_DITHER);
    built = 1;
    {
        Object *g = VGroup,
            Child, TextObject, MUIA_Text_Contents, (ULONG)TR(28006, "V43 compatible programs"), MUIA_Text_PreParse,
                "\33c", End,
            Child, ListviewObject, MUIA_Listview_List, lst, MUIA_CycleChain, 1, End,
            Child, HGroup,
                Child, button(TR(28003, "Add task"), G_ADDTASK),
                Child, button(TR(28004, "Add file"), G_ADDFILE),
                Child, button(TR(28002, "Remove"), G_REMOVE),
                End,
            Child, HGroup, Child, c_dither, Child, LLabel1(TR(28001, "Dither HiColour")), Child, HSpace(0), End,
            End;
        if (!g) { built = 0; return NULL; }
        show();
        return g;
    }
}

static void ex(void)
{
    built = 0;
    tw = tlst = NULL;                    /* disposed with the application */
    tnames_free();
    pd_clear(&cur);
    pd_clear(&snap);
}

#endif

static const Module mod = {
    .name = "PictureDatatype_OS39", .title = "Picture", .version = "0.4", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Datatypes/PictDT", .categories = AP_CATEGORY_OS39,
    .page = PAGE(page), .wintitle = "Picture.datatype", .exit = EXIT(ex),
    .write = WRITE(write_pd),
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 PictDT 45.3",
        "picture.datatype settings: the programs forced to the V43 interface and high-colour dithering.",
           "AmigaOS 3.9")
AP_MODULE(mod, PictureDatatype_OS39, "0.4 (25.11.2026)")
