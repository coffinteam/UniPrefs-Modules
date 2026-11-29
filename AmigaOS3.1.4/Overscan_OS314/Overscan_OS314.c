/* Overscan_OS314 - Overscan.prefs as AmigaOS 3.1.4 Prefs/Overscan 45.4 (2.9.2018, also in 3.1.4.1) edits it:
 * the text and graphics overscan, the view position and the programmable sync of each monitor. 45.4 is the
 * AmigaOS 3.1 editor (40.2) rebuilt, with the same file, records, defaults and edit screen; the code shared with
 * Overscan_OS31 is in modules/common/overscan_os3x.h (O3X_V314 for the differences).
 * Spec: docs/overscan-os314-spec-2026-11-24.md.
 * CLI (0.2): UniPrefs Overscan_OS314 [FROM=file] USE|SAVE reads FROM (or the ENV: file)
 * and writes ENV: (USE) or ENVARC: then ENV: (SAVE) without a window, as the editor's CLI
 * (overscan_cli in overscan_os3x.h).
 */
#include "kit.h"
#define O3X_V31 1
#define O3X_V314 1
#include "overscan_os3x.h"

static const Module mod = {
    .name = "Overscan_OS314", .title = "Overscan", .version = "0.3", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Overscan", .file = "Overscan.prefs",
    .categories = AP_CATEGORY_OS314,     /* an editor of AmigaOS 3.1.4: that category only */
    .page = PAGE(page), .wintitle = "Overscan Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_prefs),
    .mflags = MF_EXT, .cli = overscan_cli,   /* the editor's CLI without a window */
    .cat_load = 5001, .cat_save = 5002,  /* the file requesters' titles (314:0xf42, 0xf60) */
    .txt_load = "Load Overscan Preferences", .txt_save = "Save Overscan Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Overscan 45.4",
           "Text and graphics overscan, view position and programmable sync of each monitor, as AmigaOS 3.1.4 sets them (Overscan.prefs).",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Overscan_OS314, "0.3 (28.11.2026)")
