/* icontrol_os3x.h - the shared code of IControl_OS31 and IControl_OS30: AmigaOS 3.1 Prefs/IControl 40.1
 * ($VER: icontrol 40.1 (9.2.93), 10340 bytes) and AmigaOS 3.0 Prefs/IControl 39.3 ($VER: icontrol 39.3
 * (13.8.92), 10580 bytes). Two load files from the same source: the file code, the drag keys and the window
 * frame are the same; 3.0 also has "Preserve Colors" under a "Coercion" heading and other defaults.
 * Facts and offsets (hunk 0 = code, hunk 1 = the two key images, hunk 2 = data; "31:"/"30:" when they
 * differ): docs/icontrol-os31-os30-spec-2026-11-24.md.
 *
 * IC3_OS 314 (IControl_OS314): AmigaOS 3.1.4 Prefs/IControl 45.3 ($VER: icontrol 45.3 (1.5.2018), 10172
 * bytes), the same file code, defaults, gadgets and catalog numbers as 40.1 (checked in its code,
 * docs/icontrol-os314-spec-2026-11-24.md), a wider window (500 x 117) with the two columns in etched frames
 * titled "Screen Drag" and "Miscellaneous", and the file name "IControl.prefs".
 *
 * Define IC3_OS (31, 30 or 314) before including it for the module; without it only the pure helpers are
 * defined (tests/test_core.c).
 *
 * Original bugs not copied (spec section 8): 1 Open / Last Saved of a file whose ICTL chunk is shorter than
 * 28 bytes reports an IFF error but keeps the bytes it did read over the shown settings (here: the file is
 * refused, nothing changes).
 */

#define IC3_SIZE 28                      /* ReadChunkBytes / WriteChunkBytes 28 (h0+0x1184, h0+0x11e0) */

/* the 28 bytes a new file gets (InitEdData, h0+0x10f8): ic_TimeOut 50, ic_MetaDrag LEFT AMIGA, ic_Flags
 * 31: 0x1E (Avoid Flicker, Text Gadget Filter, Screen Menu Snap, Mode Promotion), 30: 0x0F (Preserve
 * Colors, Avoid Flicker, Text Gadget Filter, Screen Menu Snap), keys N M V B; ic_Reserved[4] zero.
 * 314 (45.3 InitEdData h0+0xfc0): the same values as 31 (moveq #30), ic_Reserved zero from AllocVec
 * MEMF_CLEAR (h0+0x80..0x8c) */
static inline void ic3_defaults(unsigned char *d, int os)
{
    memset(d, 0, IC3_SIZE);
    d[17] = 50;                          /* move.w #50,566(a3) */
    d[19] = 0x40;                        /* move.w #64,568(a3) */
    d[23] = os == 30 ? 0x0F : 0x1E;      /* moveq #15 / #30, move.l d0,570(a3) */
    d[24] = 'N'; d[25] = 'M'; d[26] = 'V'; d[27] = 'B';
}

/* the editor's texts are numbers 2000-2014 of the AmigaOS 3.0/3.1 prefs.catalog; the AmigaOS 3.5/3.9
 * catalog gives several of those numbers other texts (2009 "Text Gadget Filter", 2011 "Screen Drag",
 * 2014 "1:1 Aspect Ratio"...) and has 2015 and 2016, which no 3.0/3.1 catalog has. Such a catalog is not
 * the editor's: its built-in English is used then */
static inline int ic3_cat_is_os3x(const char *s2015, const char *s2016) { return !s2015 && !s2016; }

#ifdef IC3_OS

static const PChunkSel ic3_ch[] = { { PF_ID('I','C','T','L'), IC3_SIZE, 0, 0, 0 } };

/* the gadgets and their bits (31: h0+0x1720, 30: h0+0x1764): ic_MetaDrag (word, offset 18), ic_Flags
 * (long, offset 20); every other byte of the chunk is written back as read */
static const Key ic3_keys[] = {
    { .name = "DragShift", .label = "SHIFT", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x01, .min = NOR },
    { .name = "DragCtrl", .label = "CTRL", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x08, .min = NOR },
    { .name = "DragAlt", .label = "ALT", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x10, .min = NOR },
    { .name = "DragLAmiga", .label = "LEFT AMIGA", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x40, .min = NOR },
#if IC3_OS == 30
    { .name = "PreserveColors", .label = "Preserve Colors", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 0, .min = NOR },
#endif
    { .name = "AvoidFlicker", .label = "Avoid Flicker", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 1, .min = NOR },
    { .name = "TextFilter", .label = "Text Gadget Filter", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 2, .min = NOR },
    { .name = "MenuSnap", .label = "Screen Menu Snap", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 3, .min = NOR },
    { .name = "ModePromote", .label = "Mode Promotion", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 4, .min = NOR,
      .help = "Shown by the editor on AGA machines only" },
};

