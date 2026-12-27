/* Boot - the system's start-up variables (ENV:, read by S:Startup-Sequence); page like the original editor,
 * its Network tab moved to the On connect page (OnConnect.c), its Hardware tab to the Apollo specific
 * page (ApolloSpecific.c), user 11-23. 0.8: SDMount moved to Apollo specific (V2 section), SwitchControl moved here from it, user 25.11.2026. */
#include "kit.h"

/* ---- Boot: the start-up variables (S:Startup-Sequence) -------- */

#define BOOTB(n, l, h) { .name = n, .label = l, .type = KT_BOOL, .flags = KF_REBOOT, .min = NOR, .def = "0", .help = h }
static const Key boot_keys[] = {
    BOOTB("NetworkState", "Connect to the network", "Runs S:Network-Startup at boot"),
    BOOTB("DSTState", "Daylight saving time", "Runs SetDST at boot"),
    BOOTB("BootSoundState", "Start-up sound", NULL),
    BOOTB("ExecutiveState", "Executive scheduler", NULL),
    BOOTB("Patches", "Experimental patches", "TLSFMem, TagLife, WBAllocFast, CopyMem"),
    BOOTB("Mobility", "Mobility mode", "Detects the board at each boot and relinks its files (S:Startup-Mobility)"),
    BOOTB("AfAOSState", "AfA OS", "Loads AfA OS instead of VisualPrefs, TitleShadow and Birdie"),
    BOOTB("SwitchControl", "SwitchControl", NULL),     /* from Apollo specific (user 25.11.2026) */
};

#ifndef AP_NO_GUI

/* ---- Boot: the Main tab of the original editor (Network: On connect; Hardware: Apollo specific) ---- */

static Object *page_boot(Page *p)
{
    return VGroup,
        Child, VGroup, GroupFrameT("Boot"),
            Child, check_row(p, "BootSoundState", "Enable Startup Sound"),
            Child, check_row(p, "NetworkState", "Connect at Startup"),
            Child, check_row(p, "DSTState", "Adjusts time for Daylight Saving Time"),
            Child, check_row(p, "SwitchControl", "Start SwitchControl on boot"),
            End,
        Child, VGroup, GroupFrameT("Misc (requires reboot)"),
            Child, check_row(p, "AfAOSState", "Enable AfaOS"),
            Child, check_row(p, "Mobility", "Enable Mobility Mode"),
            Child, check_row(p, "ExecutiveState", "Enable Executive Scheduler"),
            Child, check_row(p, "Patches", "Enable Experimental Patches"),
            End,
        Child, VSpace(0),
        End;
}

#endif

static const Module mod = {
    .name = "coffinStartup", .title = "coffin Startup", .version = "0.10", .kind = MK_ENV,
    .keys = boot_keys, .nkeys = SIZEOF(boot_keys),
    .categories = "System",
    .page = PAGE(page_boot), .wintitle = "coffin Startup",
};

AP_INFO("Renaud Schweingruber",
        "-",
        "What the system does at boot (ENV: variables read by S:Startup-Sequence): network, start-up sound, daylight saving time, SwitchControl, AfA OS, Mobility, Executive, patches.")
AP_MODULE(mod, coffinStartup, "0.10 (27.12.2026)")
