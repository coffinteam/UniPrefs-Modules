/* Sound_OS35 - sound.prefs as AmigaOS 3.5 Prefs/Sound 44.11 (30.9.99) edits it: what DisplayBeep() does.
 * docs/sound-os35-spec-2026-11-24.md has the editor's behaviour with the offsets (C = its code hunk 1, D = its
 * data hunk 2). The window is the ReAction resource that 3.9's Sound 45.2 also uses (the same gadgets and ids), so
 * the page is laid out as Sound_OS39's; the code is 44.11's own: the beep on audio.device only, the beep length
 * text in plain "ms"/"s", the sliders as the resource sets them.
 *
 * Original bugs not copied (numbers of the spec):
 *  1 every file read, Reset To Defaults, Restore and the start-up load the named sample and put its own period
 *    over the period read (C+0x22a4): the period is taken from a sample only when one is chosen;
 *  2 with Sampled Sound and no name those loads try NewDTObject("") and show an error: no name, no load;
 *  3 switching the type to Sampled Sound does not load the named sample, so Test plays the beep: it is loaded;
 *  4 a length over 156 (only from a file) shows "0.12 s" for 1.28 s (C+0x22f2): the seconds are shown;
 *  5 DTM_TRIGGER with dtt_GInfo and dtt_Data not set (C+0x2070): NULL;
 *  6 a chosen name of 255 characters or more is copied with strncpy(255) and not terminated (C+0x27ca): the
 *    name is cut at 255 characters and terminated. */
#include "kit.h"

/* ---- sound.prefs: FORM PREF, PRHD 6 zero bytes (C+0xcb4, BSS), SOND 284 bytes (C+0x282a) ---- */

static const char *const sndtype_names[] = { "Beep", "Sample", NULL };      /* sop_AudioType 0, 1 */

static const PChunkSel sond_ch[] = { { PF_ID('S','O','N','D'), 284, 0, 0, 0 } };
static const Key sond_keys[] = {
    /* the checkboxes store GA_Selected, 0 or 1 (C+0x2610, 0x263a) */
    { .name = "FlashDisplay", .label = "Flash display", .type = KT_BOOL, .off = 16, .size = 2, .min = NOR },
    { .name = "MakeSound", .label = "Make sound", .type = KT_BOOL, .off = 18, .size = 2, .min = NOR },
    { .name = "SoundType", .label = "Sound type", .type = KT_ENUM, .off = 20, .size = 2, .names = sndtype_names, .min = NOR },
    /* the volume slider is 0..63 (D+0x13cc); the default is 64 */
    { .name = "Volume", .label = "Volume", .type = KT_INT, .off = 22, .size = 2, .min = 0, .max = 64,
      .help = "The Sound Volume slider goes 0..63; the default is 64" },
    /* the pitch slider 0..300 writes the period (300 - level) x 10 + 135 = 3135..135 (C+0x26ce); a chosen sample
     * writes its own SDTA_Period (C+0x22a4), any UWORD */
    { .name = "Pitch", .label = "Period", .type = KT_INT, .off = 24, .size = 2, .min = 0, .max = 65535,
      .help = "Audio period: lower = higher pitch" },
    /* the beep length slider 1..100 (D+0x1708) */
    { .name = "Duration", .label = "Beep length", .type = KT_INT, .off = 26, .size = 2, .min = 1, .max = 100 },
    { .name = "Sample", .label = "Sample name", .type = KT_STR, .off = 28, .size = 256, .min = NOR },
};

/* the defaults (D+0x2b8, copied by C+0x2a80 and C+0x2a16): flash 1, no sound, Beep, volume 64, period 1500,
 * length 10, no name */
