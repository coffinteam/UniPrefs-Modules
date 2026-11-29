/* IControl_OS314 - AmigaOS 3.1.4 Prefs/IControl 45.3: IControl.prefs (ICTL, 28 bytes): the screen drag qualifiers
 * and the Intuition flags. Its file code, defaults, gadgets and catalog numbers are those of 40.1 (checked in
 * 45.3's code): modules/common/icontrol_os3x.h with IC3_OS 314 (the framed page).
 * Spec: docs/icontrol-os314-spec-2026-11-24.md.
 */
#include "kit.h"
#define IC3_OS 314
#include "icontrol_os3x.h"

static const Module mod = {
    /* "ENV:Sys/IControl.prefs" (h0+0x6ea), "ENVARC:Sys/IControl.prefs" (h0+0x738) */
    .name = "IControl_OS314", .title = "IControl", .version = "0.3", .kind = MK_IFF, .file = "IControl.prefs",
    .editor = "SYS:Prefs/IControl",
    .chunks = ic3_ch, .nchunks = SIZEOF(ic3_ch), .keys = ic3_keys, .nkeys = SIZEOF(ic3_keys),
    .init = ic3_init,
    /* ReadChunkBytes(28) must give 28 bytes, else an IFF error (h0+0x1046..0x1054); any PRHD content
     * (h0+0x20d8..0x20e8); SetProtection(name, FIBF_EXECUTE) on every file written (h0+0x21ca..0x21d2) */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 2001, .cat_save = 2002, .txt_load = "Load IControl Preferences", .txt_save = "Save IControl Preferences",
    .categories = AP_CATEGORY_OS314,     /* an editor of AmigaOS 3.1.4: that category only */
    .page = PAGE(ic3_page), .exit = EXIT(ic3_exit),
    .wintitle = "IControl Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 IControl 45.3",
           "Intuition settings of AmigaOS 3.1.4 (IControl.prefs): screen drag qualifiers, screen menu snap, text gadget filter, avoid flicker and mode promotion.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, IControl_OS314, "0.3 (28.11.2026)")
