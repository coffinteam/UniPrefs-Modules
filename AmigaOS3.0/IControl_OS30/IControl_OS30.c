/* IControl_OS30 - AmigaOS 3.0 Prefs/IControl 39.3: icontrol.prefs (ICTL, 28 bytes): the screen drag qualifiers and the
 * Intuition flags. The code shared with IControl_OS31 is in modules/common/icontrol_os3x.h.
 * Spec: docs/icontrol-os31-os30-spec-2026-11-24.md.
 */
#include "kit.h"
#define IC3_OS 30
#include "icontrol_os3x.h"

static const Module mod = {
    .name = "IControl_OS30", .title = "IControl", .version = "0.3", .kind = MK_IFF, .file = "icontrol.prefs",
    .editor = "SYS:Prefs/IControl",
    .chunks = ic3_ch, .nchunks = SIZEOF(ic3_ch), .keys = ic3_keys, .nkeys = SIZEOF(ic3_keys),
    .init = ic3_init,
    /* ReadChunkBytes(28) must give 28 bytes, else an IFF error (h0+0x1192) */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 2001, .cat_save = 2002, .txt_load = "Load IControl Preferences", .txt_save = "Save IControl Preferences",
    .categories = AP_CATEGORY_OS30,      /* a base AmigaOS editor: that category only */
    .page = PAGE(ic3_page), .exit = EXIT(ic3_exit),
    .wintitle = "IControl Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 IControl 39.3",
           "Intuition settings (icontrol.prefs): screen drag qualifiers, avoid flicker, preserve colors, screen menu snap, text gadget filter and mode promotion.",
           "AmigaOS 3.0")
AP_MODULE(mod, IControl_OS30, "0.3 (28.11.2026)")
