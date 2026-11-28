/* Themes - Amiga Theme Experience: the script SYS:Prefs/Themes ("ATE SCRIPT by Turrican v0.1 (9.11.04)")
 * as a page. Its main RequestChoice becomes the page: the same text and its Continue, Backup and Restore
 * buttons; each one does what the script does, with the same AmigaDOS commands and the same requesters.
 * No settings file (MK_ACTION): every action writes at once, as the script does.
 *
 * Not copied from the script (its bugs, docs/themes-spec-2026-11-23.md):
 *  T1 it ASSIGNs THEMES: for good when it is missing (and CURRENTTHEME: while it runs): UniPrefs uses the
 *     drawer's path and assigns nothing;
 *  T2 Backup keeps the backup copy of a file that is gone from ENV:, so Restore later brings back a file the
 *     backed-up setup did not have: UniPrefs deletes that copy;
 *  T3 it checks for C:RequestFile, which it runs for the theme requester: UniPrefs uses ASL itself.
 */
#include "kit.h"

#ifndef AP_NO_GUI
#include <dos/dostags.h>

#define THEMES_DIR "SYS:Prefs/Presets/Themes"

/* the files of a theme, in the script's order: theme path (under ENV/ or Shell/), ENV: name, ENVARC: name */
static const struct { const char *theme, *env, *arc; } files[] = {
    { "ENV/SYS/gui.prefs", "ENV:SYS/gui.prefs", "ENVARC:SYS/gui.prefs" },
    { "ENV/titleshadow.prefs", "ENV:titleshadow.prefs", "ENVARC:titleshadow.prefs" },
    { "ENV/SYS/font.prefs", "ENV:SYS/font.prefs", "ENVARC:SYS/font.prefs" },
    { "ENV/SYS/wbpattern.prefs", "ENV:SYS/wbpattern.prefs", "ENVARC:SYS/wbpattern.prefs" },
    { "ENV/SYS/pointer.prefs", "ENV:SYS/pointer.prefs", "ENVARC:SYS/pointer.prefs" },
    { "ENV/SYS/palette.prefs", "ENV:SYS/palette.prefs", "ENVARC:SYS/palette.prefs" },
    { "ENV/SYS/fullpalette.prefs", "ENV:SYS/fullpalette.prefs", "ENVARC:SYS/fullpalette.prefs" },
};
#define F_FULLPAL_DIR 7                  /* then the FullPalette drawer, Birdie.prefs, Shell-Startup */

static char themes[256];                 /* THEMES: when assigned, else the drawer, else "" */

/* ---- helpers ------------------------------------------------------------------ */

static int exists(const char *path)
{
    APTR old = ((struct Process *)FindTask(NULL))->pr_WindowPtr;
    BPTR l;
    ((struct Process *)FindTask(NULL))->pr_WindowPtr = (APTR)-1;   /* no "insert volume" */
    l = Lock((STRPTR)path, ACCESS_READ);
    ((struct Process *)FindTask(NULL))->pr_WindowPtr = old;
    if (l) UnLock(l);
    return l != 0;
}

/* an AmigaDOS command line, run as the script runs it, its output to NIL: */
static void run(const char *fmt, ...)
{
    char cmd[640];
    va_list ap;
    BPTR out;
    va_start(ap, fmt);
    vsnprintf(cmd, sizeof cmd, fmt, ap);
    va_end(ap);
    if (!(out = Open((STRPTR)"NIL:", MODE_NEWFILE))) return;
    SystemTags((STRPTR)cmd, SYS_Input, 0, SYS_Output, out, NP_StackSize, 16384, TAG_DONE);
    Close(out);
}

static void join(char *buf, int len, const char *dir, const char *part)
{
    snprintf(buf, len, "%s", dir);
    AddPart((STRPTR)buf, (STRPTR)part, len);
}

static LONG choice(const char *title, const char *gadgets, const char *body)
{
    return MUI_Request(app, win, 0, (STRPTR)title, (STRPTR)gadgets, (STRPTR)"%s", (ULONG)body);
}

