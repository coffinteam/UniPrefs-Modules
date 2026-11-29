/* Workbench_OS323 - AmigaOS 3.2.3 Prefs/Workbench 47.33: Workbench.prefs, a WBNC chunk of 50 bytes (the 40 of
 * AmigaOS 3.1.4 plus the title update delay and the text-mode drawer placement), one WBHD chunk per hidden device
 * or volume and a WBTF chunk with the screen title format. Offsets h0+ (or bare 0x...) are in the editor's single
 * code hunk; a4+ is its BSS (data hunk 1, 4 bytes + 3652 of zeros).
 * Spec: docs/workbench-os323-spec-2026-11-24.md.
 */
#include "kit.h"

#define WBNC_LEN 50
static const PChunkSel ch[] = { { PF_ID('W','B','N','C'), WBNC_LEN, 0, 0, 0 } };
/* written after WBNC (writer 0x1b96): one WBHD per hidden entry, then the WBTF when the title format is set */
static const u32 wb_keep[] = { PF_ID('W','B','H','D'), PF_ID('W','B','T','F'), 0 };

static const char *const quality_names[] = { "Bad", "Poor", "Good", "Best", NULL };
static const s32 quality_values[] = { 32, 16, 0, -1 };           /* 0x2a5e: 32 - 16 * index, Best -1 */
static const char *const size_names[] = { "Small", "Medium", "Large", NULL };
static const s32 size_values[] = { 1, 2, 3 };
static const char *const drawer_names[] = { "Mixed", "Top", "Bottom", NULL };
static const s32 kb[] = { 1, 1024, 0 };

static u8 *wbnc(ModState *st)
{
    u32 n = 0;
    u8 *d = pf_find(&st->pf, &ch[0], &n);
    return d && n >= WBNC_LEN ? d : NULL;
}

static void put16(u8 *d, int v) { d[0] = (u8)(v >> 8); d[1] = (u8)v; }

/* the emboss rectangle -n,-n,n,n (0x2ac4 / 0x2ada) */
static void rect(u8 *d, int n)
{
    put16(d + 12, -n); put16(d + 14, -n); put16(d + 16, n); put16(d + 18, n);
}

/* Border Size Small/Medium/Large (0x2ac4): the rectangle -n..n, Borderless 0 */
static int size_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u8 *d = wbnc(st);
    (void)k; (void)err; (void)errlen;
    if (d) { int n = (short)((d[16] << 8) | d[17]); rect(d, n); put16(d + 20, 0); }
    return 0;
}

/* No Border (0x2ada): Borderless 1 and the rectangle -1,-1,1,1 */
static int borderless_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u8 *d = wbnc(st);
    (void)k; (void)err; (void)errlen;
    if (d && (d[20] | d[21])) rect(d, 1);
    return 0;
}

static const Key keys[] = {
    /* Stack Size: KB in the gadget (raw >> 10, 0x2a7c), 4..10000 KB, stored KB << 10 (0x26cc) */
    { .name = "StackSize", .label = "Stack Size (KB)", .type = KT_DEC, .off = 0, .size = 4, .values = kb,
      .min = 4 * 1024, .max = 10000 * 1024 },
    /* Keyboard Selection Delay: 1..10 s (0x2724) */
    { .name = "SelectionDelay", .label = "Keyboard Selection Delay (s)", .type = KT_INT, .off = 4, .size = 4,
      .min = 1, .max = 10 },
    { .name = "Quality", .label = "Icon quality", .type = KT_ENUM, .off = 8, .size = 4, .flags = KF_SIGNED,
      .names = quality_names, .values = quality_values, .min = NOR },
    /* the cycle shows the rectangle's MaxX (0x2abe); a size writes -n,-n,n,n and Borderless 0 */
    { .name = "BorderSize", .label = "Border size", .type = KT_ENUM, .off = 16, .size = 2, .flags = KF_SIGNED,
      .names = size_names, .values = size_values, .min = NOR, .hook = size_hook },
    { .name = "Borderless", .label = "No Border", .type = KT_BOOL, .off = 20, .size = 2, .min = NOR,
      .hook = borderless_hook },
    /* Maximum Filename Length: 25..101 (0x27e2) */
    { .name = "MaxNameLength", .label = "Maximum Filename Length", .type = KT_INT, .off = 22, .size = 4,
      .min = 25, .max = 101 },
    /* the "No ..." checkboxes show the field inverted (seq, 0x23c0 / 0x23f0) */
    { .name = "NewIcons", .label = "NewIcons (box: No NewIcons)", .type = KT_BOOL, .off = 26, .size = 2, .min = NOR },
    { .name = "ColorIcons", .label = "Color icons (box: No Color Icons)", .type = KT_BOOL, .off = 28, .size = 2,
      .min = NOR },
    { .name = "MagicWBColors", .label = "Set MagicWB Colors", .type = KT_BOOL, .off = 34, .size = 2, .min = NOR },
    { .name = "NoTitleBar", .label = "No Title Bar", .type = KT_BOOL, .off = 36, .size = 2, .min = NOR },
    { .name = "NoVolumeGauge", .label = "No Volume Gauge", .type = KT_BOOL, .off = 38, .size = 2, .min = NOR },
    /* Update Delay: 1..5000 in 1/10 s, an unsigned WORD (0x275e, shown 0x25b0) */
    { .name = "UpdateDelay", .label = "Title Update Delay (1/10 s)", .type = KT_INT, .off = 40, .size = 2,
      .min = 1, .max = 5000 },
    /* Drawers (text): bits 0-1 of the LONG at +46, the other bits kept (0x28dc) */
    { .name = "DrawersText", .label = "Drawers (text)", .type = KT_ENUM, .off = 46, .size = 4, .mask = 3,
      .names = drawer_names, .min = NOR },
};
enum { K_STACK, K_DELAY, K_QUALITY, K_SIZE, K_BORDERLESS, K_NAMELEN, K_NEWICONS, K_COLOR, K_MAGIC, K_TITLE,
       K_GAUGE, K_UPDATE, K_DRAWERS };

