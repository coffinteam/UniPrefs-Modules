/* ApolloSpecific - the Apollo boards' start-up variables (ENV:, read by S:Startup-Sequence): the Hardware
 * tab of the Boot page, moved to its own page "Apollo specific" (user 11-23). 0.7 (user 25.11.2026): a V4
 * section (Scanlines, DS3231 clock) and a V2 section (SDMount, moved from the Startup page); SwitchControl moved
 * to the Startup page. */
#include "kit.h"

static const char *const wheel_names[] = { "None", "Cocolino", "HID2AMI", "TankMouse", "ApolloWheel",
                                           "Micromys", "mouSTer", "XMouseD", NULL };  /* S:Startup-Mouse */

#define HWB(n, l, h) { .name = n, .label = l, .type = KT_BOOL, .flags = KF_REBOOT, .min = NOR, .def = "0", .help = h }
static const Key hw_keys[] = {
    HWB("Shield", "ApolloShield", "Apollo boards only"),
    { .name = "Scanlines", .label = "Scanlines", .type = KT_BOOL, .flags = KF_REBOOT, .min = NOR, .def = "1",
      .help = "V4 only: No turns them off at boot" },
    HWB("i2cClock", "DS3231 clock (I2C)", "V4 only"),
    HWB("SDMount", "Mount the microSD card", "Apollo boards other than V4"),   /* from Boot (Startup) 0.7 */
    { .name = "FastIDEState", .label = "Fast IDE mode", .type = KT_INT, .flags = KF_REBOOT, .min = NOR, .def = "0",
      .help = "Passed to ApolloControl ID=; 0 = not set" },
    { .name = "MouseWheel", .label = "Mouse wheel driver", .type = KT_ENUM, .flags = KF_REBOOT, .names = wheel_names,
      .min = NOR, .def = "0" },
};

#ifndef AP_NO_GUI

static const char *const wheel_lab[] = { "None", "Cocolino", "HID2AMI", "TankMouse", "ApolloWheel",
                                         "Micromys", "mouSTer", "XMouseD", NULL };

static Object *page_hw(Page *p)
{
    Object *ide = int_string(4);
    bind(p, "FastIDEState", ide, AD_STRING, NULL);
    return VGroup,
        Child, VGroup, GroupFrameT("Read by S:Startup-Sequence (requires reboot)"),
            Child, check_row(p, "Shield", "Start ApolloShield on boot"),
            Child, ColGroup(2),
                Child, Label2("Fast IDE mode"), Child, ide,
                Child, Label1("Mouse wheel driver"), Child, cycle(p, "MouseWheel", wheel_lab),
                End,
            End,
        Child, VGroup, GroupFrameT("V4"),
            Child, check_row(p, "Scanlines", "Scanlines"),
            Child, check_row(p, "i2cClock", "DS3231 clock on I2C"),
            End,
        Child, VGroup, GroupFrameT("V2"),
            Child, check_row(p, "SDMount", "Mount SD on boot"),
            End,
        Child, VSpace(0),
        End;
}

#endif

static const Module mod = {
    .name = "ApolloSpecific", .title = "Apollo specific", .version = "0.7", .kind = MK_ENV,
    .keys = hw_keys, .nkeys = SIZEOF(hw_keys),
    .categories = "System",
    .page = PAGE(page_hw), .wintitle = "Apollo specific",
};

AP_INFO("Renaud Schweingruber",
        "-",
        "Start-up settings of the Apollo boards read by S:Startup-Sequence: ApolloShield, IDE, mouse wheel; V4 scanlines and clock; V2 microSD. They take effect at the next boot.")
AP_MODULE(mod, ApolloSpecific, "0.7 (25.11.2026)")
