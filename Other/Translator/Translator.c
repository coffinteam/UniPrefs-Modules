/* Translator - ENV:Sys/Translator.prefs (the accent and its 4 marker characters) and the narrator presets
 * of S:narr.prefs; page like TranslatorPrefs 2.2 (06.01.2001), its catalog translatorprefs.catalog by its
 * numbers. docs/translator-spec-2026-11-23.md has the editor's behaviour with its code offsets.
 * translator.library 43 reads ENV:Sys/Translator.prefs itself: Use/Save only write it, as the editor.
 *
 * Original bugs not copied (spec section 5): 1/2 start-up texts (not used); 3 a 0x00 marker byte keeps the old
 * character (0 = empty here); 4 Last Saved reads ENV: (ENVARC: here); 5 write errors ignored and quit;
 * 6/7 narr.prefs warnings, no size check, endless loop on a read-only S: (checked, rebuilt in memory, written
 * only by Save/Use); 8 S:narr.prefs written on Cancel and not on close (written by Save/Use when changed);
 * 9 icons for ENV/ENVARC files; 10 narrator channel mask 13 (12 here); 11 Restore does nothing (ENV: read
 * again); 12 keys; 13 mode/sex not shown at start; 14/15 requester details; 16 stale pointer; 17 Translate
 * only speaks the last phonemes and Load does not translate again (both translate the Text field here).
 * Not done at start (the page is built when UniPrefs starts): the editor's reload of the accent (LVO -42)
 * and its narr.prefs rewrite; narrator.device is opened when speaking.
 */
#include "kit.h"

#ifndef AP_NO_GUI
#include <devices/narrator.h>

#define CATALOG "translatorprefs.catalog"
#define ENVFILE "ENV:Sys/Translator.prefs"
#define ARCFILE "ENVARC:Sys/Translator.prefs"
#define NARRFILE "S:narr.prefs"
#define NARRLEN 248

typedef struct { char name[256]; char c[4]; } TPrefs;   /* c: scope open, scope close, name prefix, suffix */

static struct Library *TRBase;
static TPrefs tp, tsnap;
static u8 narr[NARRLEN], nsnap[NARRLEN];
static int preset = 1, have_narr, quiet, built;
static u32 rate = 150, pitch = 110, freq = 22200, nmode, nsex;
static char phon[512], lasttext[256];
static Object *s_c[4], *t_accent, *c_speak, *s_text, *t_phon, *cy_pre, *t_pre, *b_set, *sl_rate, *sl_pitch,
              *sl_freq, *t_rate, *t_pitch, *t_freq, *cy_mode, *cy_sex;
static const char *pre_names[11];
static char pre_buf[10][9];

/* translator.library: Translate (-30), LVO -42 (reload, a0 = name), LVO -48 (load accent, a0 = name or path) */
static LONG tr_call(int lvo, const char *s)
{
    register LONG r __asm("d0");
    register const char *a __asm("a0") = s;
    register struct Library *b __asm("a6") = TRBase;
    if (!TRBase) return 0;
    if (lvo == 42) __asm volatile("jsr -42(a6)" : "=r"(r) : "r"(a), "r"(b) : "d1", "a1", "memory");
    else __asm volatile("jsr -48(a6)" : "=r"(r) : "r"(a), "r"(b) : "d1", "a1", "memory");
    return r;
}
static LONG tr_translate(const char *in, LONG len, char *out, LONG outlen)
{
    register LONG r __asm("d0") = len;
    register const char *a0 __asm("a0") = in;
    register char *a1 __asm("a1") = out;
    register LONG d1 __asm("d1") = outlen;
    register struct Library *b __asm("a6") = TRBase;
    __asm volatile("jsr -30(a6)" : "+r"(r), "+r"(d1) : "r"(a0), "r"(a1), "r"(b) : "memory");
    return r;
}

