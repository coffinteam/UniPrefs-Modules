/* OpenURL - openurl.library's preferences: the browsers, mailers and FTP
 * clients URLs go to, and the options. Page of OpenURL-Prefs 7.18 (tabs,
 * lists, edit windows, bubble help), its texts from OpenURL.catalog by its
 * numbers. Read and written through openurl.library (URL_GetPrefs,
 * URL_SetPrefs), as the editor does; the page shown writes on Save, Use and
 * Apply as the editor does, changed or not (another page only when changed).
 */
#include "kit.h"

#ifndef AP_NO_GUI
#include <exec/ports.h>
#include <exec/execbase.h>
#include <libraries/openurl.h>
#define __NOLIBBASE__
#include <proto/openurl.h>
static struct Library *OpenURLBase;

#define CATALOG "OpenURL.catalog"         /* OpenURL-Prefs 7.18's, by its numbers */

/* the bubble help of OpenURL-Prefs 7.18, its built-in English */
static const struct { short id; const char *text; } helps[] = {
    { 306, "Save preferences." }, { 308, "Use preferences." }, { 310, "Use preferences without closing window." },
    { 312, "Close window, without using preferences." },
    { 401, "Add a new entry." }, { 403, "Edit active entry." }, { 405, "Clone active entry." },
    { 407, "Delete active entry." }, { 409, "Disable active entry." }, { 410, "Move active entry up." },
    { 411, "Move active entry down." }, { 501, "Apply changes." }, { 503, "Close window." },
    { 511, "Name of entry." }, { 513, "Complete path to the application." },
    { 515, "Name of the application ARexx port\nto send commands to." },
    { 517, "ARexx command to uniconify the application." },
    { 519, "ARexx command to move the application\nscreen to front." },
    { 521, "ARexx command to reach an URL." }, { 523, "ARexx command to reach an URL\nin a new window (or tab)." },
    { 600, "List of browsers." }, { 700, "List of Mailers." },
    { 704, "ARexx command to open a\n\"write a new EMail window\"." }, { 800, "List of FTP clients." },
    { 804, "If selected, \"ftp://\" is removed\nfrom the URL." },
    { 903, "If selected, \"http://\" is added to any URL\nwithout a scheme, so that it is opened in the\nbrowser." },
    { 905, "If selected, \"mailto:\" URLs are sent to\nthe mailer, otherwise they are sent to the\nbrowser." },
    { 907, "If selected, \"ftp://\" URLs are sent to\nthe FTP client, otherwise they are sent to\nthe browser." },
    { 909, "If selected, the application is uniconified,\nbefore sending the URL to it." },
    { 911, "If selected, the application screen is moved\nto front, before sending the URL." },
    { 913, "If selected, a new application window (or tab)\nis opened, before sending the URL." },
    { 915, "If selected, a new application is run, if none is found." },
};

static const char *HELP(LONG id)
{
    unsigned i;
    for (i = 0; i < sizeof(helps) / sizeof(helps[0]); i++)
        if (helps[i].id == id) return TR(id, helps[i].text);
    return TR(id, "");
}

enum { T_BROWSER, T_MAILER, T_FTP, NTYPES };

/* one entry of any list: the browser layout holds the others' fields too
 * (a mailer's write-mail command is longer: its own buffer) */
struct Entry {
    struct MinNode node;
    ULONG flags;
    char name[NAME_LEN], path[PATH_LEN], port[PORT_LEN];
    char show[SHOWCMD_LEN], tofront[TOFRONTCMD_LEN], open[OPENURLCMD_LEN], openw[OPENURLWCMD_LEN];
    char write[WRITEMAILCMD_LEN];
    /* not settings: the entry's own editor window (one per entry, as OpenURL-Prefs) */
    Object *ew, *ef[8];
    int type;
};

static struct MinList lists[NTYPES];
static ULONG flags, defshow, deffront, defnew, deflaunch;
static char *snap;                       /* the settings as read: Save/Use only when they differ */
static int loaded;
static Page *pg;

static void list_init(struct MinList *l) { l->mlh_Head = (struct MinNode *)&l->mlh_Tail; l->mlh_Tail = NULL; l->mlh_TailPred = (struct MinNode *)&l->mlh_Head; }

static void list_free(struct MinList *l)
{
    struct MinNode *n, *nx;
    for (n = l->mlh_Head; (nx = n->mln_Succ) != NULL; n = nx) free(n);
    list_init(l);
}

/* ---- openurl.library <-> the lists ------------------------------------------ */

static void take(struct URL_Prefs *up)
{
    struct MinNode *n;
    int t;
    for (t = 0; t < NTYPES; t++) list_free(&lists[t]);
    for (t = 0; t < NTYPES; t++) {
        struct MinList *src = t == T_BROWSER ? &up->up_BrowserList : t == T_MAILER ? &up->up_MailerList : &up->up_FTPList;
        for (n = src->mlh_Head; n->mln_Succ; n = n->mln_Succ) {
            struct Entry *e = calloc(1, sizeof(*e));
            if (!e) break;
            if (t == T_MAILER) {
                struct URL_MailerNode *m = (struct URL_MailerNode *)n;
                e->flags = m->umn_Flags;
                memcpy(e->name, m->umn_Name, NAME_LEN); memcpy(e->path, m->umn_Path, PATH_LEN);
                memcpy(e->port, m->umn_Port, PORT_LEN); memcpy(e->show, m->umn_ShowCmd, SHOWCMD_LEN);
                memcpy(e->tofront, m->umn_ToFrontCmd, TOFRONTCMD_LEN); memcpy(e->write, m->umn_WriteMailCmd, WRITEMAILCMD_LEN);
            } else {
                struct URL_BrowserNode *b = (struct URL_BrowserNode *)n;   /* the FTP node has the same layout */
                e->flags = b->ubn_Flags;
                memcpy(e->name, b->ubn_Name, NAME_LEN); memcpy(e->path, b->ubn_Path, PATH_LEN);
                memcpy(e->port, b->ubn_Port, PORT_LEN); memcpy(e->show, b->ubn_ShowCmd, SHOWCMD_LEN);
                memcpy(e->tofront, b->ubn_ToFrontCmd, TOFRONTCMD_LEN); memcpy(e->open, b->ubn_OpenURLCmd, OPENURLCMD_LEN);
                memcpy(e->openw, b->ubn_OpenURLWCmd, OPENURLWCMD_LEN);
            }
            AddTail((struct List *)&lists[t], (struct Node *)e);
        }
    }
    flags = up->up_Flags;
    defshow = up->up_DefShow; deffront = up->up_DefBringToFront; defnew = up->up_DefNewWindow; deflaunch = up->up_DefLaunch;
}

