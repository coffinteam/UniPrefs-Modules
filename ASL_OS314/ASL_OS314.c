/* ASL_OS314 - ASL.prefs as AmigaOS 3.1.4 Prefs/Asl 45.4 (29.4.2018) edits it: file requester position, size,
 * "override application" and sorting. Offsets "0x..." are in the code hunk (hunk 0) of the original, "data 0x..."
 * in its data hunk (hunk 1); docs/asl-os314-spec-2026-11-24.md has the whole analysis. */
#include "kit.h"
/* the chunk, keys, defaults and page: shared with ASL_OS323 (the same code in Asl 47.7) */
#include "asl_os3x.h"

/* the file handling of the editor's frame: Save = ENVARC, then (window closed) ENV, nothing more after a failure
 * (0x92c); Use = ENV (0x958); every file it writes SetProtection(FIBF_EXECUTE) (0x2742); any PRHD accepted, not
 * checked (0x2648); an "ASL " chunk under 26 bytes = "Error processing IFF file" (0x1040); Restore = the settings
 * after start-up (0x9d0); Last Saved without the file = an error (0x9bc); file requester titles 51001/51002 */
static const Module mod = {
    .name = "ASL_OS314", .title = "ASL", .version = "0.2", .kind = MK_IFF, .file = "ASL.prefs",
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 51001, .cat_save = 51002, .txt_load = "Load ASL Preferences", .txt_save = "Save ASL Preferences",
    .editor = "SYS:Prefs/Asl",
    .chunks = a4_ch, .nchunks = SIZEOF(a4_ch), .keys = a4_keys, .nkeys = SIZEOF(a4_keys),
    .init = a4_init,
    .categories = AP_CATEGORY_OS314,     /* an editor of AmigaOS 3.1.4: that category only */
    .page = PAGE(a4_page), .after = AFTER(a4_after), .exit = EXIT(a4_exit), .wintitle = "ASL Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Asl 45.4",
           "ASL file requester settings of AmigaOS 3.1.4 (ASL.prefs): its position, size, override and how the files are sorted.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, ASL_OS314, "0.2 (25.11.2026)")