/* InitEdData (0x13d8, defaults at a4+1396): stack 4096, delay 3, quality 16 (Poor), rectangle -3,-3,3,3 (Large),
 * Borderless 0, label length 25, +26 (NewIcons) 1, +28 (colour icons) 1, +34..+39 0, +40 (update delay) 50,
 * +42..+49 0; +30..+33 never written (BSS zero) */
static void defaults(u8 *d)
{
    memset(d, 0, WBNC_LEN);
    d[2] = 0x10;
    d[7] = 3;
    d[11] = 16;
    rect(d, 3);
    d[25] = 25;
    d[27] = 1;
    d[29] = 1;
    d[41] = 50;
}

static void init(PFile *pf)
{
    u32 n;
    u8 *d = pf_need(pf, &ch[0], &n);
    if (d) defaults(d);
}

/* the reader (0x1aec) copies the defaults over the edited data, then ReadChunkBytes(50) (0x1a9e): a shorter WBNC
 * (the 40 bytes of AmigaOS 3.1.4) keeps the defaults after its end, a longer one gives its first 50 bytes */
static void after_load(PFile *pf)
{
    u32 n = 0;
    u8 def[WBNC_LEN], *d = pf_find(pf, &ch[0], &n);
    if (!d || n == WBNC_LEN) return;
    defaults(def);
    if (n > WBNC_LEN) n = WBNC_LEN;
    if ((d = pf_resize(pf, &ch[0], WBNC_LEN)) != NULL) memcpy(d + n, def + n, WBNC_LEN - n);
}

#ifndef AP_NO_GUI
#include "fsquery.h"
#include <dos/dosextens.h>
#include <dos/filehandler.h>

#define CATALOG "Sys/prefs.catalog"            /* the editor's (h0+0x1a02), by its numbers (table h0+0x344a) */
static int tr_done;
static const char *quality_lab[] = { "Bad", "Poor", "Good", "Best", NULL };
static const LONG quality_lab_id[] = { 52012, 52013, 52014, 52015, 0 };
static const char *border_lab[] = { "No Border", "Small", "Medium", "Large", NULL };
static const LONG border_lab_id[] = { 52017, 52018, 52019, 52020, 0 };
static const char *drawer_lab[] = { "Mixed", "Top", "Bottom", NULL };
static const LONG drawer_lab_id[] = { 52121, 52122, 52123, 0 };
static const char *state_lab[] = { "visible", "hidden", NULL };
static const LONG state_lab_id[] = { 52005, 52006, 0 };
/* the title format item wizard (0x2f26): the items (a4+3352) and the radio labels */
static const char *item_lab[] = { "Memory", "Version number", "Processor", "Env Variable", "Release string",
                                  "System info", NULL };
static const LONG item_lab_id[] = { 52048, 52050, 52049, 52051, 52052, 52054, 0 };
static const char *type_lab[] = { "Any", "Chip", "Fast", NULL };
static const LONG type_lab_id[] = { 52065, 52067, 52068, 0 };
static const char *show_lab[] = { "Free", "Used", "Total", "Largest", NULL };
static const LONG show_lab_id[] = { 52069, 52070, 52071, 52072, 0 };
static const char *unit_lab[] = { "Bytes", "KBytes", "MBytes", "Percentage", NULL };
static const LONG unit_lab_id[] = { 52073, 52074, 52075, 52076, 0 };
static const char *ver_lab[] = { "Kickstart", "Workbench", NULL };
static const LONG ver_lab_id[] = { 52077, 52078, 0 };
static const char *cpu_lab[] = { "CPU", "FPU", NULL };
static const LONG cpu_lab_id[] = { 52055, 52056, 0 };
static const char *sys_lab[] = { "Default public screen name", "Number of open screens", "Active drawer name",
                                 "Number of selected icons", "Number of running programs", "Number of active disks",
                                 NULL };