static void sound_init(PFile *pf)
{
    u8 *d = pf_need(pf, &sond_ch[0], NULL);
    if (!d) return;
    d[17] = 1;
    d[23] = 64;
    d[24] = 1500 >> 8; d[25] = 1500 & 0xff;
    d[27] = 10;
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"             /* the editor's, by its own numbers (table C0+0x460) */
#include <devices/audio.h>
#include <devices/timer.h>

struct Library *DataTypesBase;

static Bind *b_make, *b_type, *b_vol, *b_per, *b_dur, *b_name;
static Object *o_vol, *o_pitch, *o_len, *o_lentxt, *o_name, *o_bfile, *o_test;
static Object *snd_obj;                         /* the sample (BSS 0x780) */
static int tr_done;

static const char *stype_lab[] = { "Beep", "Sampled Sound", NULL };
static const LONG stype_lab_id[] = { 19009, 19010, 0 };

static LONG val(Bind *b) { return atol(value_get(b)); }
static void val_set(Bind *b, LONG v) { char t[12]; snprintf(t, sizeof(t), "%ld", (long)v); value_set(b, t); }
static LONG type_now(void) { LONG v = 0; get(b_type->o, MUIA_Cycle_Active, &v); return v; }
static LONG make_now(void) { LONG v = 0; get(b_make->o, MUIA_Selected, &v); return v; }
static LONG clamp(LONG v, LONG lo, LONG hi) { return v < lo ? lo : v > hi ? hi : v; }

/* the pitch slider's level for a period (C+0x2438): 300 - (period - 135) / 10 */
static LONG level_of(LONG per) { return clamp(300 - (per - 135) / 10, 0, 300); }

/* the beep length text (C+0x22d8): t = length x 400 x 16 us; under 100000 "%ld.%ld ms", else "0.%ld s" */
static void len_text(void)
{
    static char txt[32];
    unsigned long t = (unsigned long)(val(b_dur) & 0xffff) * 6400UL;
    if (t < 100000UL) snprintf(txt, sizeof(txt), "%lu.%lu ms", t / 1000, (t / 100) % 10);
    else if (t < 1000000UL) snprintf(txt, sizeof(txt), "0.%lu s", t / 100000);
    else snprintf(txt, sizeof(txt), "%lu.%lu s", t / 1000000, (t / 100000) % 10);   /* bug 4 */
    set(o_lentxt, MUIA_Text_Contents, (ULONG)txt);
}

/* the sliders from the values; the ReAction slider clamps the level shown, the value stays until it moves */
static void sliders(void)
{
    nnset(o_vol, MUIA_Numeric_Value, clamp(val(b_vol), 0, 63));
    nnset(o_pitch, MUIA_Numeric_Value, level_of(val(b_per)));
    nnset(o_len, MUIA_Numeric_Value, clamp(val(b_dur), 1, 100));
    nnset(o_name, MUIA_String_Contents, (ULONG)value_get(b_name));
    len_text();
}

/* the gadgets' states (C+0x234a): off = Make Sound not checked; the length text is never ghosted */
static void ghosts(void)
{
    int off = !make_now(), type = (int)type_now();
    set(b_type->o, MUIA_Disabled, off);
    set(o_vol, MUIA_Disabled, off);
    set(o_pitch, MUIA_Disabled, off);
    set(o_len, MUIA_Disabled, off || type != 0);
    set(o_bfile, MUIA_Disabled, off || type != 1);
    set(o_name, MUIA_Disabled, off || type != 1);
    set(o_test, MUIA_Disabled, off);
}

/* the sample loaded (C+0x221c): only with Sampled Sound (Make Sound not looked at); DTST_FILE, GID_SOUND;
 * errors through C+0xff8 code 4: IoErr 2000 = "Unknown datatype %s" (7), else "Error reading datatype %s" (8) */
static void sample_load(int take_period)
{
    const char *name = value_get(b_name);
    if (type_now() != 1) return;
    if (snd_obj) { DisposeDTObject(snd_obj); snd_obj = NULL; }
    if (!*name) return;                                                         /* bug 2 */
    if (!DataTypesBase && !(DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 44))) return;
    if (!(snd_obj = NewDTObject((APTR)name, DTA_SourceType, DTST_FILE, DTA_GroupID, GID_SOUND, TAG_DONE))) {
        LONG e = IoErr();
        MUI_Request(app, win, 0, (STRPTR)cat_str(CATALOG, 1, "Program Error"), (STRPTR)cat_str(CATALOG, 28, "OK"),
                    (STRPTR)(e == DTERROR_UNKNOWN_DATATYPE ? cat_str(CATALOG, 7, "Unknown datatype %s")
                                                           : cat_str(CATALOG, 8, "Error reading datatype %s")),
                    (ULONG)name);
        return;
    }
    if (take_period) {                                                          /* bug 1: only here */
        ULONG per = 0;
        GetDTAttrs(snd_obj, SDTA_Period, (ULONG)&per, TAG_DONE);
        val_set(b_per, (LONG)(per & 0xffff));
        nnset(o_pitch, MUIA_Numeric_Value, level_of(val(b_per)));
    }
}

