/* Serial_OS30 - serial.prefs as AmigaOS 3.0 Prefs/Serial 39.1 (Workbench 39.29) edits it. The same binary as in
 * AmigaOS 3.1: the keys, defaults and page are shared (modules/common/serial_os3x.h). */
#include "kit.h"
#include "serial_os3x.h"

static const Module mod = {
    .name = "Serial_OS30", .title = "Serial", .version = "0.3",
    SERIAL3_COMMON,
    .categories = AP_CATEGORY_OS30,      /* an editor of AmigaOS 3.0: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.0 Serial 39.1",
           "Serial port settings of AmigaOS 3.0: baud rate, input buffer size, handshaking, parity, data and stop bits (serial.prefs).",
           "AmigaOS 3.0")
AP_MODULE(mod, Serial_OS30, "0.3 (25.11.2026)")
