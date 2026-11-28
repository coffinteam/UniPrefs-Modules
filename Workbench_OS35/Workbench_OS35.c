/* Workbench_OS35 - AmigaOS 3.5 Prefs/Workbench 44.10: workbench.prefs, a WBNC chunk of 30 bytes (stack, selection
 * delay, icon quality, border, label length, NewIcons, colour icons) and one WBHD chunk per hidden device.
 * Offsets h1+/h2+/h3+ are in the editor's code hunk 1, data hunk 2 and BSS hunk 3.
 * Spec: docs/workbench-os35-spec-2026-11-24.md.
 */
#include "kit.h"

static const PChunkSel ch[] = { { PF_ID('W','B','N','C'), 30, 0, 0, 0 } };
/* written after WBNC, one per hidden device (writer hook h1+0x2896) */
static const u32 wb_keep[] = { PF_ID('W','B','H','D'), 0 };

static const char *const quality_names[] = { "Bad", "Poor", "Good", "Best", NULL };
static const s32 quality_values[] = { 32, 16, 0, -1 };           /* the chooser's table h2+0x2e4 */
static const char *const size_names[] = { "Small", "Mid", "Large", NULL };
static const s32 size_values[] = { 1, 2, 3 };

static u8 *wbnc(ModState *st)
{
    u32 n = 0;
    u8 *d = pf_find(&st->pf, &ch[0], &n);
    return d && n >= 30 ? d : NULL;
}

static void put16(u8 *d, int v) { d[0] = (u8)(v >> 8); d[1] = (u8)v; }

/* the emboss rectangle -n,-n,n,n (table h2+0x2f4, entry n - 1) */
static void rect(u8 *d, int n)
{
    put16(d + 12, -n); put16(d + 14, -n); put16(d + 16, n); put16(d + 18, n);
}

/* Border Size Small/Mid/Large (h1+0x2358): the rectangle -n..n, Borderless 0 */
static int size_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u8 *d = wbnc(st);
    (void)k; (void)err; (void)errlen;
    if (d) { int n = (short)((d[16] << 8) | d[17]); rect(d, n); put16(d + 20, 0); }
    return 0;
}

/* No Border (h1+0x233e): Borderless 1 and the rectangle -1,-1,1,1 */
static int borderless_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u8 *d = wbnc(st);
    (void)k; (void)err; (void)errlen;
    if (d && (d[20] | d[21])) rect(d, 1);
    return 0;
}

static const Key keys[] = {
    /* Stack Size in bytes: the integer gadget holds the field as it is (h1+0x24ae / 0x2840), labelled "KB" (bug 1:
     * the page leaves that unit out). No limit in the editor (no INTEGER_Minimum/Maximum, h2+0xbd4) */
    { .name = "StackSize", .label = "Stack Size (bytes)", .type = KT_INT, .off = 0, .size = 4, .flags = KF_SIGNED,
      .min = NOR },
    /* Keyboard Selection Delay (s): no limit either (h2+0xcf0, h1+0x2868) */
    { .name = "SelectionDelay", .label = "Keyboard Selection Delay (s)", .type = KT_INT, .off = 4, .size = 4,
      .flags = KF_SIGNED, .min = NOR },
    { .name = "Quality", .label = "Icon quality", .type = KT_ENUM, .off = 8, .size = 4, .flags = KF_SIGNED,
      .names = quality_names, .values = quality_values, .min = NOR },
    /* the chooser shows the rectangle's MaxX (h1+0x22fa); a size writes -n,-n,n,n and Borderless 0 */
    { .name = "BorderSize", .label = "Border size", .type = KT_ENUM, .off = 16, .size = 2, .flags = KF_SIGNED,
      .names = size_names, .values = size_values, .min = NOR, .hook = size_hook },
    { .name = "Borderless", .label = "No Border", .type = KT_BOOL, .off = 20, .size = 2, .min = NOR,
      .hook = borderless_hook },
    /* the "No ..." checkboxes show the field inverted (seq, h1+0x23d4 / 0x2406) */
    { .name = "NewIcons", .label = "NewIcons (box: No NewIcons)", .type = KT_BOOL, .off = 26, .size = 2, .min = NOR },
    { .name = "ColorIcons", .label = "Color icons (box: No Color Icons)", .type = KT_BOOL, .off = 28, .size = 2,
      .min = NOR },
};
enum { K_STACK, K_DELAY, K_QUALITY, K_SIZE, K_BORDERLESS, K_NEWICONS, K_COLOR };

