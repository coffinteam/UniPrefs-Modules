/* sound_os3x.h - the Sound editor of AmigaOS 3.1 (Sound 39.5, 25.1.93) and of AmigaOS 3.0 (Sound 39.4,
 * 13.8.92), shared by Sound_OS31 and Sound_OS30. docs/sound-os31-os30-spec-2026-11-24.md has the editors'
 * behaviour with the code offsets (T = code hunk 0 of 39.5; 39.4 is the same code, see the spec for the
 * one difference, its sample requester's filter).
 *
 * SND3_OS 314 (Sound_OS314.c): AmigaOS 3.1.4 Prefs/Sound 45.2 (28.4.2018), the same code for the file, the
 * defaults, the gadget actions and the test sound (checked in 45.2's code, docs/sound-os314-spec-2026-11-24.md);
 * its file is "Sound.prefs" (the module's .file) and its window has two frames: only the page changes here.
 *
 * SND3_OS 323 (Sound_OS323.c): AmigaOS 3.2.3 Prefs/Sound 47.10 (22.3.2025), rebuilt on a new frame (GadTools V47
 * grid layout) but with the same file, defaults, gadget actions, ghosting and test sound (checked in 47.10's code,
 * docs/sound-os323-spec-2026-11-24.md); the page is 3.1.4's, three things move: the "Error accessing file" text is
 * catalog string 29 (47.10's error table 0x2b9c: n + 23), the sample requester's title is "Select Sampled Sound"
 * and the beep's wave is the editor's hunk 2 (hunk 1 is its BSS).
 *
 * Include it after kit.h. It gives the chunk, the keys, the defaults (snd3_init), and the page
 * (snd3_page, snd3_after, snd3_exit).
 *
 * Original bugs not copied (numbers of the spec):
 *  1 a file whose sample cannot be loaded (deleted, not a datatype) shows "Error accessing file" with a stale
 *    DOS error, and at start-up throws every setting away for the defaults: here the values read are kept and
 *    the error shows the real reason;
 *  2 a short SOND chunk is refused after its bytes already replaced the settings: refused, nothing changed
 *    (MF_SIZE_ERROR);
 *  3 the chosen sample's full name (NameFromLock, up to 511 characters) is copied without a limit into the
 *    256-byte sop_AudioFileName: a name longer than 255 characters is refused with the DOS error;
 *  4 Reset To Defaults, Restore and Last Saved leave the previous sample loaded (Test plays a sample other than
 *    the one named): the sample named is loaded after each of them;
 *  5 Reset To Defaults and Restore leave the other sound type's pitch and length memory as it was: it is set
 *    from the values shown after each of them, as after a file read;
 *  6 DTM_TRIGGER is sent with dtt_GInfo and dtt_Data not set (stack contents): NULL;
 *  7 Test with Sampled Sound and a sample that did not load calls SetDTAttrsA() on NULL: nothing is played;
 *  8 (3.0 only) the sample requester's filter gives drawers to ObtainDataTypeA(): drawers are kept (as 3.1).
 */
#ifndef SOUND_OS3X_H
#define SOUND_OS3X_H

#ifndef SND3_OS
#define SND3_OS 31
#endif

#define SND3_EDITOR "SYS:Prefs/Sound"

#if SND3_OS == 323
#define SND3_ERR_ACCESS 29                      /* 47.10: error 6 + 23 (0x2bb2) */
#define SND3_SELECT_TITLE "Select Sampled Sound"    /* 47.10's built-in 19005 (0x23ae) */
#else
#define SND3_ERR_ACCESS 28
#define SND3_SELECT_TITLE "Select IFF Sampled Sound"
#endif

/* ---- sound.prefs: FORM PREF, PRHD (6 zero bytes, T+0x24b2), SOND (284 bytes, struct SoundPrefs) ---- */

static const char *const snd3_type_names[] = { "Beep", "Sample", NULL };   /* sop_AudioType 0, 1 */