static u32 b32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static void p32(u8 *b, u32 v) { b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(0, "Translator Prefs"), (STRPTR)TR(53, "Continus"), (STRPTR)"%s", (ULONG)t);
}

/* ---- the files ---------------------------------------------------------------------------- */

static void tp_defaults(TPrefs *t)       /* 0xe342 */
{
    memset(t, 0, sizeof *t);
    strcpy(t->name, "american");
    t->c[0] = '{'; t->c[1] = '}'; t->c[2] = '\\'; t->c[3] = 0;
}

/* 0xe136: "<name>\n" + 4 bytes; missing/unreadable = defaults, silently; no '\n' = warning 51, defaults */
static void tp_read(const char *path, TPrefs *t)
{
    u8 *b = NULL;
    u32 len = 0, i;
    tp_defaults(t);
    if (!io_load(path, &b, &len) || !len) { free(b); return; }
    for (i = 0; i < len && b[i] != '\n'; i++) ;
    if (i == len) {
        free(b);
        say(TR(51, "Warning, Could not open correct prefsfile.\nUse now Default Valute."));
        return;
    }
    memcpy(t->name, b, i < 255 ? i : 255);
    t->name[i < 255 ? i : 255] = 0;
    memset(t->c, 0, 4);
    if (i + 1 < len) memcpy(t->c, b + i + 1, len - i - 1 < 4 ? len - i - 1 : 4);   /* bug 3: 0 = empty */
    free(b);
}

static int tp_write(const char *path, const TPrefs *t)
{
    char b[262];
    int n = snprintf(b, sizeof b, "%s\n", t->name);
    BPTR f;
    LONG w;
    memcpy(b + n, t->c, 4);
    if (!(f = Open((STRPTR)path, MODE_NEWFILE))) return 0;
    w = Write(f, b, n + 4);
    Close(f);
    return w == n + 4;
}

/* the generated presets (0xe800): "Default", "Empty2".."Empty10", rate 150, pitch 110, 22200 Hz */
static void narr_gen(u8 *n)
{
    int i;
    memset(n, 0, NARRLEN);
    memcpy(n, "NARR", 4);
    n[5] = 2; n[7] = 10;
    for (i = 0; i < 10; i++) {
        u8 *e = n + 8 + 24 * i;
        if (i) snprintf((char *)e, 8, "Empty%d", i + 1); else strcpy((char *)e, "Default");
        p32(e + 8, 150); p32(e + 12, 110); p32(e + 16, 22200);
    }
}

/* 0xe66c: 'NARR', version 2, 10 entries (bug 7: and 248 bytes), else the generated table */
static void narr_read(void)
{
    u8 *b = NULL;
    u32 len = 0;
    if (io_load(NARRFILE, &b, &len) && len >= NARRLEN && !memcmp(b, "NARR", 4) && b[4] == 0 && b[5] == 2 &&
        b[6] == 0 && b[7] == 10)
        memcpy(narr, b, NARRLEN);
    else narr_gen(narr);
    free(b);
    memcpy(nsnap, narr, NARRLEN);
}

static int narr_write(void)
{
    BPTR f = Open((STRPTR)NARRFILE, MODE_NEWFILE);
    LONG w;
    if (!f) return 0;
    w = Write(f, narr, NARRLEN);
    Close(f);
    return w == NARRLEN;
}

/* ---- the page ------------------------------------------------------------------------------- */

static void num_text(Object *t, u32 v) { char b[12]; snprintf(b, sizeof b, "%lu", (unsigned long)v); set(t, MUIA_Text_Contents, (ULONG)b); }

static void show_markers(void)
{
    int i;
    char b[2];
    quiet = 1;
    for (i = 0; i < 4; i++) { b[0] = tp.c[i]; b[1] = 0; nnset(s_c[i], MUIA_String_Contents, (ULONG)b); }
    set(t_accent, MUIA_Text_Contents, (ULONG)tp.name);
    quiet = 0;
}