/* the defaults h2+0x2b8 (Reset To Defaults h1+0x2b88, InitEdData h1+0x2be0): stack 8192, delay 3, quality 16
 * (Poor), rectangle -1,-1,1,1 (Small), Borderless 0, label length 25 (+22, no gadget), NewIcons 1, colour icons 1 */
static void init(PFile *pf)
{
    u32 n;
    u8 *d = pf_need(pf, &ch[0], &n);
    if (!d) return;
    memset(d, 0, 30);
    d[2] = 0x20;
    d[7] = 3;
    d[11] = 16;
    rect(d, 1);
    d[25] = 25;
    d[27] = 1;
    d[29] = 1;
}

#ifndef AP_NO_GUI
#include "fsquery.h"
#include <dos/dosextens.h>

#define CATALOG "Sys/prefs.catalog"            /* the editor's (h1+0x1e3b), by its numbers (table h0+0x43c) */
static int tr_done;
static const char *quality_lab[] = { "Bad", "Poor", "Good", "Best", NULL };
static const LONG quality_lab_id[] = { 23006, 23007, 23008, 23009, 0 };
static const char *border_lab[] = { "No Border", "Small", "Mid", "Large", NULL };
static const LONG border_lab_id[] = { 23010, 23011, 23012, 23013, 0 };

/* the device list (h1+0x1fcc): every DosList device that IsFileSystem() accepts, sorted with Stricmp, then
 * each hidden name of the values: the device of that exact name (FindName) checked, else an entry of its own,
 * checked, in its sorted place */
#define MAXDEV 64
#define MAXHID 64
struct Dev { char name[64]; int hidden; };
static struct Dev devs[MAXDEV];
static int ndev;
static char hid[MAXHID][64];                   /* the hidden names in the editor's list order (= the WBHD order) */
static int nhid;
static Object *dgroup, *drow[MAXDEV], *dchk[MAXDEV], *dspace, *border_c, *quality_c, *chk_nocolor, *chk_nonew;
static Bind *size_b, *borderless_b, *quality_b, *new_b, *color_b;
static int border_touched;

static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

static void dev_add(const char *name, int hidden)          /* sorted insert (h1+0x1f72: before the first >= ) */
{
    int i, j;
    if (ndev >= MAXDEV) return;
    for (i = 0; i < ndev && Stricmp((STRPTR)devs[i].name, (STRPTR)name) < 0; i++) ;
    for (j = ndev; j > i; j--) devs[j] = devs[j - 1];
    strncpy(devs[i].name, name, sizeof(devs[i].name) - 1);
    devs[i].name[sizeof(devs[i].name) - 1] = 0;
    devs[i].hidden = hidden;
    ndev++;
}

static int hid_find(const char *name)
{
    int i;
    for (i = 0; i < nhid; i++) if (!strcmp(hid[i], name)) return i;
    return -1;
}

/* the hidden names from the file's WBHD chunks (reader hook h1+0x2a84: the chunk's text, in file order) */
static void hid_read(Page *p)
{
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o = 12;
    nhid = 0;
    while (f && o + 8 <= n) {
        u32 len = be32(f + o + 4), l;
        if (o + 8 + len > n) break;
        if (!memcmp(f + o, "WBHD", 4) && nhid < MAXHID) {
            for (l = 0; l < len && f[o + 8 + l]; l++) ;           /* to its NUL or the chunk end (bug 3) */
            if (l && l < sizeof(hid[0])) {                        /* empty: dropped (bug 3) */
                memcpy(hid[nhid], f + o + 8, l);
                hid[nhid++][l] = 0;
            }
        }
        o += 8 + len + (len & 1);
    }
}

