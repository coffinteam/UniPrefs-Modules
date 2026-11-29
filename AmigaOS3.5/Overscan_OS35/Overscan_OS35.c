/* Overscan_OS35 - overscan.prefs as AmigaOS 3.5 Prefs/Overscan 44.13 (30.9.99) edits it: one OSCN chunk a
 * monitor (its preferred mode) with the text and graphics overscan, the view position and the programmable
 * sync. 44.13 is the program of AmigaOS 3.9's 45.1 built by another compiler: the code is shared with
 * Overscan_OS39 in modules/common/overscan_os3x9.h (O3X9_V35 for the differences: the IFF reader's rules and
 * messages, unsigned sync limits, the edit screen's data in 44.13's data hunk).
 * Spec: docs/overscan-os35-spec-2026-11-24.md.
 * CLI (0.2): UniPrefs Overscan_OS35 [FROM=file] USE|SAVE reads FROM (or the ENV: file)
 * and writes ENV: (USE) or ENVARC: then ENV: (SAVE) without a window, as the editor's CLI
 * (overscan39_cli in overscan_os3x9.h).
 */
#include "kit.h"
#define O3X9_V35 1
#include "overscan_os3x9.h"

static const Module mod = {
    .name = "Overscan_OS35", .title = "Overscan", .version = "0.3", .kind = MK_ACTION, .editor = "SYS:Prefs/Overscan",
    .file = "overscan.prefs",            /* 35:0x2fd7, 0x2fee */
    .categories = AP_CATEGORY_OS35,      /* an editor of AmigaOS 3.5: that category only */
    .page = PAGE(page), .wintitle = "Overscan Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_prefs),
    .mflags = MF_EXT, .cli = overscan39_cli,   /* the editor's CLI without a window */
    .cat_load = 5001, .cat_save = 5002,  /* the file requesters' titles (35:0xfd4) */
    .txt_load = "Load Overscan Preferences", .txt_save = "Save Overscan Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Overscan 44.13",
           "Text and graphics overscan, view position and programmable sync of each monitor, as AmigaOS 3.5 sets them (overscan.prefs).",
           "AmigaOS 3.5")
AP_MODULE(mod, Overscan_OS35, "0.3 (28.11.2026)")
