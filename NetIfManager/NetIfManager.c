/* NetIfManager - the network interfaces Roadshow starts: the files of
 * DEVS:NetInterfaces, added from SYS:Storage/NetInterfaces. Page and
 * behaviour of NetIfManager 1.2 (its source): Add copies the file and its
 * icon, Delete removes them, Edit runs C:EditInterface, at once, as the
 * original does; Save/Use have nothing left to write (MK_ACTION).
 */
#include "kit.h"

#ifndef AP_NO_GUI
#include <dos/dostags.h>
#include <libraries/gadtools.h>

#define PATH_STORAGE "SYS:Storage/NetInterfaces"
#define PATH_DEVS    "DEVS:NetInterfaces"

static Object *lst_storage, *lst_devs, *txt_storage, *txt_devs, *btn_delete, *btn_edit;
static int editif_exists;
static char sel_txt[2][300];

/* the device= line of an interface file */
static int device_name(const char *ifname, const char *dir, char *dev, int len)
{
    char path[256], line[256];
    BPTR fh;
    int found = 0;
    snprintf(path, sizeof(path), "%s/%s", dir, ifname);
    if (!(fh = Open((STRPTR)path, MODE_OLDFILE))) return 0;
    while (FGets(fh, (STRPTR)line, sizeof(line))) {
        if (!Strnicmp((STRPTR)line, (STRPTR)"device=", 7)) {
            char *p = line + 7;
            int l = strlen(p);
            while (l > 0 && (p[l - 1] == '\n' || p[l - 1] == '\r' || p[l - 1] == ' ')) p[--l] = 0;
            snprintf(dev, len, "%s", p);
            found = 1;
            break;
        }
    }
    Close(fh);
    return found;
}

/* "ethernet.device 4.372": what Version says of DEVS:Networks/<device> */
static int device_version(const char *dev, char *ver, int len)
{
    static const char tmp[] = "T:netifmgr_ver.tmp";
    char cmd[256], line[256];
    BPTR fh;
    int found = 0;
    snprintf(cmd, sizeof(cmd), "Version DEVS:Networks/%s >%s", dev, tmp);
    SystemTags((STRPTR)cmd, TAG_DONE);
    if ((fh = Open((STRPTR)tmp, MODE_OLDFILE)) != 0) {
        if (FGets(fh, (STRPTR)line, sizeof(line))) {
            int l = strlen(line);
            while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r' || line[l - 1] == ' ')) line[--l] = 0;
            snprintf(ver, len, "%s", line);
            found = 1;
        }
        Close(fh);
    }
    DeleteFile((STRPTR)tmp);
    return found;
}

static int real_entry(const char *e)
{
    return e && strcmp(e, "(empty)") && strcmp(e, "(directory not found)");
}

static void devs_buttons(void)
{
    char *e = NULL;
    LONG n = 0;
    int has = 0;
    get(lst_devs, MUIA_List_Entries, &n);
    if (n > 0) {
        DoMethod(lst_devs, MUIM_List_GetEntry, 0, (ULONG)&e);
        has = real_entry(e);
    }
    set(btn_delete, MUIA_Disabled, !has);
    set(btn_edit, MUIA_Disabled, !editif_exists || !has);
}

