/* AHI - ENV:Sys/ahi.prefs (IFF FORM PREF: PRHD, AHIG, AHIU per unit); page like "AHI preferences 4.5"
 * (Martin Blom), its catalog ahiprefs.catalog by its numbers. docs/ahi-spec-2026-11-23.md has the editor's
 * behaviour with its code offsets. Units and modes are lists: an MK_ACTION module with its own file code
 * (ahi_parse/ahi_build, host-tested on the target's file: byte-identical round trip).
 *
 * Original bugs not copied (spec section 7): 1 PUBSCREEN unused (n/a); 2 unit cycle left on freed names after
 * Open/Reset/Last Saved/Restore (rebuilt here); 3 Gain text ignores its Muted step; 4/5 write and read errors
 * silent, quits anyway (reported here); 6/7/9/12 arguments, paths (n/a: UniPrefs' own); 8 unbounded unit name;
 * 10 frequency index clamped one too far; 11 empty mode list read past its header (no mode = first unit
 * values kept, nothing read); 13 harmless. Echo with both bits shown as "Disabled" (12, second half).
 */
#include "kit.h"

#define AHI_MAXU 16
#define AHIG_LEN 14
#define AHIU_LEN 32

typedef struct { u8 g[AHIG_LEN]; int n; u8 u[AHI_MAXU][AHIU_LEN]; } APrefs;

static u32 ab32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static void ap32(u8 *b, u32 v) { b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }

/* globals (0x5d2): everything 0, MaxCPU 0xe666 */
static void ahi_gdefaults(u8 *g) { memset(g, 0, AHIG_LEN); ap32(g + 8, 0xe666); }

/* a new unit (0x13c8): 1 channel, the best realtime mode (given), 8000 Hz, monitor 0, gain and volume 1.0 */
static void ahi_udefault(u8 *u, int unit, u32 mode)
{
    memset(u, 0, AHIU_LEN);
    u[0] = (u8)unit;
    u[3] = 1;
    ap32(u + 4, mode);
    ap32(u + 8, 8000);
    ap32(u + 16, 0x10000);
    ap32(u + 20, 0x10000);
}

/* list order: Music unit (255) first, then by unit number; equal numbers keep their file order */
static int uorder(const u8 *u) { return u[0] == 255 ? -1 : u[0]; }

static void ahi_insert(APrefs *a, const u8 *u)
{
    int k, at = a->n;
    if (a->n >= AHI_MAXU) return;
    while (at > 0 && uorder(a->u[at - 1]) > uorder(u)) at--;
    for (k = a->n; k > at; k--) memcpy(a->u[k], a->u[k - 1], AHIU_LEN);
    memcpy(a->u[at], u, AHIU_LEN);
    a->n++;
}

/* missing Music and 0-3 units made with the defaults (0x168a) */
static void ahi_complete(APrefs *a, u32 mode)
{
    static const int want[5] = { 255, 0, 1, 2, 3 };
    int i, k;
    u8 u[AHIU_LEN];
    for (i = 0; i < 5; i++) {
        for (k = 0; k < a->n && a->u[k][0] != want[i]; k++) ;
        if (k == a->n) { ahi_udefault(u, want[i], mode); ahi_insert(a, u); }
    }
}

/* parse (0x1498): 0 = taken, 1 = not a whole PREF FORM (nothing taken, as the editor) */
int ahi_parse(APrefs *a, const u8 *b, u32 len, u32 bestmode)
{
    APrefs t;
    u32 pos = 12, end;
    if (len < 12 || memcmp(b, "FORM", 4) || memcmp(b + 8, "PREF", 4)) return 1;
    end = 8 + ab32(b + 4);
    if (end > len) return 1;
    memset(&t, 0, sizeof t);
    ahi_gdefaults(t.g);
    while (pos + 8 <= end) {
        u32 id = ab32(b + pos), sz = ab32(b + pos + 4);
        const u8 *c = b + pos + 8;
        if (pos + 8 + sz > end) return 1;
        if (id == PF_ID('A','H','I','G')) memcpy(t.g, c, sz < AHIG_LEN ? sz : AHIG_LEN);
        else if (id == PF_ID('A','H','I','U')) {
            u8 u[AHIU_LEN];
            memset(u, 0, AHIU_LEN);
            memcpy(u, c, sz < AHIU_LEN ? sz : AHIU_LEN);
            ahi_insert(&t, u);
        }
        pos += 8 + sz + (sz & 1);
    }
    ahi_complete(&t, bestmode);
    *a = t;
    return 0;
}