static void devs_fill(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;
    struct DosList *dl;
    static char names[MAXDEV][64];
    static struct MsgPort *tasks[MAXDEV];
    int i, n = 0;
    ndev = 0;
    me->pr_WindowPtr = (APTR)-1;                               /* h1+0x1ff0: no requesters */
    dl = LockDosList(LDF_DEVICES | LDF_READ);
    while ((dl = NextDosEntry(dl, LDF_DEVICES)) != NULL && n < MAXDEV) {
        const UBYTE *bn = (const UBYTE *)BADDR(dl->dol_Name);
        if (!bn || !bn[0] || bn[0] > 62) continue;
        if (!dl->dol_Task) continue;     /* bug 6: 44.10 asks every device and so starts its handler (V4 24.11: one
                                          * of them never answered and the editor hung); a device whose handler is
                                          * not running is not asked, as the 3.1.4 editor does */
        memcpy(names[n], bn + 1, bn[0]);
        names[n][bn[0]] = ':';
        names[n][bn[0] + 1] = 0;
        tasks[n] = dl->dol_Task;
        n++;
    }
    UnLockDosList(LDF_DEVICES | LDF_READ);
    for (i = 0; i < n; i++)                                    /* h1+0x20e2, after the unlock */
        if (fsq_ask(tasks[i], 1000) == 1) dev_add(names[i], 0);   /* IsFileSystem, but not forever (bug 6) */
    me->pr_WindowPtr = oldwin;
    for (i = 0; i < nhid; i++) {                               /* h1+0x2130 */
        int k, found = -1;
        for (k = 0; k < ndev; k++) if (!strcmp(devs[k].name, hid[i])) { found = k; break; }
        if (found >= 0) devs[found].hidden = 1;
        else dev_add(hid[i], 1);
    }
}

/* a click on a device's checkbox (h1+0x2504): checked = hidden; checking adds the name at the end of the
 * hidden list (AddTail), unchecking removes it */
HOOK(dchk_func)
{
    int i = (int)args[0], on = args[1] != 0, k;
    (void)h; (void)o;
    if (i < 0 || i >= ndev) return 0;
    devs[i].hidden = on;
    k = hid_find(devs[i].name);
    if (!on && k >= 0) {
        memmove(hid[k], hid[k + 1], (nhid - k - 1) * sizeof(hid[0]));
        nhid--;
    } else if (on && k < 0 && nhid < MAXHID) strcpy(hid[nhid++], devs[i].name);
    return 0;
}
HOOKDEF(dchk_hook, dchk_func);

static void list_show(void)
{
    int i;
    DoMethod(dgroup, MUIM_Group_InitChange);
    for (i = 0; i < MAXDEV && drow[i]; i++) {
        DoMethod(dgroup, OM_REMMEMBER, (ULONG)drow[i]);
        MUI_DisposeObject(drow[i]);
        drow[i] = NULL;
    }
    if (dspace) { DoMethod(dgroup, OM_REMMEMBER, (ULONG)dspace); MUI_DisposeObject(dspace); }
    for (i = 0; i < ndev; i++) {
        dchk[i] = MUI_MakeObject(MUIO_Checkmark, NULL);
        set(dchk[i], MUIA_Selected, devs[i].hidden);
        DoMethod(dchk[i], MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&dchk_hook, i, MUIV_TriggerValue);
        drow[i] = HGroup, Child, dchk[i], Child, LLabel1(devs[i].name), Child, HSpace(0), End;
        DoMethod(dgroup, OM_ADDMEMBER, (ULONG)drow[i]);
    }
    DoMethod(dgroup, OM_ADDMEMBER, (ULONG)(dspace = VSpace(0)));
    DoMethod(dgroup, MUIM_Group_ExitChange);
}

HOOK(border_func)                        /* the user picked a border (h1+0x2810); written in before() */
{
    (void)h; (void)o; (void)args;
    border_touched = 1;
    return 0;
}
HOOKDEF(border_hook, border_func);

HOOK(quality_func)                       /* h1+0x22ea: Bad 32, Poor 16, Good 0, Best -1 */
{
    LONG v = (LONG)args[0];
    (void)h; (void)o;
    if (v >= 0 && v <= 3) value_set(quality_b, quality_names[v]);
    return 0;
}
HOOKDEF(quality_hook, quality_func);

/* No Color Icons (+28) and No NewIcons (+26): checked = field 0; No Color Icons ghosts No NewIcons (h1+0x2786) */
HOOK(chk_func)
{
    int i = (int)args[0];
    (void)h; (void)o;
    value_set(i ? new_b : color_b, args[1] ? "No" : "Yes");
    if (!i) set(chk_nonew, MUIA_Disabled, args[1] != 0);
    return 0;
}
HOOKDEF(chk_hook, chk_func);