static const LONG sys_lab_id[] = { 52081, 52082, 52083, 52084, 52085, 52097, 0 };

/* the device list (0x2af2): devices and volumes with a handler task, in DosList order */
#define MAXDEV 64
struct Dev { char name[256], shown[40]; int hidden, scanned; struct MsgPort *task; };
static struct Dev *devs;
static int ndev;
static Page *pg;
static Object *dlist, *border_c, *quality_c, *drawer_c, *chk_nocolor, *chk_nonew, *title_s;
static Object *wiz, *wiz_list, *wiz_pages, *wiz_radio[7], *wiz_env;
static Bind *size_b, *borderless_b, *quality_b, *new_b, *color_b, *drawer_b;
static char deftitle[256], title[256];      /* the default title (workbench.catalog), the WBTF text (a4+1754) */

static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

/* "%-10.10s - %10.10s " (h0+0x1a2a), the state "visible" 52005 / "hidden" 52006 */
static void dev_text(struct Dev *d)
{
    snprintf(d->shown, sizeof(d->shown), "%-10.10s - %10.10s ", d->name, state_lab[d->hidden ? 1 : 0]);
}

/* the list (0x2af2), built once like the editor's InitEdData (0x13d4) */
static void devs_scan(void)
{
    struct DosList *dl, *sys;
    struct MsgPort *systask = NULL;
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;
    int i;
    ndev = 0;
    if (!devs && !(devs = calloc(MAXDEV, sizeof(*devs)))) return;
    dl = LockDosList(LDF_DEVICES | LDF_VOLUMES | LDF_READ);
    /* the task of a device named SYS is left out (FindDosEntry with LDF_DEVICES, 0x2b22) */
    if ((sys = FindDosEntry(dl, (STRPTR)"SYS", LDF_DEVICES | LDF_READ)) != NULL) systask = sys->dol_Task;
    while ((dl = NextDosEntry(dl, LDF_DEVICES | LDF_VOLUMES)) != NULL && ndev < MAXDEV) {
        const UBYTE *bn = (const UBYTE *)BADDR(dl->dol_Name);
        if (!dl->dol_Task || !bn || dl->dol_Task == systask || bn[0] + 2 > 256) continue;
        memcpy(devs[ndev].name, bn + 1, bn[0]);
        devs[ndev].name[bn[0]] = ':';
        devs[ndev].name[bn[0] + 1] = 0;
        devs[ndev].hidden = 0;
        devs[ndev].scanned = 1;
        devs[ndev].task = dl->dol_Task;
        ndev++;
    }
    UnLockDosList(LDF_DEVICES | LDF_VOLUMES | LDF_READ);
    /* after the unlock, no requesters (pr_WindowPtr -1, 0x2bfe): kept when IsFileSystem() says so or its IoErr
     * is 218 (0x2c16); the module asks with a limit of 1 s (bug 1: the editor waits for ever) */
    me->pr_WindowPtr = (APTR)-1;
    for (i = 0; i < ndev; ) {
        LONG res2 = 0;
        int r = fsq_ask_res2(devs[i].task, 1000, &res2);
        if (r == 1 || (r == 0 && res2 == ERROR_DEVICE_NOT_MOUNTED)) { i++; continue; }
        memmove(&devs[i], &devs[i + 1], (ndev - i - 1) * sizeof(devs[0]));
        ndev--;
    }
    me->pr_WindowPtr = oldwin;
}

/* the marks from the file's WBHD chunks (0x1b1a, Stricmp); the reader clears them all first (0x1b00); the
 * module keeps a name that matches no entry, at the end of the list (bug 2) */
static void devs_marks(Page *p)
{
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o = 12;
    int i;
    for (i = ndev - 1; i >= 0 && !devs[i].scanned; i--) ndev--;
    for (i = 0; i < ndev; i++) devs[i].hidden = 0;
    while (f && o + 8 <= n) {
        u32 len = be32(f + o + 4);
        if (o + 8 + len > n) break;
        if (!memcmp(f + o, "WBHD", 4) && len > 0 && len < 256) {     /* 256 or more: the editor's IFF error */
            char t[256];
            int k, found = 0;
            memcpy(t, f + o + 8, len);
            t[len] = 0;
            for (k = 0; k < ndev; k++)
                if (devs[k].scanned && !Stricmp((STRPTR)t, (STRPTR)devs[k].name)) { devs[k].hidden = 1; found = 1; }
            if (!found && ndev < MAXDEV) {
                strcpy(devs[ndev].name, t);
                devs[ndev].hidden = 1;
                devs[ndev].scanned = 0;
                ndev++;
            }
        }
        o += 8 + len + (len & 1);
    }
    for (i = 0; i < ndev; i++) dev_text(&devs[i]);
}

