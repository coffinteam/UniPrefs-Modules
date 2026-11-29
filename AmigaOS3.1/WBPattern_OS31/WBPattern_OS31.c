/* WBPattern_OS31 - wbpattern.prefs: the backdrop patterns and pictures; page like AmigaOS 3.1 WBPattern 39.12.
 * The editor's behaviour, its bugs and what is done instead: modules/common/wbpattern_os3x.h and
 * docs/wbpattern-os31-os30-spec-2026-11-24.md. */
#include "kit.h"
#define WBP3_OS 31
#include "wbpattern_os3x.h"

static const Module mod = WBP3_MODULE("WBPattern_OS31", AP_CATEGORY_OS31);   /* an editor of that OS: that category only */

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 WBPattern 39.12",
           "Backdrops of the Workbench window, the other windows and the screen: a picture or a 16x16 pattern (wbpattern.prefs), as the AmigaOS 3.1 editor.",
           "AmigaOS 3.1")
AP_MODULE(mod, WBPattern_OS31, "0.4 (28.11.2026)")
