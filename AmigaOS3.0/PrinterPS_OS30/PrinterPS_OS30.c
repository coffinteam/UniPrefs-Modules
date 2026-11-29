/* PrinterPS_OS30 - printerps.prefs: the PostScript printer driver's settings; page like AmigaOS 3.0
 * PrinterPS 39.25. The editor's behaviour, its bugs and what is done instead: modules/common/printerps_os3x.h
 * and docs/printerps-os31-os30-spec-2026-11-24.md. */
#include "kit.h"
#define PS3_OS 30
#include "printerps_os3x.h"

static const Module mod = {
    .name = "PrinterPS_OS30", .title = "PostScript printer", .version = "0.3", .kind = MK_IFF,
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,                 /* a PSPD chunk under 124 bytes: an IFF error (0x1338) */
    .cat_load = 16001, .cat_save = 16002,
    .txt_load = "Load PostScript Printer Preferences", .txt_save = "Save PostScript Printer Preferences",
    .file = "printerps.prefs", .editor = PS3_EDITOR,
    .chunks = ps3_ch, .nchunks = SIZEOF(ps3_ch), .keys = ps3_keys, .nkeys = SIZEOF(ps3_keys), .init = ps3_init,
    .categories = AP_CATEGORY_OS30,      /* an editor of that OS: that category only */
    .page = PAGE(ps3_page), .wintitle = "PostScript Printer Preferences", .after = AFTER(ps3_after),
    .before_write = BEFORE(ps3_before), .exit = EXIT(ps3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 PrinterPS 39.25",
           "Settings of the PostScript printer driver: paper, margins, fonts and graphics (printerps.prefs), as the AmigaOS 3.0 editor (with its Transparent and Scaling Math gadgets).",
           "AmigaOS 3.0")
AP_MODULE(mod, PrinterPS_OS30, "0.3 (28.11.2026)")