/* the WBTF text of the file (0x1aca: ReadChunkBytes(255) over the empty default) */
static void title_read(Page *p)
{
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o = 12;
    title[0] = 0;
    while (f && o + 8 <= n) {
        u32 len = be32(f + o + 4);
        if (o + 8 + len > n) break;
        if (!memcmp(f + o, "WBTF", 4)) {
            u32 l = len < 255 ? len : 255;
            memcpy(title, f + o + 8, l);
            title[l] = 0;
        }
        o += 8 + len + (len & 1);
    }
}

/* the WBHD and WBTF chunks of the page written into the file, as the writer 0x1b96 puts them: WBNC, a WBHD of
 * strlen + 1 per hidden entry (list order), a WBTF of strlen + 1 when the text is set */
static int sync(Page *p)
{
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o, size = 12, w, tl = strlen(title);
    u8 *nb;
    int i;
    if (!f || n < 12) return 0;
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4);
        if (o + 8 + len > n) break;
        if (memcmp(f + o, "WBHD", 4) && memcmp(f + o, "WBTF", 4)) size += 8 + len + (len & 1);
        o += 8 + len + (len & 1);
    }
    for (i = 0; i < ndev; i++) size += 8 + strlen(devs[i].name) + 2;
    size += 8 + tl + 2;
    if (!(nb = malloc(size))) return 0;
    memcpy(nb, f, 12);
    w = 12;
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4), all = 8 + len + (len & 1);
        if (o + 8 + len > n) break;
        if (memcmp(f + o, "WBHD", 4) && memcmp(f + o, "WBTF", 4)) {   /* an odd last chunk without its pad: padded */
            u32 c = o + all <= n ? all : n - o;
            memcpy(nb + w, f + o, c);
            if (c < all) nb[w + c] = 0;
            w += all;
        }
        o += all;
    }
    for (i = 0; i < ndev; i++) {                 /* PushChunk WBHD, the name and its NUL (0x1bea) */
        u32 l = strlen(devs[i].name) + 1;
        if (!devs[i].hidden) continue;
        memcpy(nb + w, "WBHD", 4);
        nb[w + 4] = 0; nb[w + 5] = 0; nb[w + 6] = (u8)(l >> 8); nb[w + 7] = (u8)l;
        memcpy(nb + w + 8, devs[i].name, l);
        w += 8 + l;
        if (l & 1) nb[w++] = 0;
    }
    if (tl) {                                    /* PushChunk WBTF, the text and its NUL (0x1c3e) */
        u32 l = tl + 1;
        memcpy(nb + w, "WBTF", 4);
        nb[w + 4] = 0; nb[w + 5] = 0; nb[w + 6] = (u8)(l >> 8); nb[w + 7] = (u8)l;
        memcpy(nb + w + 8, title, l);
        w += 8 + l;
        if (l & 1) nb[w++] = 0;
    }
    nb[4] = (u8)((w - 8) >> 24); nb[5] = (u8)((w - 8) >> 16); nb[6] = (u8)((w - 8) >> 8); nb[7] = (u8)(w - 8);
    if (w == n && !memcmp(nb, f, n)) { free(nb); return 1; }
    if (!pf_take(&p->st.pf, nb, w)) return 0;
    p->st.changed = 1;
    return 1;
}

static void list_show(void)
{
    int i;
    set(dlist, MUIA_List_Quiet, TRUE);
    DoMethod(dlist, MUIM_List_Clear);
    for (i = 0; i < ndev; i++) DoMethod(dlist, MUIM_List_InsertSingle, (ULONG)devs[i].shown, MUIV_List_Insert_Bottom);
    set(dlist, MUIA_List_Quiet, FALSE);
}

HOOK(dclick_func)                        /* a click on an entry: visible <-> hidden (0x2952) */
{
    LONG a = MUIV_List_Active_Off;
    (void)h; (void)o; (void)args;
    get(dlist, MUIA_List_Active, &a);
    if (a < 0 || a >= ndev) return 0;
    devs[a].hidden = !devs[a].hidden;
    dev_text(&devs[a]);
    DoMethod(dlist, MUIM_List_Remove, a);
    DoMethod(dlist, MUIM_List_InsertSingle, (ULONG)devs[a].shown, a);
    nnset(dlist, MUIA_List_Active, MUIV_List_Active_Off);
    if (pg) sync(pg);
    return 0;
}
HOOKDEF(dclick_hook, dclick_func);

/* the title string (0x27a0): empty, or the default title, = no WBTF; else the text (255 characters) */
HOOK(title_func)
{
    char *s = NULL;
    (void)h; (void)o; (void)args;
    get(title_s, MUIA_String_Contents, &s);
    if (!s || !*s || !strncmp(s, deftitle, 256)) title[0] = 0;
    else snprintf(title, sizeof(title), "%s", s);
    if (pg) sync(pg);
    return 0;
}
HOOKDEF(title_hook, title_func);

