/* font_os39.h - the Font editor of AmigaOS 3.9 (Prefs/Font 44.26 (21.12.99)), shared by Font_OS39 and Font_OS35.
 * AmigaOS 3.5's Prefs/Font 44.21 (30.9.99) is not byte-identical but has the same code for everything this page
 * does: the same data hunk (defaults, ReAction resource, getfont tags), the same catalog strings and numbers, the
 * same reader, writer, font requester and pen mapping (docs/font-os35-spec-2026-11-24.md lists the only code
 * differences: the preview's backdrop patterns, the AppIcon position, two NULL checks). Moved here unchanged from
 * Font_OS39.c; each module gives only its descriptor (name, category, info).
 * FONT_44_26 (defined by Font_OS39.c): the fixes of the 3.9 audit (docs/font-os39-spec-2026-11-24.md): the
 * requester's pens as 0x4782-0x47c6 decode them, the preview's raw pens (0x3a7e-0x3ac8), the chosen font's style and
 * flags put into the settings at once (0x488c). 44.21 has the same code there; Font_OS35 does not define it yet. */

/* Font 44.26's icon pens: a stored pen v goes to the requester as v mod 8 when that is 0-3, else as N - (8 - v mod 8),
 * N = 1 << screen depth (0x4782-0x47c6); a chosen pen above 3 is stored as pen + 256 - N (0x48ee-0x4904) */
static inline int f39_pen_decode(int v, int n) { int r = v & 7; return r > 3 ? n - (8 - r) : r; }
static inline int f39_pen_encode(int pen, int n) { return (unsigned)pen > 3 ? pen + 256 - n : pen; }

#ifndef F39_PURE_ONLY

/* ---- Font (font.prefs, three FONT chunks told apart by fp_Type) --------- */

static const char *const drawmode_names[] = { "Text", "Field", NULL };   /* JAM1, JAM2 */

static const PChunkSel font_ch[] = {
    { PF_ID('F','O','N','T'), 156, 14, 2, 0 },    /* FP_WBFONT */
    { PF_ID('F','O','N','T'), 156, 14, 2, 1 },    /* FP_SYSFONT */
    { PF_ID('F','O','N','T'), 156, 14, 2, 2 },    /* FP_SCREENFONT */
};
#define FONTKEYS(prefix, lab, c) \
    { .name = prefix "Font", .label = lab " font", .type = KT_STR, .chunk = c, .off = 28, .size = 128, .min = NOR, \
      .help = "File name, e.g. topaz.font" }, \
    { .name = prefix "FontSize", .label = lab " font size", .type = KT_INT, .chunk = c, .off = 24, .size = 2, .min = 4, .max = 124 }   /* Font 44.26's GETFONT_Min/MaxHeight */
static const Key font_keys[] = {
    FONTKEYS("Icon", "Icon text", 0),
    { .name = "IconTextPen", .label = "Icon text pen", .type = KT_INT, .chunk = 0, .off = 16, .size = 1, .min = 0, .max = 255 },
    { .name = "IconFieldPen", .label = "Icon field pen", .type = KT_INT, .chunk = 0, .off = 17, .size = 1, .min = 0, .max = 255 },
    { .name = "IconTextMode", .label = "Icon text mode", .type = KT_ENUM, .chunk = 0, .off = 18, .size = 1,
      .names = drawmode_names, .min = NOR },
    FONTKEYS("System", "System default", 1),
    FONTKEYS("Screen", "Screen text", 2),
};