/* the file as the editor writes it (0x19b6) */
u8 *ahi_build(const APrefs *a, u32 *len)
{
    u32 l = 12 + 8 + 6 + 8 + AHIG_LEN + (u32)a->n * (8 + AHIU_LEN);
    u8 *b = malloc(l), *o;
    int i;
    if (!b) return NULL;
    memcpy(b, "FORM", 4); ap32(b + 4, l - 8); memcpy(b + 8, "PREF", 4);
    o = b + 12;
    memcpy(o, "PRHD", 4); ap32(o + 4, 6); memset(o + 8, 0, 6); o += 14;
    memcpy(o, "AHIG", 4); ap32(o + 4, AHIG_LEN); memcpy(o + 8, a->g, AHIG_LEN); o += 8 + AHIG_LEN;
    for (i = 0; i < a->n; i++) { memcpy(o, "AHIU", 4); ap32(o + 4, AHIU_LEN); memcpy(o + 8, a->u[i], AHIU_LEN); o += 8 + AHIU_LEN; }
    *len = l;
    return b;
}

#ifdef AP_NO_GUI
/* host test: parse the file, build it again; 0 = the same bytes */
int ahi_roundtrip(const u8 *b, u32 len, int *units)
{
    static APrefs a;
    u8 *o;
    u32 ol;
    int d;
    if (ahi_parse(&a, b, len, 0)) return 1;
    *units = a.n;
    if (!(o = ahi_build(&a, &ol))) return 2;
    d = ol != len ? 3 : memcmp(o, b, len) ? 4 : 0;
    free(o);
    return d;
}
#endif

#ifndef AP_NO_GUI
#include <devices/ahi.h>
#include <proto/ahi.h>

#define CATALOG "ahiprefs.catalog"
#define ENVFILE "ENV:Sys/ahi.prefs"
#define ARCFILE "ENVARC:Sys/ahi.prefs"

struct Library *AHIBase;
struct Library *MathIeeeDoubBasBase;      /* libnix soft-float doubles (AP_LIBS_AHI = -lm) */
static struct MsgPort *ahi_mp;
static struct AHIRequest *ahi_io;

/* ---- dB arithmetic: the editor's 20*log10 / 10^(x/20) (SAS/C doubles), here without libm ---- */

static double ln_(double x)              /* x > 0: x = m * 2^e, ln m by atanh series */
{
    int e = 0, k;
    double y, y2, s = 0, t;
    while (x >= 2) { x /= 2; e++; }
    while (x < 1) { x *= 2; e--; }
    if (x > 1.41421356237309505) { x /= 2; e++; }
    y = (x - 1) / (x + 1); y2 = y * y; t = y;
    for (k = 1; k < 60; k += 2) { s += t / k; t *= y2; }
    return 2 * s + e * 0.69314718055994530942;
}
static double exp_(double x)             /* exp by halving and Taylor */
{
    int n = 0, k;
    double s = 1, t = 1;
    while (x > 0.5 || x < -0.5) { x /= 2; n++; }
    for (k = 1; k < 30; k++) { t *= x / k; s += t; }
    while (n--) s *= s;
    return s;
}
static double floor_(double x) { long l = (long)x; return (double)(x < l ? l - 1 : l); }
static double db(u32 fixed) { return 20.0 * ln_(fixed / 65536.0) / 2.30258509299404568402; }
static u32 undb(double d) { return (u32)(long)(exp_(d / 20.0 * 2.30258509299404568402) * 65536.0 + 0.5); }

/* ---- state ---------------------------------------------------------------------------------- */

typedef struct { u32 id; char name[80]; } Mode;

static APrefs ap;
static u8 *snap;
static u32 snaplen;
static Mode *modes;
static int nmodes, cunit, cmode, built, quiet;
static const char **mnames, *unames[AHI_MAXU + 1];
static char unbuf[AHI_MAXU][32];
static char info[400], ivals[4][32];
/* GUI state of the shown unit (bss 36-108) */
static LONG freqs, maxch, nin, nout, lvlpos[3], lvlcnt[3], lvloff[3];
static double lvlmin[3];
static Object *cy_unit, *lst, *t_info, *sl[7], *tx[7], *cy_debug, *cy_echo, *cy_surr, *cy_clip, *sl_cpu;
enum { S_FREQ, S_CH, S_VOL, S_MON, S_GAIN, S_IN, S_OUT };

