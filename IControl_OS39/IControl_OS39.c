/* IControl_OS39 - AmigaOS 3.9 Prefs/IControl 45.2: icontrol.prefs (ICTL, 28 bytes): the screen drag qualifiers
 * and five Intuition flags. A ReAction editor (resource.library), 44.11's program plus the "1:1 Aspect Ratio"
 * checkbox, its warning and the USER argument. Offsets: code hunk 0 (h0+), data hunk 1 (h1+), BSS hunk 2 (h2+) of
 * IControl 45.2. Spec: docs/icontrol-os39-spec-2026-11-24.md.
 *
 * Original bugs not copied (spec section 8): 1 ic_Flags bit 31 (ICF_VERSIONED) is written back as read into a
 * 28-byte chunk (here: cleared after every read); 2 CLI FROM <file> USE|SAVE writes the defaults when the file
 * cannot be read (here: the error, nothing written).
 */
#include "kit.h"

/* ---- IControl (icontrol.prefs, ICTL) ------------------------------------ */

/* ReadChunkBytes / WriteChunkBytes 28 (h0+0x2380, h0+0x2114): a longer chunk gives its first 28 bytes, a shorter
 * one is an IFF error (MF_SIZE_ERROR) */
static const PChunkSel ictl_ch[] = { { PF_ID('I','C','T','L'), 28, 0, 0, 0 } };
static const Key ictl_keys[] = {
    { .name = "VerifyTimeout", .label = "Verify timeout (1/50 s)", .type = KT_INT, .off = 16, .size = 2, .min = 1, .max = 65535 },
    /* ic_MetaDrag bits as the 3.9 IControl editor writes them (measured 2026-11-22) */
    { .name = "DragShift", .label = "SHIFT", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x01, .min = NOR },
    { .name = "DragCtrl", .label = "CTRL", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x08, .min = NOR },
    { .name = "DragAlt", .label = "ALT", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x10, .min = NOR },
    { .name = "DragLAmiga", .label = "LEFT AMIGA", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x40, .min = NOR },
    { .name = "PreserveColors", .label = "Preserve colours (coerce)", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 0, .min = NOR },
    { .name = "AvoidFlicker", .label = "Avoid flicker (coerce lace)", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 1, .min = NOR },
    { .name = "TextFilter", .label = "Text gadget filter", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 2, .min = NOR },
    { .name = "MenuSnap", .label = "Menu snap", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 3, .min = NOR },
    { .name = "ModePromote", .label = "Mode promotion", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 4, .min = NOR },
    { .name = "AspectRatio", .label = "1:1 Aspect Ratio", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 5, .min = NOR },
    { .name = "OffscreenWindows", .label = "Windows may leave the screen", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 15, .min = NOR,
      .help = "Ignored by Intuition versions that do not know this flag" },
    { .name = "KeyWBToFront", .label = "Amiga+ Workbench to front", .type = KT_CHAR, .off = 24, .min = NOR },
    { .name = "KeyFrontToBack", .label = "Amiga+ front screen to back", .type = KT_CHAR, .off = 25, .min = NOR },
    { .name = "KeyReqTrue", .label = "Amiga+ requester OK", .type = KT_CHAR, .off = 26, .min = NOR },
    { .name = "KeyReqFalse", .label = "Amiga+ requester Cancel", .type = KT_CHAR, .off = 27, .min = NOR },
};

/* IControl 45.2's defaults (h1+0x2b8, InitEdData h0+0x2552, Reset To Defaults h0+0x2448): TimeOut 50, LEFT AMIGA drag, Avoid Flicker, Text
 * Filter, Menu Snap, Mode Promotion, keys N M V B */
static void ictl_init(PFile *pf)
{
    u8 *d = pf_need(pf, &ictl_ch[0], NULL);
    if (!d) return;
    d[17] = 50;                            /* big-endian words: TimeOut, MetaDrag, Flags */
    d[19] = 0x40;
    d[23] = 0x1E;
    d[24] = 'N'; d[25] = 'M'; d[26] = 'V'; d[27] = 'B';
}

/* bug 1: the 28-byte chunk has no versioned fields, so ICF_VERSIONED is not kept (45.2 copies all 28 bytes,
 * h0+0x238e..0x23be); after every read, page and CLI */
