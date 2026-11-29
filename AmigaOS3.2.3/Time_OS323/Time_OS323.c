/* Time_OS323 - AmigaOS 3.2.3 Prefs/Time 47.8: the system date and time; Save also sets the battery-backed
 * clock. No settings file (MK_ACTION). 47.8 runs on the new 3.2 preferences frame (GadTools V47 font-sensitive
 * grid layout, AmigaGuide help, iconify), but its Time part has the logic of 45.1 and 39.1: the same start
 * values, SavePrefs (TR_SETSYSTIME, WriteBattClock), year 1991..2099 with a beep, sliders 0..23 / 0..59, the
 * calendar class, the result line (FormatDate, short date-time format, "%02ld:%02ld" fallback over 36
 * characters) and the same catalog numbers, checked function by function in the 47.8 code: all code is shared in
 * modules/common/time_os3x.h. Spec: docs/time-os323-spec-2026-11-24.md.
 * CLI (0.2): UniPrefs Time_OS323 SAVE sets the battery and system clocks without a window, as the editor's
 * SAVE; FROM and USE are refused as its ReadArgs refuses them (RC 20). time_cli in time_os3x.h.
 */
#include "kit.h"
#include "time_os3x.h"

static const Module mod = {
    .name = "Time_OS323", .title = "Time", .version = "0.2", .kind = MK_ACTION, .editor = "SYS:Prefs/Time",
    .categories = AP_CATEGORY_OS323,     /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Time Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_time),
    .mflags = MF_EXT, .cli = time_cli,   /* the editor's CLI without a window */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Time 47.8",
           "The system date and time on a calendar; Save also sets the battery-backed clock.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Time_OS323, "0.2 (25.11.2026)")
