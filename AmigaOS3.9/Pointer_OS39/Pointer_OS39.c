/* Pointer_OS39 - Pointer.prefs as AmigaOS 3.9 Prefs/Pointer 44.20 (24.11.99) edits it: the normal and the busy
 * pointer, their image (16 x 24 or 32 x 48), hot spots, one size and one set of colours for both.
 * Spec: docs/pointer-os39-spec-2026-11-24.md. The code is common/pointer_os3x9.h, shared with Pointer_OS35:
 * 44.20 is AmigaOS 3.5's 44.17 but for the drawing area's refresh clip (0x11f2), the iconify icon's position
 * (0x17b6) and the version string; none of them matters to the page. Offsets in the header are 44.17's; in
 * hunk 1 from 0x1580 on, 44.20's are 0x50 less. */
#include "kit.h"
#include "pointer_os3x9.h"

static const Module mod = {
    .name = "Pointer_OS39", .title = "Pointer", .version = "0.7", .kind = MK_IFF,
    .file = "Pointer.prefs",                                    /* 44.20's name (0x2199, 0x4e4d, 0x4e63) */
    .cat_load = 17005, .cat_save = 17006, .txt_load = "Load Pointer Preferences", .txt_save = "Save Pointer Preferences",
    .editor = "SYS:Prefs/Pointer",
    .mflags = MF_VARCHUNKS | MF_AFTERLOAD | MF_EXT, .xflags = XF_F35_READER,             /* the chunk grows with the image (137 or 425 bytes) */
    .check_chunk = pt_check,                                    /* a short or cut PNTR as the reader 0x4014 takes it */
    .chunks = pt_ch, .nchunks = SIZEOF(pt_ch), .keys = pt_keys, .nkeys = SIZEOF(pt_keys), .init = pt_init,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Pointer Preferences", .after = AFTER(after), .before_write = BEFORE(before),
    .exit = EXIT(ex), .after_load = pt_read,
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.9 Pointer 44.20",
           "The normal and the busy mouse pointer: image, hot spot, one size and one set of colours for both (Pointer.prefs), as AmigaOS 3.9's Pointer editor.",
           "AmigaOS 3.9")
AP_MODULE(mod, Pointer_OS39, "0.7 (28.11.2026)")