static const PChunkSel snd3_ch[] = { { PF_ID('S','O','N','D'), 284, 0, 0, 0 } };

/* the two checkboxes store the gadget's GFLG_SELECTED bit (T+0x1926, 0x1936: Flags & 0x80), so a click that
 * leaves them on writes $0080; the defaults have 1 (T+0x1182). A value set to Yes is written as $0080, as a
 * click writes it; a value left alone keeps its raw value */
static int snd3_flag(ModState *st, const Key *k, char *err, int errlen)
{
    s32 v = 0;
    (void)err; (void)errlen;
    if (!key_raw_get(st, k, &v) && v) key_raw_set(st, k, 0x80);
    return 0;
}

static const Key snd3_keys[] = {
    { .name = "FlashDisplay", .label = "Flash display", .type = KT_BOOL, .off = 16, .size = 2, .min = NOR,
      .hook = snd3_flag },
    { .name = "MakeSound", .label = "Make sound", .type = KT_BOOL, .off = 18, .size = 2, .min = NOR,
      .hook = snd3_flag },
    { .name = "SoundType", .label = "Sound type", .type = KT_ENUM, .off = 20, .size = 2, .names = snd3_type_names,
      .min = NOR },
    /* the volume slider 0..64 (data 0x32a) */
    { .name = "Volume", .label = "Volume", .type = KT_INT, .off = 22, .size = 2, .min = 0, .max = 64 },
    /* the period: the pitch slider 1..3000 writes 3135 - level = 3134..135 (T+0x19da); a chosen sample writes
     * its own SDTA_Period unchecked (T+0x1b28), so any UWORD can be in the file */
    { .name = "Pitch", .label = "Period", .type = KT_INT, .off = 24, .size = 2, .min = 0, .max = 65535,
      .help = "Audio period: the Sound Pitch slider shows 3135 - period" },
    /* the beep length slider 1..100 (data 0x35a), steps of 15 x 400 us (T+0x26b4) */
    { .name = "Duration", .label = "Beep length", .type = KT_INT, .off = 26, .size = 2, .min = 1, .max = 100 },
    { .name = "Sample", .label = "Sample name", .type = KT_STR, .off = 28, .size = 256, .min = NOR },
};

