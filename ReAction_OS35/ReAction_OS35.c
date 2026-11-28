/* ReAction_OS35 - AmigaOS 3.5 Prefs/Reaction 44.10: reaction.prefs, the look of ReAction gadgets.
 * 44.10 is the same editor as AmigaOS 3.9's 45.1 (same GUI resource but for 45.1's Test button, same file
 * code, defaults and gadget code), compared part by part: all code is shared in modules/common/reaction_os3x9.h,
 * with REACTION_OS35 leaving out the Test button. Spec: docs/reaction-os35-spec-2026-11-24.md.
 */
#define REACTION_OS35
#include "kit.h"
#include "reaction_os3x9.h"

static const Module mod = {
    .name = "ReAction_OS35", .title = "ReAction", .version = "0.3", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 22001, .cat_save = 22002, .txt_load = "Load Reaction Preferences", .txt_save = "Save Reaction Preferences", .file = "reaction.prefs",
    .editor = "SYS:Prefs/Reaction",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .categories = AP_CATEGORY_OS35,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Reaction Preferences", .after = AFTER(after), .before_write = BEFORE(before),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Reaction 44.10",
           "Look of ReAction gadgets: refreshing, fonts, backdrop pattern and group labels (reaction.prefs).",
           "AmigaOS 3.5")
AP_MODULE(mod, ReAction_OS35, "0.3 (25.11.2026)")
