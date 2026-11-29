/* Input_OS35 - input.prefs as AmigaOS 3.5 Input 44.16 edits it: mouse speed and acceleration, double-click
 * delay, key repeat delay and rate, keymap. 44.16 is the same ReAction program as AmigaOS 3.9's 45.1 (same
 * GUI resource, file code, defaults, ranges and events); the code is ../common/input_os3x9.h with
 * INPUT_OS35 for the time texts and the test field's keymap. Spec: docs/input-os35-spec-2026-11-24.md. */
#define INPUT_OS35
#include "kit.h"
#include "input_os3x9.h"

static const Module mod = {
    /* "ENV:Sys/input.prefs", "ENVARC:Sys/input.prefs" (C:0x360a, C:0x361e); requester titles 3002/3003 */
    .name = "Input_OS35", .title = "Input", .version = "0.4", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .file = "input.prefs",
    .cat_load = 3002, .cat_save = 3003, .txt_load = "Load Input Preferences", .txt_save = "Save Input Preferences",
    .editor = "SYS:Prefs/Input",
    /* no flags: ENVARC then ENV, stop on failure (C:0x32fc); e cleared but on ENV: (C:0xdcc); PRHD version 0
     * only (C:0xc22); an INPT under 44 bytes ignored (C:0x3354) */
    .chunks = input_ch, .nchunks = SIZEOF(input_ch),
    .keys = input_keys, .nkeys = SIZEOF(input_keys),
    .init = input_init,                   /* the defaults of D:0x2b8 (C:0x33f4): those of 45.1 */
    .categories = AP_CATEGORY_OS35,       /* a base AmigaOS editor: that category only */
    .page = PAGE(page_input), .wintitle = "Input Preferences", .after = AFTER(input_after),
    .before_write = BEFORE(input_before), .exit = EXIT(input_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Input 44.16",
           "Mouse speed and acceleration, double-click delay, key repeat delay and rate, and the keymap (input.prefs), as AmigaOS 3.5's Input editor.",
           "AmigaOS 3.5")
AP_MODULE(mod, Input_OS35, "0.4 (28.11.2026)")
