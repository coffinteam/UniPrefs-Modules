/* Time - the date and time of the system clock, and of the battery-backed
 * clock on Save. No settings file (MK_ACTION). Page laid out like the 3.9
 * Time editor: year, month, a calendar, hours and minutes, the result.
 * The code is shared with Time_OS35 (AmigaOS 3.5 Time 44.12): modules/common/time_os3x9.h.
 * Spec: docs/time-os39-spec-2026-11-24.md.
 * CLI (0.6): UniPrefs Time_OS39 SAVE sets the system and battery clocks without a window, as the editor's
 * SAVE; without SAVE (FROM, USE) nothing is set: the editor opens its window there. time39_cli in time_os3x9.h.
 */
#include "kit.h"
#include "time_os3x9.h"

static const Module mod = {
    .name = "Time_OS39", .title = "Time", .version = "0.6", .kind = MK_ACTION, .editor = "SYS:Prefs/Time",
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Time Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_time),
    .mflags = MF_EXT, .cli = time39_cli,   /* the editor's CLI without a window */
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 Time 44.15",
        "The system date and time; Save also sets the battery-backed clock.",
           "AmigaOS 3.9")
AP_MODULE(mod, Time_OS39, "0.6 (25.11.2026)")
