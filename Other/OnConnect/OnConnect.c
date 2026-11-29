/* OnConnect - what the system starts once the network is up (ENV: variables read by S:Network-Startup);
 * the Network tab of the original start-up editor, moved out of Boot as its own page (user 11-23); its three run buttons
 * left out (user 11-23): Wireless Settings is the Wireless page, Manage Interfaces the Interfaces page. */
#include "kit.h"

#define CONNB(n, l, h) { .name = n, .label = l, .type = KT_BOOL, .min = NOR, .def = "0", .help = h }
static const Key conn_keys[] = {
    CONNB("VNetState", "ApolloExplorer server", NULL),
    CONNB("DboxState", "Mount DropBox drive", NULL),
    CONNB("SMBState", "Mount SMB shares", NULL),
    CONNB("NFSState", "Mount NFS share", NULL),
    CONNB("NTPState", "Synchronise the clock (NTP)", NULL),
    CONNB("SynergyState", "Synergy client", NULL),
};

#ifndef AP_NO_GUI

static Object *page_conn(Page *p)
{
    return VGroup,
        Child, VGroup, GroupFrameT("On connect"),
            Child, check_row(p, "VNetState", "Enable ApolloExplorer Server"),
            Child, check_row(p, "DboxState", "Mount DropBox drive"),
            Child, check_row(p, "SMBState", "Mount SMB shares"),
            Child, check_row(p, "NFSState", "Mount NFS share"),
            Child, check_row(p, "NTPState", "Synchronize Clock"),
            Child, check_row(p, "SynergyState", "Enable Synergy client"),
            End,
        Child, VSpace(0),
        End;
}

#endif

static const Module mod = {
    .name = "OnConnect", .title = "Auto-start on connect", .version = "0.6", .kind = MK_ENV,
    .keys = conn_keys, .nkeys = SIZEOF(conn_keys),
    .categories = AP_CATEGORY_NETWORK,
    .page = PAGE(page_conn), .wintitle = "Auto-start on connect",
};

AP_INFO("Renaud Schweingruber",
        "-",
        "What the system starts once the network is up (ENV: variables read by S:Network-Startup): ApolloExplorer, DropBox, SMB, NFS, NTP clock, Synergy.")
AP_MODULE(mod, OnConnect, "0.6 (25.11.2026)")
