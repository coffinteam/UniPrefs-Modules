/* Printer_OS30 - printer.prefs as AmigaOS 3.0 Prefs/Printer 39.1 (Workbench 39.29) edits it: driver, port, paper
 * and text settings (PTXT, PUNT). The keys, defaults and page are shared with Printer_OS31
 * (modules/common/printer_os3x.h); the graphics settings are PrinterGfx's (printergfx.prefs). */
#include "kit.h"
#define P3_OS 30
#include "printer_os3x.h"

static const Module mod = {
    .name = "Printer_OS30", .title = "Printer", .version = "0.2",
    PRINTER3_COMMON,
    .categories = AP_CATEGORY_OS30,      /* an editor of AmigaOS 3.0: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 Printer 39.1",
           "Printer settings of AmigaOS 3.0: printer driver, port, paper type and format, pitch, spacing, quality, paper length and margins (printer.prefs).",
           "AmigaOS 3.0")
AP_MODULE(mod, Printer_OS30, "0.2 (25.11.2026)")