static u32 bestmode(void)
{
    struct TagItem t[] = { { AHIDB_Realtime, TRUE }, { TAG_DONE, 0 } };
    return AHIBase ? AHI_BestAudioIDA(t) : 0;
}

static void unit_names(void)             /* 0x1450 / 0x17d4 */
{
    int i;
    for (i = 0; i < ap.n; i++) {
        if (ap.u[i][0] == 255) snprintf(unbuf[i], sizeof unbuf[i], "%s", TR(18, "Music unit"));
        else snprintf(unbuf[i], sizeof unbuf[i], TR(17, "Unit %ld"), (long)ap.u[i][0]);
        unames[i] = unbuf[i];
    }
    unames[ap.n] = NULL;
}

static int mcmp(const void *a, const void *b)
{
    return Stricmp((STRPTR)((const Mode *)a)->name, (STRPTR)((const Mode *)b)->name);
}

/* the modes for a unit (0x16c2): all for the Music unit, realtime ones for device units, sorted by name */
static void build_modes(int music)
{
    u32 id = AHI_INVALID_ID;
    int cap = 0, i;
    free(modes); modes = NULL; nmodes = 0;
    free(mnames); mnames = NULL;
    while (AHIBase && (id = AHI_NextAudioID(id)) != AHI_INVALID_ID) {
        char nm[80];
        ULONG rt = FALSE;
        struct TagItem t[] = { { AHIDB_BufferLen, 80 }, { AHIDB_Name, (ULONG)nm }, { AHIDB_Realtime, (ULONG)&rt },
                               { TAG_DONE, 0 } };
        nm[0] = 0;
        AHI_GetAudioAttrsA(id, NULL, t);
        if (!music && !rt) continue;
        if (nmodes == cap) {
            Mode *n = realloc(modes, (size_t)(cap = cap ? cap * 2 : 32) * sizeof *n);
            if (!n) break;
            modes = n;
        }
        modes[nmodes].id = id;
        snprintf(modes[nmodes].name, sizeof modes[0].name, "%s", nm);
        nmodes++;
    }
    /* a stable sort: equal names keep the scan order */
    for (i = 1; i < nmodes; i++) {
        Mode m = modes[i];
        int k = i;
        while (k > 0 && mcmp(&modes[k - 1], &m) > 0) { modes[k] = modes[k - 1]; k--; }
        modes[k] = m;
    }
    if ((mnames = malloc((size_t)(nmodes + 1) * sizeof *mnames)) != NULL) {
        for (i = 0; i < nmodes; i++) mnames[i] = modes[i].name;
        mnames[nmodes] = NULL;
    }
}

static void lvl_text(int k, char *b, int len)       /* "Muted" / "%+4.1f dB" (0x107e; bug 3: Gain too) */
{
    LONG p = lvlpos[k];
    double d;
    long t;
    if (lvloff[k] && p == 0) { snprintf(b, len, "%s", TR(30, "Muted")); return; }
    d = (p - lvloff[k]) * 0.5 + lvlmin[k];
    t = (long)(d * 10 + (d < 0 ? -0.5 : 0.5));
    snprintf(b, len, "%c%ld.%ld dB", t < 0 ? '-' : '+', (t < 0 ? -t : t) / 10, (t < 0 ? -t : t) % 10);
}

static void set_text(int s)
{
    char b[64];
    LONG v = 0;
    get(sl[s], MUIA_Numeric_Value, &v);
    switch (s) {
    case S_FREQ: {
        ULONG f = 0;
        struct TagItem t[] = { { AHIDB_FrequencyArg, (ULONG)v }, { AHIDB_Frequency, (ULONG)&f }, { TAG_DONE, 0 } };
        if (cmode >= 0) AHI_GetAudioAttrsA(modes[cmode].id, NULL, t);
        snprintf(b, sizeof b, "%lu Hz", (unsigned long)f);
        break;
    }
    case S_CH:
        if (ap.u[cunit][0] == 255) snprintf(b, sizeof b, "%s", TR(26, ""));
        else snprintf(b, sizeof b, "%ld", (long)v);
        break;
    case S_VOL: case S_MON: case S_GAIN: lvlpos[s - S_VOL] = v; lvl_text(s - S_VOL, b, sizeof b); break;
    case S_IN: case S_OUT: {
        char nm[32];
        LONG n = s == S_IN ? nin : nout;
        struct TagItem t[] = { { AHIDB_BufferLen, 32 }, { s == S_IN ? AHIDB_InputArg : AHIDB_OutputArg, (ULONG)v },
                               { s == S_IN ? AHIDB_Input : AHIDB_Output, (ULONG)nm }, { TAG_DONE, 0 } };
        nm[0] = 0;
        if (!n) snprintf(b, sizeof b, "%s", s == S_IN ? TR(32, "No inputs") : TR(34, "No outputs"));
        else { if (cmode >= 0) AHI_GetAudioAttrsA(modes[cmode].id, NULL, t); snprintf(b, sizeof b, "%s", nm); }
        break;
    }
    }
    set(tx[s], MUIA_Text_Contents, (ULONG)b);
}