/* everything in one buffer, to see whether the user changed something */
static char *serial(int *len)
{
    struct MinNode *n;
    int t, cnt = 0;
    char *b, *p;
    for (t = 0; t < NTYPES; t++) for (n = lists[t].mlh_Head; n->mln_Succ; n = n->mln_Succ) cnt++;
    *len = 5 * 4 + cnt * (int)(sizeof(struct Entry) + 4);
    if (!(p = b = calloc(1, *len))) return NULL;
    memcpy(p, &flags, 4); memcpy(p + 4, &defshow, 4); memcpy(p + 8, &deffront, 4);
    memcpy(p + 12, &defnew, 4); memcpy(p + 16, &deflaunch, 4); p += 20;
    for (t = 0; t < NTYPES; t++)
        for (n = lists[t].mlh_Head; n->mln_Succ; n = n->mln_Succ) {
            struct Entry e = *(struct Entry *)n;
            memset(&e.node, 0, sizeof(e.node));
            e.ew = NULL; memset(e.ef, 0, sizeof(e.ef));
            memcpy(p, &t, 4);
            memcpy(p + 4, &e, sizeof(e));
            p += 4 + sizeof(e);
        }
    return b;
}

static int changed(void)
{
    int l1, l2, d;
    char *now = serial(&l1);
    if (!now || !snap) { free(now); return 1; }
    memcpy(&l2, snap, 4);
    d = l1 != l2 || memcmp(now, snap + 4, l1);
    free(now);
    return d;
}

static void snapshot(void)
{
    int l;
    char *s = serial(&l);
    free(snap);
    snap = NULL;
    if (s && (snap = malloc(l + 4)) != NULL) { memcpy(snap, &l, 4); memcpy(snap + 4, s, l); }
    free(s);
}

/* a URL_Prefs of the lists for URL_SetPrefs (which copies it) */
static int give(int save)
{
    struct URL_Prefs up;
    struct MinNode *n, *nx;
    struct TagItem tg[] = { { URL_SetPrefs_Save, 0 }, { TAG_DONE, 0 } };
    int t, ok;
    memset(&up, 0, sizeof(up));
    up.up_Version = PREFS_VERSION;
    list_init(&up.up_BrowserList);
    list_init(&up.up_MailerList);
    list_init(&up.up_FTPList);
    for (t = 0; t < NTYPES; t++) {
        struct MinList *dst = t == T_BROWSER ? &up.up_BrowserList : t == T_MAILER ? &up.up_MailerList : &up.up_FTPList;
        for (n = lists[t].mlh_Head; n->mln_Succ; n = n->mln_Succ) {
            struct Entry *e = (struct Entry *)n;
            if (e->flags & UNF_NEW) continue;            /* added or cloned, its editor not confirmed: left out */
            if (t == T_MAILER) {
                struct URL_MailerNode *m = calloc(1, sizeof(*m));
                if (!m) continue;
                m->umn_Flags = e->flags & 0xFFFF;
                memcpy(m->umn_Name, e->name, NAME_LEN); memcpy(m->umn_Path, e->path, PATH_LEN);
                memcpy(m->umn_Port, e->port, PORT_LEN); memcpy(m->umn_ShowCmd, e->show, SHOWCMD_LEN);
                memcpy(m->umn_ToFrontCmd, e->tofront, TOFRONTCMD_LEN); memcpy(m->umn_WriteMailCmd, e->write, WRITEMAILCMD_LEN);
                AddTail((struct List *)dst, (struct Node *)m);
            } else {
                struct URL_BrowserNode *bn = calloc(1, sizeof(*bn));   /* an FTP node has the same layout */
                if (!bn) continue;
                bn->ubn_Flags = e->flags & 0xFFFF;
                memcpy(bn->ubn_Name, e->name, NAME_LEN); memcpy(bn->ubn_Path, e->path, PATH_LEN);
                memcpy(bn->ubn_Port, e->port, PORT_LEN); memcpy(bn->ubn_ShowCmd, e->show, SHOWCMD_LEN);
                memcpy(bn->ubn_ToFrontCmd, e->tofront, TOFRONTCMD_LEN); memcpy(bn->ubn_OpenURLCmd, e->open, OPENURLCMD_LEN);
                memcpy(bn->ubn_OpenURLWCmd, e->openw, OPENURLWCMD_LEN);
                AddTail((struct List *)dst, (struct Node *)bn);
            }
        }
    }
    up.up_Flags = flags & ~UPF_ISDEFAULTS;
    up.up_DefShow = defshow; up.up_DefBringToFront = deffront; up.up_DefNewWindow = defnew; up.up_DefLaunch = deflaunch;
    tg[0].ti_Data = save;
    ok = URL_SetPrefsA(&up, tg) != 0;              /* the library copies them */
    for (t = 0; t < NTYPES; t++) {
        struct MinList *l = t == T_BROWSER ? &up.up_BrowserList : t == T_MAILER ? &up.up_MailerList : &up.up_FTPList;
        for (n = l->mlh_Head; (nx = n->mln_Succ) != NULL; n = nx) free(n);
    }
    return ok;
}

static void ourl_error(LONG id, const char *def, LONG arg)
{
    char t[200];
    snprintf(t, sizeof(t), TR(id, def), (long)arg);
    MUI_Request(app, win, 0, (STRPTR)TR(1, "OpenURL Error"), (STRPTR)TR(2, "_Abort"), (STRPTR)"%s", (ULONG)t);
}

/* the prefs of a mode (0x5f92: Env without FallBack at start and on Restore); errors as the editor's */
static int load(ULONG mode)
{
    struct TagItem tg[] = { { URL_GetPrefs_Mode, mode }, { TAG_DONE, 0 } };
    struct URL_Prefs *up = URL_GetPrefsA(tg);
    if (!up) { ourl_error(20, "Can't obtain prefs from openurl.library", 0); return 0; }
    if (up->up_Version != PREFS_VERSION) {
        ourl_error(21, "This version of this program doesn't know how\nto handle openurl.library prefs version %ld", up->up_Version);
        URL_FreePrefsA(up, NULL);
        return 0;
    }
    take(up);
    URL_FreePrefsA(up, NULL);
    return 1;
}