/* the defaults (T+0x117a): reserved 0, flash 1, no sound, Beep, volume 64, period 1500, length 10, no sample */
static void snd3_init(PFile *pf)
{
    u8 *d = pf_need(pf, &snd3_ch[0], NULL);
    if (!d) return;
    d[17] = 1;                                  /* sop_DisplayQueue */
    d[23] = 64;                                 /* sop_AudioVolume */
    d[24] = 1500 >> 8; d[25] = 1500 & 0xff;     /* sop_AudioPeriod */
    d[27] = 10;                                 /* sop_AudioDuration */
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"             /* the editor's, by its own numbers (data 0x3a4 table) */
#include <devices/audio.h>
#include <devices/timer.h>

struct Library *DataTypesBase;

static Page *snd3_p;
static Bind *snd3_b_flash, *snd3_b_make, *snd3_b_type, *snd3_b_vol, *snd3_b_per, *snd3_b_dur, *snd3_b_name;
static Object *snd3_o_vol, *snd3_o_pitch, *snd3_o_len, *snd3_o_name, *snd3_o_select, *snd3_o_test;
static Object *snd3_obj;                        /* the sample, as the editor keeps it (T+0x12be, 0x1b08) */
static struct FileRequester *snd3_fr;           /* allocated once (T+0x18a4) */
static LONG snd3_oper, snd3_odur;               /* the other sound type's period and length (T+0x1948) */
static char snd3_lab[3][40];
static int snd3_tr;

static const char *snd3_type_lab[] = { "Beep", "Sampled Sound", NULL };
static const LONG snd3_type_lab_id[] = { 19009, 19010, 0 };

static Bind *snd3_find(Page *p, const char *n)
{
    int i;
    for (i = 0; i < p->nb; i++) if (!strcmp(p->b[i].k->name, n)) return &p->b[i];
    return NULL;
}

static LONG snd3_val(Bind *b) { return atol(value_get(b)); }

static void snd3_set(Bind *b, LONG v)
{
    char t[12];
    snprintf(t, sizeof(t), "%ld", (long)v);
    value_set(b, t);
}

static LONG snd3_sel(Bind *b) { LONG v = 0; get(b->o, MUIA_Selected, &v); return v; }
static LONG snd3_type(void) { LONG v = 0; get(snd3_b_type->o, MUIA_Cycle_Active, &v); return v; }

static LONG snd3_clamp(LONG v, LONG lo, LONG hi) { return v < lo ? lo : v > hi ? hi : v; }

/* the sliders from the values: GadTools clamps the level shown, the value stays until the slider moves */
static void snd3_sliders(void)
{
    nnset(snd3_o_vol, MUIA_Numeric_Value, snd3_clamp(snd3_val(snd3_b_vol), 0, 64));
    nnset(snd3_o_pitch, MUIA_Numeric_Value, snd3_clamp(3135 - snd3_val(snd3_b_per), 1, 3000));
    nnset(snd3_o_len, MUIA_Numeric_Value, snd3_clamp(snd3_val(snd3_b_dur), 1, 100));
}

/* the gadgets' states (T+0x1526): off = Make Sound not checked */
static void snd3_ghosts(void)
{
    int off = !snd3_sel(snd3_b_make), type = (int)snd3_type();
    const char *name = value_get(snd3_b_name);
    set(snd3_b_type->o, MUIA_Disabled, off);
    set(snd3_o_vol, MUIA_Disabled, off);
    set(snd3_o_pitch, MUIA_Disabled, off);
    set(snd3_o_len, MUIA_Disabled, off || type != 0);
    set(snd3_o_select, MUIA_Disabled, off || type != 1);
    set(snd3_o_name, MUIA_Disabled, off || type != 1);
    /* Test: a sound, and a sample name or the beep (T+0x1532) */
    set(snd3_o_test, MUIA_Disabled, off || (!*name && type != 0));
    set(snd3_o_name, MUIA_Text_Contents, (ULONG)FilePart((STRPTR)name));       /* GTTX_Text = FilePart */
}

/* the editor's error requester (T+0x21b8): "Program Error", its text, "OK" */
static void snd3_error(LONG id, const char *def, const char *a1, const char *a2)
{
    MUI_Request(app, win, 0, (STRPTR)cat_str(CATALOG, 1, "Program Error"), (STRPTR)cat_str(CATALOG, 22, "OK"),
                (STRPTR)cat_str(CATALOG, id, def), (ULONG)a1, (ULONG)a2);
}

static void snd3_fault(const char *path, LONG code)
{
    char f[100];
    Fault(code, NULL, (STRPTR)f, sizeof(f));
    snd3_error(SND3_ERR_ACCESS, "Error accessing file\n%s,\n%s", path, f);
}

/* the sample named, loaded as a file read loads it (T+0x12a6): any datatype, DTA_SourceType DTST_FILE */
static void snd3_load(void)
{
    const char *name = value_get(snd3_b_name);
    if (snd3_obj) { DisposeDTObject(snd3_obj); snd3_obj = NULL; }
    if (!*name || !DataTypesBase) return;
    if (!(snd3_obj = NewDTObject((APTR)name, DTA_SourceType, DTST_FILE, TAG_DONE)))
        snd3_fault(name, IoErr());                                            /* bug 1: the real reason */
}

/* the test (T+0x2580): a sample with the period and volume; the beep on audio.device */
static void snd3_beep(LONG vol, LONG per, LONG dur)
{
    static UBYTE map[] = { 3, 6, 1, 2, 4, 8 };                   /* the allocation map (data 0x524) */
    /* the beep's 16-byte wave: a copy of the editor's chip data (hunk 1 +0, 47.10: hunk 2 +0; CRC-32 $d2414612, the
     * same 16 bytes in 39.4, 39.5, 45.2 and 47.10) */
    static const BYTE wave[16] = { 0, 48, 86, 110, 120, 114, 86, 44, -1, -45, -84, -113, -124, -112, -84, -47 };
    struct MsgPort *mp = CreateMsgPort(), *tp = CreateMsgPort();
    struct IOAudio *a = mp ? (struct IOAudio *)CreateIORequest(mp, sizeof(struct IOAudio)) : NULL;
    struct IOAudio *c = mp ? (struct IOAudio *)CreateIORequest(mp, sizeof(struct IOAudio)) : NULL;
    struct timerequest *t = tp ? (struct timerequest *)CreateIORequest(tp, sizeof(struct timerequest)) : NULL;
    BYTE *chip = AllocVec(16, MEMF_CHIP);
    int k;
    if (!a || !c || !t || !chip) goto out;
    for (k = 0; k < 16; k++) chip[k] = wave[k];
    a->ioa_Request.io_Message.mn_Node.ln_Pri = 85;
    a->ioa_Data = map;
    a->ioa_Length = sizeof(map);
    if (OpenDevice((STRPTR)AUDIONAME, 0, (struct IORequest *)a, 0)) goto out;
    if (OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)t, 0)) {
        CloseDevice((struct IORequest *)a);
        goto out;
    }
    a->ioa_Request.io_Command = CMD_WRITE;
    a->ioa_Request.io_Flags = ADIOF_PERVOL;
    a->ioa_Data = (UBYTE *)chip;
    a->ioa_Length = 16;
    a->ioa_Period = (UWORD)per;
    a->ioa_Volume = (UWORD)(vol * 64 / 64);                     /* volume x step 0 (64) / 64 */
    a->ioa_Cycles = 0;                                          /* looped */
    BeginIO((struct IORequest *)a);
    *c = *a;
    c->ioa_Request.io_Command = ADCMD_PERVOL;
    for (k = 1; k < 16; k++) {                                  /* volume x (64 - 4k) / 64, k = 1..15 */
        c->ioa_Volume = (UWORD)(vol * (64 - 4 * k) / 64);
        c->ioa_Request.io_Flags = IOF_QUICK | ADIOF_SYNCCYCLE;
        BeginIO((struct IORequest *)c);
        WaitIO((struct IORequest *)c);
        t->tr_node.io_Command = TR_ADDREQUEST;                  /* TimeDelay(UNIT_MICROHZ, 0, length x 400) */
        t->tr_time.tv_secs = 0;
        t->tr_time.tv_micro = (ULONG)dur * 400;
        DoIO((struct IORequest *)t);
    }
    AbortIO((struct IORequest *)a);
    WaitIO((struct IORequest *)a);
    CloseDevice((struct IORequest *)t);
    CloseDevice((struct IORequest *)a);
