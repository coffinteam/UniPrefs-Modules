/* MCP - the feature switches of ENV:MCP2/MCP.config (MCP, Master Control Program, 1.48); page after MCPPrefs 1.48
 * (29.09.09, D. Gropp), its catalog MCPPrefs.catalog by its numbers. docs/mcp-spec-2026-11-24.md has the editor's
 * behaviour with its code offsets (C: = code hunk 0, D: = data hunk 1 of SYS:Prefs/MCP).
 *
 * Scope (spec section 1): MCPPrefs is a 172 KB editor for 75 MCP features with about 45 option pages (hotkeys,
 * assigns, blankers, gadget looks, screen manager, ...). This module ports its main page, the two lists of
 * features ("Features", "Patches") and their ON/OFF switch; every option line of the file is kept byte for byte and
 * the option pages stay in the original editor (XF_KEEP_EDITOR: UniPrefs never replaces it).
 * The editor rebuilds the whole file from memory on Save/Use (C:0x1450a); for a file it wrote itself that is the
 * file with the changed "[KEY=ON]"/"[KEY=OFF]" header lines, which is what mcp_build() writes (V4 check in spec 9).
 * The editor sends MCP nothing: it only writes ENV: (Use, Test) or ENV: and ENVARC: (Save) (C:0x14748-0x147a4).
 *
 * Original bugs not copied (spec section 7): 1 Cancel after Test and Open... restores the opened file, not the one
 * read at start (n/a: no Test here); 2 Open... of a non-MCP file empties the list pages before the header check
 * (refused here, nothing changed); 3 INTERNAL=OFF read but always written ON (kept as read); 4 write errors silent
 * (reported); 5 a 64 KB output buffer without bound (no limit); 6 no end-of-buffer check in the reader without
 * END-CONFIG (stops at the end of the file); 7 a non-number NOAUTODESELECT keeps the previous StrToLong result
 * (0 here); 8 version.library not opened = crash (taken as version 0); 9 CHECKJOY read but discarded (C:0x3a58) and
 * written from a gadget that is never created (D:0x227e stays NULL, GetAttr leaves D:0xa670 as it was, C:0x168ae):
 * the editor writes a leftover value (YES on the V4, 24.11); the line is kept as read.
 * V4 24.11: the editor's Save with no change rewrote the user's file identically except CHECKJOY (bug 9).
 */
#include "kit.h"

#define MCP_N 75
#define MCP_ENV "ENV:MCP2/MCP.config"
#define MCP_ARC "ENVARC:MCP2/MCP.config"
#define CATALOG "MCPPrefs.catalog"

/* the two lists (D:0x75d4 Features, D:0x7820 Patches: catalog numbers in list order; the switch number idx of the
 * reader/writer tables D:0x8928/D:0x8dec counts from 1 in each list) */