/* the beep's 16-byte wave: a copy of the editor's chip data (44.11 hunk 3 +0, CRC-32 $d2414612; the same bytes
 * in 3.9's hunk 2 and in hunk 1 of the 3.0-3.1.4 editors) */
static void wave_fill(BYTE *chip)
{
    static const BYTE w[16] = { 0, 48, 86, 110, 120, 114, 86, 44, -1, -45, -84, -113, -124, -112, -84, -47 };
    int k;
    for (k = 0; k < 16; k++) chip[k] = w[k];
}

/* the beep (C+0x2094): audio.device unit 0, map 3,6,1,2,4,8, ln_Pri 85; CMD_WRITE ADIOF_PERVOL looped at the
 * volume; then 15 steps ADCMD_PERVOL (IOF_QUICK | ADIOF_SYNCCYCLE) volume x (64 - 4k) / 64, each followed by
 * TimeDelay(UNIT_MICROHZ, 0, length x 400) (C+0x2b56); AbortIO, WaitIO, CloseDevice */
static void beep(LONG vol, LONG per, LONG dur)
{
    static UBYTE map[] = { 3, 6, 1, 2, 4, 8 };
    struct MsgPort *mp = CreateMsgPort(), *tp = CreateMsgPort();
    struct IOAudio *a = mp ? (struct IOAudio *)CreateIORequest(mp, sizeof(struct IOAudio)) : NULL;
    struct IOAudio *c = mp ? (struct IOAudio *)CreateIORequest(mp, sizeof(struct IOAudio)) : NULL;
    struct timerequest *t = tp ? (struct timerequest *)CreateIORequest(tp, sizeof(struct timerequest)) : NULL;
    BYTE *chip = AllocVec(16, MEMF_CHIP);
    int k;
    if (!a || !c || !t || !chip) goto out;
    wave_fill(chip);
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
    a->ioa_Volume = (UWORD)((vol & 0xffff) * 64 >> 6);
    a->ioa_Cycles = 0;
    BeginIO((struct IORequest *)a);
    *c = *a;
    c->ioa_Request.io_Command = ADCMD_PERVOL;
    for (k = 1; k < 16; k++) {
        c->ioa_Volume = (UWORD)((vol & 0xffff) * (64 - 4 * k) >> 6);
        c->ioa_Request.io_Flags = IOF_QUICK | ADIOF_SYNCCYCLE;
        BeginIO((struct IORequest *)c);
        WaitIO((struct IORequest *)c);
        t->tr_node.io_Command = TR_ADDREQUEST;
        t->tr_time.tv_secs = 0;
        t->tr_time.tv_micro = (ULONG)(dur & 0xffff) * 400;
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

/* the test (C+0x2010): Sampled Sound with a loaded sample plays it with the period and the volume; anything
 * else plays the beep */
static void play(void)
{
    LONG vol = val(b_vol), per = val(b_per);
    if (type_now() == 1 && snd_obj) {
        SetDTAttrs(snd_obj, NULL, NULL, SDTA_Period, per & 0xffff, SDTA_Volume, vol & 0xffff, TAG_DONE);
        DoMethod(snd_obj, DTM_TRIGGER, NULL, STM_PLAY, NULL);                  /* bug 5 */
        return;
    }
    set(app, MUIA_Application_Sleep, TRUE);
    beep(vol, per, val(b_dur));
    set(app, MUIA_Application_Sleep, FALSE);
}

HOOK(play_func) { (void)h; (void)o; (void)args; play(); return 0; }
HOOKDEF(play_hook, play_func);

/* a slider writes its value at every update (C+0x2678, 0x26b0, 0x26fe) */
HOOK(slider_func)
{
    LONG v = 0;
    (void)h; (void)args;
    get(o, MUIA_Numeric_Value, &v);
    if (o == o_vol) val_set(b_vol, v);
    else if (o == o_pitch) val_set(b_per, (300 - v) * 10 + 135);
    else { val_set(b_dur, v); len_text(); }
    return 0;
}
HOOKDEF(slider_hook, slider_func);

HOOK(make_func) { (void)h; (void)o; (void)args; ghosts(); return 0; }          /* C+0x261c */
HOOKDEF(make_hook, make_func);

HOOK(type_func) { (void)h; (void)o; (void)args; ghosts(); sample_load(0); return 0; }   /* C+0x264a; bug 3 */
HOOKDEF(type_hook, type_func);

/* a name typed into the getfile's string (C+0x279a): taken, loaded, its period */
static void name_take(const char *s)
{
    char n[256];
    snprintf(n, sizeof(n), "%s", s ? s : "");                                 /* bug 6 */
    value_set(b_name, n);
    sample_load(1);
}

HOOK(name_func) { char *s = NULL; (void)h; (void)o; (void)args; get(o_name, MUIA_String_Contents, &s); name_take(s); return 0; }
HOOKDEF(name_hook, name_func);

/* the getfile's filter (C+0x1f60): drawer + name locked; a drawer is kept, a file when its datatype is a sound */
static LONG filter_func(register struct Hook *h __asm("a0"), register struct FileRequester *fr __asm("a2"),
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
        if (ap->ap_Info.fib_DirEntryType >= 0) ok = TRUE;
        else if (DataTypesBase && (dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL)) != NULL) {
            ok = dt->dtn_Header->dth_GroupID == GID_SOUND;
            ReleaseDataType(dt);
        }
        UnLock(l);
    }
    return ok;
}
static struct Hook filter_hook = { { NULL, NULL }, (APTR)filter_func, NULL, NULL };

