/* reaction_os3x9.h - the ReAction page and reaction.prefs keys, shared by ReAction_OS39 (AmigaOS 3.9 Reaction 45.1)
 * and ReAction_OS35 (AmigaOS 3.5 Reaction 44.10). Format: <prefs/reaction.h>: one RACT chunk, struct
 * ReactionPrefs (546 bytes); the TextAttr name pointers in it are left as they are, only the sizes and the
 * name arrays count. 44.10 is the same editor as 45.1 (same GUI resource, file code, defaults, gadget code)
 * but without the Test button: define REACTION_OS35 before including this for 44.10.
 * Specs: docs/reaction-os35-spec-2026-11-24.md (44.10), docs/reaction-os39-spec-2026-11-24.md (45.1).
 */
#ifndef REACTION_OS3X9_H
#define REACTION_OS3X9_H

static const PChunkSel ch[] = { { PF_ID('R','A','C','T'), 546, 0, 0, 0 } };

static const char *const style_names[] = { "GadTools", "Thin", "Thick", "XEN", "ThinXEN", NULL };
static const char *const glyph_names[] = { "GadTools", "Flat", "3D", NULL };
/* the pens ReAction 45.1's palette offers, in this order (data 0x4da), the ones of distinct screen pens */
static const char *const pen_names[] = { "Text", "HighlightText", "FillText", "Shine", "Shadow", "Fill", NULL };
static const s32 pen_values[] = { 2, 8, 6, 3, 4, 5 };        /* DrawInfo pens, as the editor writes them */
static const char *const place_names[] = { "Left", "Center", "Right", NULL };
static const s32 place_values[] = { 1, 0, 2 };               /* bevel justification: top centre is 0 */
static const char *const refresh_names[] = { "Simple", "Smart", NULL };
static const s32 refresh_values[] = { 1, 0 };                /* rp_SimpleRefresh */

static const Key keys[] = {
    { .name = "Style", .label = "Style", .type = KT_ENUM, .off = 0, .size = 2, .names = style_names, .min = NOR },
    { .name = "Glyphs", .label = "Glyphs (unused)", .type = KT_ENUM, .off = 2, .size = 2, .names = glyph_names, .min = NOR },
    { .name = "Spacing", .label = "Spacing", .type = KT_INT, .off = 4, .size = 2, .min = 0, .max = 8 },   /* its integer gadget */
    { .name = "Scroller3D", .label = "3D Scroller", .type = KT_BOOL, .off = 6, .size = 2, .min = NOR },
    { .name = "LabelColor", .label = "Label color", .type = KT_ENUM, .off = 8, .size = 2, .names = pen_names,
      .values = pen_values, .min = NOR },
    { .name = "LabelPlace", .label = "Label place", .type = KT_ENUM, .off = 10, .size = 2, .names = place_names,
      .values = place_values, .min = NOR },
    { .name = "Label3D", .label = "3D Label", .type = KT_BOOL, .off = 12, .size = 2, .min = NOR },
    { .name = "Refresh", .label = "Refreshing method", .type = KT_ENUM, .off = 14, .size = 2, .names = refresh_names,
      .values = refresh_values, .min = NOR },
    { .name = "Look3D", .label = "3D look", .type = KT_BOOL, .off = 16, .size = 2, .min = NOR },
    { .name = "FallbackFont", .label = "Fallback font", .type = KT_STR, .off = 34, .size = 128, .min = NOR,
      .help = "empty = the screen's font" },
    { .name = "FallbackSize", .label = "Fallback font size", .type = KT_INT, .off = 22, .size = 2, .min = 0, .max = 999 },
    { .name = "LabelFont", .label = "Label font", .type = KT_STR, .off = 162, .size = 128, .min = NOR,
      .help = "empty = the screen's font" },
    { .name = "LabelSize", .label = "Label font size", .type = KT_INT, .off = 30, .size = 2, .min = 0, .max = 999 },
    { .name = "Pattern", .label = "Backdrop pattern", .type = KT_STR, .off = 290, .size = 256, .min = NOR },
};
enum { K_STYLE, K_GLYPH, K_SPACING, K_SCROLL, K_PEN, K_PLACE, K_LABEL3D, K_REFRESH, K_LOOK, K_FBNAME, K_FBSIZE,
       K_LBNAME, K_LBSIZE, K_PATTERN };