static void scan(Object *list, const char *path)
{
    struct FileInfoBlock *fib;
    BPTR lock;
    int count = 0;
    DoMethod(list, MUIM_List_Clear);
    if (!(lock = Lock((STRPTR)path, ACCESS_READ))) {
        DoMethod(list, MUIM_List_InsertSingle, (ULONG)"(directory not found)", MUIV_List_Insert_Bottom);
        return;
    }
    if ((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
        if (Examine(lock, fib))
            while (ExNext(lock, fib)) {
                int l = strlen((char *)fib->fib_FileName);
                if (fib->fib_DirEntryType >= 0) continue;
                if (l > 5 && !Stricmp((STRPTR)fib->fib_FileName + l - 5, (STRPTR)".info")) continue;
                DoMethod(list, MUIM_List_InsertSingle, (ULONG)fib->fib_FileName, MUIV_List_Insert_Sorted);
                count++;
            }
        FreeDosObject(DOS_FIB, fib);
    }
    UnLock(lock);
    if (!count) DoMethod(list, MUIM_List_InsertSingle, (ULONG)"(empty)", MUIV_List_Insert_Bottom);
}

static void sel_clear(Object *t)
{
    set(t, MUIA_Text_Contents, (ULONG)"\33c(no selection)");
}

HOOK(refresh_func)
{
    (void)h; (void)o; (void)args;
    scan(lst_storage, PATH_STORAGE);
    scan(lst_devs, PATH_DEVS);
    devs_buttons();
    sel_clear(txt_storage);
    sel_clear(txt_devs);
    return 0;
}
HOOKDEF(refresh_hook, refresh_func);

HOOK(sel_func)                           /* 0: the storage list, 1: DEVS: */
{
    int i = (int)args[0];
    Object *l = i ? lst_devs : lst_storage;
    char *e = NULL, dev[128], ver[256];
    (void)h; (void)o;
    DoMethod(l, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    if (!e) return 0;
    if (device_name(e, i ? PATH_DEVS : PATH_STORAGE, dev, sizeof(dev)))
        snprintf(sel_txt[i], sizeof(sel_txt[i]), "\33c\33b%s", device_version(dev, ver, sizeof(ver)) ? ver : dev);
    else
        snprintf(sel_txt[i], sizeof(sel_txt[i]), "\33c\33b%s", e);
    set(i ? txt_devs : txt_storage, MUIA_Text_Contents, (ULONG)sel_txt[i]);
    return 0;
}
HOOKDEF(sel_hook, sel_func);

HOOK(add_func)                           /* the file and its icon into DEVS:NetInterfaces */
{
    char *e = NULL, cmd[600];
    (void)h; (void)o; (void)args;
    DoMethod(lst_storage, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    if (!real_entry(e)) return 0;
    snprintf(cmd, sizeof(cmd), "Copy \"%s/%s\" \"%s/%s\" QUIET", PATH_STORAGE, e, PATH_DEVS, e);
    if (SystemTags((STRPTR)cmd, TAG_DONE) == 0) {
        snprintf(cmd, sizeof(cmd), "Copy \"%s/%s.info\" \"%s/%s.info\" QUIET", PATH_STORAGE, e, PATH_DEVS, e);
        SystemTags((STRPTR)cmd, TAG_DONE);
    }
    scan(lst_devs, PATH_DEVS);
    devs_buttons();
    sel_clear(txt_devs);
    return 0;
}
HOOKDEF(add_hook, add_func);

HOOK(delete_func)                        /* the file and its icon out of DEVS:NetInterfaces */
{
    char *e = NULL, path[300];
    (void)h; (void)o; (void)args;
    DoMethod(lst_devs, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    if (!real_entry(e)) return 0;
    snprintf(path, sizeof(path), "%s/%s", PATH_DEVS, e);
    DeleteFile((STRPTR)path);
    snprintf(path, sizeof(path), "%s/%s.info", PATH_DEVS, e);
    DeleteFile((STRPTR)path);
    scan(lst_devs, PATH_DEVS);
    devs_buttons();
    sel_clear(txt_devs);
    return 0;
}
HOOKDEF(delete_hook, delete_func);

HOOK(edit_func)
{
    char *e = NULL, cmd[300];
    (void)h; (void)o; (void)args;
    DoMethod(lst_devs, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&e);
    if (!real_entry(e)) return 0;
    snprintf(cmd, sizeof(cmd), "C:EditInterface \"%s/%s\"", PATH_DEVS, e);
    SystemTags((STRPTR)cmd, TAG_DONE);
    return 0;
}
HOOKDEF(edit_hook, edit_func);

static Object *string_list(void)
{
    return ListviewObject, MUIA_Listview_List, ListObject, InputListFrame,
        MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String, End, End;
}

static Object *sel_label(void)
{
    return TextObject, MUIA_Text_Contents, "\33bSelected:", MUIA_Text_SetMin, FALSE, End;
}

/* About... (NetIfManager 1.2's own window) */
static Object *about_w;
HOOK(about_close_func)
{
    (void)h; (void)o; (void)args;
    if (!about_w) return 0;
    set(about_w, MUIA_Window_Open, FALSE);
    DoMethod(app, OM_REMMEMBER, (ULONG)about_w);
    MUI_DisposeObject(about_w);
    about_w = NULL;
    return 0;
}
HOOKDEF(about_close_hook, about_close_func);

HOOK(about_btn_func)                     /* 0: OK, 1: Visit GitHub */
{
    (void)h; (void)o;
    if (args[0]) Execute((STRPTR)"C:OpenURL https://github.com/TuKo1982/NetIfManager", 0, 0);
    DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 2, MUIM_CallHook, (ULONG)&about_close_hook);
    return 0;
}
HOOKDEF(about_btn_hook, about_btn_func);

HOOK(about_func)
{
    Object *ok, *gh;
    (void)h; (void)o; (void)args;
    if (about_w) return 0;
    about_w = WindowObject, MUIA_Window_Title, "About NetIfManager", MUIA_Window_ID, MAKE_ID('A','B','O','T'),
        MUIA_Window_RefWindow, win,
        WindowContents, VGroup,
            Child, TextObject, MUIA_Text_Contents,
                "\33c\33bNetIfManager 1.2\33n\nNetwork Interface Manager\n\nRenaud Schweingruber\n"
                "renaud.schweingruber@protonmail.com\n\nhttps://github.com/TuKo1982/NetIfManager",
                MUIA_Text_SetMin, TRUE, End,
            Child, HGroup, MUIA_Group_SameSize, TRUE,
                Child, gh = SimpleButton("_Visit GitHub"),
                Child, ok = SimpleButton("_OK"),
                End,
            End,
        End;
    if (!about_w) return 0;
    DoMethod(app, OM_ADDMEMBER, (ULONG)about_w);
    DoMethod(about_w, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&about_btn_hook, 0);
    DoMethod(ok, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&about_btn_hook, 0);
    DoMethod(gh, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 3, MUIM_CallHook, (ULONG)&about_btn_hook, 1);
    set(about_w, MUIA_Window_Open, TRUE);
    return 0;
}
HOOKDEF(about_hook, about_func);

static Object *page(Page *p)
{
    Object *btn_add, *btn_refresh, *lv_s, *lv_d;
    BPTR l;
    p->buttons = PB_NOWRITE;                 /* it acts at once: Save/Use/Reset ghosted */
    /* its Project menu: About... (?), Refresh (R) */
    p->menu[0].label = "About..."; p->menu[0].key = "?"; p->menu[0].hook = &about_hook;
    p->menu[1].label = (const char *)NM_BARLABEL; p->menu[1].key = NULL; p->menu[1].hook = NULL;
    p->menu[2].label = "Refresh"; p->menu[2].key = "R"; p->menu[2].hook = &refresh_hook;
    lv_s = string_list();
    lv_d = string_list();
    get(lv_s, MUIA_Listview_List, &lst_storage);
    get(lv_d, MUIA_Listview_List, &lst_devs);
    txt_storage = TextObject, TextFrame, MUIA_Text_Contents, "\33c(no selection)", MUIA_Text_SetMin, FALSE, End;
    txt_devs = TextObject, TextFrame, MUIA_Text_Contents, "\33c(no selection)", MUIA_Text_SetMin, FALSE, End;
    btn_add = SimpleButton("_Add >>");
    btn_delete = SimpleButton("<< _Delete");
    btn_edit = SimpleButton("_Edit");
    btn_refresh = SimpleButton("_Refresh");
    /* Edit only when C:EditInterface is there */
    if ((l = Lock((STRPTR)"C:EditInterface", ACCESS_READ)) != 0) { UnLock(l); editif_exists = 1; }
    else editif_exists = 0;
    set(btn_edit, MUIA_Disabled, TRUE);
    DoMethod(lst_storage, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&sel_hook, 0);
    DoMethod(lst_devs, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&sel_hook, 1);
    DoMethod(btn_refresh, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&refresh_hook);
    DoMethod(btn_add, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&add_hook);
    DoMethod(btn_delete, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&delete_hook);
    DoMethod(btn_edit, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&edit_hook);
    /* double-click: on the left list Add, on the right list Edit (as NetIfManager 1.2) */
    DoMethod(lv_s, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&add_hook);
    DoMethod(lv_d, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&edit_hook);
    return VGroup,
        Child, TextObject, MUIA_Text_Contents, "\33b\33cNetwork Interface Manager", MUIA_Text_SetMin, FALSE,
            MUIA_Font, MUIV_Font_Big, End,
        Child, RectangleObject, MUIA_Rectangle_HBar, TRUE, MUIA_FixHeight, 8, End,
        Child, HGroup,
            Child, VGroup, GroupFrameT(PATH_STORAGE),
                Child, lv_s,
                Child, VGroup, Child, sel_label(), Child, txt_storage, End,
                Child, HGroup, Child, btn_refresh, Child, btn_add, End,
                End,
            Child, RectangleObject, MUIA_Rectangle_VBar, TRUE, MUIA_FixWidth, 8, End,
            Child, VGroup, GroupFrameT(PATH_DEVS),
                Child, lv_d,
                Child, VGroup, Child, sel_label(), Child, txt_devs, End,
                Child, HGroup, Child, btn_delete, Child, btn_edit, End,
                End,
            End,
        End;
}

static void after(Page *p)
{
    (void)p;
    refresh_func(&refresh_hook, NULL, NULL);
}

/* Add, Delete and Edit act at once, as in the original: nothing left to write */
static const char *write_none(Page *p, int archive)
{
    (void)p; (void)archive;
    return NULL;
}

#endif

static const Module mod = {
    .name = "NetIfManager", .title = "Interfaces", .version = "0.4", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Network/NetIfManager",
    .categories = AP_CATEGORY_NETWORK,
    .page = PAGE(page), .wintitle = "NetIfManager - Network Interfaces", .after = AFTER(after),
    .write = WRITE(write_none),
};

AP_INFO("Renaud Schweingruber",
        "NetIfManager 1.2 (Renaud Schweingruber)",
        "The network interfaces Roadshow starts: adds, removes and edits the files of DEVS:NetInterfaces.")
AP_MODULE(mod, NetIfManager, "0.4 (25.11.2026)")