out:
    if (chip) FreeVec(chip);
    if (t) DeleteIORequest((struct IORequest *)t);
    if (c) DeleteIORequest((struct IORequest *)c);
    if (a) DeleteIORequest((struct IORequest *)a);
    if (tp) DeleteMsgPort(tp);
    if (mp) DeleteMsgPort(mp);
}

HOOK(snd3_test_func)
{
    LONG vol = snd3_val(snd3_b_vol), per = snd3_val(snd3_b_per);
    (void)h; (void)o; (void)args;
    if (snd3_type() == 1) {
        if (snd3_obj) {                                         /* bug 7: no sample, no call */
            SetDTAttrs(snd3_obj, NULL, NULL, SDTA_Period, per, SDTA_Volume, vol, TAG_DONE);
            DoMethod(snd3_obj, DTM_TRIGGER, NULL, STM_PLAY, NULL);      /* bug 6: GInfo and Data NULL */
        }
        return 0;
    }
    if (!snd3_sel(snd3_b_make)) return 0;
    set(app, MUIA_Application_Sleep, TRUE);                     /* the editor's input-blocking requester */
    snd3_beep(vol, per, snd3_val(snd3_b_dur));
    set(app, MUIA_Application_Sleep, FALSE);
    return 0;
}
HOOKDEF(snd3_test_hook, snd3_test_func);

