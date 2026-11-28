/* Locale_OS31 - locale.prefs as the AmigaOS 3.1 Locale editor (Prefs/Locale 39.1) writes it: preferred
 * languages, country and time zone. The editor, its behaviour and its bugs are in modules/common/locale_os3x.h
 * and docs/locale-os31-os30-spec-2026-11-24.md; AmigaOS 3.0 ships the same binary (Locale_OS30). */
#include "kit.h"
#include "locale_os3x.h"

static const Module mod = {
    .name = "Locale_OS31", .version = "0.5",
    L3_MODULE_FIELDS,
    .categories = AP_CATEGORY_OS31,      /* a base AmigaOS editor: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 Locale 39.1",
           "Preferred languages, country and time zone (locale.prefs), as the AmigaOS 3.1 Locale editor.",
           "AmigaOS 3.1")
AP_MODULE(mod, Locale_OS31, "0.5 (28.11.2026)")
