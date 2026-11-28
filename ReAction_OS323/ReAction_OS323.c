/* ReAction_OS323 - Reaction.prefs as AmigaOS 3.2.3 Prefs/ReAction 47.17 (22.3.2025) edits it: refreshing, fallback
 * and label fonts, backdrop pattern, label place and colour, gadget style, spacing, 3D scrollers and labels.
 * Format <prefs/reaction.h>: one RACT chunk, struct ReactionPrefs (546 bytes); the TextAttr name pointers in it are
 * kept as read (the editor writes its own run-time addresses there). 47.17 is a new editor (GadTools window, other
 * defaults, spacing 1..8, three label colours, every change written to ENV: at once), so nothing is shared with the
 * 3.5/3.9 modules. Spec: docs/reaction-os323-spec-2026-11-24.md (offsets in its code hunk 0).
 */
#include "kit.h"

static const PChunkSel ch[] = { { PF_ID('R','A','C','T'), 546, 0, 0, 0 } };

static const char *const style_names[] = { "GadTools", "Thin", "Thick", "XEN", "ThinXEN", NULL };  /* 0x2482 */
static const char *const glyph_names[] = { "GadTools", "Flat", "3D", NULL };
/* the palette's three colours (screen colours 1..3, 0x21e4) and the DrawInfo pens they write (0x2692); "Block" (1)
 * is the defaults' value (0x1822), which no colour writes */
static const char *const pen_names[] = { "Text", "HighlightText", "Fill", "Block", NULL };
static const s32 pen_values[] = { 2, 8, 5, 1 };
static const char *const place_names[] = { "Left", "Center", "Right", NULL };
static const s32 place_values[] = { 1, 0, 2 };               /* 0x248e */
static const char *const refresh_names[] = { "Simple", "Smart", NULL };
static const s32 refresh_values[] = { 1, 0 };                /* rp_SimpleRefresh, 0x246c / 0x2164 */

static const Key keys[] = {
    { .name = "Style", .label = "Style", .type = KT_ENUM, .off = 0, .size = 2, .names = style_names, .min = NOR },
    { .name = "Glyphs", .label = "Glyphs (unused)", .type = KT_ENUM, .off = 2, .size = 2, .names = glyph_names, .min = NOR },
    { .name = "Spacing", .label = "Spacing", .type = KT_INT, .off = 4, .size = 2, .min = 1, .max = 8 },   /* 0x236e */
    { .name = "Scroller3D", .label = "3D Scroller", .type = KT_BOOL, .off = 6, .size = 2, .min = NOR },
    { .name = "LabelColor", .label = "Label color", .type = KT_ENUM, .off = 8, .size = 2, .names = pen_names,
      .values = pen_values, .min = NOR },
    { .name = "LabelPlace", .label = "Label place", .type = KT_ENUM, .off = 10, .size = 2, .names = place_names,
      .values = place_values, .min = NOR },
    { .name = "Label3D", .label = "3D Label", .type = KT_BOOL, .off = 12, .size = 2, .min = NOR },
    { .name = "Refresh", .label = "Refreshing method", .type = KT_ENUM, .off = 14, .size = 2, .names = refresh_names,
      .values = refresh_values, .min = NOR },
    { .name = "Look3D", .label = "3D look (unused)", .type = KT_BOOL, .off = 16, .size = 2, .min = NOR },
    { .name = "FallbackFont", .label = "Fallback font", .type = KT_STR, .off = 34, .size = 128, .min = NOR },
    /* the font requester's MinHeight/MaxHeight and the check after it (0x2a62, 0x2abc..0x2ac6) */
    { .name = "FallbackSize", .label = "Fallback font size", .type = KT_INT, .off = 22, .size = 2, .min = 4, .max = 124 },
    { .name = "LabelFont", .label = "Label font", .type = KT_STR, .off = 162, .size = 128, .min = NOR },
    { .name = "LabelSize", .label = "Label font size", .type = KT_INT, .off = 30, .size = 2, .min = 4, .max = 124 },
    { .name = "Pattern", .label = "Backdrop pattern", .type = KT_STR, .off = 290, .size = 256, .min = NOR },
};
enum { K_STYLE, K_GLYPH, K_SPACING, K_SCROLL, K_PEN, K_PLACE, K_LABEL3D, K_REFRESH, K_LOOK, K_FBNAME, K_FBSIZE,
       K_LBNAME, K_LBSIZE, K_PATTERN };

/* 47.17's defaults (0x1806, BSS otherwise 0): spacing 1, LabelPen 1, simple refresh, fallback SevenAlone.font 7
 * (flags FPF_DISKFONT), labels topaz.font 8 (FPF_ROMFONT), no pattern; the name pointers stay 0 here */
