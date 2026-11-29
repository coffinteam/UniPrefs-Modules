/* ScreenMode_OS31 - screenmode.prefs as AmigaOS 3.1 Prefs/ScreenMode 40.1 (Workbench 40.42) edits it: the
 * Workbench display mode, size, depth and autoscroll. Keys, defaults and page are shared with ScreenMode_OS30
 * (modules/common/screenmode_os3x.h); 40.1 differs from 39.5 only in the mode list's scroll position and in the
 * scan rate's format. Spec: docs/screenmode-os31-os30-spec-2026-11-24.md. */
#include "kit.h"
#define SM3X_OS 31
#include "screenmode_os3x.h"

static const Module mod = {
    .name = "ScreenMode_OS31", .title = "Screenmode", .version = "0.2",
    SCREENMODE3_COMMON,
    .categories = AP_CATEGORY_OS31,      /* an editor of AmigaOS 3.1: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 ScreenMode 40.1",
           "The Workbench screen's display mode, size, depth and autoscroll of AmigaOS 3.1 (screenmode.prefs).",
           "AmigaOS 3.1")
AP_MODULE(mod, ScreenMode_OS31, "0.2 (25.11.2026)")
