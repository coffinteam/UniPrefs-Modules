/* Input_OS31 - input.prefs as AmigaOS 3.1 Input 40.2 edits it: mouse speed and acceleration,
 * double-click delay, key repeat delay and rate, keymap. The code is in ../common/input_os3x.h,
 * shared with Input_OS30 (docs/input-os31-os30-spec-2026-11-24.md). */
#include "kit.h"
#include "input_os3x.h"

static const Module mod = {
    .name = "Input_OS31", .title = "Input", .version = "0.3", .kind = MK_IFF, .file = "input.prefs",
    .cat_load = 3002, .cat_save = 3003, .txt_load = "Load Input Preferences", .txt_save = "Save Input Preferences",
    .editor = "SYS:Prefs/Input",
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,                 /* an INPT chunk under 44 bytes: an IFF error (0x15dc) */
    .chunks = in3x_ch, .nchunks = SIZEOF(in3x_ch),
    .keys = in3x_keys, .nkeys = SIZEOF(in3x_keys),
    .init = in3x_init,
    .categories = AP_CATEGORY_OS31,       /* a base AmigaOS editor: that category only */
    .page = PAGE(in3x_page), .wintitle = "Input Preferences", .after = AFTER(in3x_after),
    .before_write = BEFORE(in3x_before), .exit = EXIT(in3x_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 Input 40.2",
           "Mouse speed and acceleration, double-click delay, key repeat delay and rate, and the keymap (input.prefs), as AmigaOS 3.1's Input editor.",
           "AmigaOS 3.1")
AP_MODULE(mod, Input_OS31, "0.3 (28.11.2026)")
