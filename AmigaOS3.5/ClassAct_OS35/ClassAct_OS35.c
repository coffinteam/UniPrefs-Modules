/* ClassAct_OS35 - AmigaOS 3.5 Prefs/ClassAct 44.1 (17.8.99): not an editor but a pointer to Prefs/Reaction,
 * which edits the ClassAct/ReAction GUI settings. From Workbench it only shows "Please use 'Reaction' to edit
 * reaction preferences."; the page shows that text. Code: modules/common/classact_os35.h;
 * docs/classact-os35-spec-2026-11-24.md. */
#include "kit.h"
#include "classact_os35.h"

static const Module mod = {
    .name = "ClassAct_OS35", .title = "ClassAct", .version = "0.1",
    CLASSACT35_COMMON,
    .categories = AP_CATEGORY_OS35,      /* an editor of AmigaOS 3.5 only (3.9 has no Prefs/ClassAct) */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 ClassAct 44.1",
           "AmigaOS 3.5 has no separate ClassAct editor: its ClassAct only points to Reaction, which keeps these settings in reaction.prefs.",
           "AmigaOS 3.5")
AP_MODULE(mod, ClassAct_OS35, "0.1 (24.11.2026)")
