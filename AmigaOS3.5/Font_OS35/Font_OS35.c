/* Font_OS35 - font.prefs as AmigaOS 3.5 Prefs/Font 44.21 (30.9.99) edits it: the Workbench icon text, system
 * default text and screen text fonts. 44.21 is the direct predecessor of AmigaOS 3.9's 44.26: the data hunk is the
 * same (defaults, ReAction resource, getfont tags), the catalog strings and numbers are the same, and the code is
 * the same but for the preview's backdrop patterns, the AppIcon position and two NULL checks, none of which this
 * page draws or needs (docs/font-os35-spec-2026-11-24.md). So the code is Font_OS39's, ../common/font_os39.h;
 * only the descriptor's name, category, version and info differ. */
#include "kit.h"
#define FONT_44_26                     /* 44.21 has the same pen, preview and font-choice code (0x46c8, 0x3a50, 0x4cca) */
#include "font_os39.h"

static const Module mod = {
    .name = "Font_OS35", .title = "Fonts", .version = "0.3", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 1001, .cat_save = 1002, .txt_load = "Load Font Preferences", .txt_save = "Save Font Preferences", .file = "font.prefs",
    .editor = "SYS:Prefs/Font",
    .chunks = font_ch, .nchunks = SIZEOF(font_ch),
    .keys = font_keys, .nkeys = SIZEOF(font_keys),
    .init = font_init,
    .categories = AP_CATEGORY_OS35,
    .page = PAGE(page_font), .wintitle = "Font Preferences", .after = AFTER(font_follow),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Font 44.21",
           "The Workbench icon text, system default text and screen text fonts (font.prefs), as AmigaOS 3.5's Font editor.",
           "AmigaOS 3.5")
AP_MODULE(mod, Font_OS35, "0.3 (25.11.2026)")
