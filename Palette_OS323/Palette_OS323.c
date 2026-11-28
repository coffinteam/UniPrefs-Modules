/* Palette_OS323 - Palette.prefs as AmigaOS 3.2.3 Palette 47.22 (22.3.2025) edits it: the 8 screen colours and the
 * pens the system draws with, for 4-colour screens and for more colours. 47.22 descends from 3.1's editor: the same
 * file frame, colours, presets of 3.1 and 8-colour pen coding; new are a 13th pen in each set (pen 12, "Menu
 * Bright Edges"; "Menu Dark Edges" = BARTRIMPEN is edited on its own and no longer written as Menu text), a reader
 * that completes the files of 12 pens, a Magic preset and eight NewLook presets, a font-sensitive window and a new
 * sample (docs/palette-os323-spec-2026-11-24.md, offsets C+0x.. in its only code hunk).
 * The code is ../common/palette_os3x.h with PAL3_V31 = 1 and PAL3_V47 = 1; the original's bugs and what is done
 * instead are listed there and in the spec. */
#include "kit.h"
#define PAL3_V31 1
#define PAL3_V47 1
#include "palette_os3x.h"

static const Module mod = {
    .name = "Palette_OS323", .title = "Palette", .version = "0.3", .kind = MK_IFF,
    /* PALT of another size: error 4 (C+0x1c68); PRHD read (6 bytes), contents not checked (C+0x5aa6); every file
     * written with SetProtection(name, FIBF_EXECUTE) (C+0x5b80), ENV: too; a file of 12 pens completed after
     * every read (C+0x1c34) */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD, .xflags = XF_OS3X_READER,
    .cat_load = 20003, .cat_save = 20004, .txt_load = "Load Palette Preferences", .txt_save = "Save Palette Preferences",
    .file = "Palette.prefs", .editor = PAL3_EDITOR,
    .chunks = pal3_ch, .nchunks = SIZEOF(pal3_ch),
    .keys = pal3_keys, .nkeys = SIZEOF(pal3_keys),
    .init = pal3_init,                    /* InitEdData C+0x19cc */
    .categories = AP_CATEGORY_OS323,
    .page = PAGE(pal3_page), .wintitle = "Palette Preferences", .after = AFTER(pal3_after),
    .before_write = BEFORE(pal3_before), .exit = EXIT(pal3_exit),
    .after_load = pal3_afterload,
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Palette 47.22",
           "The 8 screen colours and the 13 pens the system draws with, menu edges included, for 4-colour screens and for more (Palette.prefs), as AmigaOS 3.2.3's Palette editor.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Palette_OS323, "0.3 (28.11.2026)")
