/* Font_OS31 - font.prefs as AmigaOS 3.1 Prefs/Font 40.2 (Workbench 40.42) edits it: the Workbench icon text,
 * system default text and screen text fonts. Keys, defaults and page are shared with Font_OS30
 * (modules/common/font_os3x.h); 40.2 differs from 39.2 only in its font requester (the icon text pens mapped
 * to the screen's last four colours). Spec: docs/font-os31-os30-spec-2026-11-24.md. */
#include "kit.h"
#define F3X_OS 31
#include "font_os3x.h"

static const Module mod = {
    .name = "Font_OS31", .title = "Fonts", .version = "0.2",
    FONT3_COMMON,
    .categories = AP_CATEGORY_OS31,      /* an editor of AmigaOS 3.1: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 Font 40.2",
           "The Workbench icon text, system default text and screen text fonts of AmigaOS 3.1 (font.prefs).",
           "AmigaOS 3.1")
AP_MODULE(mod, Font_OS31, "0.2 (25.11.2026)")
