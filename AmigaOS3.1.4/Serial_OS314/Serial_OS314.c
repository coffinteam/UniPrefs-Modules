/* Serial_OS314 - serial.prefs as AmigaOS 3.1.4 Prefs/Serial 45.3 (29.4.2018) edits it. Its file handling,
 * defaults and keys are those of Serial 39.1 (checked in 45.3's code): modules/common/serial_os3x.h with
 * SERIAL_OS 314 (ten baud rates, the framed page, "Serial.prefs"); docs/serial-os314-spec-2026-11-24.md. */
#include "kit.h"
#define SERIAL_OS 314
#include "serial_os3x.h"

static const Module mod = {
    .name = "Serial_OS314", .title = "Serial", .version = "0.2",
    SERIAL3_COMMON,
    .categories = AP_CATEGORY_OS314,     /* an editor of AmigaOS 3.1.4: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Serial 45.3",
           "Serial port settings of AmigaOS 3.1.4: baud rate, input buffer size, handshaking, parity, data and stop bits (serial.prefs).",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Serial_OS314, "0.2 (25.11.2026)")
