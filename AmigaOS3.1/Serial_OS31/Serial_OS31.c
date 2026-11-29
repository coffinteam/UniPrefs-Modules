/* Serial_OS31 - serial.prefs as AmigaOS 3.1 Prefs/Serial 39.1 (Workbench 40.42) edits it. The same binary as in
 * AmigaOS 3.0: the keys, defaults and page are shared (modules/common/serial_os3x.h). */
#include "kit.h"
#include "serial_os3x.h"

static const Module mod = {
    .name = "Serial_OS31", .title = "Serial", .version = "0.3",
    SERIAL3_COMMON,
    .categories = AP_CATEGORY_OS31,      /* an editor of AmigaOS 3.1: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1 Serial 39.1",
           "Serial port settings of AmigaOS 3.1: baud rate, input buffer size, handshaking, parity, data and stop bits (serial.prefs).",
           "AmigaOS 3.1")
AP_MODULE(mod, Serial_OS31, "0.3 (25.11.2026)")