static void slider_set(int s, LONG max, LONG v)
{
    if (max < 0) max = 0;
    if (v > max) v = max;
    if (v < 0) v = 0;
    quiet = 1;
    set(sl[s], MUIA_Numeric_Max, max);
    set(sl[s], MUIA_Numeric_Value, v);
    quiet = 0;
}

/* the unit's values on the gadgets for the selected mode (0x67e) */
static void show_mode(void)
{
    u8 *u = ap.u[cunit];
    ULONG idx = 0, fr = 0, mx = 0, ni = 0, no = 0, rec = FALSE, fd = FALSE, mn[3] = { 0, 0, 0 }, mxl[3] = { 0, 0, 0 };
    u32 cur[3];
    int k;
    if (cmode < 0) { set(t_info, MUIA_Text_Contents, (ULONG)""); return; }
    {
        struct TagItem t[] = {
            { AHIDB_IndexArg, ab32(u + 8) }, { AHIDB_Index, (ULONG)&idx }, { AHIDB_Frequencies, (ULONG)&fr },
            { AHIDB_MaxChannels, (ULONG)&mx }, { AHIDB_Inputs, (ULONG)&ni }, { AHIDB_Outputs, (ULONG)&no },
            { AHIDB_MinOutputVolume, (ULONG)&mn[0] }, { AHIDB_MaxOutputVolume, (ULONG)&mxl[0] },
            { AHIDB_MinMonitorVolume, (ULONG)&mn[1] }, { AHIDB_MaxMonitorVolume, (ULONG)&mxl[1] },
            { AHIDB_MinInputGain, (ULONG)&mn[2] }, { AHIDB_MaxInputGain, (ULONG)&mxl[2] },
            { AHIDB_Record, (ULONG)&rec }, { AHIDB_FullDuplex, (ULONG)&fd },
            { AHIDB_BufferLen, 32 }, { AHIDB_Author, (ULONG)ivals[0] }, { AHIDB_Copyright, (ULONG)ivals[1] },
            { AHIDB_Driver, (ULONG)ivals[2] }, { AHIDB_Version, (ULONG)ivals[3] }, { TAG_DONE, 0 } };
        for (k = 0; k < 4; k++) ivals[k][0] = 0;
        AHI_GetAudioAttrsA(modes[cmode].id, NULL, t);
    }
    for (k = 0; k < 4; k++) {               /* trailing CR/LF removed (0xd48) */
        int l = (int)strlen(ivals[k]);
        while (l && (ivals[k][l - 1] == '\n' || ivals[k][l - 1] == '\r')) ivals[k][--l] = 0;
    }
    snprintf(info, sizeof info, "0x%08lx\n%s\n%s\n%s\nDevs:AHI/%s.audio\n%s", (unsigned long)modes[cmode].id,
             rec ? (fd ? TR(20, "Full duplex") : TR(21, "Half duplex")) : TR(22, "Nope"),
             ivals[0], ivals[1], ivals[2], ivals[3]);
    set(t_info, MUIA_Text_Contents, (ULONG)info);
    freqs = (LONG)fr; maxch = mx > 32 ? 32 : (LONG)mx; nin = (LONG)ni; nout = (LONG)no;
    cur[0] = ab32(u + 20); cur[1] = ab32(u + 12); cur[2] = ab32(u + 16);
    for (k = 0; k < 3; k++) {
        u32 lo = mn[k];
        lvloff[k] = lo == 0;
        if (!lo) lo = 1;
        if (!mxl[k]) { lvlpos[k] = 0; lvlmin[k] = 0; lvlcnt[k] = 0; continue; }
        lvlmin[k] = floor_(2 * db(lo) + 0.5) * 0.5;
        lvlcnt[k] = (LONG)((floor_(2 * db(mxl[k]) + 0.5) * 0.5 - lvlmin[k]) / 0.5 + 1 + lvloff[k]);
        lvlpos[k] = cur[k] ? (LONG)((db(cur[k]) - lvlmin[k]) / 0.5 + 0.5 + lvloff[k]) : 0;
        if (lvlpos[k] < 0) lvlpos[k] = 0;
    }
    slider_set(S_FREQ, freqs - 1, (LONG)idx);          /* bug 10: Frequencies - 1 */
    set(sl[S_CH], MUIA_Numeric_Min, maxch >= 1 ? 1 : 0);
    slider_set(S_CH, maxch, (*(u16 *)(u + 2)));
    slider_set(S_VOL, lvlcnt[0] - 1, lvlpos[0]);
    slider_set(S_MON, lvlcnt[1] - 1, lvlpos[1]);
    slider_set(S_GAIN, lvlcnt[2] - 1, lvlpos[2]);
    slider_set(S_IN, nin - 1, (LONG)ab32(u + 24));
    slider_set(S_OUT, nout - 1, (LONG)ab32(u + 28));
    set(sl[S_FREQ], MUIA_Disabled, freqs <= 1);
    set(sl[S_CH], MUIA_Disabled, ap.u[cunit][0] == 255 || maxch <= 1);
    for (k = 0; k < 3; k++) set(sl[S_VOL + k], MUIA_Disabled, lvlcnt[k] <= 1);
    set(sl[S_IN], MUIA_Disabled, nin <= 1);
    set(sl[S_OUT], MUIA_Disabled, nout <= 1);
    for (k = 0; k < 7; k++) set_text(k);
}

