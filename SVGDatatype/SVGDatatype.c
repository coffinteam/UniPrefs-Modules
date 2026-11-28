/* SVGDatatype - ENV:Datatypes/akSVG.prefs; page like akSVG V43.2 (03.03.1998, MUI-Preferences for akSVG).
 * The shared frame of the akDatatypes editors: modules/common/akdt.h, docs/akdt-spec-2026-11-23.md. */
#include "kit.h"
#include "akdt.h"

#ifndef AP_NO_GUI
static const char *const v43[] = { "V40 Dithering", "24 Bit Output", NULL };
static const char *const v43_v[] = { "V40_DITHERING", "NO_DITHERING", NULL };
static const char *const m24[] = { "Ordered Dithering", "HAM Output", NULL };
static const char *const m24_v[] = { "DITHER_ORDERED", "HAM_OUTPUT", NULL };
static const char *const ham[] = { "HAM6", "HAM8", NULL };
static const char *const onoff[] = { "On", "Off", NULL };
static const char *const onoff_v[] = { "ON", "OFF", NULL };
static const AkRow rows[] = {           /* SVG 0x82, keys data 0x48 */
    { "V43 Mode", "V43_MODE", v43, v43_v, 1, 1, 0, 0 },          /* default and unknown word: 24 Bit Output */
    { "V40 24 Bit Mode", "V40_24BIT_MODE", m24, m24_v, 0, 0, 0, 0 },
    { "V40 Depth", "V40_DEPTH", NULL, NULL, 8, 8, 3, 8 },
    { "HAM Mode", "HAM_MODE", ham, ham, 0, 0, 0, 0 },
    { "Progress Bar", "PROGRESSBAR", onoff, onoff_v, 0, 0, 0, 0 },
    { "Interleaved Bitmap", "INTERLEAVED_BM8", onoff, onoff_v, 0, 0, 0, 0 },
};

static Object *page(Page *p)
{
    return ak_page(p, rows, SIZEOF(rows), "ENV:Datatypes/akSVG.prefs", "ENVARC:Datatypes/akSVG.prefs",
                   "akSVG MUI-Preferences");
}
#endif

static const Module mod = {
    .name = "SVGDatatype", .title = "akSVG", .version = "0.4", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Datatypes/akSVGPrefs",
    .categories = AP_CATEGORY_DATATYPES,
    .page = PAGE(page), .wintitle = "akSVG MUI-Preferences", .exit = EXIT(ak_exit),
    .write = WRITE(ak_write_page),
};

AP_INFO("Renaud Schweingruber",
        "akSVG V43.2 (Achim Stegemann)",
        "Settings of the akSVG picture datatype (ENV:Datatypes/akSVG.prefs).")
AP_MODULE(mod, SVGDatatype, "0.4 (25.11.2026)")