static void init(PFile *pf)
{
    u32 n;
    u8 *d = pf_need(pf, &ch[0], &n);
    if (!d) return;
    d[5] = 1;
    d[9] = 1;
    d[15] = 1;
    d[23] = 7;                                        /* FallbackAttr.ta_YSize */
    d[25] = 2;                                        /* FallbackAttr.ta_Flags */
    d[31] = 8;                                        /* LabelAttr.ta_YSize */
    d[33] = 1;                                        /* LabelAttr.ta_Flags */
    strcpy((char *)d + 34, "SevenAlone.font");
    strcpy((char *)d + 162, "topaz.font");
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's, by its own numbers (table 0x2bb4) */

static int tr_done;
static const char *refresh_lab[] = { "Simple", "Smart", NULL };
static const LONG refresh_lab_id[] = { 22007, 22008, 0 };
static const char *place_lab[] = { "Left", "Center", "Right", NULL };
static const LONG place_lab_id[] = { 22010, 22011, 22012, 0 };
static const char *style_lab[] = { "GadTools", "Thin", "Thick", "XEN", "Thin XEN", NULL };
static const LONG style_lab_id[] = { 22015, 22016, 22017, 22018, 22019, 0 };

struct Library *DataTypesBase;
static Page *pg;
static Bind *font_b[2][2], *pen_b;               /* [fallback, label][name, size] */
static Object *font_t[2], *pen_strip, *pat_str, *spc_str;
static char font_txt[2][160];
static char pat_dir[300];                        /* the pattern requester's drawer (bss 4570) */
/* the Default buttons (0x2516, 0x264a): the TextAttr of the defaults */
static const char *const def_name[2] = { "SevenAlone.font", "topaz.font" };
static const char *const def_size[2] = { "7", "8" };
static const UBYTE def_flags[2] = { 2, 1 };

/* every change is written to ENV: at once (0x274e -> 0x1996); Cancel writes the start-up values back (0x43ee) */
static void live(void)
{
    if (pg) page_test(pg);
}
HOOK(live_func) { (void)h; (void)o; (void)args; live(); return 0; }
HOOKDEF(live_hook, live_func);

static void font_shown(int i)                    /* "%s/%ld" (0x285c) */
{
    snprintf(font_txt[i], sizeof(font_txt[i]), "%s/%s", value_get(font_b[i][0]), value_get(font_b[i][1]));
    set(font_t[i], MUIA_Text_Contents, (ULONG)font_txt[i]);
}

static void attr_set(int i, UBYTE style, UBYTE flags)    /* ta_Style, ta_Flags: no key, straight into RACT */
{
    u8 *d = pg ? pf_find(&pg->st.pf, &ch[0], NULL) : NULL;
    if (d) { d[24 + 8 * i] = style; d[25 + 8 * i] = flags; }
}

/* the font requester (0x2a0a): titles 22035 / 22034, the current TextAttr, sizes 4..124; another size: a beep */
HOOK(ff_func)
{
    int i = (int)args[0];
    struct FontRequester *fr;
    u8 *d = pf_find(&pg->st.pf, &ch[0], NULL);
    (void)h; (void)o;
    fr = MUI_AllocAslRequestTags(ASL_FontRequest,
        ASLFO_TitleText, (ULONG)(i ? TR(22034, "Select label font") : TR(22035, "Select fallback font")),
        ASLFO_InitialName, (ULONG)value_get(font_b[i][0]), ASLFO_InitialSize, atol(value_get(font_b[i][1])),
        ASLFO_InitialStyle, d ? d[24 + 8 * i] : 0, ASLFO_InitialFlags, d ? d[25 + 8 * i] : 0,
        ASLFO_MinHeight, 4, ASLFO_MaxHeight, 124, TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFO_Window, (ULONG)_window(win), TAG_DONE)) {
        if (fr->fo_Attr.ta_YSize >= 4 && fr->fo_Attr.ta_YSize <= 124) {
            char t[16];
            value_set(font_b[i][0], (char *)fr->fo_Attr.ta_Name);
            snprintf(t, sizeof(t), "%u", (unsigned)fr->fo_Attr.ta_YSize);
            value_set(font_b[i][1], t);
            attr_set(i, fr->fo_Attr.ta_Style, fr->fo_Attr.ta_Flags);
            font_shown(i);
        } else
            DisplayBeep(NULL);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    live();
    return 0;
}
HOOKDEF(ff_hook, ff_func);

HOOK(def_func)
{
    int i = (int)args[0];
    (void)h; (void)o;
    value_set(font_b[i][0], (char *)def_name[i]);
    value_set(font_b[i][1], (char *)def_size[i]);
    attr_set(i, 0, def_flags[i]);
    font_shown(i);
    live();
    return 0;
}
HOOKDEF(def_hook, def_func);

static void pat_error(LONG id, const char *def, const char *path)
{
    char fault[100], msg[400];
    if (id == 29) {
        Fault(IoErr(), NULL, (STRPTR)fault, sizeof(fault));
        snprintf(msg, sizeof(msg), TR(29, "Error accessing file\n%s,\n%s"), path, fault);
    } else
        snprintf(msg, sizeof(msg), "%s", TR(id, def));
    MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)TR(22, "OK"), (STRPTR)"%s", (ULONG)msg);
}