/* the gadgets into the shown unit (0xdae) */
static void store(void)
{
    u8 *u = ap.u[cunit];
    LONG v = 0;
    ULONG f = 0;
    int k;
    if (!built || cmode < 0) return;
    get(sl[S_CH], MUIA_Numeric_Value, &v);
    *(u16 *)(u + 2) = u[0] == 255 ? 0 : (u16)v;
    ap32(u + 4, modes[cmode].id);
    get(sl[S_FREQ], MUIA_Numeric_Value, &v);
    {
        struct TagItem t[] = { { AHIDB_FrequencyArg, (ULONG)v }, { AHIDB_Frequency, (ULONG)&f }, { TAG_DONE, 0 } };
        AHI_GetAudioAttrsA(modes[cmode].id, NULL, t);
        ap32(u + 8, f);
    }
    for (k = 0; k < 3; k++) {
        static const int off[3] = { 20, 12, 16 };
        u32 x;
        if (!lvlcnt[k]) continue;        /* no range: the value kept */
        get(sl[S_VOL + k], MUIA_Numeric_Value, &v);
        x = (lvloff[k] && v == 0) ? 0 : undb((v - lvloff[k]) * 0.5 + lvlmin[k]);
        ap32(u + off[k], x);
    }
    get(sl[S_IN], MUIA_Numeric_Value, &v); ap32(u + 24, (u32)v);
    get(sl[S_OUT], MUIA_Numeric_Value, &v); ap32(u + 28, (u32)v);
}

/* a unit shown (0x60e): its mode list, its mode chosen (not listed: the first) */
static void show_unit(int i)
{
    u32 id;
    int k;
    cunit = i;
    build_modes(ap.u[i][0] == 255);
    id = ab32(ap.u[i] + 4);
    for (cmode = 0; cmode < nmodes && modes[cmode].id != id; cmode++) ;
    if (cmode == nmodes) cmode = nmodes ? 0 : -1;
    quiet = 1;
    set(lst, MUIA_List_Quiet, TRUE);
    DoMethod(lst, MUIM_List_Clear);
    for (k = 0; k < nmodes; k++) DoMethod(lst, MUIM_List_InsertSingle, (ULONG)mnames[k], MUIV_List_Insert_Bottom);
    set(lst, MUIA_List_Quiet, FALSE);
    set(lst, MUIA_List_Active, cmode >= 0 ? cmode : MUIV_List_Active_Off);
    quiet = 0;
    show_mode();
}

