/* Input_OS314 - Input.prefs as AmigaOS 3.1.4 Input 45.3 edits it: mouse speed and acceleration,
 * double-click delay, key repeat delay and rate, keymap. The 3.1.4 editor keeps the file, values, events
 * and live effects of 3.1 (checked in its code, docs/input-os314-spec-2026-11-24.md), so the code is
 * ../common/input_os3x.h with IN3X_OS 314: its own window layout and file name. */
#include "kit.h"
#define IN3X_OS 314
#include "input_os3x.h"

static const Module mod = {
    /* "ENV:Sys/Input.prefs", "ENVARC:Sys/Input.prefs" (0x6ec, 0x736): a capital I, 3.1 had input.prefs */
    .name = "Input_OS314", .title = "Input", .version = "0.3", .kind = MK_IFF, .file = "Input.prefs",
    .cat_load = 3002, .cat_save = 3003, .txt_load = "Load Input Preferences", .txt_save = "Save Input Preferences",
    .editor = "SYS:Prefs/Input",
    /* INPT under 44 bytes: error 4 (0x1482); PRHD read, version not checked (0x2b9c); every file written
     * with SetProtection(name, FIBF_EXECUTE) (0x2c96), ENV: too */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .chunks = in3x_ch, .nchunks = SIZEOF(in3x_ch),
    .keys = in3x_keys, .nkeys = SIZEOF(in3x_keys),
    .init = in3x_init,                    /* the defaults of 0x1398: those of 3.1 */
    .categories = AP_CATEGORY_OS314,
    .page = PAGE(in3x_page), .wintitle = "Input Preferences", .after = AFTER(in3x_after),
    .before_write = BEFORE(in3x_before), .exit = EXIT(in3x_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Input 45.3",
           "Mouse speed and acceleration, double-click delay, key repeat delay and rate, and the keymap (Input.prefs), as AmigaOS 3.1.4's Input editor.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Input_OS314, "0.3 (28.11.2026)")
