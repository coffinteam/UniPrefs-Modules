/* GIFDatatype - ENV:Datatypes/akGIF.prefs; page like akGIF V43.2 (03.03.1998, MUI-Preferences for akGIF).
 * The shared frame of the akDatatypes editors: modules/common/akdt.h, docs/akdt-spec-2026-11-23.md. */
#include "kit.h"
#include "akdt.h"

#ifndef AP_NO_GUI
static const char *const onoff[] = { "On", "Off", NULL };
static const char *const onoff_v[] = { "ON", "OFF", NULL };
static const AkRow rows[] = {           /* GIF 0x82, keys data 0x14; all default On */
    { "Transparency Support", "TRANSPARENCY", onoff, onoff_v, 0, 0, 0, 0 },
    { "Progress Bar", "PROGRESSBAR", onoff, onoff_v, 0, 0, 0, 0 },
    { "Interleaved Bitmap", "INTERLEAVED_BM8", onoff, onoff_v, 0, 0, 0, 0 },
};

static Object *page(Page *p)
{
    return ak_page(p, rows, SIZEOF(rows), "ENV:Datatypes/akGIF.prefs", "ENVARC:Datatypes/akGIF.prefs",
                   "akGIF MUI-Preferences");
}
#endif

static const Module mod = {
    .name = "GIFDatatype", .title = "akGIF", .version = "0.4", .kind = MK_ACTION,
    .editor = "SYS:Prefs/Datatypes/akGIFPrefs",
    .categories = AP_CATEGORY_DATATYPES,
    .page = PAGE(page), .wintitle = "akGIF MUI-Preferences", .exit = EXIT(ak_exit),
    .write = WRITE(ak_write_page),
};

AP_INFO("Renaud Schweingruber",
        "akGIF V43.2 (Achim Stegemann)",
        "Settings of the akGIF picture datatype (ENV:Datatypes/akGIF.prefs).")
AP_MODULE(mod, GIFDatatype, "0.4 (25.11.2026)")