static void show_narr(void)              /* bug 13: mode and sex shown too */
{
    quiet = 1;
    nnset(sl_rate, MUIA_Numeric_Value, rate); num_text(t_rate, rate);
    nnset(sl_pitch, MUIA_Numeric_Value, pitch); num_text(t_pitch, pitch);
    nnset(sl_freq, MUIA_Numeric_Value, freq); num_text(t_freq, freq);
    nnset(cy_mode, MUIA_Cycle_Active, nmode > 2 ? 0 : nmode);
    nnset(cy_sex, MUIA_Cycle_Active, nsex > 1 ? 0 : nsex);
    nnset(cy_pre, MUIA_Cycle_Active, preset - 1);
    set(t_pre, MUIA_Text_Contents, (ULONG)pre_buf[preset - 1]);
    quiet = 0;
}

static void take_preset(int i)           /* 0xbba0 / 0xe5ca: the entry's values become the current ones */
{
    const u8 *e = narr + 8 + 24 * (i - 1);
    preset = i;
    rate = b32(e + 8); pitch = b32(e + 12); freq = b32(e + 16);
    nmode = (u32)(e[20] << 8 | e[21]); nsex = (u32)(e[22] << 8 | e[23]);
}

static void preset_names(void)
{
    int i;
    for (i = 0; i < 10; i++) {
        memcpy(pre_buf[i], narr + 8 + 24 * i, 8);
        pre_buf[i][8] = 0;
        pre_names[i] = pre_buf[i];
    }
    pre_names[10] = NULL;
}

/* narrator.device unit 0, rate/pitch/mode/sex/freq as set, channel masks {3,5,10,12} (bug 10), volume as opened */
static void speak(void)
{
    static UBYTE masks[4] = { 3, 5, 10, 12 };
    struct MsgPort *mp;
    struct narrator_rb *io;
    if (!have_narr || !phon[0] || !(mp = CreateMsgPort())) return;
    if ((io = (struct narrator_rb *)CreateIORequest(mp, sizeof *io)) != NULL) {
        if (!OpenDevice((STRPTR)"narrator.device", 0, (struct IORequest *)io, 0)) {
            io->ch_masks = masks; io->nm_masks = 4;
            io->rate = (UWORD)rate; io->pitch = (UWORD)pitch; io->mode = (UWORD)nmode; io->sex = (UWORD)nsex;
            io->sampfreq = (UWORD)freq;
            io->message.io_Command = CMD_WRITE;
            io->message.io_Data = phon;
            io->message.io_Length = strlen(phon);
            set(app, MUIA_Application_Sleep, TRUE);
            DoIO((struct IORequest *)io);
            set(app, MUIA_Application_Sleep, FALSE);
            CloseDevice((struct IORequest *)io);
        }
        DeleteIORequest((struct IORequest *)io);
    }
    DeleteMsgPort(mp);
}

/* the Text field (0xd3cc): phonemes shown, spoken when Speak Test is on */
static void translate(int talk)
{
    LONG sel = 0;
    if (!TRBase || !lasttext[0]) return;
    if (tr_translate(lasttext, (LONG)strlen(lasttext), phon, sizeof phon - 1) != 0) {
        say(TR(42, "ERROR: Could not translate inbuffer"));
        return;
    }
    phon[sizeof phon - 1] = 0;
    set(t_phon, MUIA_Text_Contents, (ULONG)phon);
    get(c_speak, MUIA_Selected, &sel);
    if (talk && sel) speak();
}

/* Reset, Last Saved, Open, Restore: the accent loaded by name (LVO -48), the text translated again */
static void took_prefs(void)
{
    show_markers();
    tr_call(48, tp.name);
    translate(0);
}

enum { G_C0, G_C1, G_C2, G_C3, G_LOAD, G_RELOAD, G_TRANSLATE, G_TEXT, G_PRESET, G_SET, G_RATE, G_PITCH, G_FREQ,
       G_MODE, G_SEX };