/* the sliders write their values at once (GADGETDOWN, MOUSEMOVE, GADGETUP; T+0x19d0, 0x19da, 0x19ec) */
HOOK(snd3_slider_func)
{
    LONG v = 0;
    (void)h; (void)args;
    get(o, MUIA_Numeric_Value, &v);
    if (o == snd3_o_vol) snd3_set(snd3_b_vol, v);
    else if (o == snd3_o_pitch) snd3_set(snd3_b_per, 3135 - v);
    else snd3_set(snd3_b_dur, v);
    return 0;
}
HOOKDEF(snd3_slider_hook, snd3_slider_func);

/* a click on Flash Display or Make Sound: the GFLG_SELECTED bit written (T+0x1926, 0x1936) */
HOOK(snd3_check_func)
{
    char err[100];
    Bind *b = o == snd3_b_flash->o ? snd3_b_flash : snd3_b_make;
    (void)h; (void)args;
    key_set(&snd3_p->st, b->k, "No", err, sizeof(err));
    if (snd3_sel(b)) key_set(&snd3_p->st, b->k, "Yes", err, sizeof(err));
    if (b == snd3_b_make) snd3_ghosts();
    return 0;
}
HOOKDEF(snd3_check_hook, snd3_check_func);

/* Sound Type (T+0x1948): the period and length swapped with the other type's */
HOOK(snd3_type_func)
{
    LONG per = snd3_val(snd3_b_per), dur = snd3_val(snd3_b_dur);
    (void)h; (void)o; (void)args;
    snd3_set(snd3_b_per, snd3_oper);
    snd3_set(snd3_b_dur, snd3_odur);
    snd3_oper = per;
    snd3_odur = dur;
    snd3_sliders();
    snd3_ghosts();
    return 0;
}
HOOKDEF(snd3_type_hook, snd3_type_func);

/* the requester's filter (T+0x1806): drawers, and files whose datatype is a sound */
static LONG snd3_filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *fr __asm("a2"),
                             register struct AnchorPath *ap __asm("a1"))
{
    char path[300];
    BPTR l;
    struct DataType *dt;
    LONG ok = FALSE;
    (void)h;
    snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
    AddPart((STRPTR)path, ap->ap_Info.fib_FileName, sizeof(path));
    if ((l = Lock((STRPTR)path, ACCESS_READ)) != 0) {
        if (ap->ap_Info.fib_DirEntryType >= 0) ok = TRUE;          /* bug 8 (3.0): drawers kept */
        else if ((dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL)) != NULL) {
            ok = dt->dtn_Header->dth_GroupID == GID_SOUND;
            ReleaseDataType(dt);
        }
        UnLock(l);
    }
    return ok;
}
static struct Hook snd3_filter_hook = { { NULL, NULL }, (APTR)snd3_filter_func, NULL, NULL };