static Object *inv_check(Page *p, int k, int i, Bind **b, const char *label)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    *b = bind(p, keys[k].name, NULL, AD_VALUE, NULL);
    DoMethod(c, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, (ULONG)&chk_hook, i,
             MUIV_TriggerValue);
    if (i) chk_nonew = c; else chk_nocolor = c;
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(0), End;
}

static Object *num(Page *p, int k)
{
    Object *s = int_string(10);           /* integer.gadget's default INTEGER_MaxChars */
    bind(p, keys[k].name, s, AD_STRING, NULL);
    return s;
}

/* the window resource (h2+0xfd0, tree h2+0x3d8, strings h2+0x113a): "Hidden Devices" (listbrowser with a
 * checkbox per device) beside a column of "Icons" (No Color Icons, No NewIcons, Quality:, Border Size:), "Stack
 * Size" (integer, "KB" left out) and "Keyboard Selection Delay" (integer, "s"); then a bar and _Save _Use _Cancel */
static Object *page(Page *p)
{
    p->wintitle = TR(23000, "Workbench Preferences");
    if (!tr_done) {
        TRL(quality_lab, quality_lab_id);
        TRL(border_lab, border_lab_id);
        tr_done = 1;
    }
    memset(drow, 0, sizeof(drow));
    dspace = NULL;
    dgroup = VirtgroupObject, End;
    size_b = bind(p, keys[K_SIZE].name, NULL, AD_VALUE, NULL);
    borderless_b = bind(p, keys[K_BORDERLESS].name, NULL, AD_VALUE, NULL);
    quality_b = bind(p, keys[K_QUALITY].name, NULL, AD_VALUE, NULL);
    border_c = CycleObject, MUIA_Cycle_Entries, border_lab, MUIA_CycleChain, 1, End;
    DoMethod(border_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&border_hook);
    quality_c = CycleObject, MUIA_Cycle_Entries, quality_lab, MUIA_CycleChain, 1, End;
    DoMethod(quality_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&quality_hook, MUIV_TriggerValue);
    return HGroup,
        Child, VGroup, GroupFrameT(TR(23018, "Hidden Devices")), MUIA_FixWidth, 120,
            Child, ScrollgroupObject, MUIA_Scrollgroup_Contents, dgroup, End,
            End,
        Child, VGroup, MUIA_HorizWeight, 0,
            Child, VGroup, GroupFrameT(TR(23003, "Icons")),
                Child, inv_check(p, K_COLOR, 0, &color_b, TR(23004, "No Color Icons")),
                Child, inv_check(p, K_NEWICONS, 1, &new_b, TR(23005, "No NewIcons")),
                Child, ColGroup(2),
                    Child, Label1(TR(23014, "Quality:")), Child, quality_c,
                    Child, Label1(TR(23015, "Border Size:")), Child, border_c,
                    End,
                End,
            Child, HGroup, GroupFrameT(TR(23019, "Stack Size")),      /* "KB" 23017 left out: bytes (bug 1) */
                Child, num(p, K_STACK),
                End,
            Child, HGroup, GroupFrameT(TR(23020, "Keyboard Selection Delay")),
                Child, num(p, K_DELAY), Child, LLabel2(TR(23016, "s")),
                End,
            Child, VSpace(0),
            End,
        End;
}

