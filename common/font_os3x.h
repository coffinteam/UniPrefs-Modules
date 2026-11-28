/* font_os3x.h - the shared code of Font_OS31 and Font_OS30: font.prefs as AmigaOS 3.1 Prefs/Font 40.2 and
 * AmigaOS 3.0 Prefs/Font 39.2 edit it. Two load files, the same code except the font requester (0x19d6 in both):
 * 40.2 maps the icon text pens to the screen's last four colours and gives the requester a pen list, 39.2 passes
 * the pens as they are. Define F3X_OS 31 or 30 before including this file. AmigaOS 3.1.4 Prefs/Font 45.1
 * (F3X_OS 314, Font_OS314) is a rebuild of 40.2 with the same logic (docs/font-os314-spec-2026-11-24.md); it asks
 * for "Font.prefs" (the same file on AmigaDOS; F3X_FILE can give a module that name). AmigaOS 3.2.3 Prefs/Font 47.13
 * (F3X_OS 323, Font_OS323) keeps that logic with three changes (docs/font-os323-spec-2026-11-24.md): byte 19 of
 * FontPrefs is fp_SpecialDrawMode (the icon text's Normal/Outline/Shadow, ASLFO_InitialSpecMode/DoSpecialMode), the
 * requester has asl's own mode list (Text, Text+Field, Complement) and no initial height, and a text line keeps
 * name + format within 47 characters (VSNPrintf into 48 bytes) where 40.2 keeps 45.
 * Offsets "0x..." are in the code hunk (hunk 0) of 40.2 unless said otherwise, "data 0x..." in its data hunk;
 * the 39.2 code is the same up to 0x19d6. docs/font-os31-os30-spec-2026-11-24.md has the whole analysis.
 *
 * Original bugs not copied (spec section 8): 1 a FONT chunk with fp_Type above 2 is copied through an
 * uninitialised pointer (0x1278; here: ignored, not written back); 2 40.2's pen list leaves entries 4-7
 * uninitialised on a screen of 4 colours or fewer (0x19ec-0x1a4a; here: 4 pens offered); 3 the font name is
 * copied with no length limit (0x1c48 into the 128-byte fp_Name, 0x16fa from it; here: a name of 128 characters
 * or more is refused with a beep, the shown name is cut); 4 40.2 rewrites the system and screen fonts' pens
 * through its screen mapping on every choice of those fonts (0x1c6a-0x1cc4; here: they stay as read);
 * 5 Use and the ENV half of Save close the window before writing (0x9ce; here: the page stays on an error);
 * 6 a load that fails part way keeps the chunks read before the error (here: a refused file changes nothing).
 *
 * The pure part (defaults, pens, the text lines) is outside AP_NO_GUI for the host tests (tests/test_core.c);
 * with F3X_PURE_ONLY defined only that part is compiled.
 */
#ifndef FONT_OS3X_H
#define FONT_OS3X_H

#define F3X_NAMELEN 128                  /* fp_Name[128] (FontPrefs, 156 bytes) */
#define F3X_LINE 45                      /* 0x1776/0x17d2: the text lines are 45 characters */
#define F3X_MINSIZE 4                    /* ASLFO_MinHeight 4 and the check at 0x1c1a */
#define F3X_MAXSIZE 124                  /* ASLFO_MaxHeight 124 and the check at 0x1c22 */

/* struct FontPrefs (156 bytes): fp_Reserved[3] 0, fp_Reserved2 12, fp_Type 14, fp_FrontPen 16, fp_BackPen 17,
 * fp_DrawMode 18, pad 19, fp_TextAttr 20 (ta_Name 20, ta_YSize 24, ta_Style 26, ta_Flags 27), fp_Name 28 */

/* the defaults (0x10ec), into the 156 bytes of one FONT chunk of type t: the state is MEMF_CLEAR (0x98), then
 * FrontPen 1, BackPen 0, DrawMode 1 (JAM2), YSize 8, Style 0, Flags 1 (FPF_ROMFONT), "topaz.font" (0x116a) */
