/* Font_OS314 - font.prefs as AmigaOS 3.1.4 Prefs/Font 45.1 edits it: the Workbench icon text, system default
 * text and screen text fonts. 45.1 is a rebuild of the 3.1 editor 40.2 with the same logic, checked function by
 * function in the 45.1 code: the same defaults, file (518 bytes, three FONT chunks), window, gadget and menu
 * tables, font requester and pen mapping, and the same catalog numbers. The code is shared with Font_OS31 and
 * Font_OS30 (modules/common/font_os3x.h). 45.1 asks DOS for "ENV:Sys/Font.prefs" (code 0x6ee) where 40.2 asks
 * for "font.prefs": the same file on AmigaDOS (names are not case-sensitive), only a file created new gets the
 * capital F; the module keeps "font.prefs" (F3X_FILE) like every module of that file (spec section 2, open point 1).
 * Spec: docs/font-os314-spec-2026-11-24.md. */
#include "kit.h"
#define F3X_OS 314
#define F3X_FILE "Font.prefs"          /* 45.1 asks for ENV:Sys/Font.prefs (0x6ee, 0x738); a new file gets this name */
#include "font_os3x.h"

static const Module mod = {
    .name = "Font_OS314", .title = "Fonts", .version = "0.2",
    FONT3_COMMON,
    .categories = AP_CATEGORY_OS314,     /* an editor of AmigaOS 3.1.4: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Font 45.1",
           "The Workbench icon text, system default text and screen text fonts of AmigaOS 3.1.4 (font.prefs).",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Font_OS314, "0.2 (25.11.2026)")
