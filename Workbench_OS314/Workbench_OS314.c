/* Workbench_OS314 - AmigaOS 3.1.4 Prefs/Workbench 45.6: Workbench.prefs, a WBNC chunk of 40 bytes (stack, selection
 * delay, icon quality, border, label length, colour icons, NewIcons, MagicWB colours, title bar, volume gauge) and one
 * WBHD chunk per hidden device. Offsets h0+/h1+ are in the editor's code hunk 0 and data hunk 1.
 * Spec: docs/workbench-os314-spec-2026-11-24.md.
 */
#include "kit.h"

static const PChunkSel ch[] = { { PF_ID('W','B','N','C'), 40, 0, 0, 0 } };
/* written after WBNC, one per hidden device (writer h0+0x119c) */
static const u32 wb_keep[] = { PF_ID('W','B','H','D'), 0 };

static const char *const quality_names[] = { "Bad", "Poor", "Good", "Best", NULL };
static const s32 quality_values[] = { 32, 16, 0, -1 };           /* the cycle's 0x1efc: 32 - 16 * index, Best -1 */
static const char *const size_names[] = { "Small", "Medium", "Large", NULL };
static const s32 size_values[] = { 1, 2, 3 };
static const s32 kb[] = { 1, 1024, 0 };

static u8 *wbnc(ModState *st)
{
    u32 n = 0;
    u8 *d = pf_find(&st->pf, &ch[0], &n);
    return d && n >= 40 ? d : NULL;
}

static void put16(u8 *d, int v) { d[0] = (u8)(v >> 8); d[1] = (u8)v; }

/* the emboss rectangle -n,-n,n,n (0x1f70 / 0x1f84) */
static void rect(u8 *d, int n)
{
    put16(d + 12, -n); put16(d + 14, -n); put16(d + 16, n); put16(d + 18, n);
}

/* Border Size Small/Medium/Large (0x1f70): the rectangle -n..n, Borderless 0 */
static int size_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u8 *d = wbnc(st);
    (void)k; (void)err; (void)errlen;
    if (d) { int n = (short)((d[16] << 8) | d[17]); rect(d, n); put16(d + 20, 0); }
    return 0;
}

/* No Border (0x1f84): Borderless 1 and the rectangle -1,-1,1,1 */
static int borderless_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u8 *d = wbnc(st);
    (void)k; (void)err; (void)errlen;
    if (d && (d[20] | d[21])) rect(d, 1);
    return 0;
}

static const Key keys[] = {
    /* Stack Size: KB in the gadget (raw / 1024, 0x1f1a), 4..10000 KB, stored KB * 1024 (0x1c90) */
    { .name = "StackSize", .label = "Stack Size (KB)", .type = KT_DEC, .off = 0, .size = 4, .values = kb,
      .min = 4 * 1024, .max = 10000 * 1024 },
    /* Keyboard Selection Delay: 1..10 s (0x1ce8) */
    { .name = "SelectionDelay", .label = "Keyboard Selection Delay (s)", .type = KT_INT, .off = 4, .size = 4,
      .min = 1, .max = 10 },
    { .name = "Quality", .label = "Icon quality", .type = KT_ENUM, .off = 8, .size = 4, .flags = KF_SIGNED,
      .names = quality_names, .values = quality_values, .min = NOR },
    /* the cycle shows the rectangle's MaxX (0x1f6a); a size writes -n,-n,n,n and Borderless 0 */
    { .name = "BorderSize", .label = "Border size", .type = KT_ENUM, .off = 16, .size = 2, .flags = KF_SIGNED,
      .names = size_names, .values = size_values, .min = NOR, .hook = size_hook },
    { .name = "Borderless", .label = "No Border", .type = KT_BOOL, .off = 20, .size = 2, .min = NOR,
      .hook = borderless_hook },
    /* Maximum File Name Length: 25..101 (0x1d22) */
    { .name = "MaxNameLength", .label = "Maximum File Name Length", .type = KT_INT, .off = 22, .size = 4,
      .min = 25, .max = 101 },
    /* the "No ..." checkboxes show the field inverted (seq, 0x1a7c / 0x1aa6) */
    { .name = "NewIcons", .label = "NewIcons (box: No NewIcons)", .type = KT_BOOL, .off = 26, .size = 2, .min = NOR },
    { .name = "ColorIcons", .label = "Color icons (box: No Color Icons)", .type = KT_BOOL, .off = 28, .size = 2,
      .min = NOR },
    { .name = "MagicWBColors", .label = "Set MagicWB Colors", .type = KT_BOOL, .off = 34, .size = 2, .min = NOR },
    { .name = "NoTitleBar", .label = "No Title Bar", .type = KT_BOOL, .off = 36, .size = 2, .min = NOR },
    { .name = "NoVolumeGauge", .label = "No Volume Gauge", .type = KT_BOOL, .off = 38, .size = 2, .min = NOR },
};
enum { K_STACK, K_DELAY, K_QUALITY, K_SIZE, K_BORDERLESS, K_NAMELEN, K_NEWICONS, K_COLOR, K_MAGIC, K_TITLE,
       K_GAUGE };