/* the pattern requester (0x2874): title 22036, the drawer of bss 4570, the pattern's file part, no icons; the
 * choice is locked, its full name taken, and kept only when its datatype is a picture */
HOOK(pat_func)
{
    struct FileRequester *fr;
    char *cur = NULL;
    (void)h; (void)o; (void)args;
    get(pat_str, MUIA_String_Contents, &cur);
    if (cur && *cur) {                               /* 0x2562: the pattern's drawer */
        STRPTR part = PathPart((STRPTR)cur);
        size_t n = (size_t)(part - (STRPTR)cur);
        if (n >= sizeof(pat_dir)) n = sizeof(pat_dir) - 1;
        memcpy(pat_dir, cur, n);
        pat_dir[n] = 0;
    }
    if (!DataTypesBase) DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 38);
    fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)TR(22036, "Select background pattern"),
        ASLFR_InitialDrawer, (ULONG)pat_dir, ASLFR_InitialFile, (ULONG)(cur ? FilePart((STRPTR)cur) : (STRPTR)""),
        ASLFR_RejectIcons, TRUE, TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE)) {
        char path[300];
        snprintf(pat_dir, sizeof(pat_dir), "%s", (char *)fr->fr_Drawer);
        snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)path, fr->fr_File, sizeof(path));
        if (fr->fr_File[0]) {
            BPTR l = Lock((STRPTR)path, ACCESS_READ);
            struct DataType *dt;
            if (!l || !NameFromLock(l, (STRPTR)path, sizeof(path))) pat_error(29, NULL, path);
            else if (!DataTypesBase || !(dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL)))
                pat_error(22002, "No suitable datatype available", path);
            else {
                if (dt->dtn_Header->dth_GroupID == GID_PICTURE) {
                    if (strlen(path) < 256) set(pat_str, MUIA_String_Contents, (ULONG)path);
                } else
                    pat_error(22003, "The selected file is not a picture", path);
                ReleaseDataType(dt);
            }
            if (l) UnLock(l);
        }
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    live();
    return 0;
}
HOOKDEF(pat_hook, pat_func);

HOOK(clear_func)                                     /* Clear (0x25cc): no pattern, the drawer back to the presets */
{
    (void)h; (void)o; (void)args;
    nnset(pat_str, MUIA_String_Contents, (ULONG)"");
    snprintf(pat_dir, sizeof(pat_dir), "sys:prefs/presets/");
    live();
    return 0;
}
HOOKDEF(clear_hook, clear_func);

HOOK(pen_func)                                       /* the palette: colour 1, 2, 3 = pen 2, 8, 5 */
{
    LONG i = (LONG)args[0];
    (void)h; (void)o;
    if (i >= 0 && i < 3) value_set(pen_b, pen_names[i]);
    live();
    return 0;
}
HOOKDEF(pen_hook, pen_func);

/* the integer gadget 1..8 (0x2360: beep and clamp), "+" up to 8 (0x26c2), "-" down to 1 (0x26f0) */
static int spacing_fix(void)
{
    LONG v = 0, w;
    if (!spc_str) return 1;
    get(spc_str, MUIA_String_Integer, &v);
    w = v < 1 ? 1 : v > 8 ? 8 : v;
    if (w != v) {
        nnset(spc_str, MUIA_String_Integer, w);
        DisplayBeep(NULL);
    }
    return (int)w;
}
HOOK(step_func)
{
    LONG d = (LONG)args[0], v;
    (void)h; (void)o;
    v = spacing_fix() + d;
    if (v >= 1 && v <= 8) nnset(spc_str, MUIA_String_Integer, v);
    live();
    return 0;
}
HOOKDEF(step_hook, step_func);
HOOK(spc_func) { (void)h; (void)o; (void)args; spacing_fix(); live(); return 0; }
HOOKDEF(spc_hook, spc_func);

