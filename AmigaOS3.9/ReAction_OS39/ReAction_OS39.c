/* ReAction - reaction.prefs: refreshing, fonts, backdrop pattern, group
 * labels and the look of ReAction gadgets. Page laid out like the 3.9
 * ReAction editor. Format: <prefs/reaction.h>: one RACT chunk, struct
 * ReactionPrefs (546 bytes); the TextAttr name pointers in it are left as
 * they are, only the sizes and the name arrays count.
 * The code is shared with ReAction_OS35 (AmigaOS 3.5 Reaction 44.10): modules/common/reaction_os3x9.h.
 * Spec of 45.1: docs/reaction-os39-spec-2026-11-24.md.
 */
#include "kit.h"
#include "reaction_os3x9.h"

static const Module mod = {
    .name = "ReAction_OS39", .title = "ReAction", .version = "0.6", .kind = MK_IFF, .cat_load = 22001, .cat_save = 22002, .txt_load = "Load Reaction Preferences", .txt_save = "Save Reaction Preferences", .file = "reaction.prefs",
    .editor = "SYS:Prefs/ReAction",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER,             /* 0x2362: a RACT under 546 bytes ends the read with an IFF error */
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Reaction Preferences", .after = AFTER(after), .before_write = BEFORE(before),
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 Reaction 45.1",
        "Look of ReAction gadgets: refreshing, fonts, backdrop pattern and group labels (reaction.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, ReAction_OS39, "0.6 (25.11.2026)")
