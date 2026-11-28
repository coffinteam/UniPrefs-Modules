/* Serial_OS35 - serial.prefs as AmigaOS 3.5 Prefs/Serial 44.12 (30.9.99) edits it: a ReAction editor with the
 * SERL, defaults, slider tables and keys of Serial 39.1 (checked in 44.12's code), so modules/common/serial_os3x.h
 * with SERIAL_OS 35: its own page (the Default Unit gadget always shown), no Unit0Map fix-up after a load, the
 * PRHD version checked, e cleared on ENVARC and Save As only. docs/serial-os35-spec-2026-11-24.md */
#include "kit.h"
#define SERIAL_OS 35
#include "serial_os3x.h"

static const Module mod = {
    .name = "Serial_OS35", .title = "Serial", .version = "0.2",
    SERIAL3_COMMON,
    .categories = AP_CATEGORY_OS35,      /* an editor of AmigaOS 3.5: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Serial 44.12",
           "Serial port settings of AmigaOS 3.5: baud rate, input buffer size, handshaking, parity, data and stop bits and the default unit (serial.prefs).",
           "AmigaOS 3.5")
AP_MODULE(mod, Serial_OS35, "0.2 (25.11.2026)")