static Object *notify(Object *o, ULONG attr, ULONG val, struct Hook *hk, LONG arg)
{
    if (o) DoMethod(o, MUIM_Notify, attr, val, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)hk, arg);
    return o;
}

static Object *right_label(const char *t)            /* the TEXT gadgets that label the rows (GTJ_RIGHT) */
{
    return TextObject, MUIA_Text_PreParse, "\33r", MUIA_Text_Contents, t, MUIA_HorizWeight, 0, End;
}

static Object *font_row(int i)
{
    Object *ff = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Text_Contents, "\33c\33bFf", MUIA_Text_SetMax, TRUE, MUIA_CycleChain, 1, End;
    Object *def = SimpleButton(TR(22029, "Default"));
    font_t[i] = TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_Contents, "", End;
    notify(ff, MUIA_Pressed, FALSE, &ff_hook, i);
    notify(def, MUIA_Pressed, FALSE, &def_hook, i);
    set(def, MUIA_HorizWeight, 0);
    return HGroup, MUIA_Group_Spacing, 0, Child, ff, Child, font_t[i], Child, def, End;
}

static Object *cyc(Page *p, int k, const char **labels)
{
    Object *o = CycleObject, MUIA_Cycle_Entries, labels, MUIA_CycleChain, 1, End;
    bind(p, keys[k].name, o, AD_CYCLE, NULL);
    return notify(o, MUIA_Cycle_Active, MUIV_EveryTime, &live_hook, 0);
}

static Object *check(Page *p, int k)
{
    Object *o = CheckMark(FALSE);
    set(o, MUIA_CycleChain, 1);
    bind(p, keys[k].name, o, AD_CHECK, NULL);
    return notify(o, MUIA_Selected, MUIV_EveryTime, &live_hook, 0);
}

static Object *page(Page *p)
{
    Object *bpat, *bclear, *bplus, *bminus;
    pg = p;
    p->wintitle = TR(22000, "ReAction Preferences");
    if (!tr_done) {
        TRL(refresh_lab, refresh_lab_id);
        TRL(place_lab, place_lab_id);
        TRL(style_lab, style_lab_id);
        tr_done = 1;
    }
    snprintf(pat_dir, sizeof(pat_dir), "sys:prefs/presets/");        /* 0x1894 */
    font_b[0][0] = bind(p, keys[K_FBNAME].name, NULL, AD_VALUE, NULL);
    font_b[0][1] = bind(p, keys[K_FBSIZE].name, NULL, AD_VALUE, NULL);
    font_b[1][0] = bind(p, keys[K_LBNAME].name, NULL, AD_VALUE, NULL);
    font_b[1][1] = bind(p, keys[K_LBSIZE].name, NULL, AD_VALUE, NULL);
    pen_b = bind(p, keys[K_PEN].name, NULL, AD_VALUE, NULL);
    pat_str = StringObject, StringFrame, MUIA_String_MaxLen, 256, MUIA_CycleChain, 1, End;     /* GTST_MaxChars 255 */
    bind(p, keys[K_PATTERN].name, pat_str, AD_STRING, NULL);
    notify(pat_str, MUIA_String_Acknowledge, MUIV_EveryTime, &live_hook, 0);
    bpat = notify(PopButton(MUII_PopFile), MUIA_Pressed, FALSE, &pat_hook, 0);
    bclear = notify(SimpleButton(TR(22031, "Clear")), MUIA_Pressed, FALSE, &clear_hook, 0);
    set(bclear, MUIA_HorizWeight, 0);
    pen_strip = pixels_new(PXA_Width, 4, PXA_Height, 1, PXA_Depth, 2, PXA_Preview, 3, PXA_Boxes, 3, TextFrame, TAG_DONE);
    notify(pen_strip, PXA_Pen, MUIV_EveryTime, &pen_hook, MUIV_TriggerValue);
    spc_str = StringObject, StringFrame, MUIA_String_Accept, "0123456789", MUIA_String_MaxLen, 3,   /* GTIN_MaxChars 2 */
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
    bind(p, keys[K_SPACING].name, spc_str, AD_STRING, NULL);
    notify(spc_str, MUIA_String_Acknowledge, MUIV_EveryTime, &spc_hook, 0);
    bplus = notify(SimpleButton(TR(22032, "+")), MUIA_Pressed, FALSE, &step_hook, 1);
    bminus = notify(SimpleButton(TR(22033, "-")), MUIA_Pressed, FALSE, &step_hook, -1);
    set(bplus, MUIA_HorizWeight, 0);
    set(bminus, MUIA_HorizWeight, 0);
    return VGroup,
        Child, VGroup, GroupFrameT(TR(22006, "Window")),
            Child, ColGroup(2),
                Child, right_label(TR(22021, "Refreshing Method:")),
                Child, HGroup, Child, cyc(p, K_REFRESH, refresh_lab), Child, HSpace(0), End,
                Child, right_label(TR(22022, "Fallback Font:")), Child, font_row(0),
                Child, right_label(TR(22023, "Backdrop Pattern:")),
                Child, HGroup, MUIA_Group_Spacing, 0, Child, bpat, Child, pat_str, Child, bclear, End,
                End,
            End,
        Child, HGroup,
            Child, VGroup, GroupFrameT(TR(22009, "Group")),
                Child, ColGroup(2),
                    Child, right_label(TR(22024, "Label Font:")), Child, font_row(1),
                    Child, Label1(TR(22025, "Place:")), Child, cyc(p, K_PLACE, place_lab),
                    Child, right_label(TR(22026, "Color:")), Child, pen_strip ? pen_strip : HSpace(0),
                    Child, HSpace(0),
                    Child, HGroup, Child, check(p, K_LABEL3D), Child, LLabel1(TR(22013, "3D Label")), Child, HSpace(0), End,
                    End,
                Child, VSpace(0),
                End,
            Child, VGroup, GroupFrameT(TR(22014, "Look")),
                Child, ColGroup(2),
                    Child, Label1(TR(22027, "Style:")), Child, cyc(p, K_STYLE, style_lab),
                    Child, Label2(TR(22028, "Spacing:")),
                    Child, HGroup, MUIA_Group_Spacing, 0, Child, spc_str, Child, bplus, Child, bminus, End,
                    Child, HSpace(0),
                    Child, HGroup, Child, HSpace(0), Child, Label1(TR(22020, "3D Scroller")), Child, check(p, K_SCROLL), End,
                    End,
                Child, VSpace(0),
                End,
            End,
        Child, VSpace(0),
        End;
}

