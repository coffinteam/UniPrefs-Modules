/* Sound_OS31 - sound.prefs: what DisplayBeep() does; page like AmigaOS 3.1 Sound 39.5.
 * The editor's behaviour, its bugs and what is done instead: modules/common/sound_os3x.h and
 * docs/sound-os31-os30-spec-2026-11-24.md. */
#include "kit.h"
#include "sound_os3x.h"

static const Module mod = {
    .name = "Sound_OS31", .title = "Sound", .version = "0.3", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 19003, .cat_save = 19004, .txt_load = "Load Sound Preferences", .txt_save = "Save Sound Preferences",
    .file = "sound.prefs", .editor = SND3_EDITOR,
    .chunks = snd3_ch, .nchunks = SIZEOF(snd3_ch),
    .keys = snd3_keys, .nkeys = SIZEOF(snd3_keys),
    .init = snd3_init,
    .categories = AP_CATEGORY_OS31,      /* an editor of that OS: that category only */
    .page = PAGE(snd3_page), .wintitle = "Sound Preferences", .after = AFTER(snd3_after), .exit = EXIT(snd3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 Sound 39.5",
           "What DisplayBeep() does: flash the screen and/or play a beep or a sampled sound (sound.prefs), as the AmigaOS 3.1 editor.",
           "AmigaOS 3.1")
AP_MODULE(mod, Sound_OS31, "0.3 (28.11.2026)")
