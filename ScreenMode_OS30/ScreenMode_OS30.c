/* ScreenMode_OS30 - screenmode.prefs as AmigaOS 3.0 Prefs/ScreenMode 39.5 (Workbench 39.29) edits it: the
 * Workbench display mode, size, depth and autoscroll. Keys, defaults and page are shared with ScreenMode_OS31
 * (modules/common/screenmode_os3x.h); 39.5 differs from 40.1 only in the mode list's scroll position and in the
 * scan rate's format. Spec: docs/screenmode-os31-os30-spec-2026-11-24.md. */
#include "kit.h"
#define SM3X_OS 30
#include "screenmode_os3x.h"

static const Module mod = {
    .name = "ScreenMode_OS30", .title = "Screenmode", .version = "0.2",
    SCREENMODE3_COMMON,
    .categories = AP_CATEGORY_OS30,      /* an editor of AmigaOS 3.0: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 ScreenMode 39.5",
           "The Workbench screen's display mode, size, depth and autoscroll of AmigaOS 3.0 (screenmode.prefs).",
           "AmigaOS 3.0")
AP_MODULE(mod, ScreenMode_OS30, "0.2 (25.11.2026)")