/* after every file, Reset, Restore: the font texts and the palette (colour 1 unless the pen is 8 or 5, 0x21ce) */
static void after(Page *p)
{
    ULONG rgb[3 * 3];
    struct Screen *scr = LockPubScreen(NULL);
    LONG v = atol(value_get(pen_b));
    const char *n = value_get(pen_b);
    int i, sel = 0;
    (void)p;
    font_shown(0);
    font_shown(1);
    memset(rgb, 0, sizeof(rgb));
    if (scr) {
        for (i = 0; i < 3; i++) GetRGB32(scr->ViewPort.ColorMap, i + 1, 1, &rgb[3 * i]);   /* GTPA_ColorOffset 1 */
        UnlockPubScreen(NULL, scr);
    }
    set(pen_strip, PXA_Colors, (ULONG)rgb);
    for (i = 0; i < 3; i++)
        if (str_ieq(n, pen_names[i]) || v == pen_values[i]) sel = i;
    nnset(pen_strip, PXA_Pen, sel);
}

/* Save, Use and every ENV: write: the spacing gadget clamped first (0x2814 before each command) */
static int before(Page *p)
{
    (void)p;
    spacing_fix();
    return 1;
}

static void reaction_exit(void)
{
    if (DataTypesBase) { CloseLibrary(DataTypesBase); DataTypesBase = NULL; }
    pg = NULL;
    spc_str = pat_str = pen_strip = font_t[0] = font_t[1] = NULL;
}
#endif

/* a RACT of 0 bytes is error 4 */
AP_CHUNK_MIN(ra323_check, 0, -1)

static const Module mod = {
    .name = "ReAction_OS323", .title = "ReAction", .version = "0.2", .kind = MK_IFF,
    .cat_load = 22004, .cat_save = 22005, .txt_load = "Load Reaction Preferences", .txt_save = "Save Reaction Preferences",
    .file = "Reaction.prefs", .editor = "SYS:Prefs/ReAction",
    .mflags = MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER, .check_chunk = ra323_check,       /* SetProtection on every file (0x3d3c); PRHD unchecked (0x3c5a) */
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .categories = AP_CATEGORY_OS323,             /* an editor of AmigaOS 3.2.3: that category only */
    .page = PAGE(page), .wintitle = "ReAction Preferences", .after = AFTER(after), .before_write = BEFORE(before),
    .exit = EXIT(reaction_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 ReAction 47.17",
           "Look of ReAction gadgets on AmigaOS 3.2.3: refreshing, fonts, backdrop pattern, label place and colour, style and spacing (Reaction.prefs).",
           "AmigaOS 3.2.3")
AP_MODULE(mod, ReAction_OS323, "0.2 (25.11.2026)")
