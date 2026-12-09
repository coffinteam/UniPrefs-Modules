/* Locale_OS314 - Locale.prefs as the AmigaOS 3.1.4 Locale editor (Prefs/Locale 45.2) writes it: preferred
 * languages, country and time zone. 45.2 is the 3.1 editor (39.1) rebuilt; the shared code is
 * modules/common/locale_os3x.h with L3_OS 314 (file name, data offsets, zone drawing), every fact with its
 * 45.2 offset in docs/locale-os314-spec-2026-11-24.md. */
#include "kit.h"
#define L3_OS 314
#include "locale_os3x.h"

static const Module mod = {
    .name = "Locale_OS314", .version = "0.5",
    L3_MODULE_FIELDS,
    .categories = AP_CATEGORY_OS314,     /* a base AmigaOS editor: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Locale 45.2",
           "Preferred languages, country and time zone (Locale.prefs), as the AmigaOS 3.1.4 Locale editor.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Locale_OS314, "0.5 (09.12.2026)")