/* Select Sample... (T+0x19f6) */
HOOK(snd3_select_func)
{
    char dir[512], path[512], full[512];
    const char *cur = value_get(snd3_b_name);
    char *part;
    BPTR l;
    LONG e;
    (void)h; (void)o; (void)args;
    snprintf(dir, sizeof(dir), "%s", cur);
    part = (char *)PathPart((STRPTR)dir);
    *part = 0;
    if (!snd3_fr && !(snd3_fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE))) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (!MUI_AslRequestTags(snd3_fr, ASLFR_TitleText, (ULONG)TR(19005, SND3_SELECT_TITLE),
                            ASLFR_Window, (ULONG)_window(win), ASLFR_InitialDrawer, (ULONG)dir,
                            ASLFR_InitialFile, (ULONG)FilePart((STRPTR)cur), ASLFR_SleepWindow, TRUE,
                            ASLFR_RejectIcons, TRUE,
                            ASLFR_FilterFunc, (ULONG)(DataTypesBase ? &snd3_filter_hook : NULL), TAG_DONE)) {
        set(app, MUIA_Application_Sleep, FALSE);
        return 0;
    }
    set(app, MUIA_Application_Sleep, FALSE);
    snprintf(path, sizeof(path), "%s", (char *)snd3_fr->fr_Drawer);
    AddPart((STRPTR)path, snd3_fr->fr_File, sizeof(path));
    if (snd3_obj) { DisposeDTObject(snd3_obj); snd3_obj = NULL; }
    if (DataTypesBase &&
        (snd3_obj = NewDTObject((APTR)path, DTA_SourceType, DTST_FILE, DTA_GroupID, GID_SOUND, TAG_DONE)) != NULL) {
        ULONG per = 0;
        GetDTAttrs(snd3_obj, SDTA_Period, (ULONG)&per, TAG_DONE);
        snd3_set(snd3_b_per, (UWORD)per);                       /* the sample's period, unchecked */
        if ((l = Lock((STRPTR)path, ACCESS_READ)) != 0) {
            LONG ok = NameFromLock(l, (STRPTR)full, sizeof(full));
            e = IoErr();
            UnLock(l);
            if (ok && strlen(full) < 256) {
                value_set(snd3_b_name, full);
                snd3_sliders();
                snd3_ghosts();
                return 0;
            }
            if (ok) e = ERROR_LINE_TOO_LONG;                    /* bug 3 */
            snd3_sliders();
            snd3_fault(path, e);
            return 0;
        }
        snd3_sliders();
    }
    e = IoErr();
    if (e == DTERROR_UNKNOWN_DATATYPE) snd3_error(19002, "File is not a valid\nsampled sound", NULL, NULL);
    else snd3_fault(path, e == DTERROR_COULDNT_OPEN ? ERROR_OBJECT_NOT_FOUND : e);
    return 0;
}
HOOKDEF(snd3_select_hook, snd3_select_func);

/* after every show and menu: the sliders from the values, the other type's memory, the sample, the ghosts */
static void snd3_after(Page *p)
{
    (void)p;
    snd3_oper = snd3_val(snd3_b_per);                           /* as a file read sets it (T+0x127e) */
    snd3_odur = snd3_val(snd3_b_dur);
    snd3_sliders();
    snd3_load();
    snd3_ghosts();
}

static void snd3_exit(void)
{
    if (snd3_obj) { DisposeDTObject(snd3_obj); snd3_obj = NULL; }
    snd3_fr = NULL;                                             /* disposed with the application */
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
}

/* a label as GadTools places it, left of the gadget; the catalog's trailing blanks (room for the level
 * GadTools draws there) dropped: the MUI slider shows its level itself */
static const char *snd3_trim(int i, LONG id, const char *def)
{
    int n;
    snprintf(snd3_lab[i], sizeof(snd3_lab[i]), "%s", TR(id, def));
    for (n = strlen(snd3_lab[i]); n > 0 && snd3_lab[i][n - 1] == ' '; n--) snd3_lab[i][n - 1] = 0;
    return snd3_lab[i];
}

/* the window (T+0x1370, gadgets data 0x282..0x3a0): 397 x 145 inner, GadTools in topaz 8 */
static Object *snd3_page(Page *p)
{
    Object *g, *flash, *make;
    snd3_p = p;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);    /* T+0x11e4 */
    p->wintitle = TR(19000, "Sound Preferences");
    if (!snd3_tr) { TRL(snd3_type_lab, snd3_type_lab_id); snd3_tr = 1; }
    snd3_o_vol = slider(0, 64, 1);
    snd3_o_pitch = slider(1, 3000, 1);
    snd3_o_len = slider(1, 100, 1);
    snd3_o_name = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
    snd3_o_select = SimpleButton(TR(19016, "Select Sample..."));
    snd3_o_test = SimpleButton(TR(19011, "Test Sound"));
    snd3_b_vol = bind(p, "Volume", NULL, AD_VALUE, NULL);
    snd3_b_per = bind(p, "Pitch", NULL, AD_VALUE, NULL);
    snd3_b_dur = bind(p, "Duration", NULL, AD_VALUE, NULL);
    snd3_b_name = bind(p, "Sample", NULL, AD_VALUE, NULL);
    flash = check_row(p, "FlashDisplay", TR(19006, "Flash Display"));
    make = check_row(p, "MakeSound", TR(19007, "Make Sound"));
