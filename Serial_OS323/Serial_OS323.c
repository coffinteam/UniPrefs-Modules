/* Serial_OS323 - serial.prefs as AmigaOS 3.2.3 Prefs/Serial 47.8 (22.3.2025) edits it. Its file handling,
 * defaults, keys, slider tables and frames are those of 3.1.4's Serial 45.3 (checked in 47.8's code):
 * modules/common/serial_os3x.h with SERIAL_OS 323 (= the SERIAL_OS 314 parts); docs/serial-os323-spec-2026-11-24.md. */
#include "kit.h"
#define SERIAL_OS 323
#include "serial_os3x.h"

static const Module mod = {
    .name = "Serial_OS323", .title = "Serial", .version = "0.2",
    SERIAL3_COMMON,
    .categories = AP_CATEGORY_OS323,     /* an editor of AmigaOS 3.2.3: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Serial 47.8",
           "Serial port settings of AmigaOS 3.2.3: baud rate, input buffer size, handshaking, parity, data and stop bits (serial.prefs).",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Serial_OS323, "0.2 (25.11.2026)")