HOOK(border_func)                        /* Border Size (0x2a8c): No Border, or a size and Borderless 0 */
{
    LONG c = (LONG)args[0];
    (void)h; (void)o;
    if (c == 0) value_set(borderless_b, "Yes");
    else if (c >= 1 && c <= 3) { value_set(size_b, size_names[c - 1]); value_set(borderless_b, "No"); }
    return 0;
}
HOOKDEF(border_hook, border_func);

HOOK(quality_func)                       /* 0x2a5e: Bad 32, Poor 16, Good 0, Best -1 */
{
    LONG v = (LONG)args[0];
    (void)h; (void)o;
    if (v >= 0 && v <= 3) value_set(quality_b, quality_names[v]);
    return 0;
}
HOOKDEF(quality_hook, quality_func);

HOOK(drawer_func)                        /* 0x28dc: bits 0-1 = the entry */
{
    LONG v = (LONG)args[0];
    (void)h; (void)o;
    if (v >= 0 && v <= 2) value_set(drawer_b, drawer_names[v]);
    return 0;
}
HOOKDEF(drawer_hook, drawer_func);

/* No Color Icons (+28) and No NewIcons (+26): checked = field 0; No Color Icons ghosts No NewIcons (0x28f8) */
HOOK(chk_func)
{
    int i = (int)args[0];
    (void)h; (void)o;
    value_set(i ? new_b : color_b, args[1] ? "No" : "Yes");
    if (!i) set(chk_nonew, MUIA_Disabled, args[1] != 0);
    return 0;
}
HOOKDEF(chk_hook, chk_func);

/* ---- the title format item wizard (0x2f26, window 52042, its items built by 0x4ba6, inserted by 0x4dc2) ---- */

HOOK(wiz_sel_func)                       /* a list entry shows its options (0x4ae8) */
{
    LONG a = 0;
    (void)h; (void)o; (void)args;
    get(wiz_list, MUIA_List_Active, &a);
    if (a >= 0 && a <= 5) set(wiz_pages, MUIA_Group_ActivePage, a);
    return 0;
}
HOOKDEF(wiz_sel_hook, wiz_sel_func);

static LONG radio_get(int i)
{
    LONG v = 0;
    get(wiz_radio[i], MUIA_Radio_Active, &v);
    return v;
}

HOOK(wiz_done_func)                      /* args[0]: 1 = Insert (0x29a4), 0 = Cancel or the close gadget */
{
    static const char mem_t[] = "acf", mem_s[] = "eutl", mem_u[] = "bkmq", ver[] = "kw", cpu[] = "cf",
                      sys[] = "psdira";
    char item[50], buf[512], *s = NULL, *env = NULL;
    LONG a = -1, pos = 0;
    (void)h; (void)o;
    set(wiz, MUIA_Window_Open, FALSE);
    if (!args[0]) return 0;
    item[0] = 0;
    get(wiz_list, MUIA_List_Active, &a);
    switch (a) {                         /* VSNPrintf into 50 bytes (0x4da8) */
    case 0: snprintf(item, sizeof(item), "%%m%c%c%c", mem_t[radio_get(0) % 3], mem_s[radio_get(1) % 4],
                     mem_u[radio_get(2) % 4]); break;
    case 1: snprintf(item, sizeof(item), "%%v%c", ver[radio_get(3) % 2]); break;
    case 2: snprintf(item, sizeof(item), "%%%c", cpu[radio_get(4) % 2]); break;
    case 3:                              /* an empty name: nothing (bug 5) */
        get(wiz_env, MUIA_String_Contents, &env);
        if (env && *env) snprintf(item, sizeof(item), "%%e %s", env);
        break;
    case 4: snprintf(item, sizeof(item), "%%r"); break;
    case 5: snprintf(item, sizeof(item), "%%i%c", sys[radio_get(5) % 6]); break;
    }
    if (!item[0]) return 0;
    get(title_s, MUIA_String_Contents, &s);
    get(title_s, MUIA_String_BufferPos, &pos);
    if (!s) s = "";
    /* 256 or more characters in all: the screen flashes, nothing is inserted (0x4de6, bug 6) */
    if (strlen(s) + strlen(item) >= 256) { DisplayBeep(NULL); return 0; }
    if (pos < 0 || pos > (LONG)strlen(s)) pos = strlen(s);
    snprintf(buf, sizeof(buf), "%.*s%s%s", (int)pos, s, item, s + pos);
    set(title_s, MUIA_String_Contents, (ULONG)buf);            /* the notify stores it (title_func) */
    set(title_s, MUIA_String_BufferPos, pos + (LONG)strlen(item));
    return 0;
}
HOOKDEF(wiz_done_hook, wiz_done_func);

