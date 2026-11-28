/* Palette_OS30 - palette.prefs: the 8 screen colours and the pens the system draws with, for 4-colour screens
 * and for more colours; page like AmigaOS 3.0 Palette 39.6. The editor's behaviour, its bugs and what is done
 * instead: modules/common/palette_os3x.h and docs/palette-os31-os30-spec-2026-11-24.md. */
#include "kit.h"
#define PAL3_V31 0
#include "palette_os3x.h"

static const Module mod = {
    .name = "Palette_OS30", .title = "Palette", .version = "0.3", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 20003, .cat_save = 20004, .txt_load = "Load Palette Preferences", .txt_save = "Save Palette Preferences",
    .file = "palette.prefs", .editor = PAL3_EDITOR,
    .chunks = pal3_ch, .nchunks = SIZEOF(pal3_ch),
    .keys = pal3_keys, .nkeys = SIZEOF(pal3_keys),
    .init = pal3_init,
    .categories = AP_CATEGORY_OS30,      /* an editor of that OS: that category only */
    .page = PAGE(pal3_page), .wintitle = "Palette Preferences", .after = AFTER(pal3_after),
    .before_write = BEFORE(pal3_before), .exit = EXIT(pal3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 Palette 39.6",
           "The 8 screen colours and the pens the system draws with, for 4-colour screens and for more colours (palette.prefs), as the AmigaOS 3.0 editor.",
           "AmigaOS 3.0")
AP_MODULE(mod, Palette_OS30, "0.3 (28.11.2026)")
