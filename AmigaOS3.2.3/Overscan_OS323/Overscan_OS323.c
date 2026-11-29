/* Overscan_OS323 - Overscan.prefs as AmigaOS 3.2.3 Prefs/Overscan 47.13 (22.3.2025) edits it: the text and
 * graphics overscan, the view position and the programmable sync of each monitor. 47.13 is the 3.1.4 editor (45.4)
 * rebuilt on the 3.2 preferences framework (GadTools V47 font-scaled window, AmigaGuide help, iconify), with the
 * same file, records, defaults, fitting and edit screen; the code shared with Overscan_OS314 and Overscan_OS31 is
 * in modules/common/overscan_os3x.h (O3X_V323 for the differences). Offsets "323:0x..." are in the original's
 * single code hunk (hunk 0; hunk 1 is BSS). Spec: docs/overscan-os323-spec-2026-11-24.md.
 * CLI (0.2): UniPrefs Overscan_OS323 [FROM=file] USE|SAVE reads FROM (or the ENV: file)
 * and writes ENV: (USE) or ENVARC: then ENV: (SAVE) without a window, as the editor's CLI
 * (overscan_cli in overscan_os3x.h).
 */
#include "kit.h"
#define O3X_V31 1
#define O3X_V314 1
#define O3X_V323 1
#include "overscan_os3x.h"

static const Module mod = {
    .name = "Overscan_OS323", .title = "Overscan", .version = "0.3", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Overscan", .file = "Overscan.prefs",   /* 323:0x960, 0x9ae */
    .categories = AP_CATEGORY_OS323,     /* an editor of AmigaOS 3.2.3: that category only */
    .page = PAGE(page), .wintitle = "Overscan Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_prefs),
    .mflags = MF_EXT, .cli = overscan_cli,   /* the editor's CLI without a window */
    .cat_load = 5001, .cat_save = 5002,  /* the file requesters' titles (323:0x12e6, 0x1304) */
    .txt_load = "Load Overscan Preferences", .txt_save = "Save Overscan Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Overscan 47.13",
           "Text and graphics overscan, view position and programmable sync of each monitor, as AmigaOS 3.2.3 sets them (Overscan.prefs).",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Overscan_OS323, "0.3 (28.11.2026)")