static Object *radio_col(const char *t, const char **labels, int i)
{
    wiz_radio[i] = RadioObject, MUIA_Radio_Entries, labels, MUIA_CycleChain, 1, End;
    if (!t) return wiz_radio[i];
    return VGroup, Child, TextObject, MUIA_Text_Contents, t, MUIA_Text_PreParse, "\33b", End,
        Child, wiz_radio[i], Child, VSpace(0), End;
}

/* "+" (0x2f26): the wizard, 624 x 130 inside, opened again with Memory and every first entry chosen */
HOOK(plus_func)
{
    Object *ins, *can;
    int i;
    (void)h; (void)o; (void)args;
    if (!wiz) {
        Object *l = str_list();
        for (i = 0; item_lab[i]; i++) DoMethod(l, MUIM_List_InsertSingle, (ULONG)item_lab[i], MUIV_List_Insert_Bottom);
        wiz_list = l;
        wiz_env = StringObject, StringFrame, MUIA_String_MaxLen, 100, MUIA_CycleChain, 1, End;
        wiz_pages = VGroup, MUIA_Group_PageMode, TRUE,
            Child, HGroup, Child, radio_col(TR(52057, "Type"), type_lab, 0),
                Child, radio_col(TR(52058, "Show"), show_lab, 1),
                Child, radio_col(TR(52059, "Unit"), unit_lab, 2), End,
            Child, HGroup, Child, radio_col(TR(52060, "Component"), ver_lab, 3), Child, HSpace(0), End,
            Child, HGroup, Child, radio_col(TR(52061, "Component"), cpu_lab, 4), Child, HSpace(0), End,
            Child, VGroup, Child, VSpace(0), Child, TextObject, MUIA_Text_Contents,
                TR(52044, "Enter an ENV variable name:"), MUIA_Text_PreParse, "\33b", End,
                Child, wiz_env, Child, VSpace(0), End,
            Child, VSpace(0),
            Child, HGroup, Child, radio_col(NULL, sys_lab, 5), Child, HSpace(0), End,
            End;
        ins = MUI_MakeObject(MUIO_Button, (ULONG)TR(52046, "Insert"));
        can = MUI_MakeObject(MUIO_Button, (ULONG)TR(52047, "Cancel"));
        wiz = WindowObject, MUIA_Window_Title, TR(52042, "Title format item wizard"),
            MUIA_Window_ID, MAKE_ID('W','B','T','W'),
            WindowContents, VGroup,
                Child, HGroup, GroupFrameT(TR(52043, "Configure a title format item")),
                    Child, listview(wiz_list), Child, wiz_pages, End,
                Child, HGroup, Child, ins, Child, HSpace(0), Child, can, End,
                End,
            End;
        if (!wiz) return 0;
        DoMethod(app, OM_ADDMEMBER, (ULONG)wiz);
        DoMethod(wiz_list, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                 (ULONG)&wiz_sel_hook);
        DoMethod(wiz, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, MUIV_Notify_Self, 3, MUIM_CallHook,
                 (ULONG)&wiz_done_hook, 0);
        DoMethod(ins, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&wiz_done_hook, 1);
        DoMethod(can, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&wiz_done_hook, 0);
    }
    /* the gadgets are made again each time (0x2f84): Memory, the first entries, an empty name */
    set(wiz_list, MUIA_List_Active, 0);
    set(wiz_pages, MUIA_Group_ActivePage, 0);
    for (i = 0; i < 6; i++) set(wiz_radio[i], MUIA_Radio_Active, 0);
    set(wiz_env, MUIA_String_Contents, (ULONG)"");
    set(wiz, MUIA_Window_Open, TRUE);
    return 0;
}
HOOKDEF(plus_hook, plus_func);

static Object *chk_left(Object *c)       /* a checkbox with its text on the left (gadget flags PLACETEXT_LEFT) */
{
    return HGroup, Child, c, Child, HSpace(0), End;
}

static Object *inv_check(Page *p, int k, int i, Bind **b)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    *b = bind(p, keys[k].name, NULL, AD_VALUE, NULL);
    DoMethod(c, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, (ULONG)&chk_hook, i,
             MUIV_TriggerValue);
    return c;
}

static Object *check(Page *p, int k)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, keys[k].name, c, AD_CHECK, NULL);
    return c;
}

static Object *num(Page *p, int k, int maxchars)
{
    Object *s = int_string(maxchars);
    bind(p, keys[k].name, s, AD_STRING, NULL);
    return s;
}

/* the window (0x1e3c: 624 x 236 inside, gadget table h0+0x1758 in 1/8 units scaled by GadTools): Hidden Devices and
 * Icons on top, Appearance and Miscellaneous below, Workbench Screen Title Bar Text at the bottom (bevel boxes
 * 0x21d6), then Save / Use / Cancel */