/* Set (0xc40c): a name (up to 8 characters) for the preset, then the current values stored into it */
static int ask_name(char *buf)
{
    Object *w, *s, *ok, *ca;
    ULONG sig = 0;
    LONG id, res = 0;
    w = WindowObject, MUIA_Window_Title, (ULONG)TR(0, "Translator Prefs"), MUIA_Window_RefWindow, (ULONG)win,
        MUIA_Window_LeftEdge, MUIV_Window_LeftEdge_Centered, MUIA_Window_TopEdge, MUIV_Window_TopEdge_Centered,
        WindowContents, VGroup,
            Child, TextObject, MUIA_Text_Contents, (ULONG)TR(83, "Enter a name..."), End,
            Child, s = StringObject, StringFrame, MUIA_String_MaxLen, 9, MUIA_String_Contents, (ULONG)buf, End,
            Child, HGroup, Child, ok = SimpleButton("_Ok"), Child, HSpace(0), Child, ca = SimpleButton("_Cancel"), End,
            End,
        End;
    if (!w) return 0;
    DoMethod(app, OM_ADDMEMBER, (ULONG)w);
    DoMethod(ok, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 2, MUIM_Application_ReturnID, 1);
    DoMethod(s, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, (ULONG)app, 2, MUIM_Application_ReturnID, 1);
    DoMethod(ca, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)app, 2, MUIM_Application_ReturnID, 2);
    DoMethod(w, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (ULONG)app, 2, MUIM_Application_ReturnID, 2);
    set(app, MUIA_Application_Sleep, TRUE);
    set(w, MUIA_Window_Open, TRUE);
    set(w, MUIA_Window_ActiveObject, (ULONG)s);
    for (;;) {
        id = DoMethod(app, MUIM_Application_NewInput, (ULONG)&sig);
        if (id == 1 || id == 2) { res = id == 1; break; }
        if (sig) sig = Wait(sig | SIGBREAKF_CTRL_C);
    }
    if (res) { STRPTR t = NULL; get(s, MUIA_String_Contents, &t); snprintf(buf, 9, "%s", t ? (char *)t : ""); }
    set(w, MUIA_Window_Open, FALSE);
    set(app, MUIA_Application_Sleep, FALSE);
    DoMethod(app, OM_REMMEMBER, (ULONG)w);
    MUI_DisposeObject(w);
    return res;
}

