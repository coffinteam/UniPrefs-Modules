/* Printer_OS35 - printer.prefs as AmigaOS 3.5 Prefs/Printer 44.20 (30.9.99) edits it: units 0-9 (printer.prefs,
 * printer1-9.prefs), driver, port, page, text and graphics settings (PrinterGfx 44.6 only points here). 44.20 is
 * the same source as AmigaOS 3.9's 45.2 built by another compiler: the same data hunk (defaults, paper table,
 * ReAction resource, pictures, 8 bytes further), catalog, reader, writer, units, ghosting, ranges and previews
 * (docs/printer-os35-spec-2026-11-24.md). So the code is Printer_OS39's, ../common/printer_os3x9.h, with its
 * own preview pictures (common/printer_art.h); only the descriptor's name, category, editor and info differ. */
#include "kit.h"
#define PRINTER9_RAWNAMES 1                      /* 44.20 has the same code (0x5d66, 0x5ef2, 0x6e4a; 3.9 audit 25.11) */
#include "printer_os3x9.h"

static const Module mod = {
    .name = "Printer_OS35", .title = "Printer", .version = "0.5", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 8001, .cat_save = 8002, .txt_load = "Load Printer Preferences", .txt_save = "Save Printer Preferences", .file = "printer.prefs",
    .editor = "SYS:Prefs/Printer",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .categories = AP_CATEGORY_OS35,      /* an editor of AmigaOS 3.5: that category only */
    .page = PAGE(page), .wintitle = "Printer Preferences", .after = AFTER(after),
    .before_write = BEFORE(units_before), .exit = EXIT(pr_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Printer 44.20",
           "Printer driver, port, paper, text and graphics settings of units 0-9 (printer.prefs), as AmigaOS 3.5's Printer editor.",
           "AmigaOS 3.5")
AP_MODULE(mod, Printer_OS35, "0.5 (28.11.2026)")