/* InitEdData (0x1002): stack 4096, delay 3, quality 16 (Poor), rectangle -3,-3,3,3 (Large), Borderless 0,
 * label length 25, +26 (NewIcons) 0, +28 (colour icons) 1; +30..+39 zero (AllocVec MEMF_CLEAR, 0x86) */
static void init(PFile *pf)
{
    u32 n;
    u8 *d = pf_need(pf, &ch[0], &n);
    if (!d) return;
    memset(d, 0, 40);
    d[2] = 0x10;
    d[7] = 3;
    d[11] = 16;
    rect(d, 3);
    d[25] = 25;
    d[29] = 1;
}

#ifndef AP_NO_GUI
#include "fsquery.h"
#include <dos/dosextens.h>
#include <dos/filehandler.h>

#define CATALOG "Sys/prefs.catalog"            /* the editor's (h0+0x67a), by its numbers (table h0+0x229c) */
static int tr_done;
static const char *quality_lab[] = { "Bad", "Poor", "Good", "Best", NULL };
static const LONG quality_lab_id[] = { 52012, 52013, 52014, 52015, 0 };
static const char *border_lab[] = { "No Border", "Small", "Medium", "Large", NULL };
static const LONG border_lab_id[] = { 52017, 52018, 52019, 52020, 0 };
static const char *state_lab[] = { "visible", "hidden", NULL };
static const LONG state_lab_id[] = { 52005, 52006, 0 };

/* the device list (0x1f9e): every DosList device with a handler task and a name that is a file system, in
 * DosList order; then (module only, bug 4) the file's hidden devices that are not in it */
#define MAXDEV 64
struct Dev { char name[40], shown[40]; int hidden, scanned; struct MsgPort *task; };
static struct Dev devs[MAXDEV];
static int ndev;
static Object *dlist, *border_c, *quality_c, *chk_nocolor, *chk_nonew;
static Bind *size_b, *borderless_b, *quality_b, *new_b, *color_b;
static int border_touched;

static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

/* "%-10.10s - %10.10s " (h0+0x1080), the state "visible" 52005 / "hidden" 52006 */
static void dev_text(struct Dev *d)
{
    snprintf(d->shown, sizeof(d->shown), "%-10.10s - %10.10s ", d->name, state_lab[d->hidden ? 1 : 0]);
}