typedef struct { const char *kw; unsigned char patch, idx; unsigned short cat; const char *label; } McpSw;
static const McpSw mcp_sw[MCP_N] = {
    { "CHANGETD", 0, 1, 341, "Trackdisk Prefs" },
    { "AUTOACTIVATE", 0, 2, 3, "Screen Activation" },
    { "WBTITLEACTIVE", 0, 3, 7, "Activate on Workbenchtitle" },
    { "NOTOPAZ", 0, 4, 13, "ReplaceTopaz" },
    { "MOUSESPEEDER", 0, 5, 20, "Mouse-Speeder" },
    { "NOCAPSLOCK", 0, 6, 22, "No Capslock" },
    { "SCREENSMENU", 0, 7, 25, "ScreensMenu" },
    { "DEFPUBSCREEN", 0, 8, 27, "Default PubScreen" },
    { "SUNOPTS", 0, 9, 30, "Sun Options" },
    { "PROCESSOR", 0, 10, 35, "Processor" },
    { "BLANKER", 0, 11, 36, "Screen Blanker" },
    { "DIMMER", 0, 12, 37, "Screen Dimmer" },
    { "POINTERBLANKER", 0, 13, 38, "Pointer Blanker" },
    { "ASSIGNPREFS", 0, 14, 42, "AssignPrefs" },
    { "HOTKEYS", 0, 15, 44, "Hotkeys" },
    { "CAPSSHIFT", 0, 16, 119, "CapsShift" },
    { "MAPUMLAUTS", 0, 17, 120, "MapUmlauts" },
    { "SWAPJOYMOUSEPORT", 0, 18, 581, "SwapJoyMousePort" },
    { "PUBMODES", 0, 19, 125, "PubModes" },
    { "POWERSAVE", 0, 20, 280, "Power Saver" },
    { "WAITVALIDATE", 0, 21, 260, "Wait Validate" },
    { "SETQUANTUM", 0, 22, 528, "SetQuantum" },
    { "SNAP", 0, 23, 381, "Snap" },
    { "ALERTHISTORY", 0, 24, 14, "Alert-History" },
    { "WILDSTAR", 0, 25, 9, "Dos-Wildstar" },
    { "APPICON", 0, 26, 601, "AppIcon" },
    { "WINDOWSMENU", 0, 27, 617, "WindowsMenu" },
    { "LOGBOOK", 0, 28, 623, "LogBook" },
    { "WINDOWCLOCK", 0, 29, 667, "Window Clocks" },
    { "RAMPATCH", 1, 1, 370, "RamPatch" },
    { "PATCHRGB32", 1, 2, 2, "PatchRGB32" },
    { "ASSIGNWEDGE", 1, 3, 4, "AssignWedge" },
    { "APPCHANGE", 1, 4, 5, "AppChange" },
    { "LIBSEARCH", 1, 5, 6, "Library Search" },
    { "RTPATCH", 1, 6, 8, "ReqTools Patch" },
    { "ALERTTIMEOUT", 1, 7, 351, "AlertTimeOut" },
    { "FONTSEARCH", 1, 8, 10, "Font Search" },
    { "NOICONBORDER", 1, 9, 365, "No Iconborder" },
    { "AUTOMOUNT", 1, 10, 330, "Automount" },
    { "NEWWBTITLE", 1, 11, 16, "Change Workbenchtitle" },
    { "COPYMEMQUICK", 1, 12, 18, "CopyMemQuick" },
    { "NOGURU", 1, 13, 19, "NoGuru" },
    { "BORDERBLANK", 1, 14, 17, "BorderBlank" },
    { "TOOLTYPE", 1, 15, 23, "New ToolTypes" },
    { "CACHEFONTS", 1, 16, 24, "Cachefont" },
    { "HDPREFS", 1, 17, 516, "HD Prefs" },
    { "WBCLOCK", 1, 18, 28, "Title Clock" },
    { "QUICKLAYER", 1, 19, 29, "QuickLayers" },
    { "PATCHOPENWB", 1, 20, 31, "PatchOpenWB" },
    { "NEWLOOK", 1, 21, 33, "Force NewLook-Menus" },
    { "SCREENMAN", 1, 22, 39, "ScreenManager" },
    { "CRUNCHPATCH", 1, 23, 40, "CrunchPatch" },
    { "TOOLALIAS", 1, 24, 41, "ToolAlias" },
    { "FASTMEM", 1, 25, 43, "Memory Patch" },
    { "REQTIMEOUT", 1, 26, 45, "Requester Timeout" },
    { "HIRESPOINTER", 1, 27, 122, "Force Hires Pointer" },
    { "QUICKDRAW", 1, 28, 123, "QuickDraw" },
    { "NEWEDIT", 1, 29, 124, "NewEdit" },
    { "WBABOUT", 1, 30, 327, "WBAbout" },
    { "SHAPESHIFTER", 1, 31, 127, "ShapeShifter" },
    { "LOCKPATCH", 1, 32, 261, "Lock Patch" },
    { "FRAMEIHACK", 1, 33, 267, "FrameIHack" },
    { "SYSIHACK", 1, 34, 269, "SysIHack" },
    { "NEWGADTOOLS", 1, 35, 288, "New Gadtools" },
    { "NODISPLAYBEEP", 1, 36, 328, "No Displaybeep" },
    { "PATCHMATH", 1, 37, 329, "Patch Mathieeesingbas" },
    { "WBGAUGE", 1, 38, 349, "WBGauge" },
    { "CYCLETOMENU", 1, 39, 350, "CycleToMenu" },
    { "MOVEWINDOW", 1, 40, 11, "Solid Windowmoving" },
    { "SIZEWINDOW", 1, 41, 12, "Solid Windowsizing" },
    { "VIRTUALICONS", 1, 42, 610, "Virtual Icons" },
    { "MCPVARNAMES", 1, 43, 639, "MCP Var Names" },
    { "CLOCK", 1, 44, 651, "New Clock" },
    { "MENUSHADDOW", 1, 45, 613, "Menu-Shadow" },
    { "WINDOWGADGETS", 1, 46, 681, "Add Window Gadgets" },
};