/* ReAction 45.1's defaults (its data 0x2b8): GadTools look, spacing 1, 3D scrollers, labels in the
 * text pen, centred, smart refresh, font sizes 8, no names */
static void init(PFile *pf)
{
    u32 n;
    u8 *d = pf_need(pf, &ch[0], &n);
    if (!d) return;
    d[1] = 0;
    d[5] = 1;
    d[7] = 1;
    d[9] = 2;
    d[23] = 8;                                        /* FallbackAttr.ta_YSize */
    d[31] = 8;                                        /* LabelAttr.ta_YSize */
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
static int tr_done;

static const char * refresh_lab[] = { "Simple", "Smart", NULL };
static const LONG refresh_lab_id[] = { 22004, 22005, 0 };
static const char * place_lab[] = { "Left", "Center", "Right", NULL };
static const LONG place_lab_id[] = { 22007, 22008, 22009, 0 };
static const char * style_lab[] = { "GadTools", "Thin", "Thick", "XEN", "Thin XEN", NULL };
static const LONG style_lab_id[] = { 22012, 22013, 22014, 22015, 22016, 0 };

static Bind *font_b[2][2], *pen_b;        /* [fallback, label][name, size] */
static Object *font_t[2], *pen_strip, *pat_str;
#ifndef REACTION_OS35
static Page *pg;                         /* 44.10 has no Test button */
#endif
static char font_txt[2][160];
static UBYTE style_of[2], flags_of[2];
static int style_set[2];
static int npens, pen_of[6];             /* the palette's entries: indexes into pen_values */

static void font_shown(int i)
{
    const char *n = value_get(font_b[i][0]);
    if (*n) snprintf(font_txt[i], sizeof(font_txt[i]), "%s/%s", n, value_get(font_b[i][1]));
    else font_txt[i][0] = 0;
    set(font_t[i], MUIA_Text_Contents, (ULONG)font_txt[i]);
}

HOOK(ff_func)                            /* Ff: a font requester */
{
    int i = (int)args[0];
    struct FontRequester *fr;
    (void)h; (void)o;
    fr = MUI_AllocAslRequestTags(ASL_FontRequest,           /* getfont.gadget's: no title of its own */
        ASLFO_InitialName, (ULONG)value_get(font_b[i][0]), ASLFO_InitialSize, atol(value_get(font_b[i][1])), TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFO_Window, (ULONG)_window(win), TAG_DONE)) {
        char t[16];
        value_set(font_b[i][0], (char *)fr->fo_Attr.ta_Name);
        snprintf(t, sizeof(t), "%u", (unsigned)fr->fo_Attr.ta_YSize);
        value_set(font_b[i][1], t);
        style_of[i] = fr->fo_Attr.ta_Style;           /* the whole TextAttr, as the editor copies it */
        flags_of[i] = fr->fo_Attr.ta_Flags;
        style_set[i] = 1;
        font_shown(i);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(ff_hook, ff_func);

HOOK(def_func)                           /* Default: no font of its own, the screen's */
{
    int i = (int)args[0];
    (void)h; (void)o;
    value_set(font_b[i][0], "");
    font_shown(i);
    return 0;
}
HOOKDEF(def_hook, def_func);

HOOK(pat_func)                           /* the button left of the pattern: a file requester */
{
    struct FileRequester *fr;
    char *cur = NULL, dir[256], *part;
    (void)h; (void)o; (void)args;
    get(pat_str, MUIA_String_Contents, &cur);
    snprintf(dir, sizeof(dir), "%s", cur ? cur : "");
    part = (char *)PathPart((STRPTR)dir);
    if (part) *part = 0;
    fr = MUI_AllocAslRequestTags(ASL_FileRequest,           /* getfile.gadget's: no title of its own */
        ASLFR_InitialDrawer, (ULONG)dir, ASLFR_InitialFile, (ULONG)(cur ? FilePart((STRPTR)cur) : (STRPTR)""), TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE) && fr->fr_File[0]) {
        char path[300];
        snprintf(path, sizeof(path), "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)path, fr->fr_File, sizeof(path));
        set(pat_str, MUIA_String_Contents, (ULONG)path);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(pat_hook, pat_func);

HOOK(pen_func)                           /* the label colour strip */
{
    LONG i = (LONG)args[0];
    (void)h; (void)o;
    if (i >= 0 && i < npens) value_set(pen_b, pen_names[pen_of[i]]);
    return 0;
}
HOOKDEF(pen_hook, pen_func);

#ifndef REACTION_OS35
HOOK(test_func)
{
    (void)h; (void)o; (void)args;
    page_test(pg);
    return 0;
}
HOOKDEF(test_hook, test_func);
#endif

static Object *ff_button(int i)
{
    Object *ff = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Text_Contents, "\33c\33bFf", MUIA_Text_SetMax, TRUE, MUIA_CycleChain, 1, End;
    if (ff) DoMethod(ff, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ff_hook, i);
    return ff;
}

static Object *font_row(int i)
{
    Object *def = SimpleButton(TR(22026, "Default"));
    font_t[i] = TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_Contents, "", End;
    if (def) DoMethod(def, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&def_hook, i);
    set(def, MUIA_HorizWeight, 0);
    return HGroup, MUIA_Group_Spacing, 2, Child, ff_button(i), Child, font_t[i], Child, def, End;
}

static Object *cyc(Page *p, int k, const char *const *labels)
{
    Object *o = CycleObject, MUIA_Cycle_Entries, labels, MUIA_CycleChain, 1, End;
    bind(p, keys[k].name, o, AD_CYCLE, NULL);
    return o;
}

static Object *page(Page *p)
{
    p->wintitle = TR(22000, "Reaction Preferences");
    if (!tr_done) {             /* the lists in the catalog's language, once */
        TRL(refresh_lab, refresh_lab_id);
        TRL(place_lab, place_lab_id);
        TRL(style_lab, style_lab_id);
        tr_done = 1;
    }
    Object *bpat, *spacing, *cols;
#ifndef REACTION_OS35
    Object *btest;
#endif
    int i;
#ifndef REACTION_OS35
    pg = p;
#endif
    font_b[0][0] = bind(p, keys[K_FBNAME].name, NULL, AD_VALUE, NULL);
    font_b[0][1] = bind(p, keys[K_FBSIZE].name, NULL, AD_VALUE, NULL);
    font_b[1][0] = bind(p, keys[K_LBNAME].name, NULL, AD_VALUE, NULL);
    font_b[1][1] = bind(p, keys[K_LBSIZE].name, NULL, AD_VALUE, NULL);
    pen_b = bind(p, keys[K_PEN].name, NULL, AD_VALUE, NULL);
    pat_str = StringObject, StringFrame, MUIA_String_MaxLen, 256, MUIA_CycleChain, 1, End;
    bind(p, keys[K_PATTERN].name, pat_str, AD_STRING, NULL);
    bpat = PopButton(MUII_PopFile);
    DoMethod(bpat, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&pat_hook);
    {   /* the palette: the six pens in order, a pen whose screen pen is already there left out (0x250e) */
        struct Screen *scr = LockPubScreen(NULL);
        struct DrawInfo *dri = scr ? GetScreenDrawInfo(scr) : NULL;
        int k, j;
        npens = 0;
        for (k = 0; k < 6; k++) {
            int dup = 0;
            for (j = 0; j < npens && dri; j++)
                if (dri->dri_Pens[pen_values[pen_of[j]]] == dri->dri_Pens[pen_values[k]]) dup = 1;
            if (!dup) pen_of[npens++] = k;
            if (!dri) break;
        }
        if (dri) FreeScreenDrawInfo(scr, dri);
        if (scr) UnlockPubScreen(NULL, scr);
    }
    pen_strip = pixels_new(PXA_Width, npens + 1, PXA_Height, 1, PXA_Depth, 3, PXA_Preview, 3, PXA_Boxes, npens,
                           TextFrame, TAG_DONE);
    if (pen_strip)
        DoMethod(pen_strip, MUIM_Notify, PXA_Pen, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&pen_hook, MUIV_TriggerValue);
    spacing = StringObject, StringFrame, MUIA_String_Accept, "0123456789", MUIA_String_MaxLen, 4,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
    bind(p, keys[K_SPACING].name, spacing, AD_STRING, NULL);
#ifndef REACTION_OS35
    btest = SimpleButton(TR(22027, "Test"));
    set(btest, MUIA_HorizWeight, 0);
    DoMethod(btest, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&test_hook);
#endif
    cols = ColGroup(2),
        Child, Label1(TR(22024, "Style:")), Child, cyc(p, K_STYLE, style_lab),
        Child, Label2(TR(22025, "Spacing:")), Child, stepper(spacing),
        Child, HSpace(0), Child, check_row(p, keys[K_SCROLL].name, TR(22017, "3D Scroller")),
        End;
    (void)i;
    return VGroup,
        Child, VGroup, GroupFrameT(TR(22003, "Window")),
            Child, ColGroup(2),
                Child, Label1(TR(22018, "Refreshing Method:")),
                Child, HGroup, Child, cyc(p, K_REFRESH, refresh_lab), Child, HSpace(0), End,
                Child, Label1(TR(22019, "Fallback Font:")), Child, font_row(0),
                Child, Label2(TR(22020, "Backdrop Pattern:")),
                Child, HGroup, MUIA_Group_Spacing, 0, Child, bpat, Child, pat_str, End,
                End,
            End,
        Child, HGroup,
            Child, VGroup, GroupFrameT(TR(22006, "Group")),
                Child, ColGroup(2),
                    Child, Label1(TR(22021, "Label Font:")), Child, font_row(1),
                    Child, Label1(TR(22022, "Place:")),
                    Child, HGroup, Child, cyc(p, K_PLACE, place_lab),
                                   Child, check_row(p, keys[K_LABEL3D].name, TR(22010, "3D Label")), End,
                    Child, Label1(TR(22023, "Color:")), Child, pen_strip ? pen_strip : HSpace(0),
                    End,
                End,
            Child, VGroup, GroupFrameT(TR(22011, "Look")), Child, cols, Child, VSpace(0), End,
            End,
#ifndef REACTION_OS35
        Child, HGroup, Child, HSpace(0), Child, btest, Child, HSpace(0), End,   /* a row of its own, centred */
#endif
        Child, VSpace(0),
        End;
}

/* the binds hold the file's values: fonts and the label colour */
static void after(Page *p)
{
    ULONG rgb[6 * 3];
    struct Screen *scr = LockPubScreen(NULL);
    const char *v = value_get(pen_b);
    int i, sel = 0;
    (void)p;
    font_shown(0);
    font_shown(1);
    memset(rgb, 0, sizeof(rgb));
    if (scr) {
        struct DrawInfo *dri = GetScreenDrawInfo(scr);
        if (dri) {
            for (i = 0; i < npens; i++)
                GetRGB32(scr->ViewPort.ColorMap, dri->dri_Pens[pen_values[pen_of[i]]], 1, &rgb[3 * i]);
            FreeScreenDrawInfo(scr, dri);
        }
        UnlockPubScreen(NULL, scr);
    }
    set(pen_strip, PXA_Colors, (ULONG)rgb);
    for (i = 0; i < npens; i++)
        if (str_ieq(v, pen_names[pen_of[i]])) sel = i;      /* another pen: the first entry (0x1c84) */
    nnset(pen_strip, PXA_Pen, sel);
}

/* Save/Use: the style and flags of a font chosen */
static int before(Page *p)
{
    u8 *d = pf_find(&p->st.pf, &ch[0], NULL);
    int i;
    for (i = 0; d && i < 2; i++)
        if (style_set[i]) { d[24 + 8 * i] = style_of[i]; d[25 + 8 * i] = flags_of[i]; }
    return 1;
}

#endif

#endif /* REACTION_OS3X9_H */