static void ic3_init(PFile *pf)
{
    u8 *d = pf_need(pf, &ic3_ch[0], NULL);
    if (d) ic3_defaults(d, IC3_OS);
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's (h0+0x6f0), by its numbers (table h2+0x3b4) */

static int ic3_catok = -1;
static const char *T(LONG id, const char *s)
{
    if (ic3_catok < 0) ic3_catok = ic3_cat_is_os3x(cat_str(CATALOG, 2015, NULL), cat_str(CATALOG, 2016, NULL));
    return ic3_catok ? TR(id, s) : s;
}

/* the two key images (Image structs 31: h2+0x38a / 0x39e, 30: h2+0x3a2 / 0x3b6): 12 x 8 and 12 x 7, one
 * plane, drawn in pen 1 on pen 0 (PlanePick 1, PlaneOnOff 0). UniPrefs' own key caps (icontrol_art.h, from
 * tools/icontrol_art.py), in the layout of the editors' hunk 1: nothing is read from SYS:Prefs/IControl */
#include "icontrol_art.h"
static const ULONG ic3_cols[6] = { 0xAAAAAAAAUL, 0xAAAAAAAAUL, 0xAAAAAAAAUL, 0, 0, 0 };

static Object *ic3_image(int k)
{
    static const u8 h[2] = { 8, 7 }, off[2] = { 0, 16 };
    return MUI_NewObject((STRPTR)MUIC_Bodychunk, MUIA_FixWidth, 12, MUIA_FixHeight, h[k],
                         MUIA_Bitmap_Width, 12, MUIA_Bitmap_Height, h[k], MUIA_Bodychunk_Depth, 1,
                         MUIA_Bodychunk_Body, (ULONG)(ic_art_keys + off[k]), MUIA_Bodychunk_Compression, 0,
                         MUIA_Bodychunk_Masking, 0, MUIA_Bitmap_SourceColors, (ULONG)ic3_cols,
                         MUIA_Bitmap_Transparent, 0, TAG_DONE);
}

#if IC3_OS != 314   /* 314 draws its headings as frame titles */
/* a heading the editor draws itself (h0+0x13c2): centred, HIGHLIGHTTEXTPEN, no frame */
static Object *ic3_head(LONG id, const char *s)
{
    return TextObject, MUIA_Text_PreParse, (ULONG)"\33c\33" "8", MUIA_Text_Contents, (ULONG)T(id, s), End;
}
#endif

static Object *ic3_check(Page *p, const char *key)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, key, c, AD_CHECK, NULL);
    return c;
}

/* Screen Drag: SHIFT and LEFT AMIGA are a checkbox without text, the key image and a text drawn after it
 * ("(SHIFT)" x 57); CTRL and ALT are checkboxes with their text on the right (PLACETEXT_RIGHT) */
static Object *ic3_drag_row(Page *p, const char *key, int img, LONG id, const char *label)
{
    Object *g = HGroup, Child, ic3_check(p, key), End;
    if (img >= 0) DoMethod(g, OM_ADDMEMBER, (ULONG)ic3_image(img));
    DoMethod(g, OM_ADDMEMBER, (ULONG)LLabel1(T(id, label)));
    DoMethod(g, OM_ADDMEMBER, (ULONG)HSpace(0));
    return g;
}

/* a checkbox of the right column: its text on the left, ending at the gadget (x 386) */
static void ic3_misc_row(Page *p, Object *col, const char *key, LONG id, const char *label)
{
    DoMethod(col, OM_ADDMEMBER, (ULONG)Label1(T(id, label)));
    DoMethod(col, OM_ADDMEMBER, (ULONG)ic3_check(p, key));
}

/* the window (31: 420 x 117 inside, 30: 420 x 127; topaz 8): Screen Drag on the left (heading x 10..204),
 * the flags on the right (headings x 202..402), then Save / Use / Cancel. 314 (45.3: 500 x 117, h0+0x10c8):
 * the same gadgets in two etched frames with the title in the top line (h0+0x14c4: SHADOWPEN and SHINEPEN
 * borders, title in HIGHLIGHTTEXTPEN on BACKGROUNDPEN), "Screen Drag" inner x 10..240 and "Miscellaneous"
 * x 250..488 (h0+0x1302) */