static void show_globals(void)
{
    const u8 *g = ap.g;
    int echo = (g[5] ? 2 : 0) | (g[7] ? 1 : 0);
    quiet = 1;
    nnset(cy_debug, MUIA_Cycle_Active, g[1] > 3 ? 0 : g[1]);
    nnset(cy_echo, MUIA_Cycle_Active, echo > 2 ? 2 : echo);
    nnset(cy_surr, MUIA_Cycle_Active, g[3] ? 1 : 0);
    nnset(cy_clip, MUIA_Cycle_Active, g[13] ? 1 : 0);
    nnset(sl_cpu, MUIA_Numeric_Value, (LONG)(((long)ab32(g + 8) * 100 + 0x8000) / 65536));
    quiet = 0;
}

static void show_all(void)               /* bug 2: the unit cycle gets its new names */
{
    unit_names();
    quiet = 1;
    set(cy_unit, MUIA_Cycle_Entries, (ULONG)unames);
    set(cy_unit, MUIA_Cycle_Active, 0);
    quiet = 0;
    show_globals();
    show_unit(0);
}

enum { G_UNIT, G_LIST, G_SL, G_DEBUG = G_SL + 7, G_ECHO, G_SURR, G_CLIP, G_CPU };

HOOK(gad_func)
{
    int g = (int)args[0];
    LONG v = 0;
    u8 *gp = ap.g;
    (void)h;
    if (quiet) return 0;
    get(o, g == G_UNIT || (g >= G_DEBUG && g <= G_CLIP) ? MUIA_Cycle_Active : g == G_LIST ? MUIA_List_Active
        : MUIA_Numeric_Value, &v);
    switch (g) {
    case G_UNIT: store(); show_unit((int)v); break;
    case G_LIST: if (v >= 0 && v < nmodes && v != cmode) { store(); cmode = (int)v; show_mode(); } break;
    case G_DEBUG: gp[0] = 0; gp[1] = (u8)v; break;
    case G_ECHO: gp[4] = 0; gp[5] = v == 2; gp[6] = 0; gp[7] = v == 1; break;
    case G_SURR: gp[2] = 0; gp[3] = (u8)(v != 0); break;
    case G_CLIP: gp[12] = 0; gp[13] = (u8)(v != 0); break;
    case G_CPU: ap32(gp + 8, (u32)(((u32)v << 16) / 100)); break;
    default: set_text(g - G_SL); break;
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static void watch(Object *o, ULONG attr, int g)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
}

/* "_Frequency" -> "Frequency" (the editor's labels: '_' removed, 0x2a1e) */
static const char *nous(const char *s)
{
    static char b[16][48];
    static int k;
    char *d = b[k++ & 15], *r = d;
    for (; *s && d - r < 47; s++) if (*s != '_') *d++ = *s;
    *d = 0;
    return r;
}

/* ---- files ------------------------------------------------------------------------------------ */

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(53, "AHI preferences"), (STRPTR)TR(52, "OK"), (STRPTR)"%s", (ULONG)t);
}

/* the load wrapper (0x5b8): defaults first, then the file if it is a whole PREF FORM; NULL = defaults */
static int load(const char *path, int quiet_missing)
{
    u8 *b = NULL;
    u32 len = 0;
    int ok = 1;
    memset(&ap, 0, sizeof ap);
    ahi_gdefaults(ap.g);
    if (path) {
        if (!io_load(path, &b, &len)) { ok = 0; if (!quiet_missing) say("Unable to read the file."); }
        else if (ahi_parse(&ap, b, len, bestmode())) {          /* bug 5: said */
            ok = 0;
            memset(&ap, 0, sizeof ap);
            ahi_gdefaults(ap.g);
            if (!quiet_missing) say("Not an AHI preferences file.");
        }
        free(b);
    }
    if (!ap.n) ahi_complete(&ap, bestmode());
    return ok;
}

static void remember(void)
{
    free(snap);
    snap = ahi_build(&ap, &snaplen);
}

