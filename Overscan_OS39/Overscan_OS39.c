/* Overscan_OS39 - overscan.prefs as AmigaOS 3.9 Prefs/Overscan 45.1 (27.11.2000) edits it: one OSCN chunk a
 * monitor (its preferred mode) with the text and graphics overscan, the view position and the programmable
 * sync. Spec: docs/overscan-os39-spec-2026-11-24.md (addresses = 45.1's code hunk 0, "D:" its data hunk 1):
 *  - monitors 0x1d06, names 0x1f92, sizes and ghosting 0x27e8, Workbench monitor first 0x2906,
 *  - writer 0xbfa + 0x2ad6, reader 0xa64 + 0x2c92 + 0x23a4, messages 0xf34, defaults 0x2e34,
 *    menus 0x2dcc/0x2dea/0x2dfc, Save 0x2c52, Use 0x2c78,
 *  - the edit screen 0x43fe (handles 0x3328-0x3a24, readouts 0x3d2e, commit 0x3b1e, events 0x40e6).
 * The screen's colours are the editor's table (copied, common/overscan_os3x9.h); the sync arrows' outlines are
 * UniPrefs' own (common/overscan_art.h): nothing is read from the editor.
 * CLI (0.9): UniPrefs Overscan_OS39 [FROM=file] USE|SAVE reads FROM (or the ENV: file)
 * and writes ENV: (USE) or ENVARC: then ENV: (SAVE) without a window, as the editor's CLI
 * (overscan39_cli in overscan_os3x9.h).
 */
#include "kit.h"

/* the code: modules/common/overscan_os3x9.h (shared with Overscan_OS35) */
#include "overscan_os3x9.h"

static const Module mod = {
    .name = "Overscan_OS39", .title = "Overscan", .version = "0.10", .kind = MK_ACTION, .editor = "SYS:Prefs/Overscan",
    .file = "overscan.prefs",            /* 0x2bac, 0x2bc3 */
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Overscan Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_prefs),
    .mflags = MF_EXT, .cli = overscan39_cli,   /* the editor's CLI without a window */
    .cat_load = 5001, .cat_save = 5002,  /* the file requesters' titles (0xefa) */
    .txt_load = "Load Overscan Preferences", .txt_save = "Save Overscan Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 Overscan 45.1",
        "Text and graphics overscan, view position and programmable sync of each monitor (overscan.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, Overscan_OS39, "0.10 (28.11.2026)")
