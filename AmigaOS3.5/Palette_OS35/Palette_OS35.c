/* Palette_OS35 - palette.prefs as AmigaOS 3.5 Palette 44.16 (30.9.99) edits it: the 8 screen colours and the
 * pens the system draws with, for 4-colour screens and for more colours. AmigaOS 3.5's Prefs/Palette is
 * byte-identical to AmigaOS 3.9's (MD5 a7938865a944e77f6606e06737744a3f, 43564 bytes;
 * docs/palette-os35-spec-2026-11-24.md), so the code is Palette_OS39's, ../common/palette_os39.h; only the
 * descriptor's name, category, version and info differ. */
#include "kit.h"
#include "palette_os39.h"

static const Module mod = {
    .name = "Palette_OS35", .title = "Palette", .version = "0.4", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 20001, .cat_save = 20002, .txt_load = "Load Palette Preferences", .txt_save = "Save Palette Preferences", .file = "palette.prefs",
    .editor = "SYS:Prefs/Palette",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .categories = AP_CATEGORY_OS35,
    .page = PAGE(page), .wintitle = "Palette Preferences", .after = AFTER(after),
    .before_write = BEFORE(palette_before), .exit = EXIT(palette_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Palette 44.16",
           "The 8 screen colours and the pens the system draws with, for 4-colour screens and for more colours (palette.prefs), as AmigaOS 3.5's Palette editor.",
           "AmigaOS 3.5")
AP_MODULE(mod, Palette_OS35, "0.4 (28.11.2026)")