static void ictl_after_load(PFile *pf)
{
    u8 *d = pf_find(pf, &ictl_ch[0], NULL);
    if (d) d[20] &= 0x7f;
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */

/* ---- IControl ----------------------------------------------------------- */

/* Save (h0+0x21de) / Use (h0+0x22a4): the warning when ic_Flags bit 5 is on in the edited data (h2+0x56d) and
 * off in the start-up copy (h2+0x589, taken by h0+0x2502 after the first read), unless USER=ADVANCED or EXPERT
 * (h2+0x218, h0+0x11ea..0x121a, case-insensitive). EasyRequest title 2000, text 2015, gadgets 2016: Cancel
 * (0) writes nothing. 45.2 takes USER from its USER/K argument or tool type: UniPrefs' own USER argument or
 * tool type (start_arg) */
static int aspect_ok(Page *p)
{
    int k;
    for (k = 0; k < p->nb; k++) {
        Bind *b = &p->b[k];
        char g[8], was[8];
        const char *user = start_arg("USER");
        if (strcmp(b->k->name, "AspectRatio")) continue;
        bind_text(b, g, sizeof(g));
        was[0] = 0;
        if (p->start_ok) key_get(&p->start, b->k, was, sizeof(was));
        if (!user) user = "";
        if (!strcmp(g, "Yes") && !strcmp(was, "No") && Stricmp((STRPTR)user, (STRPTR)"ADVANCED") &&
            Stricmp((STRPTR)user, (STRPTR)"EXPERT") &&
            MUI_Request(app, win, 0, (STRPTR)TR(2000, "IControl Preferences"), (STRPTR)TR(2016, "OK|Cancel"),
                (STRPTR)TR(2015, "You have enabled the 1:1 aspect ratio.\nThis may cause graphical distortions in\n"
                "the window frames of some programs in\nconjunction with patches like MCP and\n"
                "VisualPrefs. If you encounter problems\nlike these, disable the patches or the\n"
                "1:1 aspect ratio setting in IControl."), 0) != 1)
            return 0;
    }
    return 1;
}

/* [x] SHIFT [key]: the cap right after its label, as the 3.9 editor */
static Object *drag_row(Page *p, const char *key, const char *label, int kind)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, key, c, AD_CHECK, NULL);
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(10),
        Child, art_new(ART_KEY, ARTA_Value, kind, TAG_DONE), Child, HSpace(0), End;
}

/* the window resource (strings h1+0x22fc): "Screen Drag" (SHIFT, CTRL, ALT, LEFT AMIGA: gadget IDs 5, 13, 14,
 * 15) beside "Miscellaneous" (Screen Menu Snap 19, Text Gadget Filter 20, Avoid Flicker 21, Mode Promotion 22,
 * always shown, 1:1 Aspect Ratio 32), then _Save _Use _Cancel; handler h0+0x1eb0, refresh h0+0x1d30 */
static Object *page_icontrol(Page *p)
{
    p->wintitle = TR(2000, "IControl Preferences");
    return HGroup,
        Child, VGroup, GroupFrameT(TR(2011, "Screen Drag")),
            Child, drag_row(p, "DragShift", TR(2003, "SHIFT"), KEY_SHIFT),
            Child, drag_row(p, "DragCtrl", TR(2004, "CTRL"), KEY_CTRL),
            Child, drag_row(p, "DragAlt", TR(2005, "ALT"), KEY_ALT),
            Child, drag_row(p, "DragLAmiga", TR(2006, "LEFT AMIGA"), KEY_AMIGA),
            Child, VSpace(0),
            End,
        Child, VGroup, GroupFrameT(TR(2013, "Miscellaneous")),
            Child, check_row(p, "MenuSnap", TR(2008, "Screen Menu Snap")),
            Child, check_row(p, "TextFilter", TR(2009, "Text Gadget Filter")),
            Child, check_row(p, "AvoidFlicker", TR(2007, "Avoid Flicker")),
            Child, check_row(p, "ModePromote", TR(2010, "Mode Promotion")),
            Child, check_row(p, "AspectRatio", TR(2014, "1:1 Aspect Ratio")),
            Child, VSpace(0),
            End,
        End;
}

#endif

static const Module mod = {
    .name = "IControl_OS39", .title = "IControl", .version = "0.7", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_AFTERLOAD | MF_EXT, .xflags = XF_F35_READER,
    .after_load = ictl_after_load, .cat_load = 2001, .cat_save = 2002, .txt_load = "Load IControl Preferences", .txt_save = "Save IControl Preferences", .file = "icontrol.prefs",
    .editor = "SYS:Prefs/IControl",      /* "ENV:Sys/icontrol.prefs" h0+0x2138, "ENVARC:Sys/icontrol.prefs" h0+0x214f */
    .chunks = ictl_ch, .nchunks = SIZEOF(ictl_ch),
    .keys = ictl_keys, .nkeys = SIZEOF(ictl_keys),
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
        .init = ictl_init,
    .page = PAGE(page_icontrol), .wintitle = "IControl Preferences", .before_write = BEFORE(aspect_ok),
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 IControl 45.2",
        "Intuition settings (icontrol.prefs): screen drag keys, menu snap, text gadget filter and other Intuition options.",
           "AmigaOS 3.9")
AP_MODULE(mod, IControl_OS39, "0.7 (25.11.2026)")