/* ---- the lists on the page ---------------------------------------------------- */

static Object *lv[NTYPES], *lvv[NTYPES], *btn[NTYPES][7], *misc[7];
static struct MUI_CustomClass *lamp_mcc, *list_mcc;
static Object *lamp_obj[2];
static APTR lamp_img[2];
static int deep;                         /* screen depth > 3: drawn lamps, else ">" / " " */

/* a lamp: a green or red square with a black outline (OpenURL-Prefs' custom lamp) */
struct LampData { LONG pen, black; int col; };
static ULONG lamp_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"), register Msg msg __asm("a1"))
{
    struct LampData *d = INST_DATA(cl, obj);
    switch (msg->MethodID) {
    case OM_NEW:
        if (!(obj = (Object *)DoSuperMethodA(cl, obj, msg))) return 0;
        d = INST_DATA(cl, obj);
        d->col = (int)GetTagData(TAG_USER + 1, 0, ((struct opSet *)msg)->ops_AttrList);
        d->pen = d->black = -1;
        return (ULONG)obj;
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        d->pen = ObtainBestPen(_screen(obj)->ViewPort.ColorMap, d->col ? 0xFFFFFFFF : 0, d->col ? 0 : 0xFFFFFFFF, 0, TAG_DONE);
        d->black = ObtainBestPen(_screen(obj)->ViewPort.ColorMap, 0, 0, 0, TAG_DONE);
        return TRUE;
    case MUIM_Cleanup:
        if (d->pen >= 0) ReleasePen(_screen(obj)->ViewPort.ColorMap, d->pen);
        if (d->black >= 0) ReleasePen(_screen(obj)->ViewPort.ColorMap, d->black);
        d->pen = d->black = -1;
        break;
    case MUIM_AskMinMax: {
        struct MUI_MinMax *mm;
        LONG h;
        DoSuperMethodA(cl, obj, msg);
        mm = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
        h = _font(obj) ? _font(obj)->tf_YSize - 2 : 6;
        mm->MinWidth = mm->DefWidth = mm->MaxWidth = h;
        mm->MinHeight = mm->DefHeight = mm->MaxHeight = h;
        return 0;
    }
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) {
            struct RastPort *rp = _rp(obj);
            if (d->pen >= 0) { SetAPen(rp, d->pen); RectFill(rp, _mleft(obj), _mtop(obj), _mright(obj), _mbottom(obj)); }
            if (d->black >= 0) {
                SetAPen(rp, d->black);
                Move(rp, _mleft(obj), _mtop(obj)); Draw(rp, _mright(obj), _mtop(obj));
                Draw(rp, _mright(obj), _mbottom(obj)); Draw(rp, _mleft(obj), _mbottom(obj)); Draw(rp, _mleft(obj), _mtop(obj));
            }
        }
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* the lists: the lamp images exist between Setup and Cleanup */
static ULONG list_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"), register Msg msg __asm("a1"))
{
    switch (msg->MethodID) {
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        deep = _screen(obj)->RastPort.BitMap->Depth > 3;
        if (deep && obj == lv[0]) {
            int k;
            for (k = 0; k < 2; k++) if (lamp_obj[k] && !lamp_img[k]) lamp_img[k] = (APTR)DoMethod(obj, MUIM_List_CreateImage, (ULONG)lamp_obj[k], 0);
        }
        return TRUE;
    case MUIM_Cleanup:
        if (obj == lv[0]) {
            int k;
            for (k = 0; k < 2; k++) if (lamp_img[k]) { DoMethod(obj, MUIM_List_DeleteImage, (ULONG)lamp_img[k]); lamp_img[k] = NULL; }
        }
        break;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static char lamp_txt[2][24];

static LONG disp_func(register struct Hook *h __asm("a0"), register char **array __asm("a2"),
                      register struct Entry *e __asm("a1"))
{
    (void)h;
    if (!e) {                            /* the title line */
        array[0] = " ";
        array[1] = (char *)TR(504, "Name");
        array[2] = (char *)TR(505, "Path");
    } else {
        int off = (e->flags & UNF_DISABLED) != 0;
        if (deep && lamp_img[off]) snprintf(lamp_txt[off], sizeof(lamp_txt[off]), "\33O[%08lx]", (unsigned long)lamp_img[off]);
        else snprintf(lamp_txt[off], sizeof(lamp_txt[off]), "%s", off ? " " : ">");
        array[0] = lamp_txt[off];
        array[1] = e->name;
        array[2] = e->path;
    }
    return 0;
}
static struct Hook disp_hook = { { NULL, NULL }, (APTR)disp_func, NULL, NULL };

static int quiet_list;

static void fill(int t, struct Entry *active)
{
    struct MinNode *n;
    LONG i = 0, a = MUIV_List_Active_Off;
    quiet_list++;
    set(lv[t], MUIA_List_Quiet, TRUE);
    DoMethod(lv[t], MUIM_List_Clear);
    for (n = lists[t].mlh_Head; n->mln_Succ; n = n->mln_Succ, i++) {
        DoMethod(lv[t], MUIM_List_InsertSingle, (ULONG)n, MUIV_List_Insert_Bottom);
        if ((struct Entry *)n == active) a = i;
    }
    set(lv[t], MUIA_List_Quiet, FALSE);
    set(lv[t], MUIA_List_Active, a);
    quiet_list--;
}

static struct Entry *active(int t)
{
    struct Entry *e = NULL;
    DoMethod(lv[t], MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    return e;
}

/* buttons: Add, Edit, Clone, Delete, up, down, Disable (a toggle that follows the entry, 0x5272) */
static void buttons(int t)
{
    struct Entry *e = active(t);
    LONG a = MUIV_List_Active_Off, n = 0;
    get(lv[t], MUIA_List_Active, &a);
    get(lv[t], MUIA_List_Entries, &n);
    set(btn[t][1], MUIA_Disabled, !e);
    set(btn[t][2], MUIA_Disabled, !e);
    set(btn[t][3], MUIA_Disabled, !e);
    set(btn[t][4], MUIA_Disabled, !e || a <= 0);
    set(btn[t][5], MUIA_Disabled, !e || a >= n - 1);
    set(btn[t][6], MUIA_Disabled, !e);
    nnset(btn[t][6], MUIA_Selected, e && (e->flags & UNF_DISABLED));
}

HOOK(sel_func) { (void)h; (void)o; buttons((int)args[0]); return 0; }
HOOKDEF(sel_hook, sel_func);

/* the list order after a drag (DragSortable): the entries in the list's order */
HOOK(drop_func)
{
    int t = (int)args[0];
    LONG i, n = 0;
    (void)h; (void)o;
    if (quiet_list) return 0;
    get(lv[t], MUIA_List_Entries, &n);
    list_init(&lists[t]);
    for (i = 0; i < n; i++) {
        struct Node *e = NULL;
        DoMethod(lv[t], MUIM_List_GetEntry, i, (ULONG)&e);
        if (e) AddTail((struct List *)&lists[t], e);
    }
    buttons(t);
    return 0;
}
HOOKDEF(drop_hook, drop_func);

/* ---- the edit windows: one for each entry ------------------------------------ */

static void edit_close(struct Entry *e)
{
    if (!e->ew) return;
    set(e->ew, MUIA_Window_Open, FALSE);
    DoMethod(app, OM_REMMEMBER, (ULONG)e->ew);
    MUI_DisposeObject(e->ew);
    e->ew = NULL;
    memset(e->ef, 0, sizeof(e->ef));
}

HOOK(editclose_func) { (void)h; (void)o; edit_close((struct Entry *)args[0]); return 0; }
HOOKDEF(editclose_hook, editclose_func);

static void field_get(Object *o, char *dst, int len)
{
    char *s = NULL;
    get(o, MUIA_String_Contents, &s);
    snprintf(dst, len, "%s", s ? s : "");
}

static int entry_type(struct Entry *e)
{
    int t;
    struct MinNode *n;
    for (t = 0; t < NTYPES; t++)
        for (n = lists[t].mlh_Head; n->mln_Succ; n = n->mln_Succ) if ((struct Entry *)n == e) return t;
    return -1;
}

HOOK(editdone_func)                      /* args: entry, 1 = Use, 0 = Cancel or the close gadget */
{
    struct Entry *e = (struct Entry *)args[0];
    int use = (int)args[1], t = entry_type(e);
    (void)h; (void)o;
    if (t < 0) return 0;
    if (use) {
        field_get(e->ef[0], e->name, NAME_LEN);
        field_get(e->ef[1], e->path, PATH_LEN);
        field_get(e->ef[2], e->port, PORT_LEN);
        field_get(e->ef[3], e->show, SHOWCMD_LEN);
        field_get(e->ef[4], e->tofront, TOFRONTCMD_LEN);
        if (t == T_MAILER) field_get(e->ef[5], e->write, WRITEMAILCMD_LEN);
        else { field_get(e->ef[5], e->open, OPENURLCMD_LEN); field_get(e->ef[6], e->openw, OPENURLWCMD_LEN); }
        if (t == T_FTP) {
            LONG sel = 0;
            get(e->ef[7], MUIA_Selected, &sel);
            e->flags = sel ? (e->flags | UFNF_REMOVEFTP) : (e->flags & ~UFNF_REMOVEFTP);
        }
        e->flags &= ~UNF_NEW;
        DoMethod(lv[t], MUIM_List_Redraw, MUIV_List_Redraw_All);   /* that entry redrawn only */
    } else if (e->flags & UNF_NEW) {     /* a new entry given up */
        DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 3, MUIM_CallHook, (ULONG)&editclose_hook, (ULONG)e);
        Remove((struct Node *)e);
        e->ew ? (void)0 : (void)0;
        fill(t, NULL);
        buttons(t);
        /* freed after its window is gone */
        return 0;
    }
    DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 3, MUIM_CallHook, (ULONG)&editclose_hook, (ULONG)e);
    return 0;
}
HOOKDEF(editdone_hook, editdone_func);

/* the placeholder popups: a list of placeholder and meaning, the chosen one put at the cursor */
static const char *const ph_url[][2] = { { "%u", NULL }, { "%p", NULL } };
static const LONG ph_url_id[] = { 508, 509 };
static const char *const ph_url_def[] = { "URL", "Public screen name" };
static const char *const ph_mail[] = { "%a", "%s", "%b", "%f", "%u", "%p" };
static const LONG ph_mail_id[] = { 705, 706, 707, 708, 508, 509 };
static const char *const ph_mail_def[] = { "Address", "Subject", "Body text", "Body file", "URL", "Public screen name" };

static LONG pdisp_func(register struct Hook *h __asm("a0"), register char **array __asm("a2"), register char *e __asm("a1"))
{
    static char a[8], b[80];
    (void)h;
    if (!e) { array[0] = array[1] = ""; return 0; }
    snprintf(a, sizeof(a), "%.2s", e);
    snprintf(b, sizeof(b), "%s", e + 3);
    array[0] = a; array[1] = b;
    return 0;
}
static struct Hook pdisp_hook = { { NULL, NULL }, (APTR)pdisp_func, NULL, NULL };

static LONG popopen_func(register struct Hook *h __asm("a0"), register Object *lvo __asm("a2"),
                         register Object *str __asm("a1"))
{
    int kind = (int)(LONG)h->h_Data, i;
    Object *lst = NULL;
    char *cur = NULL;
    get(lvo, MUIA_Listview_List, &lst);
    if (!lst) return FALSE;
    DoMethod(lst, MUIM_List_Clear);
    if (kind == 0) {                     /* the public ports, the current one chosen */
        struct Node *n;
        LONG k, cnt = 0;
        Forbid();
        for (n = SysBase->PortList.lh_Head; n->ln_Succ; n = n->ln_Succ)
            if (n->ln_Name && *n->ln_Name)
                DoMethod(lst, MUIM_List_InsertSingle, (ULONG)n->ln_Name, MUIV_List_Insert_Sorted);
        Permit();
        get(str, MUIA_String_Contents, &cur);
        get(lst, MUIA_List_Entries, &cnt);
        for (k = 0; cur && k < cnt; k++) {
            char *x = NULL;
            DoMethod(lst, MUIM_List_GetEntry, k, (ULONG)&x);
            if (x && !strcmp(x, cur)) { set(lst, MUIA_List_Active, k); break; }
        }
    } else {
        static char line[6][96];
        int n = kind == 1 ? 2 : 6;
        for (i = 0; i < n; i++) {
            snprintf(line[i], sizeof(line[i]), "%s %s", kind == 1 ? ph_url[i][0] : ph_mail[i],
                     kind == 1 ? TR(ph_url_id[i], ph_url_def[i]) : TR(ph_mail_id[i], ph_mail_def[i]));
            DoMethod(lst, MUIM_List_InsertSingle, (ULONG)line[i], MUIV_List_Insert_Bottom);
        }
    }
    return TRUE;
}

static LONG popclose_func(register struct Hook *h __asm("a0"), register Object *lvo __asm("a2"),
                          register Object *str __asm("a1"))
{
    char *s = NULL, buf[400];
    int kind = (int)(LONG)h->h_Data;
    Object *lst = NULL;
    get(lvo, MUIA_Listview_List, &lst);
    if (!lst) return 0;
    DoMethod(lst, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&s);
    if (!s) return 0;
    if (kind == 0) {                     /* a port, its ".<digits>" taken off (AWEB.1 -> AWEB) */
        char port[PORT_LEN], *d;
        snprintf(port, sizeof(port), "%s", s);
        if ((d = strrchr(port, '.')) != NULL && d[1]) {
            char *q = d + 1;
            while (*q >= '0' && *q <= '9') q++;
            if (!*q) *d = 0;
        }
        set(str, MUIA_String_Contents, (ULONG)port);
    } else {                             /* the placeholder at the cursor */
        char *cur = NULL;
        LONG pos = 0, l;
        get(str, MUIA_String_Contents, &cur);
        get(str, MUIA_String_BufferPos, &pos);
        l = cur ? (LONG)strlen(cur) : 0;
        if (pos < 0 || pos > l) pos = l;
        snprintf(buf, sizeof(buf), "%.*s%.2s%s", (int)pos, cur ? cur : "", s, cur ? cur + pos : "");
        set(str, MUIA_String_Contents, (ULONG)buf);
        set(str, MUIA_String_BufferPos, pos + 2);
    }
    return 0;
}

static struct Hook popopen_hook[3], popclose_hook[3];

static Object *pop(Object *str, int kind)
{
    Object *lst, *lview, *po;
    if (!popopen_hook[kind].h_Entry) {
        popopen_hook[kind].h_Entry = (APTR)popopen_func; popopen_hook[kind].h_Data = (APTR)(LONG)kind;
        popclose_hook[kind].h_Entry = (APTR)popclose_func; popclose_hook[kind].h_Data = (APTR)(LONG)kind;
    }
    lst = kind == 0 ? ListObject, InputListFrame,
            MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
            MUIA_List_DestructHook, MUIV_List_DestructHook_String, End
        : ListObject, InputListFrame, MUIA_List_Format, ",",
            MUIA_List_DisplayHook, (ULONG)&pdisp_hook,
            MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
            MUIA_List_DestructHook, MUIV_List_DestructHook_String, End;
    lview = ListviewObject, MUIA_Listview_List, lst, End;
    po = PopobjectObject, MUIA_Popstring_String, str, MUIA_Popstring_Button, PopButton(MUII_PopUp),
        MUIA_Popobject_StrObjHook, &popopen_hook[kind], MUIA_Popobject_ObjStrHook, &popclose_hook[kind],
        MUIA_Popobject_Object, lview, End;
    if (po) {                            /* a double-click closes it */
        DoMethod(lview, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, (ULONG)po, 2, MUIM_Popstring_Close, TRUE);
        set(lview, MUIA_Window_DefaultObject, (ULONG)lview);
    }
    return po;
}

/* a string with its label's underlined letter, Return moving on (AdvanceOnCR) */
static Object *estr(const char *text, int len, LONG help, LONG lab_id, const char *lab_def)
{
    const char *u = strchr(TR(lab_id, lab_def), '_');
    Object *o = StringObject, StringFrame, MUIA_String_MaxLen, len, MUIA_String_Contents, text,
        MUIA_String_AdvanceOnCR, TRUE, MUIA_CycleChain, 1,
        u && u[1] ? MUIA_ControlChar : TAG_IGNORE, u ? ToLower((UBYTE)u[1]) : 0, End;
    if (o && help) set(o, MUIA_ShortHelp, (ULONG)HELP(help));
    return o;
}

static Object *elabel(LONG id, const char *def)
{
    return MUI_MakeObject(MUIO_Label, (ULONG)TR(id, def), MUIO_Label_DoubleFrame);
}

/* the Path's file button (0x... ASL): InitialFile/Drawer from the text, no icons, no title */
static struct Entry *path_e;
HOOK(pathreq_func)
{
    struct FileRequester *fr;
    struct Entry *e = (struct Entry *)args[0];
    char *cur = NULL, dir[PATH_LEN];
    (void)h; (void)o;
    if (!e || !e->ew) return 0;
    path_e = e;
    get(e->ef[1], MUIA_String_Contents, &cur);
    snprintf(dir, sizeof(dir), "%s", cur ? cur : "");
    *(char *)PathPart((STRPTR)dir) = 0;
    if (!(fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_InitialDrawer, (ULONG)dir,
                                       ASLFR_InitialFile, (ULONG)(cur ? FilePart((STRPTR)cur) : (STRPTR)""),
                                       ASLFR_RejectIcons, TRUE, TAG_DONE))) { DisplayBeep(NULL); return 0; }
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(e->ew), TAG_DONE)) {
        char path[PATH_LEN];
        snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
        if (fr->fr_File[0] && !AddPart((STRPTR)path, fr->fr_File, sizeof(path))) DisplayBeep(NULL);
        else set(e->ef[1], MUIA_String_Contents, (ULONG)path);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(pathreq_hook, pathreq_func);

static void edit_open(int t, struct Entry *e)
{
    static const LONG title_id[NTYPES] = { 601, 701, 801 };
    static const char *const title_def[NTYPES] = { "Edit Browser", "Edit Mailer", "Edit FTP client" };
    Object *defs, *cmds, *bu, *bc, *pathgrp, *bfile;
    int ph = t == T_MAILER ? 2 : 1;
    if (e->ew) { DoMethod(e->ew, MUIM_Window_ToFront); set(e->ew, MUIA_Window_Activate, TRUE); return; }
    e->type = t;
    e->ef[0] = estr(e->name, NAME_LEN, 511, 510, "_Name");
    e->ef[1] = estr(e->path, PATH_LEN, 513, 512, "_Path");
    e->ef[2] = estr(e->port, PORT_LEN, 515, 514, "_ARexx port");
    e->ef[3] = estr(e->show, SHOWCMD_LEN, 517, 516, "_Show");
    e->ef[4] = estr(e->tofront, TOFRONTCMD_LEN, 519, 518, "_To front");
    if (t == T_MAILER) { e->ef[5] = estr(e->write, WRITEMAILCMD_LEN, 704, 703, "_Write mail"); e->ef[6] = NULL; }
    else { e->ef[5] = estr(e->open, OPENURLCMD_LEN, 521, 520, "_Open URL"); e->ef[6] = estr(e->openw, OPENURLWCMD_LEN, 523, 522, "N_ew window"); }
    bfile = PopButton(MUII_PopFile);
    set(bfile, MUIA_CycleChain, 1);
    pathgrp = HGroup, MUIA_Group_Spacing, 1, Child, pop(e->ef[1], ph), Child, bfile, End;
    DoMethod(bfile, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&pathreq_hook, (ULONG)e);
    defs = ColGroup(2), GroupFrameT(TR(506, "Definitions")),
        Child, elabel(510, "_Name"), Child, e->ef[0],
        Child, elabel(512, "_Path"), Child, pathgrp,
        Child, elabel(514, "_ARexx port"), Child, pop(e->ef[2], 0),
        End;
    if (t == T_FTP) {                    /* Remove 'ftp://': in Definitions, its label on the left */
        e->ef[7] = MUI_MakeObject(MUIO_Checkmark, (ULONG)TR(803, "Re_move 'ftp://'"));
        set(e->ef[7], MUIA_Selected, (e->flags & UFNF_REMOVEFTP) != 0);
        set(e->ef[7], MUIA_ShortHelp, (ULONG)HELP(804));
        set(e->ef[7], MUIA_CycleChain, 1);
        DoMethod(defs, OM_ADDMEMBER, (ULONG)Label2(TR(803, "Re_move 'ftp://'")));
        DoMethod(defs, OM_ADDMEMBER, (ULONG)(HGroup, Child, e->ef[7], Child, HSpace(0), End));
    }
    cmds = ColGroup(2), GroupFrameT(TR(507, "ARexx commands")),
        Child, elabel(516, "_Show"), Child, e->ef[3],
        Child, elabel(518, "_To front"), Child, e->ef[4],
        End;
    if (t == T_MAILER) {
        DoMethod(cmds, OM_ADDMEMBER, (ULONG)elabel(703, "_Write mail"));
        DoMethod(cmds, OM_ADDMEMBER, (ULONG)pop(e->ef[5], 2));
    } else {
        DoMethod(cmds, OM_ADDMEMBER, (ULONG)elabel(520, "_Open URL"));
        DoMethod(cmds, OM_ADDMEMBER, (ULONG)pop(e->ef[5], 1));
        DoMethod(cmds, OM_ADDMEMBER, (ULONG)elabel(522, "N_ew window"));
        DoMethod(cmds, OM_ADDMEMBER, (ULONG)pop(e->ef[6], 1));
    }
    bu = MUI_MakeObject(MUIO_Button, (ULONG)TR(500, "_Use"));
    bc = MUI_MakeObject(MUIO_Button, (ULONG)TR(502, "_Cancel"));
    set(bu, MUIA_ShortHelp, (ULONG)HELP(501)); set(bu, MUIA_CycleChain, 1);
    set(bc, MUIA_ShortHelp, (ULONG)HELP(503)); set(bc, MUIA_CycleChain, 1);
    e->ew = WindowObject, MUIA_Window_Title, TR(title_id[t], title_def[t]),
        MUIA_Window_ID, t == T_MAILER ? MAKE_ID('E','D','M','L') : MAKE_ID('E','D','B','R'),
        WindowContents, VGroup,
            Child, defs,
            Child, cmds,
            Child, HGroup, Child, bu, Child, HSpace(0), Child, bc, End,
            End,
        End;
    if (!e->ew) return;
    DoMethod(app, OM_ADDMEMBER, (ULONG)e->ew);
    DoMethod(e->ew, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (ULONG)app, 4, MUIM_CallHook, (ULONG)&editdone_hook, (ULONG)e, 0);
    DoMethod(bu, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 4, MUIM_CallHook, (ULONG)&editdone_hook, (ULONG)e, 1);
    DoMethod(bc, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 4, MUIM_CallHook, (ULONG)&editdone_hook, (ULONG)e, 0);
    set(e->ew, MUIA_Window_Open, TRUE);
}

/* ---- the buttons of a list ------------------------------------------------------- */

static void entry_free(struct Entry *e) { edit_close(e); free(e); }

HOOK(btn_func)                           /* args: type, button */
{
    static const LONG new_id[NTYPES] = { 602, 702, 802 };
    static const char *const new_def[NTYPES] = { "New browser", "New mailer", "New FTP client" };
    int t = (int)args[0], b = (int)args[1];
    struct Entry *e = active(t), *n;
    (void)h; (void)o;
    switch (b) {
    case 0:                              /* Add: at the bottom, its default name, its editor, new */
        if ((n = calloc(1, sizeof(*n))) != NULL) {
            snprintf(n->name, NAME_LEN, "%s", TR(new_id[t], new_def[t]));
            n->flags = UNF_NEW;
            AddTail((struct List *)&lists[t], (struct Node *)n);
            fill(t, n);
            edit_open(t, n);
        }
        break;
    case 1: if (e) edit_open(t, e); break;
    case 2:                              /* Clone (0x54fe): at the bottom, its editor, new */
        if (e && (n = malloc(sizeof(*n))) != NULL) {
            *n = *e;
            n->ew = NULL; memset(n->ef, 0, sizeof(n->ef));
            n->flags |= UNF_NEW;
            AddTail((struct List *)&lists[t], (struct Node *)n);
            fill(t, n);
            edit_open(t, n);
        }
        break;
    case 3:                              /* Delete: its editor closed first */
        if (e) {   /* then the next entry is active, or the previous one after the last (measured on the V4 23.11) */
            struct Entry *nx = e->node.mln_Succ->mln_Succ ? (struct Entry *)e->node.mln_Succ :
                               e->node.mln_Pred->mln_Pred ? (struct Entry *)e->node.mln_Pred : NULL;
            Remove((struct Node *)e);
            entry_free(e);
            fill(t, nx);
        }
        break;
    case 4:                              /* up */
        if (e && e->node.mln_Pred->mln_Pred) {
            struct Node *pp = (struct Node *)e->node.mln_Pred->mln_Pred;
            Remove((struct Node *)e);
            Insert((struct List *)&lists[t], (struct Node *)e, pp);
            fill(t, e);
        }
        break;
    case 5:                              /* down */
        if (e && e->node.mln_Succ->mln_Succ) {
            struct Node *nx = (struct Node *)e->node.mln_Succ;
            Remove((struct Node *)e);
            Insert((struct List *)&lists[t], (struct Node *)e, nx);
            fill(t, e);
        }
        break;
    case 6:                              /* Disable */
        if (e) {
            LONG sel = 0;
            get(btn[t][6], MUIA_Selected, &sel);
            e->flags = sel ? (e->flags | UNF_DISABLED) : (e->flags & ~UNF_DISABLED);
            DoMethod(lv[t], MUIM_List_Redraw, MUIV_List_Redraw_Active);
        }
        break;
    }
    buttons(t);
    return 0;
}
HOOKDEF(btn_hook, btn_func);

/* a double-click (0x50d4): on the lamp column Disable, elsewhere the editor */
HOOK(dclick_func)
{
    int t = (int)args[0];
    LONG col = 1;
    struct Entry *e = active(t);
    (void)h; (void)o;
    if (!e) return 0;
    get(lvv[t], MUIA_Listview_ClickColumn, &col);
    if (col == 0) {
        e->flags ^= UNF_DISABLED;
        DoMethod(lv[t], MUIM_List_Redraw, MUIV_List_Redraw_Active);
        buttons(t);
    } else
        edit_open(t, e);
    return 0;
}
HOOKDEF(dclick_hook, dclick_func);

HOOK(misc_func)                          /* a Misc checkmark */
{
    int i = (int)args[0];
    ULONG on = args[1] ? 1 : 0;
    (void)h; (void)o;
    switch (i) {
    case 0: defshow = on; break;
    case 1: deffront = on; break;
    case 2: defnew = on; break;
    case 3: deflaunch = on; break;
    case 4: flags = on ? flags | UPF_PREPENDHTTP : flags & ~UPF_PREPENDHTTP; break;
    case 5: flags = on ? flags | UPF_DOMAILTO : flags & ~UPF_DOMAILTO; break;
    case 6: flags = on ? flags | UPF_DOFTP : flags & ~UPF_DOFTP; break;
    }
    return 0;
}
HOOKDEF(misc_hook, misc_func);

/* after every load the first entry of each list (0x61ee) */
static void show_all(void)
{
    int t;
    ULONG v[7];
    for (t = 0; t < NTYPES; t++) {
        fill(t, (struct Entry *)(lists[t].mlh_Head->mln_Succ ? lists[t].mlh_Head : NULL));
        buttons(t);
    }
    v[0] = defshow; v[1] = deffront; v[2] = defnew; v[3] = deflaunch;
    v[4] = (flags & UPF_PREPENDHTTP) != 0; v[5] = (flags & UPF_DOMAILTO) != 0; v[6] = (flags & UPF_DOFTP) != 0;
    for (t = 0; t < 7; t++) nnset(misc[t], MUIA_Selected, v[t] != 0);
}

static void close_editors(void)
{
    int t;
    struct MinNode *n;
    for (t = 0; t < NTYPES; t++) for (n = lists[t].mlh_Head; n->mln_Succ; n = n->mln_Succ) edit_close((struct Entry *)n);
}

/* UniPrefs menu of the editor: Last saved, Restore, Default settings */
HOOK(reload_func)
{
    (void)o; (void)args;
    if (!OpenURLBase || !lv[0]) return 0;
    close_editors();
    if (load((ULONG)h->h_Data)) show_all();
    return 0;
}
static struct Hook reload_hook[3];

/* an arrow button: a text image, repeating while held (MUIA_Timer) */
static Object *arrow_btn(const char *img)
{
    return TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Text_Contents, img, MUIA_Text_PreParse, "\33c", MUIA_Text_SetMax, TRUE, MUIA_CycleChain, 1, End;
}

static Object *tab_list(int t)
{
    static const LONG help[NTYPES] = { 600, 700, 800 };
    static const LONG bl[5] = { 400, 402, 404, 406, 408 };
    static const char *const bd[5] = { "A_dd", "_Edit", "C_lone", "Dele_te", "D_isable" };
    static const LONG bh[7] = { 401, 403, 405, 407, 410, 411, 409 };
    Object *g;
    int i;
    for (i = 0; i < 4; i++) btn[t][i] = MUI_MakeObject(MUIO_Button, (ULONG)TR(bl[i], bd[i]));
    btn[t][4] = arrow_btn("\33I[6:38]");
    btn[t][5] = arrow_btn("\33I[6:39]");
    btn[t][6] = MUI_MakeObject(MUIO_Button, (ULONG)TR(bl[4], bd[4]));
    set(btn[t][6], MUIA_InputMode, MUIV_InputMode_Toggle);
    set(btn[t][6], MUIA_ControlChar, 'i');
    for (i = 0; i < 7; i++) {
        set(btn[t][i], MUIA_ShortHelp, (ULONG)HELP(bh[i]));
        set(btn[t][i], MUIA_CycleChain, 1);
        if (i == 4 || i == 5)
            DoMethod(btn[t][i], MUIM_Notify, MUIA_Timer, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, (ULONG)&btn_hook, t, i);
        else if (i == 6)
            DoMethod(btn[t][i], MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, (ULONG)&btn_hook, t, i);
        else
            DoMethod(btn[t][i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 4, MUIM_CallHook, (ULONG)&btn_hook, t, i);
    }
    lv[t] = NewObject(list_mcc->mcc_Class, NULL, InputListFrame,
        MUIA_List_Format, (ULONG)",,", MUIA_List_Title, TRUE, MUIA_List_DisplayHook, (ULONG)&disp_hook,
        MUIA_List_DragSortable, TRUE, MUIA_List_ShowDropMarks, TRUE, TAG_DONE);
    g = HGroup,
        Child, lvv[t] = ListviewObject, MUIA_Listview_Input, TRUE, MUIA_ShortHelp, HELP(help[t]), MUIA_CycleChain, 1,
            MUIA_Listview_DragType, MUIV_Listview_DragType_Immediate,
            MUIA_Listview_List, lv[t],
            End,
        Child, VGroup, MUIA_HorizWeight, 0,
            Child, btn[t][0], Child, btn[t][1], Child, btn[t][2], Child, btn[t][3],
            Child, HGroup, MUIA_Group_Spacing, 1, Child, btn[t][4], Child, btn[t][5], Child, btn[t][6], End,
            Child, VSpace(0),
            End,
        End;
    DoMethod(lv[t], MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&sel_hook, t);
    DoMethod(lv[t], MUIM_Notify, MUIA_List_InsertPosition, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&drop_hook, t);
    DoMethod(lvv[t], MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&dclick_hook, t);
    return g;
}

static Object *misc_row(int i, LONG id, const char *def, LONG help)
{
    misc[i] = MUI_MakeObject(MUIO_Checkmark, (ULONG)TR(id, def));
    set(misc[i], MUIA_ShortHelp, (ULONG)HELP(help));
    set(misc[i], MUIA_CycleChain, 1);
    DoMethod(misc[i], MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, (ULONG)&misc_hook,
             i, MUIV_TriggerValue);
    return HGroup, Child, misc[i], Child, LLabel1(TR(id, def)), Child, HSpace(0), End;
}

static const char *tabs[5];

/* changes not written yet: asked about when the window closes */
static int pending(Page *p) { (void)p; return OpenURLBase && lv[0] && changed(); }

static Object *page(Page *p)
{
    int t;
    pg = p;
    if (!OpenURLBase) OpenURLBase = OpenLibrary((STRPTR)"openurl.library", 7);
    p->wintitle = TR(300, "OpenURL");
    p->apply = TR(309, "_Apply");
    if (!OpenURLBase) {
        static char t9[120];
        snprintf(t9, sizeof(t9), TR(9, "Can't open openurl.library %ld.%ld or higher"), 7L, 5L);
        return TextObject, MUIA_Text_Contents, t9, End;
    }
    /* the editor's Last saved, Restore (Env, as at start), Default settings: UniPrefs' Edit menu */
    for (t = 0; t < 3; t++) {
        static const ULONG mode[3] = { URL_GetPrefs_Mode_Default, URL_GetPrefs_Mode_Envarc, URL_GetPrefs_Mode_Env };
        reload_hook[t].h_Entry = (APTR)reload_func;
        reload_hook[t].h_Data = (APTR)mode[t];
        p->fileop[2 + t] = &reload_hook[t];
    }
    p->pending = pending;
    if (!lamp_mcc) lamp_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, sizeof(struct LampData), (APTR)lamp_dispatch);
    if (!list_mcc) list_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_List, NULL, 0, (APTR)list_dispatch);
    if (!lamp_mcc || !list_mcc) return NULL;
    lamp_obj[0] = NewObject(lamp_mcc->mcc_Class, NULL, TAG_USER + 1, 0, TAG_DONE);   /* green */
    lamp_obj[1] = NewObject(lamp_mcc->mcc_Class, NULL, TAG_USER + 1, 1, TAG_DONE);   /* red */
    tabs[0] = TR(301, "Browsers"); tabs[1] = TR(302, "Mailers"); tabs[2] = TR(303, "FTPs"); tabs[3] = TR(304, "Misc");
    tabs[4] = NULL;
    for (t = 0; t < NTYPES; t++) list_init(&lists[t]);
    loaded = 1;
    return RegisterGroup(tabs),
        Child, tab_list(T_BROWSER),
        Child, tab_list(T_MAILER),
        Child, tab_list(T_FTP),
        Child, VGroup,
            Child, VGroup, GroupFrameT(TR(901, "Defaults")),
                Child, misc_row(0, 908, "Un_iconify application", 909),
                Child, misc_row(1, 910, "_Bring browser screen to front", 911),
                Child, misc_row(2, 912, "_Open URL in new client window (or tab)", 913),
                Child, misc_row(3, 914, "_Launch browser if one isn't running", 915),
                End,
            Child, VGroup, GroupFrameT(TR(900, "Options")),
                Child, misc_row(4, 902, "_Prepend \"http://\" to URLs without a scheme", 903),
                Child, misc_row(5, 904, "S_end mailto: URLs to email application", 905),
                Child, misc_row(6, 906, "Se_nd \"ftp://\" URLs to FTP application", 907),
                End,
            Child, VSpace(0),
            End,
        End;
}

