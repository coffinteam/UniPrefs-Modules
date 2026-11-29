/* Pointer_OS314 - Pointer.prefs as AmigaOS 3.1.4 Prefs/Pointer 45.4 (12.8.2018) edits it: the normal and the
 * busy pointer, their image (16 x 24 or 32 x 48), hot spots, one size and one set of colours for both.
 * 45.4 is 40.2 rebuilt: the same data hunks (D:0x0-0x41c byte for byte, the chip images CRC 0x1855577c), the
 * same reader (0x307c + 0x41d8), writer (0x31ac + 0x4438), defaults (0x4646), window and gadget table; it names
 * its file "ENV:Sys/Pointer.prefs" / "ENVARC:Sys/Pointer.prefs" (0x722, 0x76e). So the code is
 * ../common/pointer_os3x.h, shared with Pointer_OS31 and Pointer_OS30 (docs/pointer-os314-spec-2026-11-24.md). */
#include "kit.h"
#include "pointer_os3x.h"

static const Module mod = {
    .name = "Pointer_OS314", .title = "Pointer", .version = "0.3", .kind = MK_IFF,
    .file = "Pointer.prefs",                                                /* 45.4's name (0x722, 0x76e) */
    .cat_load = 17005, .cat_save = 17006, .txt_load = "Load Pointer Preferences", .txt_save = "Save Pointer Preferences",
    .editor = "SYS:Prefs/Pointer",
    .mflags = MF_VARCHUNKS | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD, .xflags = XF_OS3X_READER,
    .check_chunk = p3_check, .after_load = p3_after_load,                  /* the chunk grows with the image (137 or 425 bytes) */
    .chunks = p3_ch, .nchunks = SIZEOF(p3_ch), .keys = p3_keys, .nkeys = SIZEOF(p3_keys), .init = p3_init,
    .categories = AP_CATEGORY_OS314,      /* an editor of AmigaOS 3.1.4: that category only */
    .page = PAGE(p3_page), .wintitle = "Pointer Preferences", .after = AFTER(p3_after),
    .before_write = BEFORE(p3_before), .exit = EXIT(p3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Pointer 45.4",
           "The normal and the busy mouse pointer: image, hot spot, size and colours (Pointer.prefs), as AmigaOS 3.1.4's Pointer editor.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Pointer_OS314, "0.3 (28.11.2026)")
