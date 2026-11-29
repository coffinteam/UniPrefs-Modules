/* Palette_OS314 - Palette.prefs as AmigaOS 3.1.4 Palette 45.1 (18.2.2018) edits it: the 8 screen colours and the
 * pens the system draws with, for 4-colour screens and for more colours. 45.1 is the 3.1 editor (40.2) built
 * again: the same reader, writer, defaults, presets, menus, gadget tables (data hunk 0..0x5d4 byte-identical but
 * one relocated pointer), screen and window rules, checked in its code (docs/palette-os314-spec-2026-11-24.md).
 * Only the file name changed: "ENV:Sys/Palette.prefs" (code 0x6d2), "ENVARC:Sys/Palette.prefs" (0x71e).
 * So the code is ../common/palette_os3x.h with PAL3_V31 = 1; the original's bugs and what is done instead are
 * listed there and in the spec. */
#include "kit.h"
#define PAL3_V31 1
#include "palette_os3x.h"

static const Module mod = {
    .name = "Palette_OS314", .title = "Palette", .version = "0.3", .kind = MK_IFF,
    /* PALT under 400 bytes: error 4 (0x1294); PRHD read, contents not checked (0x4da0); every file written
     * with SetProtection(name, FIBF_EXECUTE) (0x4e9a), ENV: too */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 20003, .cat_save = 20004, .txt_load = "Load Palette Preferences", .txt_save = "Save Palette Preferences",
    .file = "Palette.prefs", .editor = PAL3_EDITOR,
    .chunks = pal3_ch, .nchunks = SIZEOF(pal3_ch),
    .keys = pal3_keys, .nkeys = SIZEOF(pal3_keys),
    .init = pal3_init,                    /* InitEdData 0x1034: the defaults of 3.1 */
    .categories = AP_CATEGORY_OS314,
    .page = PAGE(pal3_page), .wintitle = "Palette Preferences", .after = AFTER(pal3_after),
    .before_write = BEFORE(pal3_before), .exit = EXIT(pal3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Palette 45.1",
           "The 8 screen colours and the pens the system draws with, for 4-colour screens and for more colours (Palette.prefs), as AmigaOS 3.1.4's Palette editor.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Palette_OS314, "0.3 (28.11.2026)")