HOOK(gad_func)
{
    int g = (int)args[0];
    LONG v = 0;
    (void)h;
    if (quiet) return 0;
    switch (g) {
    case G_C0: case G_C1: case G_C2: case G_C3:
        get(o, MUIA_String_Contents, &v);
        tp.c[g - G_C0] = v ? ((char *)v)[0] : 0;
        break;
    case G_LOAD: {                       /* Load (0xd56a): LOCALE:Accents/, name = file minus ".accent" */
        static char dir[256] = "LOCALE:Accents/";
        struct FileRequester *fr;
        char path[300], init[40];
        int ok;
        snprintf(init, sizeof init, "%s.accent", tp.name);
        fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)TR(43, "Load Accent file..."),
                                     ASLFR_PositiveText, (ULONG)TR(44, "_Load"), ASLFR_InitialDrawer, (ULONG)dir,
                                     ASLFR_InitialFile, (ULONG)init, TAG_DONE);
        if (!fr) break;
        set(app, MUIA_Application_Sleep, TRUE);
        ok = MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE) && fr->fr_File[0];
        set(app, MUIA_Application_Sleep, FALSE);
        if (ok) {
            int l = (int)strlen((char *)fr->fr_File);
            snprintf(dir, sizeof dir, "%s", (char *)fr->fr_Drawer);
            snprintf(path, sizeof path, "%s", dir);
            AddPart((STRPTR)path, fr->fr_File, sizeof path);
            if (l > 7 && !Stricmp((STRPTR)fr->fr_File + l - 7, (STRPTR)".accent")) l -= 7;
            if (!tr_call(48, path)) say(TR(46, "ERROR: LoadAccent()"));
            else {
                snprintf(tp.name, sizeof tp.name, "%.*s", l, (char *)fr->fr_File);
                set(t_accent, MUIA_Text_Contents, (ULONG)tp.name);
                translate(0);            /* bug 17 */
            }
        }
        MUI_FreeAslRequest(fr);
        break;
    }
    case G_RELOAD: tr_call(42, tp.name); break;
    case G_TRANSLATE:                    /* bug 17: the Text field translated, then spoken */
    case G_TEXT:
        get(s_text, MUIA_String_Contents, &v);
        snprintf(lasttext, sizeof lasttext, "%s", v ? (char *)v : "");
        translate(1);
        break;
    case G_PRESET:
        get(o, MUIA_Cycle_Active, &v);
        take_preset((int)v + 1);
        show_narr();
        break;
    case G_SET: {
        char nm[9];
        u8 *e;
        if (preset == 1) { say(TR(82, "Entry Nr.1 \"Default\" cannot be altered")); break; }
        snprintf(nm, sizeof nm, "%s", pre_buf[preset - 1]);
        if (!ask_name(nm)) break;
        e = narr + 8 + 24 * (preset - 1);
        memset(e, 0, 8);
        memcpy(e, nm, strlen(nm) < 7 ? strlen(nm) : 7);   /* NUL-terminated in its 8 bytes */
        p32(e + 8, rate); p32(e + 12, pitch); p32(e + 16, freq);
        e[20] = 0; e[21] = (u8)nmode; e[22] = 0; e[23] = (u8)nsex;
        preset_names();
        set(cy_pre, MUIA_Cycle_Entries, (ULONG)pre_names);
        show_narr();
        break;
    }
    case G_RATE: get(o, MUIA_Numeric_Value, &v); rate = (u32)v; num_text(t_rate, rate); break;
    case G_PITCH: get(o, MUIA_Numeric_Value, &v); pitch = (u32)v; num_text(t_pitch, pitch); break;
    case G_FREQ: get(o, MUIA_Numeric_Value, &v); freq = (u32)v; num_text(t_freq, freq); break;
    case G_MODE: get(o, MUIA_Cycle_Active, &v); nmode = (u32)v; break;
    case G_SEX: get(o, MUIA_Cycle_Active, &v); nsex = (u32)v; break;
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

static Object *marker(int i)
{
    s_c[i] = StringObject, StringFrame, MUIA_String_MaxLen, 2, MUIA_FixWidthTxt, (ULONG)"MM", MUIA_CycleChain, 1,
        MUIA_String_Format, MUIV_String_Format_Center, End;
    watch(s_c[i], MUIA_String_Contents, G_C0 + i);
    return s_c[i];
}

static Object *rtext(void) { return TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_SetMin, FALSE, End; }

static Object *slide(LONG lo, LONG hi, int g, Object **t)
{
    Object *s = slider(lo, hi, 1);
    watch(s, MUIA_Numeric_Value, g);
    *t = text_fixed("28000");
    return s;
}

static Object *title(const char *t)
{
    static char b[2][80];
    static int k;
    snprintf(b[k & 1], sizeof b[0], "\33c\33b%s", t);
    return TextObject, MUIA_Text_Contents, (ULONG)b[k++ & 1], End;
}

/* message 81, as the editor reports a narr.prefs write error (bug 5: for every file here) */
static const char *save_err(const char *path)
{
    static char m[200];
    snprintf(m, sizeof m, TR(81, "ERROR %ld: file %s could not be saved."), (long)IoErr(), path);
    return m;
}