/* THEMES: assigned (not touched: no ASSIGN query that could remove it), else the script's drawer */
static int find_themes(void)
{
    struct DosList *dl = LockDosList(LDF_ASSIGNS | LDF_READ);
    int have = FindDosEntry(dl, (STRPTR)"THEMES", LDF_ASSIGNS) != NULL;
    UnLockDosList(LDF_ASSIGNS | LDF_READ);
    if (have) strcpy(themes, "THEMES:");
    else if (exists(THEMES_DIR)) strcpy(themes, THEMES_DIR);
    else {
        themes[0] = 0;
        choice("THEME ERROR", "Quit", "Themes not installed!");
        return 0;
    }
    return 1;
}

/* the script's checks before its main requester: Birdie and VisualPrefs in C:, an AfA OS setup */
static int ready(void)
{
    char v[8];
    if (!find_themes()) return 0;
    if (!exists("C:Birdie")) {
        choice("THEME ERROR", "Quit", "I'm Sorry, but this utility requests\nBirdie in C: Drawer.");
        return 0;
    }
    if (!exists("C:VisualPrefs")) {
        choice("THEME ERROR", "Quit", "I'm Sorry, but this utility requests\nVisualPrefs in C: Drawer.");
        return 0;
    }
    if (GetVar((STRPTR)"AfaOSState", (STRPTR)v, sizeof v, 0) >= 0 && !strcmp(v, "1")) {
        run("DH0:System/Afa_OS/Prefs/AfA_Prefs");
        return 0;
    }
    return 1;
}

/* a theme or backup drawer to ENVARC: and S: (install, del = 0) or the same, deleting what it lacks (restore) */
static void apply_from(const char *dir, int del)
{
    char src[300];
    unsigned i;
    for (i = 0; i < SIZEOF(files); i++) {
        join(src, sizeof src, dir, files[i].theme);
        if (exists(src)) run("COPY \"%s\" to %s", src, files[i].arc);
        else if (del) run("DELETE >NIL: %s QUIET FORCE", files[i].arc);
    }
    join(src, sizeof src, dir, "ENV/FullPalette");
    if (exists(src)) {
        if (!exists("ENVARC:FullPalette")) run("MAKEDIR ENVARC:FullPalette >NIL:");
        run("COPY \"%s/#?\" to ENVARC:FullPalette/ ALL CLONE QUIET", src);
    }
    join(src, sizeof src, dir, "ENV/Birdie.prefs");
    if (exists(src)) run("COPY \"%s\" to ENVARC:Birdie.prefs", src);
    else if (del) run("DELETE >NIL: ENVARC:Birdie.prefs QUIET FORCE");
    join(src, sizeof src, dir, "Shell/Shell-Startup");
    if (exists(src)) run("COPY \"%s\" to S:Shell-Startup", src);
}

/* ---- the three buttons -------------------------------------------------------------- */

HOOK(continue_func)                      /* a theme drawer, installed to ENVARC: */
{
    struct FileRequester *fr;
    char dir[300], chk[340];
    int ok;
    (void)h; (void)o; (void)args;
    if (!ready()) return 0;
    fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)"Select the Theme...",
                                 ASLFR_InitialDrawer, (ULONG)themes, ASLFR_DrawersOnly, TRUE,
                                 ASLFR_RejectIcons, TRUE, TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    ok = MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE) != 0;
    set(app, MUIA_Application_Sleep, FALSE);
    if (ok) snprintf(dir, sizeof dir, "%s", (char *)fr->fr_Drawer);
    MUI_FreeAslRequest(fr);
    if (!ok) return 0;                   /* the script: IF WARN, the end */
    join(chk, sizeof chk, dir, "ENV/SYS/gui.prefs");
    if (!exists(dir) || !exists(chk)) {
        choice("THEME ERROR", "Quit", "I'm Sorry, theme not exists!.");
        return 0;
    }
    set(app, MUIA_Application_Sleep, TRUE);
    apply_from(dir, 0);
    set(app, MUIA_Application_Sleep, FALSE);
    choice("Amiga Theme Experience", "OK", "The Theme is installed!\n\nPlease, reboot to apply the settings!");
    return 0;
}
HOOKDEF(continue_hook, continue_func);