/* the gadgets from the values (h1+0x2378), after every file read, Reset To Defaults, Restore */
static void after(Page *p)
{
    const char *q = value_get(quality_b);
    long v;
    int i, idx = -1;
    hid_read(p);
    devs_fill();
    list_show();
    /* Quality (h1+0x22c2): below 0 Best, below 12 Good, below 24 Poor, else Bad */
    for (i = 0; i < 4; i++) if (str_ieq(q, quality_names[i])) idx = i;
    if (idx < 0) { v = atol(q); idx = v < 0 ? 3 : v < 12 ? 2 : v < 24 ? 1 : 0; }
    nnset(quality_c, MUIA_Cycle_Active, idx);
    /* Border Size (h1+0x22fa): Borderless = No Border, else MaxX up to 1 Small, 2 Mid, more Large */
    if (str_ieq(value_get(borderless_b), "Yes")) idx = 0;
    else {
        const char *s = value_get(size_b);
        v = atol(s);
        for (i = 0; i < 3; i++) if (str_ieq(s, size_names[i])) v = i + 1;
        idx = v <= 1 ? 1 : v == 2 ? 2 : 3;
    }
    nnset(border_c, MUIA_Cycle_Active, idx);
    border_touched = 0;
    nnset(chk_nocolor, MUIA_Selected, str_ieq(value_get(color_b), "No"));
    nnset(chk_nonew, MUIA_Selected, str_ieq(value_get(new_b), "No"));
    set(chk_nonew, MUIA_Disabled, str_ieq(value_get(color_b), "No"));
}

/* the border as chosen, then the WBHD chunks of the hidden list (writer hook h1+0x2896) */
static int before(Page *p)
{
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o, size = 12, w;
    u8 *nb, *d = wbnc(&p->st);
    int i;
    if (!d) return 1;
    if (border_touched) {                        /* h1+0x2328 */
        LONG c = 0;
        get(border_c, MUIA_Cycle_Active, &c);
        rect(d, c ? c : 1);
        put16(d + 20, c == 0);
    }
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4);
        if (o + 8 + len > n) break;
        if (memcmp(f + o, "WBHD", 4)) size += 8 + len + (len & 1);
        o += 8 + len + (len & 1);
    }
    for (i = 0; i < nhid; i++) size += 8 + strlen(hid[i]) + 2;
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
    for (i = 0; i < nhid; i++) {                 /* PushChunk WBHD of strlen + 1, the name and its NUL (h1+0x2902) */
        u32 l = strlen(hid[i]) + 1;
        memcpy(nb + w, "WBHD", 4);
        nb[w + 4] = 0; nb[w + 5] = 0; nb[w + 6] = (u8)(l >> 8); nb[w + 7] = (u8)l;
        memcpy(nb + w + 8, hid[i], l);
        w += 8 + l;
        if (l & 1) nb[w++] = 0;
    }
    nb[4] = (u8)((w - 8) >> 24); nb[5] = (u8)((w - 8) >> 16); nb[6] = (u8)((w - 8) >> 8); nb[7] = (u8)(w - 8);
    if (!pf_take(&p->st.pf, nb, w)) return 0;
    p->st.changed = 1;
    return 1;
}

static void wb_exit(void)
{
    int i;
    for (i = 0; i < MAXDEV; i++) drow[i] = dchk[i] = NULL;
    dgroup = dspace = border_c = quality_c = chk_nocolor = chk_nonew = NULL;
}

#endif

static const Module mod = {
    /* "ENV:Sys/workbench.prefs" (h1+0x2c78), "ENVARC:Sys/workbench.prefs" (h1+0x2c90) */
    .name = "Workbench_OS35", .title = "Workbench", .version = "0.3", .kind = MK_IFF, .file = "workbench.prefs",
    .editor = "SYS:Prefs/Workbench",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init, .keep_ids = wb_keep,
    /* ReadChunkBytes(30) into a buffer, taken only when it gives 30, else its count is the error (h1+0x2a64);
     * WBNC replaces the whole edited data, its hidden list included (h1+0x222e), the WBHD after it are added;
     * PRHD version must be 0 (h1+0xc1a); e cleared on ENVARC and Save As only (h1+0xdc4) */
    .mflags = MF_SIZE_ERROR | MF_KEEP_RESET | MF_EXT, .xflags = XF_F35_READER,
    .cat_load = 23001, .cat_save = 23002, .txt_load = "Load Workbench Preferences",
    .txt_save = "Save Workbench Preferences",
    .categories = AP_CATEGORY_OS35,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Workbench Preferences", .after = AFTER(after), .before_write = BEFORE(before),
    .exit = EXIT(wb_exit),
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.5 Workbench 44.10",
           "Workbench settings of AmigaOS 3.5 (workbench.prefs): stack, selection delay, icon quality and border, colour icons, NewIcons and hidden devices.",
           "AmigaOS 3.5")
AP_MODULE(mod, Workbench_OS35, "0.3 (25.11.2026)")
