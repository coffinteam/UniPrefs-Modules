/* Printer_OS323 - Printer.prefs as AmigaOS 3.2.3 Prefs/Printer 47.14 (22.3.2025) edits it: driver, port and output
 * device, paper and text settings (PTXT, PUNT). Its file, defaults, reader, writer and limits are those of 3.1.4's
 * Printer 45.3 (checked in 47.14's code); the Printer Port frame is new (Custom: an output device of DEVS: or
 * netprint, the Device Unit always shown): modules/common/printer_os3x.h with P3_OS 323;
 * docs/printer-os323-spec-2026-11-24.md. The graphics settings are PrinterGfx's. */
#include "kit.h"
#define P3_OS 323
#define P3_XFLAGS XF_UNITS                   /* UNIT=n: Printer<n>.prefs (0x1378, 0x1660) */
#include "printer_os3x.h"

static const Module mod = {
    .name = "Printer_OS323", .title = "Printer", .version = "0.2",
    PRINTER3_COMMON,
    .after = AFTER(printer3_after),      /* the Printer Port frame from the values */
    .categories = AP_CATEGORY_OS323,     /* an editor of AmigaOS 3.2.3: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Printer 47.14",
           "Printer settings of AmigaOS 3.2.3: printer driver, port or output device and unit, paper type and format, pitch, spacing, quality, paper length and margins (Printer.prefs).",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Printer_OS323, "0.2 (25.11.2026)")