static Object *ic3_page(Page *p)
{
#if IC3_OS == 314
    Object *right = VGroup, GroupFrameT(T(2014, "Miscellaneous")), End, *col;
#else
    Object *right = VGroup, End, *col;
#endif
    /* Mode Promotion: created only when GfxBase->ChipRevBits0 has GFXF_AA_ALICE (h0+0x16ec) */
    int aga = (GfxBase->ChipRevBits0 & GFXF_AA_ALICE) != 0;
    p->wintitle = T(2000, "IControl Preferences");
#if IC3_OS == 30
    /* 30: "Coercion" (y 10): Avoid Flicker (id 15), Preserve Colors (id 16); "Miscellaneous" (y 59):
     * Screen Menu Snap (17), Text Gadget Filter (18), Mode Promotion (19) */
    col = ColGroup(2), End;
    ic3_misc_row(p, col, "AvoidFlicker", 2007, "Avoid Flicker:");
    ic3_misc_row(p, col, "PreserveColors", 2008, "Preserve Colors:");
    DoMethod(right, OM_ADDMEMBER, (ULONG)ic3_head(2013, "Coercion"));
    DoMethod(right, OM_ADDMEMBER, (ULONG)col);
    col = ColGroup(2), End;
    ic3_misc_row(p, col, "MenuSnap", 2009, "Screen Menu Snap:");
    ic3_misc_row(p, col, "TextFilter", 2010, "Text Gadget Filter:");
    if (aga) ic3_misc_row(p, col, "ModePromote", 2011, "Mode Promotion:");
    DoMethod(right, OM_ADDMEMBER, (ULONG)ic3_head(2014, "Miscellaneous"));
    DoMethod(right, OM_ADDMEMBER, (ULONG)col);
#else
    /* 31: "Miscellaneous" (y 20): Screen Menu Snap (id 16), Text Gadget Filter (17), Avoid Flicker (15),
     * Mode Promotion (18); 314 the same (data h2+0x32a..0x372, x 454, h0+0x16c6..0x1766) */
    col = ColGroup(2), End;
    ic3_misc_row(p, col, "MenuSnap", 2009, "Screen Menu Snap:");
    ic3_misc_row(p, col, "TextFilter", 2010, "Text Gadget Filter:");
    ic3_misc_row(p, col, "AvoidFlicker", 2007, "Avoid Flicker:");
    if (aga) ic3_misc_row(p, col, "ModePromote", 2011, "Mode Promotion:");
#if IC3_OS != 314
    DoMethod(right, OM_ADDMEMBER, (ULONG)ic3_head(2014, "Miscellaneous"));
#endif
    DoMethod(right, OM_ADDMEMBER, (ULONG)col);
#endif
    DoMethod(right, OM_ADDMEMBER, (ULONG)VSpace(0));
#if IC3_OS == 314
    /* 45.3: checkboxes x 20 (data h2+0x2ca..0x312), key images x 52, texts x 67 (h0+0x1302..0x13d0) */
    return HGroup,
        Child, VGroup, GroupFrameT(T(2012, "Screen Drag")),
            Child, ic3_drag_row(p, "DragShift", 0, 2003, "(SHIFT)"),
            Child, ic3_drag_row(p, "DragCtrl", -1, 2004, "CTRL"),
            Child, ic3_drag_row(p, "DragAlt", -1, 2005, "ALT"),
            Child, ic3_drag_row(p, "DragLAmiga", 1, 2006, "(LEFT AMIGA)"),
            Child, VSpace(0),
            End,
        Child, right,
        End;
#else
    return HGroup,
        Child, VGroup,
            Child, ic3_head(2012, "Screen Drag"),
            Child, ic3_drag_row(p, "DragShift", 0, 2003, "(SHIFT)"),
            Child, ic3_drag_row(p, "DragCtrl", -1, 2004, "CTRL"),
            Child, ic3_drag_row(p, "DragAlt", -1, 2005, "ALT"),
            Child, ic3_drag_row(p, "DragLAmiga", 1, 2006, "(LEFT AMIGA)"),
            Child, VSpace(0),
            End,
        Child, right,
        End;
#endif
}

static void ic3_exit(void)
{
    ic3_catok = -1;
}

#endif /* AP_NO_GUI */
#endif /* IC3_OS */
