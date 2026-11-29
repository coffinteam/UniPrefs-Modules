/* PrinterGfx_OS30 - printergfx.prefs as AmigaOS 3.0 Prefs/PrinterGfx 39.1 (Workbench 39.29) edits it. The same
 * binary as in AmigaOS 3.1: the keys, defaults and page are shared (modules/common/printergfx_os3x.h). */
#include "kit.h"
#define PG3_MODULE
#include "printergfx_os3x.h"

static const Module mod = {
    .name = "PrinterGfx_OS30", .title = "Printer graphics", .version = "0.2",
    PRINTERGFX3_COMMON,
    .categories = AP_CATEGORY_OS30,      /* an editor of AmigaOS 3.0: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 PrinterGfx 39.1",
           "Graphics printing settings of AmigaOS 3.0: dithering, scaling, shade, threshold, density, color correction and size limits (printergfx.prefs).",
           "AmigaOS 3.0")
AP_MODULE(mod, PrinterGfx_OS30, "0.2 (25.11.2026)")
