/* Input - input.prefs: mouse, double-click, key repeat, keymap; page like Input 45.1. The code is in
 * ../common/input_os3x9.h, shared with Input_OS35 (AmigaOS 3.5 Input 44.16, the same program).
 * Spec: docs/input-os39-spec-2026-11-24.md. "ENV:Sys/input.prefs", "ENVARC:Sys/input.prefs" (0x118a, 0x2f60);
 * no flags: ENVARC then ENV, stop on failure (0x2fec); e cleared but on ENV: (0xcfc); PRHD version 0 only
 * (0xb6e); an INPT under 44 bytes ignored, a longer one gives its first 44 (0x304e). */
#include "kit.h"
#include "input_os3x9.h"

static const Module mod = {
    .name = "Input_OS39", .title = "Input", .version = "0.10", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 3002, .cat_save = 3003, .txt_load = "Load Input Preferences", .txt_save = "Save Input Preferences", .file = "input.prefs",
    .editor = "SYS:Prefs/Input",
    .chunks = input_ch, .nchunks = SIZEOF(input_ch),
    .keys = input_keys, .nkeys = SIZEOF(input_keys),
    .init = input_init,                  /* the 44 bytes of data 0x2b8 (0x3130, start-up 0x32e2) */
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page_input), .wintitle = "Input Preferences", .after = AFTER(input_after),
    .before_write = BEFORE(input_before), .exit = EXIT(input_exit),
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 Input 45.1",
        "Mouse speed and acceleration, double-click time, key repeat delay and rate, and the keymap (input.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, Input_OS39, "0.10 (27.12.2026)")