static inline void f3x_default_chunk(unsigned char *d, int t)
{
    memset(d, 0, 156);
    d[15] = (unsigned char)t;
    d[16] = 1; d[17] = 0; d[18] = 1;
    d[24] = 0; d[25] = 8;
    d[26] = 0; d[27] = 1;
    memcpy(d + 28, "topaz.font", 11);
}

/* 40.2's pen mapping (0x1a66-0x1ac0, 0x1c8c-0x1cc4), n = 1 << the screen's depth (DrawInfo dri_Depth):
 * a stored pen modulo 8 of 0-3 is that pen, 4-7 the screen's colour n - (8 - it); a chosen pen above 3 is
 * stored as pen - n + 256 (the last four colours as 252-255) */
static inline int f3x_pen_decode(int v, int n)
{
    int r = (v & 255) % 8;
    return (r > 3 ? n - (8 - r) : r) & 255;      /* a UBYTE in the requester's tags (0x1a90) */
}
static inline int f3x_pen_encode(int pen, int n)
{
    pen &= 255;
    return pen > 3 ? (pen - n + 256) & 255 : pen;
}

/* 40.2's pen list for the requester (0x19ec-0x1a4a): 0-3, then n-4 .. n-1 when the screen has more than 4
 * colours; returns how many pens to offer (bug 2: the original leaves 4-7 unset and still offers 8) */
static inline int f3x_pens(unsigned char pens[8], int n)
{
    int k;
    for (k = 0; k < 4; k++) pens[k] = (unsigned char)k;
    if (n <= 4) return 4;
    for (k = 4; k < 8; k++) pens[k] = (unsigned char)(n - (8 - k));
    return 8;
}

/* a catalog text is used as the line's format only when it is "...%s...%lu..." (the editor's RawDoFmt with the
 * name and the size, 0x17a6); anything else (another system's catalog text for the same number) falls back
 * to the built-in English */
static inline int f3x_fmt_ok(const char *f)
{
    const char *s = strstr(f, "%s"), *p;
    int n = 0;
    if (!s || !strstr(s + 2, "%lu")) return 0;
    for (p = f; *p; p++)
        if (*p == '%') {
            if (p[1] == '%') { p++; continue; }
            n++;
        }
    return n == 2;
}

/* one line of the "Selected Fonts" box (0x16d8): the name without a ".font" ending (case-insensitive, names
 * longer than 5 characters only, 0x1720), cut so that name + format stay within cut characters (45 at 0x1776;
 * 47.13: 47, 0x1a94), formatted with the size into outlen bytes, padded with spaces to 45 characters (0x17c0) */
