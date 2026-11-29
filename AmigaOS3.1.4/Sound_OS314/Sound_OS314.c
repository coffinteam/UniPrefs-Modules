/* Sound_OS314 - Sound.prefs: what DisplayBeep() does; page like AmigaOS 3.1.4 Prefs/Sound 45.2 (28.4.2018).
 * Its file handling, defaults, gadget actions and test sound are those of Sound 39.5 (checked in 45.2's code):
 * modules/common/sound_os3x.h with SND3_OS 314 (the two frames of 45.2's window), the file "Sound.prefs"
 * (ENV:Sys/Sound.prefs, ENVARC:Sys/Sound.prefs: code 0x6f0, 0x73a); docs/sound-os314-spec-2026-11-24.md. */
#include "kit.h"
#define SND3_OS 314
#include "sound_os3x.h"

static const Module mod = {
    .name = "Sound_OS314", .title = "Sound", .version = "0.3", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 19003, .cat_save = 19004, .txt_load = "Load Sound Preferences", .txt_save = "Save Sound Preferences",
    .file = "Sound.prefs", .editor = SND3_EDITOR,
    .chunks = snd3_ch, .nchunks = SIZEOF(snd3_ch),
    .keys = snd3_keys, .nkeys = SIZEOF(snd3_keys),
    .init = snd3_init,
    .categories = AP_CATEGORY_OS314,     /* an editor of AmigaOS 3.1.4: that category only */
    .page = PAGE(snd3_page), .wintitle = "Sound Preferences", .after = AFTER(snd3_after), .exit = EXIT(snd3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Sound 45.2",
           "What DisplayBeep() does: flash the screen and/or play a beep or a sampled sound (Sound.prefs), as the AmigaOS 3.1.4 editor.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Sound_OS314, "0.3 (28.11.2026)")