static const char *write_to(const char *path)
{
    static char m[200];
    u8 *b;
    u32 len;
    BPTR f;
    LONG n;
    if (!(b = ahi_build(&ap, &len))) return "Out of memory";
    if (!(f = Open((STRPTR)path, MODE_NEWFILE))) {                /* through a hard link, as the editor */
        char why[80];
        free(b);
        Fault(IoErr(), NULL, (STRPTR)why, sizeof why);
        snprintf(m, sizeof m, "%s:\n%s", path, why);
        return m;
    }
    n = Write(f, b, (LONG)len);
    Close(f);
    free(b);
    if (n != (LONG)len) { snprintf(m, sizeof m, "%s: write error", path); return m; }
    return NULL;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    const char *m;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: load(path, 0); show_all(); return 0;                    /* Open... */
    case 1: store(); if ((m = write_to(path)) != NULL) { say(m); return 1; } return 0;   /* Save As */
    case 2: load(NULL, 1); show_all(); return 0;                    /* Reset To Defaults */
    case 3: load(ARCFILE, 0); show_all(); return 0;                 /* Last Saved */
    case 4: load(ENVFILE, 1); show_all(); return 0;                 /* Restore: the start file again */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p)
{
    u8 *b;
    u32 len;
    int d;
    (void)p;
    if (!built) return 0;
    store();
    if (!(b = ahi_build(&ap, &len))) return 0;
    d = !snap || len != snaplen || memcmp(b, snap, len);
    free(b);
    return d;
}

/* Save: ENV then ENVARC; Use: ENV (0x3e12) */
static const char *write_ahi(Page *p, int archive)
{
    const char *m;
    if (!built || (!p->shown && !pending(p))) return NULL;
    store();
    if ((m = write_to(ENVFILE)) != NULL) return m;
    if (archive && (m = write_to(ARCFILE)) != NULL) return m;
    remember();
    return NULL;
}

static Object *cyc(const char **e, int g)
{
    Object *c = CycleObject, MUIA_Cycle_Entries, e, MUIA_CycleChain, 1, End;
    watch(c, MUIA_Cycle_Active, g);
    return c;
}