static Object *page(Page *p)
{
    Object *icons, *misc, *appear, *tbar, *plus;
    pg = p;
    p->wintitle = TR(52000, "Workbench Preferences");
    if (!tr_done) {
        TRL(quality_lab, quality_lab_id);
        TRL(border_lab, border_lab_id);
        TRL(drawer_lab, drawer_lab_id);
        TRL(state_lab, state_lab_id);
        TRL(item_lab, item_lab_id);
        TRL(type_lab, type_lab_id);
        TRL(show_lab, show_lab_id);
        TRL(unit_lab, unit_lab_id);
        TRL(ver_lab, ver_lab_id);
        TRL(cpu_lab, cpu_lab_id);
        TRL(sys_lab, sys_lab_id);
        tr_done = 1;
    }
    /* the default title (0x4f18): string 26 of Sys/workbench.catalog, else the built-in text */
    snprintf(deftitle, sizeof(deftitle), "%s", cat_str("Sys/workbench.catalog", 26,
             "Amiga Workbench %r  %mceb graphics mem  %mfeb other mem"));
    devs_scan();
    dlist = ListObject, InputListFrame, MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String, MUIA_Font, MUIV_Font_Fixed, End;
    DoMethod(dlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&dclick_hook);
    size_b = bind(p, keys[K_SIZE].name, NULL, AD_VALUE, NULL);
    borderless_b = bind(p, keys[K_BORDERLESS].name, NULL, AD_VALUE, NULL);
    quality_b = bind(p, keys[K_QUALITY].name, NULL, AD_VALUE, NULL);
    drawer_b = bind(p, keys[K_DRAWERS].name, NULL, AD_VALUE, NULL);
    border_c = CycleObject, MUIA_Cycle_Entries, border_lab, MUIA_CycleChain, 1, End;
    DoMethod(border_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&border_hook, MUIV_TriggerValue);
    quality_c = CycleObject, MUIA_Cycle_Entries, quality_lab, MUIA_CycleChain, 1, End;
    DoMethod(quality_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&quality_hook, MUIV_TriggerValue);
    drawer_c = CycleObject, MUIA_Cycle_Entries, drawer_lab, MUIA_CycleChain, 1, End;
    DoMethod(drawer_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&drawer_hook, MUIV_TriggerValue);
    chk_nocolor = inv_check(p, K_COLOR, 0, &color_b);
    chk_nonew = inv_check(p, K_NEWICONS, 1, &new_b);
    title_s = StringObject, StringFrame, MUIA_String_MaxLen, 256, MUIA_CycleChain, 1, End;
    DoMethod(title_s, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&title_hook);
    plus = MUI_MakeObject(MUIO_Button, (ULONG)TR(52040, "+"));
    set(plus, MUIA_Weight, 0);
    DoMethod(plus, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&plus_hook);
    /* Icons (h0+0x17b8..0x18a7): the checkboxes x 576 with their text on the left, the cycles x 428 (w 176),
     * Maximum Filename Length x 544 (w 60, 3 characters) */
    icons = VGroup, GroupFrameT(TR(52007, "Icons")),
        Child, ColGroup(2),
            Child, Label1(TR(52008, "No Color Icons")), Child, chk_left(chk_nocolor),
            Child, Label1(TR(52009, "No NewIcons")), Child, chk_left(chk_nonew),
            Child, Label1(TR(52010, "Set MagicWB Colors")), Child, chk_left(check(p, K_MAGIC)),
            Child, Label1(TR(52011, "Quality:")), Child, quality_c,
            Child, Label1(TR(52016, "Border Size:")), Child, border_c,
            Child, Label2(TR(52029, "Maximum Filename Length:")), Child, chk_left(num(p, K_NAMELEN, 3)),
            End,
        Child, VSpace(0),
        End;
    /* Appearance: No Volume Gauge x 224 y 130 text left; Drawers (text) x 152 y 146 (w 100) */
    appear = VGroup, GroupFrameT(TR(52021, "Appearance")),
        Child, ColGroup(2),
            Child, Label1(TR(52023, "No Volume Gauge")), Child, chk_left(check(p, K_GAUGE)),
            Child, Label1(TR(52120, "Drawers (text):")), Child, drawer_c,
            End,
        Child, VSpace(0),
        End;
    /* Miscellaneous: Stack Size x 520 y 130 (w 60, 5 characters) "KB" right, Keyboard Selection Delay y 146
     * (2 characters) "s"; their labels drawn right-aligned to x 512 (0x21f6) */
    misc = VGroup, GroupFrameT(TR(52024, "Miscellaneous")),
        Child, ColGroup(3),
            Child, Label2(TR(52025, "Stack Size:")), Child, num(p, K_STACK, 5), Child, LLabel2(TR(52026, "KB")),
            Child, Label2(TR(52027, "Keyboard Selection Delay:")), Child, num(p, K_DELAY, 2),
            Child, LLabel2(TR(52028, "s")),
            End,
        Child, VSpace(0),
        End;
    /* Workbench Screen Title Bar Text: Screen Title Format x 220 y 178 (w 356, 255 characters) and "+" x 576;
     * No Title Bar x 20 y 194 text right; Update Delay x 484 (4 characters) "1/10 s", its label drawn to x 476 */
    tbar = VGroup, GroupFrameT(TR(52039, "Workbench Screen Title Bar Text")),
        Child, HGroup,
            Child, Label2(TR(52034, "Screen Title Format:")), Child, title_s, Child, plus,
            End,
        Child, HGroup,
            Child, check(p, K_TITLE), Child, LLabel1(TR(52022, "No Title Bar")), Child, HSpace(0),
            Child, Label2(TR(52033, "Update Delay:")), Child, num(p, K_UPDATE, 4), Child, LLabel2(TR(52032, "1/10 s")),
            End,
        End;
    return VGroup,
        Child, HGroup,
            Child, VGroup, GroupFrameT(TR(52004, "Hidden Devices")), Child, listview(dlist), End,
            Child, icons,
            End,
        Child, HGroup, Child, appear, Child, misc, End,
        Child, tbar,
        End;
}