static int mcp_find(int patch, int idx)
{
    int i;
    for (i = 0; i < MCP_N; i++) if (mcp_sw[i].patch == patch && mcp_sw[i].idx == idx) return i;
    return -1;
}

/* the header check (C:0x1584-0x15c6): "MCP-CONFIG\nVERSION=" then the version to the line end (C:0x15d0);
 * returns the offset of the first line after it, 0 = not an MCP configuration */
static u32 mcp_body(const u8 *b, u32 len, char *ver, int verlen)
{
    u32 p = 19, n = 0;
    if (len < 19 || memcmp(b, "MCP-CONFIG\nVERSION=", 19)) return 0;
    while (p < len && b[p] != '\n') { if (ver && (int)n < verlen - 1) ver[n++] = (char)b[p]; p++; }
    if (ver && verlen) ver[n] = 0;
    return p < len ? p + 1 : 0;
}

/* one line seen by the reader's main loop (C:0x15e2-0x168a): -2 = END-CONFIG (C:0x169e), -1 = no section header,
 * else the switch (MCP_N = INTERNAL); *val = 1 "O","N" / 0 "O","F","F" / -2 anything else (line skipped, C:0x160c) */
static int mcp_line(const u8 *l, u32 n, int *val)
{
    int i;
    if (n >= 10 && !memcmp(l, "END-CONFIG", 10)) return -2;
    if (!n || l[0] != '[') return -1;
    for (i = 0; i <= MCP_N; i++) {       /* C:0x170c: '[' keyword '=' */
        const char *k = i < MCP_N ? mcp_sw[i].kw : "INTERNAL";
        u32 kl = (u32)strlen(k);
        const u8 *v;
        if (n < kl + 2 || memcmp(l + 1, k, kl) || l[kl + 1] != '=') continue;
        v = l + kl + 2;
        n -= kl + 2;
        *val = n >= 2 && v[0] == 'O' && v[1] == 'N' ? 1 : n >= 3 && v[0] == 'O' && v[1] == 'F' && v[2] == 'F' ? 0 : -2;
        return i;
    }
    return -1;
}

/* the switches as read: -1 no header in the file, -2 only unreadable values, 0 OFF, 1 ON (the last one wins, as the
 * reader sets the bit at each header, C:0x1652/0x1684); 0 = taken, 1 = not an MCP configuration */
int mcp_read(const u8 *b, u32 len, signed char st[MCP_N], char *ver, int verlen)
{
    u32 p = mcp_body(b, len, ver, verlen);
    int i, v;
    for (i = 0; i < MCP_N; i++) st[i] = -1;
    if (!p) return 1;
    while (p < len) {
        u32 e = p;
        while (e < len && b[e] != '\n') e++;
        i = mcp_line(b + p, e - p, &v);
        if (i == -2) break;
        if (i >= 0 && i < MCP_N) { if (v >= 0) st[i] = (signed char)v; else if (st[i] == -1) st[i] = -2; }
        p = e + 1;
    }
    return 0;
}

