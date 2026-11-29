/* Overscan_OS31 - overscan.prefs as AmigaOS 3.1 Prefs/Overscan 40.2 (Workbench 40.42) edits it: the text and
 * graphics overscan, the view position and the programmable sync of each monitor. The code shared with
 * Overscan_OS30 (AmigaOS 3.0 Prefs/Overscan 39.2, another load file) is in modules/common/overscan_os3x.h.
 * Spec: docs/overscan-os31-os30-spec-2026-11-24.md.
 * CLI (0.2): UniPrefs Overscan_OS31 [FROM=file] USE|SAVE reads FROM (or the ENV: file)
 * and writes ENV: (USE) or ENVARC: then ENV: (SAVE) without a window, as the editor's CLI
 * (overscan_cli in overscan_os3x.h).
 */
#include "kit.h"
#define O3X_V31 1
#include "overscan_os3x.h"

static const Module mod = {
    .name = "Overscan_OS31", .title = "Overscan", .version = "0.3", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Overscan", .file = "overscan.prefs",
    .categories = AP_CATEGORY_OS31,      /* an editor of AmigaOS 3.1: that category only */
    .page = PAGE(page), .wintitle = "Overscan Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_prefs),
    .mflags = MF_EXT, .cli = overscan_cli,   /* the editor's CLI without a window */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 Overscan 40.2",
           "Text and graphics overscan, view position and programmable sync of each monitor, as AmigaOS 3.1 sets them (overscan.prefs).",
           "AmigaOS 3.1")
AP_MODULE(mod, Overscan_OS31, "0.3 (28.11.2026)")