/* ---- the host's file operations (MK_ACTION) -------------------------------------------------- */

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: tp_read(path, &tp); took_prefs(); return 0;                 /* Open... */
    case 1: if (!tp_write(path, &tp)) { say(save_err(path)); return 1; } return 0;
    case 2: tp_defaults(&tp); took_prefs(); return 0;                   /* Reset to Default */
    case 3: tp_read(ARCFILE, &tp); took_prefs(); return 0;              /* Last Saved: ENVARC (bug 4) */
    case 4:                                                             /* Restore: ENV again (bug 11) */
        tp_read(ENVFILE, &tp); took_prefs();
        memcpy(narr, nsnap, NARRLEN); preset_names(); set(cy_pre, MUIA_Cycle_Entries, (ULONG)pre_names);
        take_preset(1); show_narr();
        return 0;
    }
    return 1;
}
static struct Hook fileop_hook[5];


static int pending(Page *p)
{
    (void)p;
    return built && (memcmp(&tp, &tsnap, sizeof tp) || memcmp(narr, nsnap, NARRLEN));
}

/* Save: ENV then ENVARC (0xdaa4); Use: ENV; S:narr.prefs when a preset changed (bug 8) */
static const char *write_tr(Page *p, int archive)
{
    if (!built || (!p->shown && !pending(p))) return NULL;
    if (!tp_write(ENVFILE, &tp)) return save_err(ENVFILE);
    if (archive && !tp_write(ARCFILE, &tp)) return save_err(ARCFILE);
    tsnap = tp;
    if (memcmp(narr, nsnap, NARRLEN)) {
        if (!narr_write()) return save_err(NARRFILE);
        memcpy(nsnap, narr, NARRLEN);
    }
    return NULL;
}

