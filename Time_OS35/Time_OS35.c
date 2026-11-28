/* Time_OS35 - AmigaOS 3.5 Prefs/Time 44.12: the system date and time; Save also sets the battery-backed clock.
 * No settings file (MK_ACTION). 44.12 is the same ReAction editor as AmigaOS 3.9's 44.15 but for three places,
 * compared instruction by instruction: all code is shared in modules/common/time_os3x9.h, with TIME_OS35 for
 * the one visible difference (Save is not ghosted without a battery-backed clock).
 * Spec: docs/time-os35-spec-2026-11-24.md.
 * CLI (0.3): UniPrefs Time_OS35 SAVE sets the system and battery clocks without a window, as the editor's
 * SAVE; without SAVE (FROM, USE) nothing is set: the editor opens its window there. time39_cli in time_os3x9.h.
 */
#define TIME_OS35
#include "kit.h"
#include "time_os3x9.h"

static const Module mod = {
    .name = "Time_OS35", .title = "Time", .version = "0.3", .kind = MK_ACTION, .editor = "SYS:Prefs/Time",
    .categories = AP_CATEGORY_OS35,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Time Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_time),
    .mflags = MF_EXT, .cli = time39_cli,   /* the editor's CLI without a window */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Time 44.12",
           "The system date and time on a calendar; Save also sets the battery-backed clock.",
           "AmigaOS 3.5")
AP_MODULE(mod, Time_OS35, "0.3 (25.11.2026)")