HOOK(backup_func)                        /* ENV: and S:Shell-Startup to <themes>/MyBackup */
{
    static const char *const dirs[] = { "MyBackup", "MyBackup/ENV", "MyBackup/ENV/SYS", "MyBackup/Shell" };
    char d[300], dst[340];
    unsigned i;
    (void)h; (void)o; (void)args;
    if (!ready()) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    for (i = 0; i < SIZEOF(dirs); i++) {
        join(d, sizeof d, themes, dirs[i]);
        if (!exists(d)) run("MAKEDIR \"%s\"", d);
    }
    join(d, sizeof d, themes, "MyBackup");
    for (i = 0; i < SIZEOF(files); i++) {
        join(dst, sizeof dst, d, files[i].theme);
        if (exists(files[i].env)) run("COPY %s to \"%s\"", files[i].env, dst);
        else if (exists(dst)) DeleteFile((STRPTR)dst);           /* T2 */
    }
    if (exists("ENV:FullPalette")) {
        join(dst, sizeof dst, d, "ENV/FullPalette");
        if (!exists(dst)) run("MAKEDIR \"%s\" >NIL:", dst);
        run("COPY ENV:FullPalette/#? to \"%s/\" ALL CLONE QUIET", dst);
    }
    join(dst, sizeof dst, d, "ENV/Birdie.prefs");
    if (exists("ENV:Birdie.prefs")) run("COPY ENV:Birdie.prefs to \"%s\"", dst);
    else if (exists(dst)) DeleteFile((STRPTR)dst);               /* T2 */
    join(dst, sizeof dst, d, "Shell/Shell-Startup");
    if (exists("S:Shell-Startup")) run("COPY S:Shell-Startup to \"%s\"", dst);
    set(app, MUIA_Application_Sleep, FALSE);
    choice("Amiga Theme Experience", "Ok", "Backup finished!");
    return 0;
}
HOOKDEF(backup_hook, backup_func);

HOOK(restore_func)                       /* <themes>/MyBackup to ENVARC:, what it lacks deleted */
{
    char d[300];
    (void)h; (void)o; (void)args;
    if (!ready()) return 0;
    join(d, sizeof d, themes, "MyBackup");
    if (!exists(d)) {
        choice("RESTORE ERROR", "Continue", "I'm Sorry, but you have no backup to restore!\n"
               "First of all, you have to backup your settings by press Backup.");
        return 0;
    }
    set(app, MUIA_Application_Sleep, TRUE);
    apply_from(d, 1);
    set(app, MUIA_Application_Sleep, FALSE);
    choice("Amiga Theme Experience", "I will", "Restore finished!\nYou have to reboot, now");
    return 0;
}
HOOKDEF(restore_hook, restore_func);

/* the script's main requester as a page: its text, its buttons (Quit = leaving the page) */
static Object *page(Page *p)
{
    Object *b_cont, *b_back, *b_rest;
    p->wintitle = "Amiga Theme Experience";
    p->nosave = 1;
    b_cont = SimpleButton("Continue");
    b_back = SimpleButton("Backup");
    b_rest = SimpleButton("Restore");
    DoMethod(b_cont, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&continue_hook);
    DoMethod(b_back, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&backup_hook);
    DoMethod(b_rest, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&restore_hook);
    return VGroup,
        Child, TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_Contents,
            "Amiga Theme Experience\nVersion: 0.1beta\nBy Davide (Turrican) Michelini\n\nSelect:\n"
            "CONTINUE - To apply a Theme\nBACKUP - To backup your current Theme\n"
            "RESTORE - To restore the last Theme under backup", End,
        Child, HGroup, MUIA_Group_SameSize, TRUE, Child, b_cont, Child, b_back, Child, b_rest, End,
        Child, VSpace(0),
        End;
}

/* every button acts at once, as the script: nothing left to write */
static const char *write_none(Page *p, int archive)
{
    (void)p; (void)archive;
    return NULL;
}

#endif

static const Module mod = {
    .name = "Themes", .title = "Themes", .version = "0.4", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Themes",
    .categories = AP_CATEGORY_LOOK,
    .page = PAGE(page), .wintitle = "Amiga Theme Experience",
    .write = WRITE(write_none),
};

AP_INFO("Renaud Schweingruber",
        "ATE script 0.1 (Davide 'Turrican' Michelini)",
        "Amiga Theme Experience: installs a theme, backs up the current setup or restores it.")
AP_MODULE(mod, Themes, "0.4 (25.11.2026)")
