/* Sound_OS323 - Sound.prefs: what DisplayBeep() does; page like AmigaOS 3.2.3 Prefs/Sound 47.10 (22.3.2025).
 * 47.10 is a rebuild on a new frame (GadTools V47 grid layout, iconify, AmigaGuide help) with the same file
 * handling, defaults, gadgets, gadget actions and test sound as 3.1.4's 45.2 (checked in 47.10's code):
 * modules/common/sound_os3x.h with SND3_OS 323, the file "Sound.prefs" (ENV:Sys/Sound.prefs, ENVARC:Sys/Sound.prefs:
 * code 0x966, 0x9b0); docs/sound-os323-spec-2026-11-24.md. */
#include "kit.h"
#define SND3_OS 323
#include "sound_os3x.h"

static const Module mod = {
    .name = "Sound_OS323", .title = "Sound", .version = "0.3", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 19003, .cat_save = 19004, .txt_load = "Load Sound Preferences", .txt_save = "Save Sound Preferences",
    .file = "Sound.prefs", .editor = SND3_EDITOR,
    .chunks = snd3_ch, .nchunks = SIZEOF(snd3_ch),
    .keys = snd3_keys, .nkeys = SIZEOF(snd3_keys),
    .init = snd3_init,
    .categories = AP_CATEGORY_OS323,     /* an editor of AmigaOS 3.2.3: that category only */
    .page = PAGE(snd3_page), .wintitle = "Sound Preferences", .after = AFTER(snd3_after), .exit = EXIT(snd3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Sound 47.10",
           "What DisplayBeep() does: flash the screen and/or play a beep or a sampled sound (Sound.prefs), as the AmigaOS 3.2.3 editor.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Sound_OS323, "0.3 (28.11.2026)")