/* the getfile's button (GFILE_REQUEST, C+0x278c): title 19005, RejectIcons, DoPatterns, the filter, from the
 * name shown; OK takes drawer + file as the name */
HOOK(sndfile_func)
{
    struct FileRequester *fr;
    char *cur = NULL, dir[256];
    STRPTR part;
    (void)h; (void)o; (void)args;
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 44);
    get(o_name, MUIA_String_Contents, &cur);
    snprintf(dir, sizeof(dir), "%s", cur ? cur : "");
    part = PathPart((STRPTR)dir);
    if (part) *part = 0;
    fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)TR(19005, "Select IFF Sampled Sound"),
        ASLFR_InitialDrawer, (ULONG)dir, ASLFR_InitialFile, (ULONG)(cur ? FilePart((STRPTR)cur) : (STRPTR)""),
        ASLFR_RejectIcons, TRUE, ASLFR_DoPatterns, TRUE, ASLFR_FilterFunc, (ULONG)&filter_hook, TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE)) {
        char path[300];
        snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)path, fr->fr_File, sizeof(path));
        nnset(o_name, MUIA_String_Contents, (ULONG)path);
        name_take(path);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(sndfile_hook, sndfile_func);

/* after every show and menu (a file read, Reset To Defaults, Last Saved, Restore: C+0x2998, 0x2a16, 0x2a44):
 * the gadgets from the values, the sample loaded without its period (bug 1) */
static void sound_after(Page *p)
{
    (void)p;
    sliders();
    ghosts();
    sample_load(0);
}

static void sound_exit(void)                    /* C+0x2aaa */
{
    if (snd_obj) { DisposeDTObject(snd_obj); snd_obj = NULL; }
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
}

static Object *lab(const char *t)
{
    return TextObject, MUIA_Text_PreParse, "\33r", MUIA_Text_Contents, t, MUIA_FixWidthTxt, "Sound Volume:",
        MUIA_Frame, MUIV_Frame_Button, MUIA_FramePhantomHoriz, TRUE, MUIA_InnerLeft, 0, MUIA_InnerRight, 0, End;
}

static Bind *find_bind(Page *p, const char *n)
{
    int i;
    for (i = 0; i < p->nb; i++) if (!strcmp(p->b[i].k->name, n)) return &p->b[i];
    return NULL;
}

/* the resource (D+0x47c on): Flash Display | Make Sound with their pictures; Sound Type: chooser; Sound Volume:
 * 0..63, Sound Pitch: 0..300, Beep Length: a read-only button (domain "00,00 ms", D+0x1688, not from the catalog)
 * and a slider 1..100; Sample: getfile (title 19005) and the test button with the speaker picture */