/* the file with the switches set: want[i] = 0/1 makes every header line of switch i say so, -1 leaves it. A line
 * that changes is written as the editor's writer does (C:0x145c2-0x14642: '[' keyword "=ON]" or "=OFF]"); every
 * other byte is kept. NULL when out of memory or not an MCP configuration. */
u8 *mcp_build(const u8 *b, u32 len, const signed char want[MCP_N], u32 *olen)
{
    u32 p = mcp_body(b, len, NULL, 0), o, cap = len + MCP_N * 2 + 1;
    u8 *out;
    int i, v;
    if (!p || !(out = malloc(cap))) return NULL;
    memcpy(out, b, p);
    o = p;
    while (p < len) {
        u32 e = p;
        while (e < len && b[e] != '\n') e++;
        i = mcp_line(b + p, e - p, &v);
        if (i == -2) { memcpy(out + o, b + p, len - p); o += len - p; p = len; break; }
        if (i >= 0 && i < MCP_N && want[i] >= 0 && v != want[i])
            o += (u32)snprintf((char *)out + o, cap - o, "[%s=%s]", mcp_sw[i].kw, want[i] ? "ON" : "OFF");
        else { memcpy(out + o, b + p, e - p); o += e - p; }
        if (e < len) out[o++] = '\n';
        p = e + 1;
    }
    *olen = o;
    return out;
}

/* the switches the editor shows "N/A" and always writes OFF (C:0xb2e-0xc60; tt = NOAUTODESELECT, C:0x1374):
 * all in the Patches list. execver = exec's lib_Version (C:0x110), attn = AttnFlags (C:0xb90), chiprev =
 * ChipRevBits0 (C:0xbb2), verver = version.library's lib_Version (C:0x190). */
void mcp_unavail(long tt, int execver, unsigned attn, unsigned chiprev, int verver, unsigned char un[MCP_N])
{
    static const unsigned char old[] = { 2, 9, 21, 33, 27, 20, 0 }, v44[] = { 9, 30, 0 },
        v50[] = { 7, 20, 27, 30, 31, 33, 34, 37, 38, 0 };      /* D:0x92c0, D:0x92ce, D:0x92d4 */
    const unsigned char *q;
    memset(un, 0, MCP_N);
#define NA(n) do { int k_ = mcp_find(1, (n)); if (k_ >= 0) un[k_] = 1; } while (0)
    /* bit 7: the Features bytes at D:0x9304 (none) */
    if (!(tt & 0x40)) NA(9);                                     /* D:0x9308 */
    if (!(attn & 8)) NA(37);                                     /* no AFF_68040 (C:0xb90) */
    if (!(tt & 4)) {
        if (!(chiprev & 2) && execver < 39) NA(46);              /* no GFXF_HR_DENISE before V39 */
        if (chiprev & 8) NA(2);                                  /* GFXF_AA_LISA */
    }
    if (!(tt & 1)) {
        if (execver < 39) for (q = old; *q; q++) NA(*q);
        if (verver >= 44) for (q = v44; *q; q++) NA(*q);
        if (verver >= 50) for (q = v50; *q; q++) NA(*q);
    }
#undef NA
}

#ifdef AP_NO_GUI
/* host tests: the label and keyword of a switch, for the checks */
const char *mcp_kw(int i) { return i >= 0 && i < MCP_N ? mcp_sw[i].kw : NULL; }
int mcp_count(void) { return MCP_N; }
#endif

#ifndef AP_NO_GUI
#include <workbench/workbench.h>
#include <workbench/icon.h>
#include <graphics/gfxbase.h>
#include <proto/icon.h>

struct Library *IconBase;
static u8 *base;                         /* the file the switches were read from */
static u32 base_len;
static int base_env;                     /* 1: read from ENV: (start, Restore): rebased on ENV: at write time */
static signed char st0[MCP_N], cur[MCP_N];
static unsigned char un[MCP_N];
static char ver[16];
static int built, quiet;
static Object *chk[MCP_N], *t_ver, *t_msg;

