/* Time_OS30 - AmigaOS 3.0 Prefs/Time 39.1: the system date and time; Save also sets the battery-backed
 * clock. No settings file (MK_ACTION). The same load file as AmigaOS 3.1: all code is shared in
 * modules/common/time_os3x.h. Spec: docs/time-os31-os30-spec-2026-11-24.md.
 * CLI (0.2): UniPrefs Time_OS30 SAVE sets the battery and system clocks without a window, as the editor's
 * SAVE; FROM and USE are refused as its ReadArgs refuses them (RC 20). time_cli in time_os3x.h.
 */
#include "kit.h"
#include "time_os3x.h"

static const Module mod = {
    .name = "Time_OS30", .title = "Time", .version = "0.2", .kind = MK_ACTION, .editor = "SYS:Prefs/Time",
    .categories = AP_CATEGORY_OS30,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Time Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_time),
    .mflags = MF_EXT, .cli = time_cli,   /* the editor's CLI without a window */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 Time 39.1",
           "The system date and time on a calendar; Save also sets the battery-backed clock.",
           "AmigaOS 3.0")
AP_MODULE(mod, Time_OS30, "0.2 (25.11.2026)")