/* Font 44.26's defaults (its data 0x2b8/0x354/0x3f0): topaz.font 8, pens 1/0, JAM1 for all three */
static void font_init(PFile *pf)
{
    int i;
    for (i = 0; i < 3; i++) {
        u8 *d = pf_need(pf, &font_ch[i], NULL);
        if (!d) continue;
        d[16] = 1; d[17] = 0; d[18] = 0;
        d[24] = 0; d[25] = 8;
        memcpy(d + 28, "topaz.font", 11);
    }
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
static int tr_done;

/* ---- Font --------------------------------------------------------------- */

/* "Ff" opens a font requester, as in the 3.9 editor; the icon font's also
 * chooses the text and field pens and the draw mode */
static Object *ff_str[3], *ff_txt[3];
static Bind *pen_b[3];                    /* IconTextPen, IconFieldPen, IconTextMode */
static const char * ff_title[] = { "Workbench Icon Font", "System Default Font", "Screen Font" };
static const LONG ff_title_id[] = { 1003, 1004, 1005, 0 };
static void pens_shown(void);
#ifdef FONT_44_26
static Page *font_pg;                     /* the requester's ta_Style and ta_Flags go into its settings at once (0x488c) */
#else
static UBYTE style_of[3], flags_of[3];    /* the requester's ta_Style and ta_Flags, kept as Font 44.26 keeps them */
static int style_set[3];
#endif

/* the icon font pens as Font 44.26 offers them: 0-3 and the last four of the screen (N = 1 << depth),
 * stored as 252-255 */
static int scr_colors(void)
{
    struct Screen *scr = NULL;
    get(win, MUIA_Window_Screen, &scr);
    return scr ? 1 << scr->RastPort.BitMap->Depth : 256;
}
#ifdef FONT_44_26
static LONG pen_decode(LONG v) { return f39_pen_decode((int)v, scr_colors()); }
#define PREVIEW_PEN(v) (v)                /* the preview sets the stored pens as they are (0x3a7e-0x3ac8) */
#else
static LONG pen_decode(LONG v) { int n = scr_colors(); return v < 4 ? v : n - (8 - (v & 7)); }
#define PREVIEW_PEN(v) pen_decode(v)
#endif
static LONG pen_encode(LONG pen) { int n = scr_colors(); return pen < 4 ? pen : pen + 256 - n; }

HOOK(ff_func)
{
    int i = (int)args[0];
    char *cur = NULL, name[140], *slash;
    struct FontRequester *fr;
    LONG size = 8, fp = 1, bp = 0, mode = 0;
    (void)h; (void)o;
    get(ff_str[i], MUIA_String_Contents, &cur);
    snprintf(name, sizeof(name), "%s", cur ? cur : "");
    if ((slash = strrchr(name, '/')) != NULL) { size = atol(slash + 1); *slash = 0; }
    if (i == 0) {
        fp = pen_decode(atol(value_get(pen_b[0])));
        bp = pen_decode(atol(value_get(pen_b[1])));
        mode = !strcmp(value_get(pen_b[2]), "Field") ? 1 : 0;
    }
    {
        static UBYTE pens[8];
        static STRPTR modes[4];
        int n = scr_colors(), k;
        for (k = 0; k < 8; k++) pens[k] = (UBYTE)(k < 4 ? k : n - 8 + k);
        modes[0] = (STRPTR)TR(1009, "Mode:");
        modes[1] = (STRPTR)TR(1010, "Text");
        modes[2] = (STRPTR)TR(1011, "Text+Field");
        modes[3] = NULL;
    static const char *const sel_title[3] = { "Select Workbench Icon Font", "Select System Default Font",
                                              "Select Screen Font" };
    fr = MUI_AllocAslRequestTags(ASL_FontRequest, ASLFO_TitleText, (ULONG)TR(1006 + i, sel_title[i]),
        ASLFO_InitialName, (ULONG)name, ASLFO_InitialSize, size,
        i == 1 ? ASLFO_FixedWidthOnly : TAG_IGNORE, TRUE,
        i == 0 ? ASLFO_DoFrontPen : TAG_IGNORE, TRUE, i == 0 ? ASLFO_DoBackPen : TAG_IGNORE, TRUE,
        i == 0 ? ASLFO_DoDrawMode : TAG_IGNORE, TRUE,
        i == 0 ? ASLFO_InitialFrontPen : TAG_IGNORE, fp, i == 0 ? ASLFO_InitialBackPen : TAG_IGNORE, bp,
        i == 0 ? ASLFO_InitialDrawMode : TAG_IGNORE, mode,
        i == 0 ? ASLFO_FrontPens : TAG_IGNORE, (ULONG)pens, i == 0 ? ASLFO_BackPens : TAG_IGNORE, (ULONG)pens,
        i == 0 ? ASLFO_MaxFrontPen : TAG_IGNORE, 8, i == 0 ? ASLFO_MaxBackPen : TAG_IGNORE, 8,
        i == 0 ? ASLFO_ModeList : TAG_IGNORE, (ULONG)modes,
        ASLFO_MinHeight, 4, ASLFO_MaxHeight, 124, TAG_DONE);
    }
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFO_Window, (ULONG)_window(win), TAG_DONE)) {
        char t[160];
        snprintf(t, sizeof(t), "%s/%u", (char *)fr->fo_Attr.ta_Name, (unsigned)fr->fo_Attr.ta_YSize);
        set(ff_str[i], MUIA_String_Contents, (ULONG)t);
#ifdef FONT_44_26
        {                                             /* the whole TextAttr is taken (0x488c) */
            u8 *d = font_pg ? pf_find(&font_pg->st.pf, &font_ch[i], NULL) : NULL;
            if (d) { d[26] = fr->fo_Attr.ta_Style; d[27] = fr->fo_Attr.ta_Flags; }
        }
#else
        style_of[i] = fr->fo_Attr.ta_Style;           /* the whole TextAttr is taken */
        flags_of[i] = fr->fo_Attr.ta_Flags;
        style_set[i] = 1;
#endif
        if (i == 0) {
            snprintf(t, sizeof(t), "%ld", (long)pen_encode(fr->fo_FrontPen));
            value_set(pen_b[0], t);
            snprintf(t, sizeof(t), "%ld", (long)pen_encode(fr->fo_BackPen));
            value_set(pen_b[1], t);
            value_set(pen_b[2], fr->fo_DrawMode == 1 ? "Field" : "Text");
            pens_shown();
        }
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(ff_hook, ff_func);

static Object *font_pop(Page *p, const char *key, int i)
{
    Object *ff = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Text_Contents, "\33c\33bFf", MUIA_Text_SetMax, TRUE, MUIA_CycleChain, 1, End;
    /* the editor's getfont gadget: a read-only "name/size" display, only the button opens the requester
     * (measured on the V4 23.11); the value lives in a hidden string the host reads and sets */
    ff_str[i] = StringObject, StringFrame, MUIA_ShowMe, FALSE, End;
    ff_txt[i] = TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_Contents, "", End;
    bind(p, key, ff_str[i], AD_FONT, NULL);
    if (ff) DoMethod(ff, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ff_hook, i);
    if (ff_str[i] && ff_txt[i])
        DoMethod(ff_str[i], MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, (ULONG)ff_txt[i], 3, MUIM_Set,
                 MUIA_Text_Contents, MUIV_TriggerValue);
    return HGroup, MUIA_Group_Spacing, 2, Child, ff, Child, ff_txt[i], Child, ff_str[i], End;
}

static Object *font_preview;

static Object *page_font(Page *p)
{
    p->wintitle = TR(1000, "Font Preferences");
#ifdef FONT_44_26
    font_pg = p;
#endif
    if (!tr_done) {             /* the lists in the catalog's language, once */
        TRL(ff_title, ff_title_id);
        tr_done = 1;
    }
    Object *f1, *f2, *f3, *g;
    char tp[8], fp[8], md[8];
    LONG pens;
    const Key *k;
    f1 = font_pop(p, "IconFont", 0);
    f2 = font_pop(p, "SystemFont", 1);
    f3 = font_pop(p, "ScreenFont", 2);
    pen_b[0] = bind(p, "IconTextPen", NULL, AD_VALUE, NULL);
    pen_b[1] = bind(p, "IconFieldPen", NULL, AD_VALUE, NULL);
    pen_b[2] = bind(p, "IconTextMode", NULL, AD_VALUE, NULL);
    tp[0] = fp[0] = md[0] = 0;
    if ((k = key_find(p->m, "IconTextPen"))) key_get(&p->st, k, tp, sizeof(tp));
    if ((k = key_find(p->m, "IconFieldPen"))) key_get(&p->st, k, fp, sizeof(fp));
    if ((k = key_find(p->m, "IconTextMode"))) key_get(&p->st, k, md, sizeof(md));
    pens = (PREVIEW_PEN(atol(tp)) << 16) | (PREVIEW_PEN(atol(fp)) << 8) | (!strcmp(md, "Field") ? 1 : 0);
    font_preview = art_new(ART_PREVIEW, TextFrame, ARTA_IconPens, pens, TAG_DONE);
    g = VGroup,
        Child, font_preview,
        Child, ColGroup(2),
            Child, Label2(TR(1003, "Workbench Icon Font")), Child, f1,
            Child, Label2(TR(1004, "System Default Font")), Child, f2,
            Child, Label2(TR(1005, "Screen Font")), Child, f3,
            End,
        End;
    return g;
}

/* the preview's icon text takes the chosen pens and mode */
static void pens_shown(void)
{
    LONG pens = (PREVIEW_PEN(atol(value_get(pen_b[0]))) << 16) | (PREVIEW_PEN(atol(value_get(pen_b[1]))) << 8) |
                (!strcmp(value_get(pen_b[2]), "Field") ? 1 : 0);
    if (font_preview) set(font_preview, ARTA_IconPens, pens);
}

/* the preview follows the three font strings (after page_show filled them) */
static void font_follow(Page *p)
{
    int i;
    static const ULONG tags[] = { ARTA_FontIcon, ARTA_FontSystem, ARTA_FontScreen };
    static const char *const keys[] = { "IconFont", "SystemFont", "ScreenFont" };
    for (i = 0; i < 3; i++) if (ff_str[i] && ff_txt[i]) {     /* the host sets the hidden string quietly */
        char *s = NULL;
        get(ff_str[i], MUIA_String_Contents, &s);
        set(ff_txt[i], MUIA_Text_Contents, (ULONG)(s ? s : ""));
    }
    if (!font_preview) return;
    for (i = 0; i < p->nb; i++) {
        int k;
        for (k = 0; k < 3; k++)
            if (!strcmp(p->b[i].k->name, keys[k])) {
                char *s = NULL;
                get(p->b[i].o, MUIA_String_Contents, &s);
                set(font_preview, tags[k], (ULONG)s);
                DoMethod(p->b[i].o, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, (ULONG)font_preview, 3,
                         MUIM_Set, tags[k], MUIV_TriggerValue);
            }
    }
}

#ifndef FONT_44_26
/* Save/Use: the style and flags of a font chosen with the requester */
static int font_before(Page *p)
{
    int i;
    for (i = 0; i < 3; i++) {
        u8 *d;
        if (!style_set[i] || !(d = pf_find(&p->st.pf, &font_ch[i], NULL))) continue;
        d[26] = style_of[i];
        d[27] = flags_of[i];
    }
    return 1;
}

#endif /* !FONT_44_26 */

#endif /* !AP_NO_GUI */
#endif /* !F39_PURE_ONLY */
