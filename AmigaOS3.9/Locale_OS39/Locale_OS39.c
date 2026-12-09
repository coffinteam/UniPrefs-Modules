/* Locale - locale.prefs: languages, country and time zone, as the AmigaOS 3.9 Locale editor (Prefs/Locale 44.18).
 * The editor is shared with Locale_OS35 (Locale 44.16): modules/common/locale_os3x9.h; L9_V4418 selects what the
 * 44.18 audit fixed (docs/locale-os39-spec-2026-11-24.md: country file errors, the zone text's width). */
#define L9_V4418 1
#include "kit.h"
#include "locale_os3x9.h"

static const Module mod = {
    .name = "Locale_OS39", .version = "0.7",
    L9_MODULE_FIELDS,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 Locale 44.18",
        "Preferred languages, country and time zone (locale.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, Locale_OS39, "0.7 (09.12.2026)")
