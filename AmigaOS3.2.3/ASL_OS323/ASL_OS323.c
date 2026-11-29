/* ASL_OS323 - ASL.prefs as AmigaOS 3.2.3 Prefs/Asl 47.7 (22.3.2025) edits it: file requester position, size,
 * "override application" and sorting. Offsets "0x..." are in the original's single code hunk (hunk 0, 12228
 * bytes; hunk 1 is BSS); docs/asl-os323-spec-2026-11-24.md has the whole analysis. The file, the defaults, the
 * ranges and the gadget actions are the code of 3.1.4's Asl 45.4, so the page and keys are shared with ASL_OS314. */
#include "kit.h"
/* the chunk, keys, defaults (0x1378) and page (window 0x1662, gadgets 0x1966, actions 0x1eaa/0x1c70) */
#include "asl_os3x.h"

/* the file handling of the editor's frame: Save = ENVARC, then (window closed) ENV, nothing more after a failure
 * (0xbac); Use = ENV (0xbd2); every file it writes, ENV included, SetProtection(FIBF_EXECUTE) (0x2f0c); the PRHD
 * is read (6 bytes) but not checked (0x2e2a); an "ASL " chunk under 26 bytes = "Error processing IFF file"
 * (0x15ee); Restore = the settings after start-up (0xc3c); Last Saved without the file = an error (0xc2c); file
 * requester titles 51001/51002 (0x12e4, 0x1302) */
static const Module mod = {
    .name = "ASL_OS323", .title = "ASL", .version = "0.2", .kind = MK_IFF, .file = "ASL.prefs",
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 51001, .cat_save = 51002, .txt_load = "Load ASL Preferences", .txt_save = "Save ASL Preferences",
    .editor = "SYS:Prefs/Asl",
    .chunks = a4_ch, .nchunks = SIZEOF(a4_ch), .keys = a4_keys, .nkeys = SIZEOF(a4_keys),
    .init = a4_init,
    .categories = AP_CATEGORY_OS323,     /* an editor of AmigaOS 3.2.3: that category only */
    .page = PAGE(a4_page), .after = AFTER(a4_after), .exit = EXIT(a4_exit), .wintitle = "ASL Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Asl 47.7",
           "ASL file requester settings of AmigaOS 3.2.3 (ASL.prefs): its position, size, override and how the files are sorted.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, ASL_OS323, "0.2 (25.11.2026)")
