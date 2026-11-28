/* Font - font.prefs: icon, system and screen fonts; page like Font 44.26. The code is ../common/font_os39.h,
 * shared with Font_OS35 (AmigaOS 3.5's Font 44.21 has the same code for this page).
 * docs/font-os39-spec-2026-11-24.md; FONT_44_26 turns on what that audit fixed. */
#include "kit.h"
#define FONT_44_26
#include "font_os39.h"

static const Module mod = {
    .name = "Font_OS39", .title = "Fonts", .version = "0.6", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 1001, .cat_save = 1002, .txt_load = "Load Font Preferences", .txt_save = "Save Font Preferences", .file = "font.prefs",
    .editor = "SYS:Prefs/Font",
    .chunks = font_ch, .nchunks = SIZEOF(font_ch),
    .keys = font_keys, .nkeys = SIZEOF(font_keys),
    .init = font_init,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page_font), .wintitle = "Font Preferences", .after = AFTER(font_follow),
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 Font 44.26",
        "The icon, system and screen fonts (font.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, Font_OS39, "0.6 (25.11.2026)")
