/* PrinterPS_OS314 - PrinterPS.prefs: the PostScript printer driver's settings; page like AmigaOS 3.1.4
 * PrinterPS 45.1. The 3.1.4 editor is the 3.1 one (40.3) built again: same file reader and writer, defaults,
 * gadgets, number parser, ranges, preview and bugs (checked in its code, docs/printerps-os314-spec-2026-11-24.md),
 * only the file name has capitals. So the code is ../common/printerps_os3x.h with PS3_OS 314. */
#include "kit.h"
#define PS3_OS 314
#include "printerps_os3x.h"

static const Module mod = {
    /* "ENV:Sys/PrinterPS.prefs", "ENVARC:Sys/PrinterPS.prefs" (0x71a, 0x768): 3.1 had printerps.prefs */
    .name = "PrinterPS_OS314", .title = "PostScript printer", .version = "0.3", .kind = MK_IFF,
    /* PSPD under 124 bytes: error 4 (0x11ca); PRHD read, version not checked (0x3f2c); every file written
     * with SetProtection(name, FIBF_EXECUTE) (0x4026), ENV: too */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 16001, .cat_save = 16002,
    .txt_load = "Load PostScript Printer Preferences", .txt_save = "Save PostScript Printer Preferences",
    .file = "PrinterPS.prefs", .editor = PS3_EDITOR,
    .chunks = ps3_ch, .nchunks = SIZEOF(ps3_ch), .keys = ps3_keys, .nkeys = SIZEOF(ps3_keys),
    .init = ps3_init,                    /* the defaults of 0x1090: those of 3.1 */
    .categories = AP_CATEGORY_OS314,
    .page = PAGE(ps3_page), .wintitle = "PostScript Printer Preferences", .after = AFTER(ps3_after),
    .before_write = BEFORE(ps3_before), .exit = EXIT(ps3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 PrinterPS 45.1",
           "Settings of the PostScript printer driver: paper, margins, fonts and graphics (PrinterPS.prefs), as the AmigaOS 3.1.4 editor.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, PrinterPS_OS314, "0.3 (28.11.2026)")
