/* Input_OS323 - Input.prefs as AmigaOS 3.2.3 Input 47.9 edits it: mouse speed and acceleration, double-click
 * delay, key repeat delay and rate, keymap. The 3.2.3 editor keeps the file, defaults, values, events and live
 * effects of 3.1.4 (checked in its code, docs/input-os323-spec-2026-11-24.md; offsets in its only data-bearing
 * hunk, the code hunk 0), in a font-scaled GadTools V47 window, so the code is ../common/input_os3x.h with
 * IN3X_OS 323: the 3.1.4 page with the 3.2.3 frame widths. */
#include "kit.h"
#define IN3X_OS 323
#include "input_os3x.h"

static const Module mod = {
    /* "ENV:Sys/Input.prefs", "ENVARC:Sys/Input.prefs" (0x95e, 0x9a8) */
    .name = "Input_OS323", .title = "Input", .version = "0.3", .kind = MK_IFF, .file = "Input.prefs",
    .cat_load = 3002, .cat_save = 3003, .txt_load = "Load Input Preferences", .txt_save = "Save Input Preferences",
    .editor = "SYS:Prefs/Input",
    /* INPT under 44 bytes: error 4 (0x1a66); PRHD read, its version not checked (0x334a); every file written
     * with SetProtection(name, FIBF_EXECUTE) (0x342c), ENV: too */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .chunks = in3x_ch, .nchunks = SIZEOF(in3x_ch),
    .keys = in3x_keys, .nkeys = SIZEOF(in3x_keys),
    .init = in3x_init,                    /* the defaults of 0x199a: those of 3.1.4 */
    .categories = AP_CATEGORY_OS323,
    .page = PAGE(in3x_page), .wintitle = "Input Preferences", .after = AFTER(in3x_after),
    .before_write = BEFORE(in3x_before), .exit = EXIT(in3x_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Input 47.9",
           "Mouse speed and acceleration, double-click delay, key repeat delay and rate, and the keymap (Input.prefs), as AmigaOS 3.2.3's Input editor.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Input_OS323, "0.3 (28.11.2026)")
