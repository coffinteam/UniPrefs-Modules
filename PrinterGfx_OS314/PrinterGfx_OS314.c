/* PrinterGfx_OS314 - PrinterGfx.prefs as AmigaOS 3.1.4 Prefs/PrinterGfx 45.1 (18.2.2018) edits it. 45.1 is
 * 39.1 (AmigaOS 3.1/3.0) recompiled: the same data hunk (gadgets, menus, icon), file handling, defaults, ranges
 * and texts, checked in 45.1's code; only the file name differs ("PrinterGfx.prefs", 0x6f0, 0x740). Keys,
 * defaults and page: modules/common/printergfx_os3x.h; docs/printergfx-os314-spec-2026-11-24.md. */
#include "kit.h"
#define PG3_MODULE
#define PG3_FILE "PrinterGfx.prefs"
#include "printergfx_os3x.h"

static const Module mod = {
    .name = "PrinterGfx_OS314", .title = "Printer graphics", .version = "0.2",
    PRINTERGFX3_COMMON,
    .categories = AP_CATEGORY_OS314,     /* an editor of AmigaOS 3.1.4: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 PrinterGfx 45.1",
           "Graphics printing settings of AmigaOS 3.1.4: dithering, scaling, shade, threshold, density, color correction and size limits (PrinterGfx.prefs).",
           "AmigaOS 3.1.4")
AP_MODULE(mod, PrinterGfx_OS314, "0.2 (25.11.2026)")