/* NOAUTODESELECT of the editor's icon (C:0x2a8-0x30c, handler C:0x1374 -> StrToLong C:0x3e06 on 7 characters) */
static long mcp_tooltype(void)
{
    struct DiskObject *d;
    long r = 0;
    if (!IconBase) IconBase = OpenLibrary((STRPTR)"icon.library", 37);
    if (!IconBase || !(d = GetDiskObject((STRPTR)"SYS:Prefs/MCP"))) return 0;
    {
        char *s = (char *)FindToolType((CONST_STRPTR *)d->do_ToolTypes, (STRPTR)"NOAUTODESELECT");
        if (s) {
            char t[8];
            LONG v = 0;
            int n = 0;
            while (n < 7 && s[n] && s[n] != '\n' && s[n] != ' ') { t[n] = s[n]; n++; }
            t[n] = 0;
            if (StrToLong((STRPTR)t, &v) >= 0) r = v;      /* bug 7: no number = 0 */
        }
    }
    FreeDiskObject(d);
    return r;
}

static void mcp_avail(void)
{
    struct Library *v = OpenLibrary((STRPTR)"version.library", 0);
    int vv = v ? v->lib_Version : 0;                         /* bug 8 */
    if (v) CloseLibrary(v);
    mcp_unavail(mcp_tooltype(), SysBase->LibNode.lib_Version, SysBase->AttnFlags,
                GfxBase->ChipRevBits0, vv, un);
}

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(149, "MCP Preferences"), (STRPTR)"OK", (STRPTR)"%s", (ULONG)t);
}

/* takes a file as the page's base; 0 = not an MCP configuration (nothing changed, bug 2) */
static int take(u8 *b, u32 len, int env)
{
    signed char s[MCP_N];
    char v[16];
    int i;
    if (mcp_read(b, len, s, v, sizeof v)) { free(b); return 0; }
    free(base);
    base = b; base_len = len; base_env = env;
    memcpy(ver, v, sizeof ver);
    for (i = 0; i < MCP_N; i++) {        /* an N/A switch shows OFF (C:0x14612: written OFF) */
        st0[i] = s[i];
        cur[i] = un[i] && s[i] >= 0 ? 0 : s[i];
    }
    return 1;
}

static int load(const char *path, int env)
{
    u8 *b = NULL;
    u32 l = 0;
    if (!io_load(path, &b, &l)) { free(b); return 0; }
    return take(b, l, env);
}

static void show(void)
{
    int i;
    quiet = 1;
    for (i = 0; i < MCP_N; i++) {
        if (!chk[i]) continue;
        nnset(chk[i], MUIA_Selected, cur[i] == 1);
        nnset(chk[i], MUIA_Disabled, !base || un[i] || cur[i] < 0);
    }
    if (t_ver) nnset(t_ver, MUIA_Text_Contents, (ULONG)(base ? ver : ""));
    if (t_msg) nnset(t_msg, MUIA_ShowMe, !base);
    quiet = 0;
}

HOOK(chk_func)
{
    int i = (int)args[0];
    LONG v = 0;
    (void)h;
    if (quiet || i < 0 || i >= MCP_N || cur[i] < 0 || un[i]) return 0;
    get(o, MUIA_Selected, &v);
    cur[i] = v != 0;
    return 0;
}
HOOKDEF(chk_hook, chk_func);

static int touched(int i) { return cur[i] >= 0 && cur[i] != (un[i] ? 0 : st0[i]); }

static int pending(Page *p)
{
    int i;
    (void)p;
    if (!built || !base) return 0;
    for (i = 0; i < MCP_N; i++) if (touched(i)) return 1;
    return 0;
}

/* the text to write: the base (or ENV: as it is now, when the base came from ENV: and the original editor changed
 * it meanwhile), the switches the user changed, the N/A switches OFF (C:0x14612) */
