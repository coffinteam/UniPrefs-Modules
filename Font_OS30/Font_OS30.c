/* Font_OS30 - font.prefs as AmigaOS 3.0 Prefs/Font 39.2 (Workbench 39.29) edits it: the Workbench icon text,
 * system default text and screen text fonts. Keys, defaults and page are shared with Font_OS31
 * (modules/common/font_os3x.h); 39.2 gives the font requester the icon text pens as stored, with no pen list.
 * Spec: docs/font-os31-os30-spec-2026-11-24.md. */
#include "kit.h"
#define F3X_OS 30
#include "font_os3x.h"

static const Module mod = {
    .name = "Font_OS30", .title = "Fonts", .version = "0.2",
    FONT3_COMMON,
    .categories = AP_CATEGORY_OS30,      /* an editor of AmigaOS 3.0: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 Font 39.2",
           "The Workbench icon text, system default text and screen text fonts of AmigaOS 3.0 (font.prefs).",
           "AmigaOS 3.0")
AP_MODULE(mod, Font_OS30, "0.2 (25.11.2026)")
