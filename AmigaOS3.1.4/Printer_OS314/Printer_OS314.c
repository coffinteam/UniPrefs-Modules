/* Printer_OS314 - Printer.prefs as AmigaOS 3.1.4 Prefs/Printer 45.3 (11.9.2018) edits it: driver, port, paper and
 * text settings (PTXT, PUNT). Its file handling, defaults, limits and commands are those of Printer 40.1 (checked in
 * 45.3's code): modules/common/printer_os3x.h with P3_OS 314 (the framed window, "Printer.prefs", catalog texts
 * 8031-8032); docs/printer-os314-spec-2026-11-24.md. The graphics settings are PrinterGfx's (printergfx.prefs). */
#include "kit.h"
#define P3_OS 314
#include "printer_os3x.h"

static const Module mod = {
    .name = "Printer_OS314", .title = "Printer", .version = "0.2",
    PRINTER3_COMMON,
    .categories = AP_CATEGORY_OS314,     /* an editor of AmigaOS 3.1.4: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Printer 45.3",
           "Printer settings of AmigaOS 3.1.4: printer driver, port, paper type and format, pitch, spacing, quality, paper length and margins (Printer.prefs).",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Printer_OS314, "0.2 (25.11.2026)")