static u8 *mcp_text(u32 *len)
{
    signed char want[MCP_N];
    const u8 *b = base;
    u32 l = base_len;
    u8 *now = NULL, *r;
    u32 nl = 0;
    int i;
    if (base_env && io_load(MCP_ENV, &now, &nl) && !mcp_body(now, nl, NULL, 0)) { free(now); now = NULL; }
    if (now) { b = now; l = nl; }
    for (i = 0; i < MCP_N; i++) want[i] = un[i] ? 0 : touched(i) ? cur[i] : -1;
    r = mcp_build(b, l, want, len);
    free(now);
    return r;
}

static int write_file(const char *path, const u8 *b, u32 l)
{
    BPTR f = Open((STRPTR)path, MODE_NEWFILE);
    LONG w = -1;
    if (f) { w = Write(f, (APTR)b, (LONG)l); Close(f); }
    return w == (LONG)l;
}

static void mkdirs(void)                 /* C:0x16f2-0x16d2: ENV:MCP2 and ENVARC:MCP2 when ENV:MCP2 is missing */
{
    BPTR l = Lock((STRPTR)"ENV:MCP2", ACCESS_READ);
    if (l) { UnLock(l); return; }
    if ((l = CreateDir((STRPTR)"ENV:MCP2")) != 0) UnLock(l);
    if ((l = CreateDir((STRPTR)"ENVARC:MCP2")) != 0) UnLock(l);
}

/* Save: ENV: then ENVARC: from one text (C:0x14748-0x147a4); Use: ENV: */
static const char *write_mcp(Page *p, int archive)
{
    static char m[160];
    u8 *b;
    u32 l;
    if (!built || !base || (!p->shown && !pending(p))) return NULL;
    if (!(b = mcp_text(&l))) return "Out of memory";
    mkdirs();
    if (!write_file(MCP_ENV, b, l) || (archive && !write_file(MCP_ARC, b, l))) {   /* bug 4 */
        free(b);
        snprintf(m, sizeof m, "%s could not be written.", archive ? MCP_ARC : MCP_ENV);
        return m;
    }
    take(b, l, 1);
    show();
    return NULL;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    int i;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0:                              /* Open... (C:0x5ae): the file replaces the page's */
        if (!load(path, 0)) { say("This file is not an MCP configuration."); return 1; }
        show();
        return 0;
    case 1: {                            /* Save as... (C:0x14676): the text to the chosen file only */
        u8 *b; u32 l;
        if (!base || !(b = mcp_text(&l))) return 1;
        i = write_file(path, b, l);
        free(b);
        if (!i) { say("The file could not be written."); return 1; }
        return 0;
    }
    case 2:                              /* Reset To Defaults: every switch OFF (state words cleared, C:0x1078) */
        for (i = 0; i < MCP_N; i++) if (cur[i] >= 0) cur[i] = 0;
        show();
        return 0;
    case 3:                              /* Last Saved */
        if (!load(MCP_ARC, 0)) say("ENVARC:MCP2/MCP.config could not be read.");
        show();
        return 0;
    case 4:                              /* Restore: ENV: as at start (C:0x155c) */
        load(MCP_ENV, 1);
        show();
        return 0;
    }
    return 1;
}
static struct Hook fileop_hook[5];

/* the list order: the editor inserts sorted (MUIV_List_Insert_Sorted, C:0x10ca) with C:0x144c0: escape
 * sequences skipped, each character ORed with 0x20 */
static int mcp_cmp(const char *a, const char *b)
{
    for (;;) {
        unsigned c1 = (unsigned char)*a++, c2;
        if (!c1) return *b ? -1 : 0;
        if (c1 == 27) { if (*a) a++; continue; }
        c1 |= 0x20;
        while (*b == 27) { b++; if (*b) b++; }
        c2 = (unsigned char)*b++ | 0x20;
        if (c1 != c2) return c2 > c1 ? -1 : 1;
    }
}

