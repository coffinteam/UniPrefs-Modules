/* Pointer_OS30 - pointer.prefs as AmigaOS 3.0 Pointer 39.10 edits it: the normal and the busy pointer, their
 * image (16 x 24 or 32 x 48), hot spots, one size and one set of colours for both. The code is in
 * ../common/pointer_os3x.h, shared with Pointer_OS31 (docs/pointer-os31-os30-spec-2026-11-24.md). */
#include "kit.h"
#include "pointer_os3x.h"

static const Module mod = {
    .name = "Pointer_OS30", .title = "Pointer", .version = "0.3", .kind = MK_IFF, .file = "pointer.prefs",
    .cat_load = 17005, .cat_save = 17006, .txt_load = "Load Pointer Preferences", .txt_save = "Save Pointer Preferences",
    .editor = "SYS:Prefs/Pointer",
    .mflags = MF_VARCHUNKS | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD, .xflags = XF_OS3X_READER,
    .check_chunk = p3_check, .after_load = p3_after_load,                  /* the chunk grows with the image (137 or 425 bytes) */
    .chunks = p3_ch, .nchunks = SIZEOF(p3_ch), .keys = p3_keys, .nkeys = SIZEOF(p3_keys), .init = p3_init,
    .categories = AP_CATEGORY_OS30,       /* a base AmigaOS editor: that category only */
    .page = PAGE(p3_page), .wintitle = "Pointer Preferences", .after = AFTER(p3_after),
    .before_write = BEFORE(p3_before), .exit = EXIT(p3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 Pointer 39.10",
           "The normal and the busy mouse pointer: image, hot spot, size and colours (pointer.prefs), as AmigaOS 3.0's Pointer editor.",
           "AmigaOS 3.0")
AP_MODULE(mod, Pointer_OS30, "0.3 (28.11.2026)")