#if SND3_OS == 314 || SND3_OS == 323
    /* 45.2's window (0x1204: 417 x 182 inner, topaz 8; gadgets data 0x282..0x3a0): a frame "Signal Type" (19017,
     * drawn by 0x168c/0x1762, y 8, 29 high) around the two checkboxes (x 28 and 210, y 18), a frame "Sound
     * Settings" (19018, y 48, 105 high) around Sound Type (x 210, y 58), the three sliders (x 238, y 76/89/102),
     * Select Sample... (x 28, y 117, 182 wide) with the sample's name right of it (x 210, a TEXT gadget with no
     * label: 19015 is not used) and Test Sound (x 108, y 135, 200 wide); Save/Use/Cancel at y 163.
     * 47.10 (gadgets 0x1442..0x154a, frames 0x1bac) has the same gadgets and frames in GadTools V47 grid units
     * (quarter font cells): at 8 x 8 the same places within 2 pixels */
    g = VGroup,
        Child, HGroup, GroupFrameT(TR(19017, "Signal Type")),
            Child, flash, Child, make,
            End,
        Child, VGroup, GroupFrameT(TR(19018, "Sound Settings")),
            Child, ColGroup(2),
                Child, Label1(TR(19008, "Sound Type:")), Child, cycle(p, "SoundType", snd3_type_lab),
                Child, Label1(snd3_trim(0, 19012, "Sound Volume:      ")), Child, snd3_o_vol,
                Child, Label1(snd3_trim(1, 19013, "Sound Pitch:      ")), Child, snd3_o_pitch,
                Child, Label1(snd3_trim(2, 19014, "Beep Length:      ")), Child, snd3_o_len,
                Child, snd3_o_select, Child, snd3_o_name,
                End,
            Child, HGroup, Child, HSpace(0), Child, snd3_o_test, Child, HSpace(0), End,
            End,
        Child, VSpace(0),
        End;
#else
    g = VGroup,
        Child, ColGroup(2),
            Child, flash, Child, make,
            Child, Label1(TR(19008, "Sound Type:")), Child, cycle(p, "SoundType", snd3_type_lab),
            Child, Label1(snd3_trim(0, 19012, "Sound Volume:      ")), Child, snd3_o_vol,
            Child, Label1(snd3_trim(1, 19013, "Sound Pitch:      ")), Child, snd3_o_pitch,
            Child, Label1(snd3_trim(2, 19014, "Beep Length:      ")), Child, snd3_o_len,
            Child, HSpace(0), Child, snd3_o_select,
            Child, Label1(TR(19015, "Sample Name:")), Child, snd3_o_name,
            Child, HSpace(0), Child, snd3_o_test,
            End,
        Child, VSpace(0),
        End;
#endif
    if (!g) return NULL;
    snd3_b_flash = snd3_find(p, "FlashDisplay");
    snd3_b_make = snd3_find(p, "MakeSound");
    snd3_b_type = snd3_find(p, "SoundType");
    DoMethod(snd3_o_vol, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&snd3_slider_hook);
    DoMethod(snd3_o_pitch, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&snd3_slider_hook);
    DoMethod(snd3_o_len, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&snd3_slider_hook);
    DoMethod(snd3_b_flash->o, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&snd3_check_hook);
    DoMethod(snd3_b_make->o, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&snd3_check_hook);
    DoMethod(snd3_b_type->o, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&snd3_type_hook);
    DoMethod(snd3_o_select, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&snd3_select_hook);
    DoMethod(snd3_o_test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&snd3_test_hook);
    return g;
}
#endif /* AP_NO_GUI */

#endif