/* the settings of ENV:, as the editor opens with them */
static void after(Page *p)
{
    (void)p;
    if (!OpenURLBase || !lv[0]) return;
    if (load(URL_GetPrefs_Mode_Env)) show_all();
    snapshot();
}

static const char *write_ourl(Page *p, int archive)
{
    /* the page shown writes as OpenURL-Prefs does (0x6232), changed or not; another page only when changed */
    if (!OpenURLBase || !lv[0] || (!p->shown && !changed())) return NULL;
    if (!give(archive)) return TR(22, "Can't save prefs");
    snapshot();
    return NULL;
}

static void ex(void)
{
    int t;
    struct MinNode *n;
    /* the windows went with the application before exit(): only forget them */
    if (loaded)
        for (t = 0; t < NTYPES; t++) {
            for (n = lists[t].mlh_Head; n->mln_Succ; n = n->mln_Succ) ((struct Entry *)n)->ew = NULL;
            list_free(&lists[t]);
        }
    free(snap);
    snap = NULL;
    for (t = 0; t < 2; t++) { if (lamp_obj[t]) MUI_DisposeObject(lamp_obj[t]); lamp_obj[t] = NULL; lamp_img[t] = NULL; }
    if (list_mcc) { MUI_DeleteCustomClass(list_mcc); list_mcc = NULL; }
    if (lamp_mcc) { MUI_DeleteCustomClass(lamp_mcc); lamp_mcc = NULL; }
    if (OpenURLBase) CloseLibrary(OpenURLBase);
    OpenURLBase = NULL;
    for (t = 0; t < NTYPES; t++) lv[t] = NULL;
    loaded = 0;
}

#endif

static const Module mod = {
    .name = "OpenURL", .title = "OpenURL", .version = "0.4", .kind = MK_ACTION, .editor = "SYS:Prefs/Network/OpenURL",
    .categories = AP_CATEGORY_NETWORK,
    .page = PAGE(page), .wintitle = "OpenURL", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_ourl),
};

AP_INFO("Renaud Schweingruber",
        "OpenURL-Prefs 7.18 (openurl.library Open Source Team)",
        "openurl.library settings: the browsers, mailers and FTP clients URLs go to, and the options.")
AP_MODULE(mod, OpenURL, "0.4 (25.11.2026)")