static inline void f3x_line_cut(char *out, int outlen, const char *fmt, const char *name, unsigned size, int cut)
{
    char n[F3X_NAMELEN];
    int len, fl = (int)strlen(fmt), i, o;
    snprintf(n, sizeof(n), "%s", name);
    len = (int)strlen(n);
    if (len > 5) {
        const char *e = n + len - 5, *x = ".font";
        for (i = 0; i < 5; i++) {
            char a = e[i], b = x[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (a != b) break;
        }
        if (i == 5) n[len - 5] = 0;
    }
    if ((int)strlen(n) + fl > cut) n[cut - fl > 0 ? cut - fl : 0] = 0;
    o = snprintf(out, outlen, fmt, n, (unsigned long)size);
    if (o < 0) o = 0;
    if (o > outlen - 1) o = outlen - 1;
    while (o < F3X_LINE && o < outlen - 1) out[o++] = ' ';
    out[o] = 0;
}
static inline void f3x_line(char *out, int outlen, const char *fmt, const char *name, unsigned size)
{
    f3x_line_cut(out, outlen, fmt, name, size, F3X_LINE);
}

#ifndef F3X_PURE_ONLY

#ifndef F3X_FILE
#define F3X_FILE "font.prefs"            /* 40.2/39.2 (0x420); 45.1 asks for "Font.prefs" (code 0x6ee, 0x738) */
#endif

/* ---- font.prefs: FORM PREF, PRHD 6 (zeros, data 0x1ec), FONT 156 x 3 (0x12c8: types 0, 1, 2 in that order) ---- */

#if F3X_OS == 323
/* fp_DrawMode: 47.13 gives no ASLFO_ModeList, so asl's own list is offered: JAM1 0, JAM2 1, COMPLEMENT 2 (asl.doc) */
static const char *const f3x_mode_names[] = { "Text", "Field", "Complement", NULL };
/* fp_SpecialDrawMode (byte 19, V47): FO_SPECIALMODE_NONE 0, OUTLINE 1, SHADOW 2 (NDK 3.2 libraries/asl.h) */
static const char *const f3x_spec_names[] = { "Normal", "Outline", "Shadow", NULL };
#else
static const char *const f3x_mode_names[] = { "Text", "Field", NULL };   /* fp_DrawMode JAM1 0, JAM2 1 (0x1b36) */
#endif

static const PChunkSel f3x_ch[] = {
    { PF_ID('F','O','N','T'), 156, 14, 2, 0 },    /* FP_WBFONT: Workbench icon text */
    { PF_ID('F','O','N','T'), 156, 14, 2, 1 },    /* FP_SYSFONT: system default text */
    { PF_ID('F','O','N','T'), 156, 14, 2, 2 },    /* FP_SCREENFONT: screen text */
};

/* name, size, style and flags of one font: the requester's whole TextAttr is taken (0x1c48-0x1c64) */
#define F3X_FONTKEYS(prefix, lab, c) \
    { .name = prefix "Font", .label = lab " font", .type = KT_STR, .chunk = c, .off = 28, .size = F3X_NAMELEN, \
      .min = NOR, .help = "File name, e.g. topaz.font" }, \
    { .name = prefix "FontSize", .label = lab " font size", .type = KT_INT, .chunk = c, .off = 24, .size = 2, \
      .min = F3X_MINSIZE, .max = F3X_MAXSIZE }, \
    { .name = prefix "FontStyle", .label = lab " font style", .type = KT_INT, .chunk = c, .off = 26, .size = 1, \
      .min = 0, .max = 255, .help = "ta_Style, as the font requester gives it" }, \
    { .name = prefix "FontFlags", .label = lab " font flags", .type = KT_INT, .chunk = c, .off = 27, .size = 1, \
      .min = 0, .max = 255, .help = "ta_Flags, as the font requester gives it" }

static const Key f3x_keys[] = {
    F3X_FONTKEYS("Icon", "Workbench icon text", 0),
    { .name = "IconTextPen", .label = "Icon text pen", .type = KT_INT, .chunk = 0, .off = 16, .size = 1, .min = 0,
      .max = 255 },
    { .name = "IconFieldPen", .label = "Icon field pen", .type = KT_INT, .chunk = 0, .off = 17, .size = 1, .min = 0,
      .max = 255 },
    { .name = "IconTextMode", .label = "Icon text mode", .type = KT_ENUM, .chunk = 0, .off = 18, .size = 1,
      .names = f3x_mode_names, .min = NOR },
#if F3X_OS == 323
    { .name = "IconSpecialMode", .label = "Icon text special mode", .type = KT_ENUM, .chunk = 0, .off = 19, .size = 1,
      .names = f3x_spec_names, .min = NOR },
#endif
    F3X_FONTKEYS("System", "System default text", 1),
    F3X_FONTKEYS("Screen", "Screen text", 2),
};

static void f3x_init(PFile *pf)
{
    int i;
    for (i = 0; i < 3; i++) {
        u8 *d = pf_need(pf, &f3x_ch[i], NULL);
        if (d) f3x_default_chunk(d, i);
    }
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's catalog (0x6f0) and numbers (table data 0x314) */

static Bind *f3x_b[3][4];                 /* per font: name, size, style, flags */
#if F3X_OS == 323
static Bind *f3x_pen_b[4];                /* IconTextPen, IconFieldPen, IconTextMode, IconSpecialMode */
#ifndef ASLFO_InitialSpecMode
#define ASLFO_InitialSpecMode (ASL_TB+139)   /* V47 (NDK 3.2 libraries/asl.h) */
#define ASLFO_DoSpecialMode   (ASL_TB+140)
#endif
#else
static Bind *f3x_pen_b[3];                /* IconTextPen, IconFieldPen, IconTextMode */
#endif
static Object *f3x_txt[3];
static const char *const f3x_prefix[3] = { "Icon", "System", "Screen" };
static const char *const f3x_fmt_def[3] = { "Workbench Icon Text: %s %lu", "System Default Text: %s %lu",
                                            "        Screen Text: %s %lu" };

/* the three lines (0x18a4), from the values the page holds */
static void f3x_show(void)
{
    int i;
    for (i = 0; i < 3; i++) {
        static char line[3][F3X_LINE + 80];
        const char *fmt = TR(1004 + i, f3x_fmt_def[i]);
        if (!f3x_fmt_ok(fmt) || strlen(fmt) > 80) fmt = f3x_fmt_def[i];
#if F3X_OS == 323                        /* 47.13: cut at 47 (0x1a94), VSNPrintf into 48 bytes (0x1ac4) */
        f3x_line_cut(line[i], 48, fmt, value_get(f3x_b[i][0]), (unsigned)atol(value_get(f3x_b[i][1])), 47);
#else
        f3x_line(line[i], sizeof(line[i]), fmt, value_get(f3x_b[i][0]), (unsigned)atol(value_get(f3x_b[i][1])));
#endif
        if (f3x_txt[i]) set(f3x_txt[i], MUIA_Text_Contents, (ULONG)line[i]);
    }
}

#if F3X_OS >= 31                         /* 40.2 and 45.1 (AmigaOS 3.1.4, F3X_OS 314) */
/* n = 1 << the screen's DrawInfo dri_Depth (0x1a08-0x1a12; the editor's word shift gives 0 from depth 16 up, bug 2:
 * here the depth counts as 8 at most) */
static int f3x_colors(void)
{
    struct Screen *scr = NULL;
    struct DrawInfo *dri;
    int d = 8;
    get(win, MUIA_Window_Screen, &scr);
    if (scr && (dri = GetScreenDrawInfo(scr)) != NULL) {
        d = dri->dri_Depth;
        FreeScreenDrawInfo(scr, dri);
    }
    return 1 << (d > 8 ? 8 : d < 1 ? 1 : d);
}
#endif

static void f3x_setnum(Bind *b, long v)
{
    char t[16];
    snprintf(t, sizeof(t), "%ld", v);
    value_set(b, t);
}

/* "Select ... Text..." (0x1ce4 -> 0x19d6): i 0 Workbench icon (pens and mode too), 1 system (fixed-width fonts
 * only), 2 screen */
HOOK(f3x_req_func)
{
    int i = (int)args[0];
#if F3X_OS >= 31
    int n = f3x_colors(), npens = 8;
    static UBYTE pens[8];
#endif
    struct FontRequester *fr;
#if F3X_OS != 323
    static STRPTR modes[4];
#endif
    static const char *const title[3] = { "Select Workbench Icon Text", "Select System Default Text",
                                          "Select Screen Text" };
    ULONG flags = 0;
    LONG fp = 0, bp = 0, dm = 0;
#if F3X_OS == 323
    LONG sm = 0;
#endif
    char name[F3X_NAMELEN];
    (void)h; (void)o;
    if (i == 0) {
        fp = atol(value_get(f3x_pen_b[0]));
        bp = atol(value_get(f3x_pen_b[1]));
        dm = !strcmp(value_get(f3x_pen_b[2]), "Field") ? 1 : 0;
#if F3X_OS == 323
        if (!strcmp(value_get(f3x_pen_b[2]), "Complement")) dm = 2;
        sm = !strcmp(value_get(f3x_pen_b[3]), "Outline") ? 1 : !strcmp(value_get(f3x_pen_b[3]), "Shadow") ? 2 : 0;
#endif
        flags = FOF_DOFRONTPEN | FOF_DOBACKPEN | FOF_DODRAWMODE;       /* 0x1a62: 11 */
#if F3X_OS >= 31
        fp = f3x_pen_decode(fp, n);
        bp = f3x_pen_decode(bp, n);
        npens = f3x_pens(pens, n);
#endif
    }
    if (i == 1) flags |= FOF_FIXEDWIDTHONLY;                              /* 0x1a5a: 16 */
    snprintf(name, sizeof(name), "%s", value_get(f3x_b[i][0]));
#if F3X_OS != 323                        /* 47.13 passes no mode list (asl's own) */
    modes[0] = (STRPTR)TR(1013, "Mode:");
    modes[1] = (STRPTR)TR(1014, "Text");
    modes[2] = (STRPTR)TR(1015, "Text+Field");
    modes[3] = NULL;
#endif
    fr = MUI_AllocAslRequestTags(ASL_FontRequest, ASLFO_TitleText, (ULONG)TR(1010 + i, title[i]),
#if F3X_OS >= 31 && F3X_OS != 323
        ASLFO_InitialHeight, 350,                                         /* 40.2 only */
#endif
        ASLFO_InitialName, (ULONG)name, ASLFO_InitialSize, atol(value_get(f3x_b[i][1])),
        ASLFO_InitialStyle, atol(value_get(f3x_b[i][2])), ASLFO_InitialFlags, atol(value_get(f3x_b[i][3])),
        i == 0 ? ASLFO_InitialFrontPen : TAG_IGNORE, fp, i == 0 ? ASLFO_InitialBackPen : TAG_IGNORE, bp,
        i == 0 ? ASLFO_InitialDrawMode : TAG_IGNORE, dm,
        ASLFO_MinHeight, F3X_MINSIZE, ASLFO_MaxHeight, F3X_MAXSIZE, ASLFO_Flags, flags,
#if F3X_OS == 323
        /* 47.13 (0x1dde-0x1dec): byte 19 as the initial special mode and the special mode gadget for the icon
         * text (the editor passes byte 19 of the other two as well, with no gadget: no visible effect) */
        i == 0 ? ASLFO_InitialSpecMode : TAG_IGNORE, sm, i == 0 ? ASLFO_DoSpecialMode : TAG_IGNORE, TRUE,
#else
        ASLFO_ModeList, (ULONG)modes,
#endif
#if F3X_OS >= 31
        i == 0 ? ASLFO_MaxFrontPen : TAG_IGNORE, npens, i == 0 ? ASLFO_MaxBackPen : TAG_IGNORE, npens,
        i == 0 ? ASLFO_FrontPens : TAG_IGNORE, (ULONG)pens, i == 0 ? ASLFO_BackPens : TAG_IGNORE, (ULONG)pens,
#endif
        TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFO_Window, (ULONG)_window(win), TAG_DONE)) {
        struct TextAttr *ta = &fr->fo_Attr;
        /* 0x1c16-0x1c34: a size outside 4..124, or a proportional system font: a beep, nothing taken */
        if (ta->ta_YSize < F3X_MINSIZE || ta->ta_YSize > F3X_MAXSIZE || (i == 1 && (ta->ta_Flags & FPF_PROPORTIONAL))
            || !ta->ta_Name || strlen((char *)ta->ta_Name) >= F3X_NAMELEN)          /* bug 3 */
            DisplayBeep(NULL);
        else {
            value_set(f3x_b[i][0], (char *)ta->ta_Name);
            f3x_setnum(f3x_b[i][1], ta->ta_YSize);
            f3x_setnum(f3x_b[i][2], ta->ta_Style);
            f3x_setnum(f3x_b[i][3], ta->ta_Flags);
            if (i == 0) {               /* bug 4: the other two keep their pens as read */
#if F3X_OS >= 31
                f3x_setnum(f3x_pen_b[0], f3x_pen_encode(fr->fo_FrontPen, n));
                f3x_setnum(f3x_pen_b[1], f3x_pen_encode(fr->fo_BackPen, n));
#else
                f3x_setnum(f3x_pen_b[0], fr->fo_FrontPen);
                f3x_setnum(f3x_pen_b[1], fr->fo_BackPen);
#endif
#if F3X_OS == 323
                value_set(f3x_pen_b[2], fr->fo_DrawMode == 1 ? "Field" : fr->fo_DrawMode == 2 ? "Complement" : "Text");
                {   /* fo_SpecialDrawMode (0x1eb6) exists from asl V47 on: an older asl leaves the value as read */
                    struct Library *al = OpenLibrary((STRPTR)"asl.library", 47);
                    if (al) {
                        UBYTE s = ((UBYTE *)&fr->fo_DrawMode)[1];
                        if (s <= 2) value_set(f3x_pen_b[3], f3x_spec_names[s]);
                        CloseLibrary(al);
                    }
                }
#else
                value_set(f3x_pen_b[2], fr->fo_DrawMode == 1 ? "Field" : "Text");
#endif
            }
            f3x_show();
        }
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(f3x_req_hook, f3x_req_func);

/* the window (0x1474, gadget table data 0x282): "Selected Fonts" above a recessed box with the three lines
 * (0x18a4), the three "Select ... Text..." buttons (data 0x2ca-0x311), then Save / Use / Cancel (UniPrefs') */
static Object *f3x_page(Page *p)
{
    static const char *const btn[3] = { "Select Workbench Icon Text...", "Select System Default Text...",
                                        "Select Screen Text..." };
    static const char *const part[4] = { "Font", "FontSize", "FontStyle", "FontFlags" };
    Object *b[3], *g;
    int i, k;
    p->wintitle = TR(1000, "Font Preferences");
    for (i = 0; i < 3; i++) {
        for (k = 0; k < 4; k++) {
            char key[24];
            snprintf(key, sizeof(key), "%s%s", f3x_prefix[i], part[k]);
            f3x_b[i][k] = bind(p, key, NULL, AD_VALUE, NULL);
        }
        f3x_txt[i] = TextObject, MUIA_Font, MUIV_Font_Fixed, MUIA_Text_Contents, "", End;
        b[i] = SimpleButton(TR(1007 + i, btn[i]));
        if (b[i]) DoMethod(b[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook,
                           (ULONG)&f3x_req_hook, i);
    }
    f3x_pen_b[0] = bind(p, "IconTextPen", NULL, AD_VALUE, NULL);
    f3x_pen_b[1] = bind(p, "IconFieldPen", NULL, AD_VALUE, NULL);
    f3x_pen_b[2] = bind(p, "IconTextMode", NULL, AD_VALUE, NULL);
#if F3X_OS == 323
    f3x_pen_b[3] = bind(p, "IconSpecialMode", NULL, AD_VALUE, NULL);
#endif
    g = VGroup,
        Child, TextObject, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, (ULONG)TR(1003, "Selected Fonts"), End,
        Child, VGroup, ReadListFrame, MUIA_Background, MUII_GroupBack,
            Child, f3x_txt[0], Child, f3x_txt[1], Child, f3x_txt[2],
            End,
        Child, b[0], Child, b[1], Child, b[2],
        End;
    return g;
}

/* after the page shows its values, and after Reset To Defaults, Last Saved, Restore, Open */
static void f3x_after(Page *p)
{
    (void)p;
    f3x_show();
}

static void f3x_exit(void)
{
    int i;
    for (i = 0; i < 3; i++) f3x_txt[i] = NULL;
}
#endif /* AP_NO_GUI */

#define FONT3_COMMON \
    .kind = MK_IFF, .file = F3X_FILE, .editor = "SYS:Prefs/Font", \
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER, \
    .cat_load = 1001, .cat_save = 1002, .txt_load = "Load Font Preferences", .txt_save = "Save Font Preferences", \
    .chunks = f3x_ch, .nchunks = SIZEOF(f3x_ch), .keys = f3x_keys, .nkeys = SIZEOF(f3x_keys), \
    .init = f3x_init, \
    .page = PAGE(f3x_page), .wintitle = "Font Preferences", .after = AFTER(f3x_after), .exit = EXIT(f3x_exit)

#endif /* F3X_PURE_ONLY */
#endif /* FONT_OS3X_H */