static Object *page_sound(Page *p)
{
    Object *g, *flash, *make;
    o_vol = slider(0, 63, 1);
    o_pitch = slider(0, 300, 1);
    o_len = slider(1, 100, 1);
    o_lentxt = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_Text_PreParse, "\33c",
        MUIA_FixWidthTxt, "00,00 ms", End;
    o_name = StringObject, StringFrame, MUIA_String_MaxLen, 256, MUIA_CycleChain, 1, End;
    p->wintitle = TR(19000, "Sound Preferences");
    if (!tr_done) { TRL(stype_lab, stype_lab_id); tr_done = 1; }
    b_vol = bind(p, "Volume", NULL, AD_VALUE, NULL);
    b_per = bind(p, "Pitch", NULL, AD_VALUE, NULL);
    b_dur = bind(p, "Duration", NULL, AD_VALUE, NULL);
    b_name = bind(p, "Sample", NULL, AD_VALUE, NULL);
    flash = check_row(p, "FlashDisplay", TR(19006, "Flash Display"));
    make = check_row(p, "MakeSound", TR(19007, "Make Sound"));
    g = VGroup,
        Child, HGroup,
            Child, art_new(ART_SCREEN, TAG_DONE), Child, flash,
            Child, art_new(ART_SPEAKER, TAG_DONE), Child, make,
            End,
        Child, HGroup, Child, lab(TR(19008, "Sound Type:")), Child, cycle(p, "SoundType", stype_lab), End,
        Child, HGroup, Child, lab(""), Child, art_new(ART_WEDGE, TAG_DONE), End,
        Child, HGroup, Child, lab(TR(19012, "Sound Volume:")), Child, o_vol, End,
        Child, HGroup, Child, lab(TR(19013, "Sound Pitch:")), Child, o_pitch, End,
        Child, HGroup, Child, lab(TR(19014, "Beep Length:")), Child, o_lentxt, Child, o_len, End,
        Child, HGroup,
            Child, lab(TR(19015, "Sample:")),
            Child, o_bfile = PopButton(MUII_PopFile),
            Child, o_name,
            Child, o_test = art_new(ART_SPEAKER, ButtonFrame, MUIA_Background, MUII_ButtonBack,
                                    MUIA_InputMode, MUIV_InputMode_RelVerify, TAG_DONE),
            End,
        Child, VSpace(0),
        End;
    if (!g) return NULL;
    b_make = find_bind(p, "MakeSound");
    b_type = find_bind(p, "SoundType");
    DoMethod(o_vol, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&slider_hook);
    DoMethod(o_pitch, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&slider_hook);
    DoMethod(o_len, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&slider_hook);
    /* a slider released (LAYOUT_RelVerify, code 1) plays the test (C+0x269e, 0x26ec, 0x275c) */
    DoMethod(o_vol, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&play_hook);
    DoMethod(o_pitch, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&play_hook);
    DoMethod(o_len, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&play_hook);
    DoMethod(b_make->o, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&make_hook);
    DoMethod(b_type->o, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&type_hook);
    DoMethod(o_bfile, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&sndfile_hook);
    DoMethod(o_name, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&name_hook);
    DoMethod(o_test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&play_hook);
    return g;
}

#endif

static const Module mod = {
    .name = "Sound_OS35", .title = "Sound", .version = "0.3", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 19003, .cat_save = 19004, .txt_load = "Load Sound Preferences", .txt_save = "Save Sound Preferences", .file = "sound.prefs",
    .editor = "SYS:Prefs/Sound",
    .chunks = sond_ch, .nchunks = SIZEOF(sond_ch),
    .keys = sond_keys, .nkeys = SIZEOF(sond_keys),
    .init = sound_init,
    .categories = AP_CATEGORY_OS35,
    .page = PAGE(page_sound), .wintitle = "Sound Preferences", .after = AFTER(sound_after), .exit = EXIT(sound_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Sound 44.11",
           "What DisplayBeep() does: flash the screen and/or play a sound (sound.prefs), as AmigaOS 3.5's Sound editor.",
           "AmigaOS 3.5")
AP_MODULE(mod, Sound_OS35, "0.3 (28.11.2026)")
