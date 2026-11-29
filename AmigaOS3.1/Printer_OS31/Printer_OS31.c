/* Printer_OS31 - printer.prefs as AmigaOS 3.1 Prefs/Printer 40.1 (Workbench 40.42) edits it: driver, port, paper
 * and text settings (PTXT, PUNT). The keys, defaults and page are shared with Printer_OS30
 * (modules/common/printer_os3x.h); the graphics settings are PrinterGfx's (printergfx.prefs). */
#include "kit.h"
#define P3_OS 31
#include "printer_os3x.h"

static const Module mod = {
    .name = "Printer_OS31", .title = "Printer", .version = "0.2",
    PRINTER3_COMMON,
    .categories = AP_CATEGORY_OS31,      /* an editor of AmigaOS 3.1: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 Printer 40.1",
           "Printer settings of AmigaOS 3.1: printer driver, port, paper type and format, pitch, spacing, quality, paper length and margins (printer.prefs).",
           "AmigaOS 3.1")
AP_MODULE(mod, Printer_OS31, "0.2 (25.11.2026)")
