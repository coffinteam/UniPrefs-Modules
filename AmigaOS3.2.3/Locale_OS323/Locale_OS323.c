/* Locale_OS323 - Locale.prefs as the AmigaOS 3.2.3 Locale editor (Prefs/Locale 47.14) writes it: preferred
 * languages, country and time zone. 47.14 is 45.2 (AmigaOS 3.1.4) on the AmigaOS 3.2 prefs framework: the
 * same file, defaults, lists, map and zones; the shared code is modules/common/locale_os3x.h with L3_OS 323
 * (data offsets, catalog number 29, 60-byte zone text), every fact with its 47.14 offset in
 * docs/locale-os323-spec-2026-11-24.md. */
#include "kit.h"
#define L3_OS 323
#include "locale_os3x.h"

static const Module mod = {
    .name = "Locale_OS323", .version = "0.5",
    L3_MODULE_FIELDS,
    .categories = AP_CATEGORY_OS323,     /* a base AmigaOS editor: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Locale 47.14",
           "Preferred languages, country and time zone (Locale.prefs), as the AmigaOS 3.2.3 Locale editor.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Locale_OS323, "0.5 (09.12.2026)")