static Object *list_group(int patch)
{
    Object *g = ColGroup(6), End;      /* three switches a row: the 46 patches fit a 720-line screen */
    int ord[MCP_N], n = 0, i, k;
    if (!g) return NULL;
    for (i = 0; i < MCP_N; i++) {
        if (mcp_sw[i].patch != patch) continue;
        for (k = n; k > 0 && mcp_cmp(TR(mcp_sw[ord[k - 1]].cat, mcp_sw[ord[k - 1]].label),
                                    TR(mcp_sw[i].cat, mcp_sw[i].label)) > 0; k--) ord[k] = ord[k - 1];
        ord[k] = i;
        n++;
    }
    for (k = 0; k < n; k++) {
        i = ord[k];
        chk[i] = MUI_MakeObject(MUIO_Checkmark, NULL);
        set(chk[i], MUIA_CycleChain, 1);
        DoMethod(chk[i], MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&chk_hook, i);
        DoMethod(g, OM_ADDMEMBER, (ULONG)chk[i]);
        DoMethod(g, OM_ADDMEMBER, (ULONG)LLabel1(TR(mcp_sw[i].cat, mcp_sw[i].label)));
    }
    for (; n % 3; n++) { DoMethod(g, OM_ADDMEMBER, (ULONG)HSpace(0)); DoMethod(g, OM_ADDMEMBER, (ULONG)HSpace(0)); }
    return g;
}

static Object *page(Page *p)
{
    static const char *regs[3];
    int i;
    p->wintitle = TR(149, "MCP Preferences");
    mcp_avail();
    load(MCP_ENV, 1);                    /* the editor reads ENV: only (C:0x155c) */
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    regs[0] = TR(342, "Features");
    regs[1] = TR(580, "Patches");
    regs[2] = NULL;
    {
        Object *g = VGroup,
            Child, HGroup,                                   /* C:0x193fe: the top row */
                Child, Label1(TR(643, "Version of the configfile: V")),
                Child, t_ver = TextObject, MUIA_Text_Contents, "", End,
                Child, HSpace(0),
                End,
            Child, t_msg = TextObject, MUIA_ShowMe, FALSE, MUIA_Text_Contents,
                "\33cENV:MCP2/MCP.config is missing or is not an MCP configuration.\n"
                "Create it with the original editor.", End,
            Child, RegisterGroup(regs), MUIA_CycleChain, 1,
                Child, VGroup, Child, list_group(0), Child, VSpace(0), End,
                Child, VGroup, Child, list_group(1), Child, VSpace(0), End,
                End,
            Child, TextObject, MUIA_Text_Contents,
                "\33cThe options of each feature: MCP's own editor (SYS:Prefs/MCP).", End,
            End;
        built = g != NULL;
        if (built) show();
        return g;
    }
}

static void ex(void)
{
    int i;
    built = 0;
    for (i = 0; i < MCP_N; i++) chk[i] = NULL;
    t_ver = t_msg = NULL;
    free(base); base = NULL; base_len = 0;
    if (IconBase) { CloseLibrary(IconBase); IconBase = NULL; }
}

#endif

static const Module mod = {
    .name = "MCP", .title = "MCP", .version = "0.5", .kind = MK_ACTION, .editor = "SYS:Prefs/MCP",
    .categories = AP_CATEGORY_INPUT, .mflags = MF_EXT, .xflags = XF_KEEP_EDITOR,   /* the option pages */
    .page = PAGE(page), .exit = EXIT(ex), .write = WRITE(write_mcp),
    .wintitle = "MCP Preferences",
};

AP_INFO("Renaud Schweingruber",
        "MCP Preferences 1.48 (D. Gropp)",
        "Switches the features and patches of MCP, the Master Control Program, on or off (ENV:MCP2/MCP.config). Option pages stay in the original editor.")
AP_MODULE(mod, MCP, "0.5 (28.11.2026)")
