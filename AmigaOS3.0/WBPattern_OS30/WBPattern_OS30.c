/* WBPattern_OS30 - wbpattern.prefs: the backdrop patterns and pictures; page like AmigaOS 3.0 WBPattern 39.11.
 * The editor's behaviour, its bugs and what is done instead: modules/common/wbpattern_os3x.h and
 * docs/wbpattern-os31-os30-spec-2026-11-24.md (39.11 = 39.12 but for the requester filter, bug 1). */
#include "kit.h"
#define WBP3_OS 30
#include "wbpattern_os3x.h"

static const Module mod = WBP3_MODULE("WBPattern_OS30", AP_CATEGORY_OS30);   /* an editor of that OS: that category only */

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 WBPattern 39.11",
           "Backdrops of the Workbench window, the other windows and the screen: a picture or a 16x16 pattern (wbpattern.prefs), as the AmigaOS 3.0 editor.",
           "AmigaOS 3.0")
AP_MODULE(mod, WBPattern_OS30, "0.4 (28.11.2026)")