static Object *page(Page *p)
{
    static const char *regs[3], *dbg[5], *echo[4], *surr[3], *clip[3];
    static const LONG reg_id[] = { 15, 16, 0 }, dbg_id[] = { 40, 41, 42, 43, 0 }, echo_id[] = { 44, 45, 46, 0 },
                      surr_id[] = { 47, 48, 0 }, clip_id[] = { 60, 61, 0 };
    static const LONG lab_id[7] = { 24, 25, 27, 28, 29, 31, 33 };
    static const char *const lab[7] = { "_Frequency", "C_hannels", "_Volume", "_Monitor", "_Gain", "_Input", "_Output" };
    Object *opts, *g;
    int i;
    p->wintitle = TR(53, "AHI preferences");
    if (!ahi_mp && (ahi_mp = CreateMsgPort()) != NULL &&
        (ahi_io = (struct AHIRequest *)CreateIORequest(ahi_mp, sizeof(struct AHIRequest))) != NULL) {
        ahi_io->ahir_Version = 4;
        if (!OpenDevice((STRPTR)AHINAME, AHI_NO_UNIT, (struct IORequest *)ahi_io, 0))
            AHIBase = (struct Library *)ahi_io->ahir_Std.io_Device;
    }
    if (!MathIeeeDoubBasBase) MathIeeeDoubBasBase = OpenLibrary((STRPTR)"mathieeedoubbas.library", 34);
    if (!MathIeeeDoubBasBase && AHIBase) {
        CloseDevice((struct IORequest *)ahi_io);
        AHIBase = NULL;
    }
    if (!AHIBase) {
        static char t[80];
        p->nosave = 1;
        snprintf(t, sizeof t, TR(58, "Unable to open `%s\264 version %ld."), "ahi.device", 4L);
        return TextObject, MUIA_Text_Contents, (ULONG)t, End;
    }
    regs[0] = "Mode settings"; regs[1] = "Advanced settings"; regs[2] = NULL;
    dbg[0] = "None"; dbg[1] = "Low"; dbg[2] = "High"; dbg[3] = "Full"; dbg[4] = NULL;
    echo[0] = "Enabled"; echo[1] = "Fast"; echo[2] = "Disabled"; echo[3] = NULL;
    surr[0] = "Enabled"; surr[1] = "Disabled"; surr[2] = NULL;
    clip[0] = "Without clipping"; clip[1] = "With clipping"; clip[2] = NULL;
    TRL(regs, reg_id); TRL(dbg, dbg_id); TRL(echo, echo_id); TRL(surr, surr_id); TRL(clip, clip_id);

    load(ENVFILE, 1);                    /* start: FROM default ENV:Sys/ahi.prefs */
    remember();
    unit_names();
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;

    cy_unit = cyc(unames, G_UNIT);
    lst = ListObject, InputListFrame, MUIA_List_AutoVisible, TRUE, End;
    watch(lst, MUIA_List_Active, G_LIST);
    t_info = TextObject, MUIA_Text_SetMin, FALSE, End;
    opts = ColGroup(3), GroupFrameT(TR(23, "Options")), End;
    for (i = 0; i < 7; i++) {
        sl[i] = slider(0, 0, 1);
        set(sl[i], MUIA_CycleChain, 1);
        watch(sl[i], MUIA_Numeric_Value, G_SL + i);
        tx[i] = TextObject, MUIA_Text_PreParse, (ULONG)"\33l", MUIA_HorizWeight, 75, End;
        DoMethod(opts, OM_ADDMEMBER, (ULONG)Label(nous(TR(lab_id[i], lab[i]))));
        DoMethod(opts, OM_ADDMEMBER, (ULONG)sl[i]);
        DoMethod(opts, OM_ADDMEMBER, (ULONG)tx[i]);
    }
    cy_debug = cyc(dbg, G_DEBUG);
    cy_echo = cyc(echo, G_ECHO);
    cy_surr = cyc(surr, G_SURR);
    cy_clip = cyc(clip, G_CLIP);
    sl_cpu = SliderObject, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 100, MUIA_Numeric_Format, (ULONG)"%ld%%",
        MUIA_CycleChain, 1, End;
    watch(sl_cpu, MUIA_Numeric_Value, G_CPU);

    g = RegisterGroup(regs), MUIA_CycleChain, 1,
        Child, HGroup,
            Child, VGroup,
                Child, cy_unit,
                Child, ListviewObject, MUIA_Listview_List, lst, MUIA_CycleChain, 1, End,
                Child, HGroup, ReadListFrame, MUIA_Background, MUII_TextBack,
                    Child, TextObject, MUIA_Text_Contents, (ULONG)TR(19, "Mode ID\nRecording\nAuthor\nCopyright\nDriver\nVersion"),
                        MUIA_Text_SetMax, TRUE, End,
                    Child, t_info,
                    End,
                End,
            Child, BalanceObject, End,
            Child, VGroup, Child, opts, Child, RectangleObject, End, End,
            End,
        Child, VGroup,
            Child, HGroup, Child, RectangleObject, End,
                Child, ColGroup(2), GroupFrameT(TR(35, "Global options")),
                    Child, Label1(nous(TR(36, "_Debug level"))), Child, cy_debug,
                    Child, Label1(nous(TR(37, "_Echo"))), Child, cy_echo,
                    Child, Label1(nous(TR(38, "Surround in \"_Fast\" modes"))), Child, cy_surr,
                    Child, Label1(nous(TR(59, "_Master volume"))), Child, cy_clip,
                    Child, Label1(nous(TR(39, "CPU usage _limit"))), Child, sl_cpu,
                    End,
                Child, RectangleObject, End,
                End,
            Child, RectangleObject, End,
            End,
        End;
    built = g != NULL;
    return g;
}

static void after(Page *p)
{
    (void)p;
    if (built) show_all();
}

static void ex(void)
{
    built = 0;
    free(modes); modes = NULL;
    free(mnames); mnames = NULL;
    free(snap); snap = NULL;
    if (AHIBase) { CloseDevice((struct IORequest *)ahi_io); AHIBase = NULL; }
    if (ahi_io) { DeleteIORequest((struct IORequest *)ahi_io); ahi_io = NULL; }
    if (ahi_mp) { DeleteMsgPort(ahi_mp); ahi_mp = NULL; }
    if (MathIeeeDoubBasBase) { CloseLibrary(MathIeeeDoubBasBase); MathIeeeDoubBasBase = NULL; }
}

#endif

static const Module mod = {
    .name = "AHI", .title = "AHI", .version = "0.4", .kind = MK_ACTION, .editor = "SYS:Prefs/AHI",
    .categories = AP_CATEGORY_SOUND,
    .page = PAGE(page), .wintitle = "AHI preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_ahi),
};

AP_INFO("Renaud Schweingruber",
        "AHI preferences 4.5 (Martin Blom)",
        "AHI audio settings (ENV:Sys/ahi.prefs): the audio mode, frequency, channels, volume and gain of each unit, and the global options.")
AP_MODULE(mod, AHI, "0.4 (25.11.2026)")
