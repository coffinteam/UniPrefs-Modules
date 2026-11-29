/* PrinterPS_OS323 - PrinterPS.prefs: the PostScript printer driver's settings; page like AmigaOS 3.2.3
 * PrinterPS 47.11 (22.3.2025). Its file (name, reader, writer, bytes), defaults, gadgets, labels, number parser
 * and shown texts, ranges, preview table and most bugs are those of 3.1.4's 45.1, checked in 47.11's code
 * (docs/printerps-os323-spec-2026-11-24.md); the differences (Font Point Size refuses 0, typed fields read at
 * every event, the preview table in grid units) are the PS3_OS == 323 parts of ../common/printerps_os3x.h. */
#include "kit.h"
#define PS3_OS 323
#include "printerps_os3x.h"

static const Module mod = {
    /* "ENV:Sys/PrinterPS.prefs", "ENVARC:Sys/PrinterPS.prefs" (0x19ba, 0x19d2; without UNIT, 0x1a9a) */
    .name = "PrinterPS_OS323", .title = "PostScript printer", .version = "0.3", .kind = MK_IFF,
    /* PSPD under 124 bytes: error 4 (0x1aee); PRHD read, not checked (0x4b76); every file written gets
     * SetProtection(name, FIBF_EXECUTE) (0x4c50), ENV: too */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT,
    .xflags = XF_UNITS | XF_OS3X_READER,                  /* UNIT=n (0x1a0e): PrinterPS<n>.prefs, UniPrefs' UNIT=n */
    .cat_load = 16001, .cat_save = 16002,
    .txt_load = "Load PostScript Printer Preferences", .txt_save = "Save PostScript Printer Preferences",
    .file = "PrinterPS.prefs", .editor = PS3_EDITOR,
    .chunks = ps3_ch, .nchunks = SIZEOF(ps3_ch), .keys = ps3_keys, .nkeys = SIZEOF(ps3_keys),
    .init = ps3_init,                    /* the defaults of 0x13ec: those of 3.1 and 3.1.4 */
    .categories = AP_CATEGORY_OS323,
    .page = PAGE(ps3_page), .wintitle = "PostScript Printer Preferences", .after = AFTER(ps3_after),
    .before_write = BEFORE(ps3_before), .exit = EXIT(ps3_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 PrinterPS 47.11",
           "Settings of the PostScript printer driver: paper, margins, fonts and graphics (PrinterPS.prefs), as the AmigaOS 3.2.3 editor.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, PrinterPS_OS323, "0.3 (28.11.2026)")