static Object *page(Page *p)
{
    static const char *modes[4], *sexes[3];
    static const LONG mode_id[] = { 30, 31, 32, 0 }, sex_id[] = { 33, 34, 0 };
    Object *g;
    int i;
    p->wintitle = TR(0, "Translator Prefs");
    if (!TRBase) TRBase = OpenLibrary((STRPTR)"translator.library", 41);
    if (!TRBase) {
        p->nosave = 1;
        return TextObject, MUIA_Text_Contents, (ULONG)"translator.library V41+ is needed.", End;
    }
    modes[0] = "Nature"; modes[1] = "Robotic"; modes[2] = "Manual"; modes[3] = NULL;
    sexes[0] = "male"; sexes[1] = "female"; sexes[2] = NULL;
    TRL(modes, mode_id); TRL(sexes, sex_id);
    tp_read(ENVFILE, &tp);               /* start: ENV, never ENVARC (0xb1c8) */
    tsnap = tp;
    narr_read();
    preset_names();
    take_preset(1);
    {                                     /* narrator.device there: its controls enabled (0xb2d2) */
        struct MsgPort *mp = CreateMsgPort();
        struct IORequest *io = mp ? CreateIORequest(mp, sizeof(struct narrator_rb)) : NULL;
        have_narr = io && !OpenDevice((STRPTR)"narrator.device", 0, io, 0);
        if (have_narr) CloseDevice(io);
        if (io) DeleteIORequest(io);
        if (mp) DeleteMsgPort(mp);
    }
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;

    t_accent = rtext();
    t_phon = rtext();
    t_pre = rtext();
    c_speak = MUI_MakeObject(MUIO_Checkmark, NULL);
    set(c_speak, MUIA_Selected, TRUE);   /* checked at start */
    s_text = StringObject, StringFrame, MUIA_String_MaxLen, 251, MUIA_CycleChain, 1, End;
    watch(s_text, MUIA_String_Acknowledge, G_TEXT);
    cy_pre = CycleObject, MUIA_Cycle_Entries, pre_names, MUIA_CycleChain, 1, End;
    watch(cy_pre, MUIA_Cycle_Active, G_PRESET);
    cy_mode = CycleObject, MUIA_Cycle_Entries, modes, MUIA_CycleChain, 1, End;
    watch(cy_mode, MUIA_Cycle_Active, G_MODE);
    cy_sex = CycleObject, MUIA_Cycle_Entries, sexes, MUIA_CycleChain, 1, End;
    watch(cy_sex, MUIA_Cycle_Active, G_SEX);
    b_set = button(TR(80, "Set"), G_SET);
    sl_rate = slide(40, 400, G_RATE, &t_rate);
    sl_pitch = slide(65, 320, G_PITCH, &t_pitch);
    sl_freq = slide(5000, 28000, G_FREQ, &t_freq);

    g = VGroup,
        Child, VGroup, TextFrame, MUIA_Background, MUII_GroupBack,
            Child, ColGroup(6),
                Child, Label2(TR(12, "Specify")), Child, marker(2), Child, Label2(TR(13, "accent name")), Child, marker(3),
                Child, HSpace(0), Child, HSpace(0),
                Child, Label2(TR(74, "Befor")), Child, marker(0), Child, Label2(TR(14, "accent scope")), Child, marker(1),
                Child, LLabel2(TR(15, "after")), Child, HSpace(0),
                End,
            Child, HGroup, Child, Label1(TR(16, "Accent name")), Child, t_accent, Child, button(TR(17, "_Load"), G_LOAD), End,
            End,
        Child, title(TR(18, "Translator Action")),
        Child, VGroup, TextFrame, MUIA_Background, MUII_GroupBack,
            Child, HGroup,
                Child, c_speak, Child, LLabel1(TR(19, "Speak Test")), Child, HSpace(0),
                Child, button(TR(20, "_Relaod accent file"), G_RELOAD), Child, button(TR(21, "Translate"), G_TRANSLATE),
                End,
            Child, HGroup, Child, Label2(TR(22, "Text")), Child, s_text, End,
            Child, HGroup, Child, Label1(TR(23, "Phonemes")), Child, t_phon, End,
            End,
        Child, title(TR(25, "Narrator.device Settings")),
        Child, ColGroup(3), TextFrame, MUIA_Background, MUII_GroupBack,
            Child, HSpace(0), Child, HGroup, Child, cy_pre, Child, t_pre, Child, b_set, End, Child, HSpace(0),
            Child, Label(TR(26, "Rate")), Child, sl_rate, Child, t_rate,
            Child, Label(TR(27, "Pitch")), Child, sl_pitch, Child, t_pitch,
            Child, Label(TR(28, "Sample Freq.")), Child, sl_freq, Child, t_freq,
            Child, Label1(TR(29, "Speech")), Child, HGroup, Child, cy_mode, Child, cy_sex, End,
                Child, LLabel1(TR(35, "Type")),
            End,
        End;
    if (g && !have_narr) {               /* narrator.device missing: its controls ghosted (0x104f8) */
        Object *o[] = { c_speak, cy_pre, b_set, sl_rate, sl_pitch, sl_freq, cy_mode, cy_sex };
        for (i = 0; i < (int)SIZEOF(o); i++) set(o[i], MUIA_Disabled, TRUE);
    }
    set(t_phon, MUIA_Text_Contents, (ULONG)TR(24, "no phone"));
    built = g != NULL;
    return g;
}

static void after(Page *p)
{
    (void)p;
    if (!built) return;
    show_markers();
    show_narr();
}

static void ex(void)
{
    if (TRBase) { CloseLibrary(TRBase); TRBase = NULL; }
    built = 0;
}

#endif

static const Module mod = {
    .name = "Translator", .title = "Translator", .version = "0.3", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Translator",
    .categories = AP_CATEGORY_SOUND,
    .page = PAGE(page), .wintitle = "Translator Prefs", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_tr),
};

AP_INFO("Renaud Schweingruber",
        "TranslatorPrefs 2.2 (Buster)",
        "translator.library settings (ENV:Sys/Translator.prefs): the accent and its markers, and the narrator presets (S:narr.prefs).")
AP_MODULE(mod, Translator, "0.3 (25.11.2026)")
