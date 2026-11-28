/* Font_OS323 - Font.prefs as AmigaOS 3.2.3 Prefs/Font 47.13 edits it: the Workbench icon text, system default
 * text and screen text fonts. 47.13 keeps the file, defaults, page, font requester checks and pen mapping of
 * 3.1.4's 45.1 (checked function by function in the 47.13 code), so the code is shared with Font_OS314/OS31/OS30
 * (modules/common/font_os3x.h, F3X_OS 323): the differences are byte 19 of each FONT chunk, now fp_SpecialDrawMode
 * (the icon text's Normal/Outline/Shadow from the V47 font requester, key IconSpecialMode), asl's own draw mode
 * list (Text, Text+Field, Complement) and the 47-character cut of the text lines.
 * Spec: docs/font-os323-spec-2026-11-24.md (offsets in the 47.13 code hunk). */
#include "kit.h"
#define F3X_OS 323
#define F3X_FILE "Font.prefs"          /* 47.13 asks for ENV:Sys/Font.prefs (0x964, 0x1540) and ENVARC: (0x9ae) */
#include "font_os3x.h"

static const Module mod = {
    .name = "Font_OS323", .title = "Fonts", .version = "0.2",
    FONT3_COMMON,
    .categories = AP_CATEGORY_OS323,     /* an editor of AmigaOS 3.2.3: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Font 47.13",
           "The Workbench icon text, system default text and screen text fonts of AmigaOS 3.2.3 (Font.prefs), "
           "with the icon text's special mode (Normal, Outline, Shadow).",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Font_OS323, "0.2 (25.11.2026)")