static void devs_fill(Page *p)
{
    struct DosList *dl;
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o = 12;
    int i;
    ndev = 0;
    dl = LockDosList(LDF_DEVICES | LDF_READ);
    while ((dl = NextDosEntry(dl, LDF_DEVICES)) != NULL && ndev < MAXDEV) {
        const UBYTE *bn = (const UBYTE *)BADDR(dl->dol_Name);
        if (!dl->dol_Task || !bn || bn[0] >= sizeof(devs[0].name) - 1) continue;
        memcpy(devs[ndev].name, bn + 1, bn[0]);
        devs[ndev].name[bn[0]] = ':';
        devs[ndev].name[bn[0] + 1] = 0;
        devs[ndev].hidden = 0;
        devs[ndev].scanned = 1;
        devs[ndev].task = dl->dol_Task;
        ndev++;
    }
    UnLockDosList(LDF_DEVICES | LDF_READ);
    /* IsFileSystem after the lock is released (bug 3: the editor asks the handlers inside it) */
    for (i = 0; i < ndev; ) {
        if (fsq_ask(devs[i].task, 1000) == 1) { i++; continue; }   /* IsFileSystem, not forever (fsquery.h) */
        memmove(&devs[i], &devs[i + 1], (ndev - i - 1) * sizeof(devs[0]));
        ndev--;
    }
    /* the file's WBHD chunks, matched with Stricmp (0x1164) */
    while (f && o + 8 <= n) {
        u32 len = be32(f + o + 4);
        if (o + 8 + len > n) break;
        if (!memcmp(f + o, "WBHD", 4) && len > 0 && len < 256) {     /* 256 or more: the editor's IFF error */
            char t[256];
            int k, found = 0;
            memcpy(t, f + o + 8, len);
            t[len] = 0;
            for (k = 0; k < ndev; k++)
                if (!Stricmp((STRPTR)t, (STRPTR)devs[k].name)) { devs[k].hidden = 1; found = 1; }
            if (!found && ndev < MAXDEV && strlen(t) < sizeof(devs[0].name)) {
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

static void list_show(void)
{
    int i;
    set(dlist, MUIA_List_Quiet, TRUE);
    DoMethod(dlist, MUIM_List_Clear);
    for (i = 0; i < ndev; i++) DoMethod(dlist, MUIM_List_InsertSingle, (ULONG)devs[i].shown, MUIV_List_Insert_Bottom);
    set(dlist, MUIA_List_Quiet, FALSE);
}

HOOK(dclick_func)                        /* a click on an entry: visible <-> hidden (0x1e6a) */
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
    return 0;
}
HOOKDEF(dclick_hook, dclick_func);

HOOK(border_func)                        /* the user picked a border (0x1e9c); written in before() */
{
    (void)h; (void)o; (void)args;
    border_touched = 1;
    return 0;
}
HOOKDEF(border_hook, border_func);

HOOK(quality_func)                       /* 0x1efc: Bad 32, Poor 16, Good 0, Best -1 */
{
    LONG v = (LONG)args[0];
    (void)h; (void)o;
    if (v >= 0 && v <= 3) value_set(quality_b, quality_names[v]);
    return 0;
}
HOOKDEF(quality_hook, quality_func);

/* No Color Icons (+28) and No NewIcons (+26): checked = field 0; No Color Icons ghosts No NewIcons (0x1e14) */
HOOK(chk_func)
{
    int i = (int)args[0];
    (void)h; (void)o;
    value_set(i ? new_b : color_b, args[1] ? "No" : "Yes");
    if (!i) set(chk_nonew, MUIA_Disabled, args[1] != 0);
    return 0;
}
HOOKDEF(chk_hook, chk_func);

static Object *chk_row(Object *c, const char *label)
{
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(0), End;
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

/* the window (0x153e: 632 x 200 inside, topaz 8): Hidden Devices and Icons on top, Appearance and
 * Miscellaneous below (boxes drawn by 0x16a2), then Save / Use / Cancel */
static Object *page(Page *p)
{
    Object *icons, *misc;
    p->wintitle = TR(52000, "Workbench Preferences");
    if (!tr_done) {
        TRL(quality_lab, quality_lab_id);
        TRL(border_lab, border_lab_id);
        TRL(state_lab, state_lab_id);
        tr_done = 1;
    }
    dlist = ListObject, InputListFrame, MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String, MUIA_Font, MUIV_Font_Fixed, End;
    DoMethod(dlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&dclick_hook);
    size_b = bind(p, keys[K_SIZE].name, NULL, AD_VALUE, NULL);
    borderless_b = bind(p, keys[K_BORDERLESS].name, NULL, AD_VALUE, NULL);
    quality_b = bind(p, keys[K_QUALITY].name, NULL, AD_VALUE, NULL);
    border_c = CycleObject, MUIA_Cycle_Entries, border_lab, MUIA_CycleChain, 1, End;
    DoMethod(border_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&border_hook);
    quality_c = CycleObject, MUIA_Cycle_Entries, quality_lab, MUIA_CycleChain, 1, End;
    DoMethod(quality_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&quality_hook, MUIV_TriggerValue);
    chk_nocolor = inv_check(p, K_COLOR, 0, &color_b);
    chk_nonew = inv_check(p, K_NEWICONS, 1, &new_b);
    /* gadget table h1+0x2ea..0x3c2: the checkboxes x 370 text right, the cycles x 370 text left (w 176),
     * Maximum File Name Length x 500 (w 46, 3 characters) text left */
    icons = VGroup, GroupFrameT(TR(52007, "Icons")),
        Child, ColGroup(2),
            Child, HSpace(0), Child, chk_row(chk_nocolor, TR(52008, "No Color Icons")),
            Child, HSpace(0), Child, chk_row(chk_nonew, TR(52009, "No NewIcons")),
            Child, HSpace(0), Child, chk_row(check(p, K_MAGIC), TR(52010, "Set MagicWB Colors")),
            Child, Label1(TR(52011, "Quality:")), Child, quality_c,
            Child, Label1(TR(52016, "Border Size:")), Child, border_c,
            End,
        Child, HGroup, Child, HSpace(0), Child, Label2(TR(52029, "Maximum File Name Length:")),
            Child, num(p, K_NAMELEN, 3), End,
        Child, VSpace(0),
        End;
    /* Stack Size x 520 (w 60, 5 characters) "KB" right, Keyboard Selection Delay (w 60, 2 characters) "s";
     * their labels drawn right-aligned to x 516 (0x16e4) */
    misc = VGroup, GroupFrameT(TR(52024, "Miscellaneous")),
        Child, ColGroup(3),
            Child, Label2(TR(52025, "Stack Size:")), Child, num(p, K_STACK, 5), Child, LLabel2(TR(52026, "KB")),
            Child, Label2(TR(52027, "Keyboard Selection Delay:")), Child, num(p, K_DELAY, 2),
            Child, LLabel2(TR(52028, "s")),
            End,
        Child, VSpace(0),
        End;
    return VGroup,
        Child, HGroup,
            Child, VGroup, GroupFrameT(TR(52004, "Hidden Devices")), Child, listview(dlist), End,
            Child, icons,
            End,
        Child, HGroup,
            Child, VGroup, GroupFrameT(TR(52021, "Appearance")),
                Child, chk_row(check(p, K_TITLE), TR(52022, "No Title Bar")),
                Child, chk_row(check(p, K_GAUGE), TR(52023, "No Volume Gauge")),
                Child, VSpace(0),
                End,
            Child, misc,
            End,
        End;
}

/* the gadgets from the values (0x1a3e), after every file read, Reset To Defaults, Restore */
static void after(Page *p)
{
    const char *q = value_get(quality_b);
    long e = 0, raw;
    int i, idx = -1;
    devs_fill(p);
    list_show();
    /* Quality (0x1eea): index ((32 - q) >> 4) | ((32 - q) & 1) as a UWORD; outside 0..3 (bug 2) the nearest end */
    for (i = 0; i < 4; i++) if (str_ieq(q, quality_names[i])) idx = i;
    if (idx < 0) {
        raw = 32 - atol(q);
        idx = raw < 0 ? 0 : raw > 63 ? 3 : (int)(((raw & 0xFFFF) >> 4) | (raw & 1));
        if (idx > 3) idx = 3;
    }
    nnset(quality_c, MUIA_Cycle_Active, idx);
    /* Border Size (0x1f52): Borderless = No Border, else the rectangle's MaxX; MaxX outside 1..3 shown Small
     * (bug 2) */
    for (i = 0; i < 3; i++) if (str_ieq(value_get(size_b), size_names[i])) e = i + 1;
    nnset(border_c, MUIA_Cycle_Active, str_ieq(value_get(borderless_b), "Yes") ? 0 : e ? e : 1);
    border_touched = 0;
    nnset(chk_nocolor, MUIA_Selected, str_ieq(value_get(color_b), "No"));
    nnset(chk_nonew, MUIA_Selected, str_ieq(value_get(new_b), "No"));
    set(chk_nonew, MUIA_Disabled, str_ieq(value_get(color_b), "No"));
}

/* the border as the editor leaves it, then the WBHD chunks of the hidden devices (writer 0x119c) */
static int before(Page *p)
{
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o, size = 12, w;
    u8 *nb, *d = wbnc(&p->st);
    int i;
    if (!d) return 1;
    if (border_touched) {                        /* 0x1f70 / 0x1f84 */
        LONG c = 0;
        get(border_c, MUIA_Cycle_Active, &c);
        rect(d, c ? c : 1);
        put16(d + 20, c == 0);
    } else if (d[20] | d[21]) rect(d, 1);        /* shown as No Border: the rectangle set -1,-1,1,1 (0x1f58) */
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4);
        if (o + 8 + len > n) break;
        if (memcmp(f + o, "WBHD", 4)) size += 8 + len + (len & 1);
        o += 8 + len + (len & 1);
    }
    for (i = 0; i < ndev; i++) size += 8 + strlen(devs[i].name) + 2;
    if (!(nb = malloc(size))) return 0;
    memcpy(nb, f, 12);
    w = 12;
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4), all = 8 + len + (len & 1);
        if (o + 8 + len > n) break;
        if (memcmp(f + o, "WBHD", 4)) {          /* an odd last chunk without its pad byte: padded */
            u32 c = o + all <= n ? all : n - o;
            memcpy(nb + w, f + o, c);
            if (c < all) nb[w + c] = 0;
            w += all;
        }
        o += all;
    }
    for (i = 0; i < ndev; i++) {                 /* PushChunk WBHD, the name and its NUL (0x1204) */
        u32 l = strlen(devs[i].name) + 1;
        if (!devs[i].hidden) continue;
        memcpy(nb + w, "WBHD", 4);
        nb[w + 4] = 0; nb[w + 5] = 0; nb[w + 6] = (u8)(l >> 8); nb[w + 7] = (u8)l;
        memcpy(nb + w + 8, devs[i].name, l);
        w += 8 + l;
        if (l & 1) nb[w++] = 0;
    }
    nb[4] = (u8)((w - 8) >> 24); nb[5] = (u8)((w - 8) >> 16); nb[6] = (u8)((w - 8) >> 8); nb[7] = (u8)(w - 8);
    if (!pf_take(&p->st.pf, nb, w)) return 0;
    p->st.changed = 1;
    return 1;
}

#endif

static const Module mod = {
    .name = "Workbench_OS314", .title = "Workbench", .version = "0.3", .kind = MK_IFF, .file = "Workbench.prefs",
    .editor = "SYS:Prefs/Workbench",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init, .keep_ids = wb_keep,
    /* ReadChunkBytes(40) must give 40 bytes (0x10e0), PRHD content not checked (0x2c84), SetProtection on
     * every file written (0x2d7e) */
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER,
    .cat_load = 52001, .cat_save = 52002, .txt_load = "Load Workbench Preferences",
    .txt_save = "Save Workbench Preferences",
    .categories = AP_CATEGORY_OS314,     /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Workbench Preferences", .after = AFTER(after), .before_write = BEFORE(before),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 Workbench 45.6",
           "Workbench settings (Workbench.prefs): stack, selection delay, icon quality and border, colour icons, NewIcons, title bar, volume gauge and hidden devices.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, Workbench_OS314, "0.3 (25.11.2026)")
