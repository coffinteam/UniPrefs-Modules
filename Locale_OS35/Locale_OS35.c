/* Locale_OS35 - locale.prefs as the AmigaOS 3.5 Locale editor (Prefs/Locale 44.16) writes it: preferred
 * languages, country and time zone. 44.16 is the same program as AmigaOS 3.9's 44.18 (only the map image's
 * BITMAP_Masking tag and $VER differ), so the code is modules/common/locale_os3x9.h, shared with Locale_OS39;
 * every fact with its 44.16 offset in docs/locale-os35-spec-2026-11-24.md. */
#define L9_V4418 1                     /* 44.16 has the same code (time zone text, country file errors, refused country kept out) */
#include "kit.h"
#include "locale_os3x9.h"

static const Module mod = {
    .name = "Locale_OS35", .version = "0.3",
    L9_MODULE_FIELDS,
    .categories = AP_CATEGORY_OS35,      /* a base AmigaOS editor: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Locale 44.16",
           "Preferred languages, country and time zone (locale.prefs), as the AmigaOS 3.5 Locale editor.",
           "AmigaOS 3.5")
AP_MODULE(mod, Locale_OS35, "0.3 (25.11.2026)")
