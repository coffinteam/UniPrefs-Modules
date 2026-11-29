/* Palette_OS39 - palette.prefs as AmigaOS 3.9 Palette 44.16 (30.9.99) edits it: the 8 screen colours and the
 * pens the system draws with, one set for 4-colour screens and one for more colours. Page laid out like the
 * editor: sample, colour strip and wheel, pen list. The code is ../common/palette_os39.h, shared with
 * Palette_OS35 (the same 44.16 binary); its behaviour, bugs and offsets: docs/palette-os39-spec-2026-11-24.md.
 */
#include "kit.h"
#include "palette_os39.h"

static const Module mod = {
    .name = "Palette_OS39", .title = "Palette", .version = "0.7", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 20001, .cat_save = 20002, .txt_load = "Load Palette Preferences", .txt_save = "Save Palette Preferences", .file = "palette.prefs",
    .editor = "SYS:Prefs/Palette",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Palette Preferences", .after = AFTER(after),
    .before_write = BEFORE(palette_before), .exit = EXIT(palette_exit),
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 Palette 44.16",
        "The 8 screen colours and the pens the system draws with, for 4-colour screens and for more colours (palette.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, Palette_OS39, "0.7 (28.11.2026)")
