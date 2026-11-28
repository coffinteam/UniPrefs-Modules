/* PrinterGfx_OS323 - PrinterGfx.prefs as AmigaOS 3.2.3 Prefs/PrinterGfx 47.9 (22.3.2025) edits it. 47.9 keeps
 * 3.1.4's file handling, defaults, ranges, catalog numbers and page (checked in 47.9's code); its own changes are
 * the GadTools V47 font-scaled window, help, iconify and UNIT=n (PrinterGfx<n>.prefs: UniPrefs' UNIT=n), and
 * Left Edge is converted back from mm (0x22de), as this shared page already does. Keys, defaults and page:
 * modules/common/printergfx_os3x.h; docs/printergfx-os323-spec-2026-11-24.md. */
#include "kit.h"
#define PG3_MODULE
#define PG3_FILE "PrinterGfx.prefs"     /* 0x16c0, 0x16da: without UNIT (0x1788) */
#define PG3_XFLAGS XF_UNITS              /* UNIT=n: PrinterGfx<n>.prefs (0x170a-0x1746) */
#include "printergfx_os3x.h"

static const Module mod = {
    .name = "PrinterGfx_OS323", .title = "Printer graphics", .version = "0.2",
    PRINTERGFX3_COMMON,
    .categories = AP_CATEGORY_OS323,     /* an editor of AmigaOS 3.2.3: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 PrinterGfx 47.9",
           "Graphics printing settings of AmigaOS 3.2.3: dithering, scaling, shade, threshold, density, color correction and size limits (PrinterGfx.prefs).",
           "AmigaOS 3.2.3")
AP_MODULE(mod, PrinterGfx_OS323, "0.2 (25.11.2026)")
