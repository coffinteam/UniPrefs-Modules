/* Pointer_OS35 - Pointer.prefs as AmigaOS 3.5 Prefs/Pointer 44.17 (30.9.99) edits it: the normal and the busy
 * pointer, their image (16 x 24 or 32 x 48), hot spots, one size and one set of colours for both.
 * Spec: docs/pointer-os35-spec-2026-11-24.md. The code is common/pointer_os3x9.h, shared with Pointer_OS39:
 * 44.17 differs from the 3.9 editor (44.20) only in its version string, the drawing area's refresh clip
 * (0x11f2) and the position of its iconify icon (0x1806): same file format, defaults and window. */
#include "kit.h"
#include "pointer_os3x9.h"

static const Module mod = {
    .name = "Pointer_OS35", .title = "Pointer", .version = "0.3", .kind = MK_IFF,
    .file = "Pointer.prefs",                                    /* 44.17's name (0x21e8, 0x4e9d, 0x4eb3) */
    .cat_load = 17005, .cat_save = 17006, .txt_load = "Load Pointer Preferences", .txt_save = "Save Pointer Preferences",
    .editor = "SYS:Prefs/Pointer",
    .mflags = MF_VARCHUNKS | MF_AFTERLOAD | MF_EXT, .xflags = XF_F35_READER,             /* the chunk grows with the image (137 or 425 bytes) */
    .check_chunk = pt_check,                                    /* a short or cut PNTR as the reader 0x4014 takes it */
    .chunks = pt_ch, .nchunks = SIZEOF(pt_ch), .keys = pt_keys, .nkeys = SIZEOF(pt_keys), .init = pt_init,
    .categories = AP_CATEGORY_OS35,      /* an editor of AmigaOS 3.5: that category only */
    .page = PAGE(page), .wintitle = "Pointer Preferences", .after = AFTER(after), .before_write = BEFORE(before),
    .exit = EXIT(ex), .after_load = pt_read,
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Pointer 44.17",
           "The normal and the busy mouse pointer: image, hot spot, one size and one set of colours for both (Pointer.prefs), as AmigaOS 3.5's Pointer editor.",
           "AmigaOS 3.5")
AP_MODULE(mod, Pointer_OS35, "0.3 (28.11.2026)")
