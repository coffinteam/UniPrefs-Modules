/* Printer_OS39 - printer.prefs as AmigaOS 3.9 Prefs/Printer 45.2 edits it (units 0-9, driver, port, page, text
 * and graphics settings). The code is ../common/printer_os3x9.h, shared with Printer_OS35 (AmigaOS 3.5's
 * Printer 44.20 is the same source). */
#include "kit.h"
#define PRINTER9_RAWNAMES 1                      /* the name fields and the start unit as 45.2 writes them */
#include "printer_os3x9.h"

static const Module mod = {
    .name = "Printer_OS39", .title = "Printer", .version = "0.10", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 8001, .cat_save = 8002, .txt_load = "Load Printer Preferences", .txt_save = "Save Printer Preferences", .file = "printer.prefs",
    .editor = "SYS:Prefs/Printing/Printer",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Printer Preferences", .after = AFTER(after),
    .before_write = BEFORE(units_before), .exit = EXIT(pr_exit),
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 Printer 45.2",
        "Printer driver, port, paper, text and graphics settings of units 0-9 (printer.prefs, printer1-9.prefs); also replaces PrinterGfx.",
           "AmigaOS 3.9")
AP_MODULE(mod, Printer_OS39, "0.10 (27.12.2026)")
