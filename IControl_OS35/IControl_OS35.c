/* IControl_OS35 - AmigaOS 3.5 Prefs/IControl 44.11: icontrol.prefs (ICTL, 28 bytes): the screen drag qualifiers
 * and four Intuition flags. A ReAction editor (resource.library) whose window resource is 3.9's IControl 45.2's
 * without the "1:1 Aspect Ratio" checkbox; no aspect ratio warning. Offsets: code hunk 1 (h1+), data hunk 2
 * (h2+), BSS hunk 3 (h3+) of IControl 44.11. Spec: docs/icontrol-os35-spec-2026-11-24.md.
 *
 * Original bugs not copied (spec section 8): 1 ic_Flags bit 31 (ICF_VERSIONED) is written back as read into a
 * 28-byte chunk (here: cleared after every read, as IControl_OS39 does when it writes); 2 CLI FROM <file>
 * USE|SAVE writes the defaults when the file cannot be read (here: the error, nothing written).
 */
#include "kit.h"

/* ReadChunkBytes / WriteChunkBytes 28 (h1+0x2508, h1+0x2410) */
static const PChunkSel ictl_ch[] = { { PF_ID('I','C','T','L'), 28, 0, 0, 0 } };

/* the gadgets (refresh h1+0x1ef8, handler h1+0x20c4): ic_MetaDrag (word, offset 18), ic_Flags (long, offset 20);
 * every other byte of the chunk is written back as read */
static const Key ictl_keys[] = {
    { .name = "DragShift", .label = "SHIFT", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x01, .min = NOR },
    { .name = "DragCtrl", .label = "CTRL", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x08, .min = NOR },
    { .name = "DragAlt", .label = "ALT", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x10, .min = NOR },
    { .name = "DragLAmiga", .label = "LEFT AMIGA", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x40, .min = NOR },
    { .name = "MenuSnap", .label = "Screen Menu Snap", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 3, .min = NOR },
    { .name = "TextFilter", .label = "Text Gadget Filter", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 2, .min = NOR },
    { .name = "AvoidFlicker", .label = "Avoid Flicker", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 1, .min = NOR },
    { .name = "ModePromote", .label = "Mode Promotion", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 4, .min = NOR },
};

/* the defaults (h2+0x2b8, copied by InitEdData h1+0x2610 and Reset To Defaults h1+0x25b2): ic_Reserved zero,
 * TimeOut 50, MetaDrag LEFT AMIGA, Flags 0x1E (Avoid Flicker, Text Gadget Filter, Screen Menu Snap, Mode
 * Promotion), keys N M V B */
static void ictl_init(PFile *pf)
{
    u8 *d = pf_need(pf, &ictl_ch[0], NULL);
    if (!d) return;
    memset(d, 0, 28);
    d[17] = 50;
    d[19] = 0x40;
    d[23] = 0x1E;
    d[24] = 'N'; d[25] = 'M'; d[26] = 'V'; d[27] = 'B';
}

/* bug 1: the 28-byte chunk has no versioned fields, so ICF_VERSIONED is not kept */
static void ictl_after_load(PFile *pf)
{
    u8 *d = pf_find(pf, &ictl_ch[0], NULL);
    if (d) d[20] &= 0x7f;
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's (h1+0x1e1b), by its numbers (table h0+0x500) */

/* [x] SHIFT [key]: the checkbox, its label and the key image (penmap.image), as the 45.2 resource */
static Object *drag_row(Page *p, const char *key, const char *label, int kind)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, key, c, AD_CHECK, NULL);
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(10),
        Child, art_new(ART_KEY, ARTA_Value, kind, TAG_DONE), Child, HSpace(0), End;
}

/* the window resource (h2+0x2195, strings h2+0x2281): "Screen Drag" (SHIFT, CTRL, ALT, LEFT AMIGA, gadget IDs 5,
 * 13, 14, 15) beside "Miscellaneous" (Screen Menu Snap 19, Text Gadget Filter 20, Avoid Flicker 21, Mode
 * Promotion 22, always shown), then _Save _Use _Cancel */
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
            Child, VSpace(0),
            End,
        End;
}
#endif

static const Module mod = {
    /* "ENV:Sys/icontrol.prefs" (h1+0x2638), "ENVARC:Sys/icontrol.prefs" (h1+0x264f) */
    .name = "IControl_OS35", .title = "IControl", .version = "0.2", .kind = MK_IFF, .file = "icontrol.prefs",
    .editor = "SYS:Prefs/IControl",
    .chunks = ictl_ch, .nchunks = SIZEOF(ictl_ch), .keys = ictl_keys, .nkeys = SIZEOF(ictl_keys),
    .init = ictl_init,
    /* a short ICTL: ReadChunkBytes(28) into a buffer, taken only when it gives 28, else its count is the error
     * (h1+0x2508..0x252e -> h1+0xc4e); PRHD version must be 0 (h1+0xc1a); e cleared on ENVARC and Save As only
     * (h1+0xdc4..0xdd2) */
    .mflags = MF_SIZE_ERROR | MF_AFTERLOAD | MF_EXT, .xflags = XF_F35_READER, .after_load = ictl_after_load,
    .cat_load = 2001, .cat_save = 2002, .txt_load = "Load IControl Preferences", .txt_save = "Save IControl Preferences",
    .categories = AP_CATEGORY_OS35,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page_icontrol), .wintitle = "IControl Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 IControl 44.11",
           "Intuition settings of AmigaOS 3.5 (icontrol.prefs): screen drag qualifiers, screen menu snap, text gadget filter, avoid flicker and mode promotion.",
           "AmigaOS 3.5")
AP_MODULE(mod, IControl_OS35, "0.2 (25.11.2026)")