/* the gadgets from the values (0x2376), after every file read, Reset To Defaults, Restore */
static void after(Page *p)
{
    const char *q = value_get(quality_b);
    long e = 0, raw;
    int i, idx = -1;
    devs_marks(p);
    list_show();
    title_read(p);
    nnset(title_s, MUIA_String_Contents, (ULONG)(title[0] ? title : deftitle));
    /* Quality (0x2a4c): index ((32 - q) >> 4) | ((32 - q) & 1) as a UWORD; outside 0..3 (bug 4) the nearest end */
    for (i = 0; i < 4; i++) if (str_ieq(q, quality_names[i])) idx = i;
    if (idx < 0) {
        raw = 32 - atol(q);
        idx = raw < 0 ? 0 : raw > 63 ? 3 : (int)(((raw & 0xFFFF) >> 4) | (raw & 1));
        if (idx > 3) idx = 3;
    }
    nnset(quality_c, MUIA_Cycle_Active, idx);
    /* Border Size (0x2a8c): Borderless = No Border, else the rectangle's MaxX; MaxX outside 1..3 shown Small
     * (bug 4) */
    for (i = 0; i < 3; i++) if (str_ieq(value_get(size_b), size_names[i])) e = i + 1;
    nnset(border_c, MUIA_Cycle_Active, str_ieq(value_get(borderless_b), "Yes") ? 0 : e ? e : 1);
    /* Drawers (text) (0x265a): bits 0-1; 3 (no entry, bug 4) shown Bottom */
    for (i = 0, idx = 2; i < 3; i++) if (str_ieq(value_get(drawer_b), drawer_names[i])) idx = i;
    nnset(drawer_c, MUIA_Cycle_Active, idx);
    nnset(chk_nocolor, MUIA_Selected, str_ieq(value_get(color_b), "No"));
    nnset(chk_nonew, MUIA_Selected, str_ieq(value_get(new_b), "No"));
    set(chk_nonew, MUIA_Disabled, str_ieq(value_get(color_b), "No"));
}

/* Save / Use: the rectangle -1,-1,1,1 while No Border shows (0x2aa4), the WBHD and WBTF chunks */
static int before(Page *p)
{
    u8 *d = wbnc(&p->st);
    if (!d) return 1;
    if (d[20] | d[21]) rect(d, 1);
    return sync(p);
}

static void ex(void)
{
    wiz = NULL;                          /* went with the application */
    pg = NULL;
    free(devs);
    devs = NULL;
    ndev = 0;
}

#endif

/* a WBNC of 0 bytes is error 4 (reader table 3.2.3) */
AP_CHUNK_MIN(wb323_check, 0, -1)

static const Module mod = {
    .name = "Workbench_OS323", .title = "Workbench", .version = "0.2", .kind = MK_IFF, .file = "Workbench.prefs",
    .editor = "SYS:Prefs/Workbench",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init, .keep_ids = wb_keep,
    /* ReadChunkBytes(50) takes any length (0x1aaa), PRHD content not checked (0x49f6), SetProtection on every file
     * written (0x4ad8), the reader starts from the defaults: a file with WBNC replaces the WBHD and WBTF (0x1aec) */
    .mflags = MF_VARCHUNKS | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD | MF_KEEP_RESET, .xflags = XF_OS3X_READER, .check_chunk = wb323_check,
    .after_load = after_load,
    .cat_load = 52001, .cat_save = 52002, .txt_load = "Load Workbench Preferences",
    .txt_save = "Save Workbench Preferences",
    .categories = AP_CATEGORY_OS323,     /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Workbench Preferences", .after = AFTER(after), .before_write = BEFORE(before),
    .exit = EXIT(ex),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 Workbench 47.33",
           "Workbench settings (Workbench.prefs): stack, delays, icon quality and border, colour icons, NewIcons, drawers, screen title format and hidden devices.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, Workbench_OS323, "0.2 (25.11.2026)")
