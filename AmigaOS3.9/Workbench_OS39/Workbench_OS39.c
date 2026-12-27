/* Workbench - workbench.prefs as the installed editor writes it ("Workbench
 * UniPrefs clone - Ghostbuster V2.1 (OS3.9)"): WBNC (struct
 * WorkbenchExtendedPrefs, 40 bytes), WBHD (the devices workbench.library
 * hides) and WBGB (Ghostbuster: a mode for every device, ULONG + name:
 * 0 Always Show, 1 Show If Valid, 2 Never Show). Values measured on the
 * editor 2026-11-23: quality Bad 32 Poor 16 Good 0 Best -1; border No =
 * Borderless, Small/Mid/Large = emboss 1/2/3; title bar Show 0 No 1 Flip 2.
 * Offsets are in its code hunk (MD5 a900b6f78e7f1f33aa4d9fc41a0174d7, 20620 bytes); d+ = its data hunk.
 * Spec: docs/workbench-os39-spec-2026-11-24.md.
 */
#include "kit.h"

static const PChunkSel ch[] = { { PF_ID('W','B','N','C'), 40, 0, 0, 0 } };
/* written after WBNC, as Ghostbuster writes them: every WBHD, then every WBGB */
static const u32 wb_keep[] = { PF_ID('W','B','H','D'), PF_ID('W','B','G','B'), 0 };

static const char *const quality_names[] = { "Bad", "Poor", "Good", "Best", NULL };
static const s32 quality_values[] = { 32, 16, 0, -1 };
static const char *const mem_names[] = { "Graphics", "Other", NULL };
static const s32 mem_values[] = { 2, 1 };                 /* MEMF_CHIP, MEMF_PUBLIC */
static const char *const title_names[] = { "Show", "No", "Flip", NULL };
static const char *const yesno_inv[] = { "Yes", "No", NULL };
static const s32 inv_values[] = { 0, 1 };                 /* "No NewIcons": the file says supported */
static const s32 kb[] = { 1, 1024, 0 };

static int s16v(const u8 *p) { return (short)((p[0] << 8) | p[1]); }
static void put16(u8 *d, int v) { d[0] = (u8)(v >> 8); d[1] = (u8)v; }

/* the emboss rectangle -n,-n,n,n (writer 0x2cfa) */
static void rect(u8 *d, int n)
{
    put16(d + 12, -n); put16(d + 14, -n); put16(d + 16, n); put16(d + 18, n);
}

/* what the editor makes of a WBNC it reads (0x2884-0x2964: the gadget values) and writes back (0x2ca8-0x2d5a):
 * stack in whole KB, quality 32/16/0/-1 else Poor 16, Borderless (any value) = 1 and -1,-1,1,1, else MaxX 1..3
 * (else 1) as -n,-n,n,n and Borderless 0, label length 25, images in 2 (graphics) else 1. Delay, the "No" words,
 * MagicWB, title bar and gauge go back as read. Bugs 1 and 2 (16-bit stack KB, delay low word) not copied. */
static void wbnc_norm(u8 *d)
{
    long q = (long)(s32)((d[8] << 24) | (d[9] << 16) | (d[10] << 8) | d[11]);
    u32 mem = ((u32)d[30] << 24) | ((u32)d[31] << 16) | ((u32)d[32] << 8) | d[33];
    int n = s16v(d + 16);
    d[3] = 0; d[2] &= 0xFC;
    if (q != 32 && q != 16 && q != 0 && q != -1) { d[8] = d[9] = d[10] = 0; d[11] = 16; }
    if (d[20] | d[21]) { rect(d, 1); put16(d + 20, 1); }
    else { rect(d, n >= 1 && n <= 3 ? n : 1); put16(d + 20, 0); }
    d[22] = d[23] = d[24] = 0; d[25] = 25;
    if (mem != 2 && mem != 1) { d[30] = d[31] = d[32] = 0; d[33] = 1; }
}

static void wb_after_load(PFile *pf)
{
    u32 n = 0;
    u8 *d = pf_find(pf, &ch[0], &n);
    if (d && n >= 40) wbnc_norm(d);
}

static u8 *wbnc(ModState *st)
{
    u32 n = 0;
    u8 *d = pf_find(&st->pf, &ch[0], &n);
    return d && n >= 40 ? d : NULL;
}

/* Border Size Small/Mid/Large (chooser 0x2218, writer 0x2d00): -n,-n,n,n and Borderless 0 */
static int emboss_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u8 *d = wbnc(st);
    (void)k; (void)err; (void)errlen;
    if (d) { rect(d, s16v(d + 16)); put16(d + 20, 0); }
    return 0;
}

/* No Border (writer 0x2d28): Borderless 1 and -1,-1,1,1; Borderless No: the size of MaxX */
static int borderless_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u8 *d = wbnc(st);
    int n;
    (void)k; (void)err; (void)errlen;
    if (!d) return 0;
    n = s16v(d + 16);
    if (d[20] | d[21]) { rect(d, 1); put16(d + 20, 1); }
    else rect(d, n >= 1 && n <= 3 ? n : 1);
    return 0;
}

static const Key keys[] = {
    /* Ghostbuster V2.1's integer gadgets: stack 8..10000 KB, delay 1..10 */
    { .name = "StackSize", .label = "Stack size (KB)", .type = KT_DEC, .off = 0, .size = 4, .values = kb,
      .min = 8 * 1024, .max = 10000 * 1024 },
    { .name = "SelectionDelay", .label = "Keyboard selection delay (s)", .type = KT_INT, .off = 4, .size = 4,
      .min = 1, .max = 10 },
    { .name = "Quality", .label = "Icon quality", .type = KT_ENUM, .off = 8, .size = 4, .flags = KF_SIGNED,
      .names = quality_names, .values = quality_values, .min = NOR },
    /* the editor reads the emboss rectangle's MaxX (1..3, else Small) and the whole Borderless word (0x2926) */
    { .name = "Emboss", .label = "Border size (1 Small, 2 Mid, 3 Large)", .type = KT_INT, .off = 16, .size = 2,
      .flags = KF_SIGNED, .min = 1, .max = 3, .hook = emboss_hook },
    { .name = "Borderless", .label = "No border", .type = KT_BOOL, .off = 20, .size = 2, .min = NOR,
      .hook = borderless_hook },
    { .name = "MaxNameLength", .label = "Longest icon label", .type = KT_INT, .off = 22, .size = 4, .min = 1, .max = 99 },
    { .name = "NoNewIcons", .label = "No NewIcons", .type = KT_ENUM, .off = 26, .size = 2, .names = yesno_inv,
      .values = inv_values, .min = NOR },
    { .name = "NoColourIcons", .label = "No colour icons", .type = KT_ENUM, .off = 28, .size = 2, .names = yesno_inv,
      .values = inv_values, .min = NOR },
    { .name = "ImagesIn", .label = "Icon images in", .type = KT_ENUM, .off = 30, .size = 4, .names = mem_names,
      .values = mem_values, .min = NOR },
    { .name = "MagicWBColours", .label = "Set MagicWB colours", .type = KT_BOOL, .off = 34, .size = 2, .min = NOR },
    { .name = "TitleBar", .label = "Title bar", .type = KT_ENUM, .off = 36, .size = 2, .names = title_names, .min = NOR },
    { .name = "NoVolumeGauge", .label = "No volume gauge", .type = KT_BOOL, .off = 38, .size = 2, .min = NOR },
};
enum { K_STACK, K_DELAY, K_QUALITY, K_EMBOSS, K_BORDERLESS, K_NAMELEN, K_NONEW, K_NOCOLOR, K_MEM, K_MAGIC,
       K_TITLE, K_NOGAUGE };

/* Ghostbuster V2.1's Reset To Defaults (its 0x1f84; the same values at start, d+0x7c8): stack 8 KB, delay 3,
 * Poor, small border, images in graphics memory, both icon supports on; written as 0x2ca8 writes them */
static void init(PFile *pf)
{
    u32 n;
    u8 *d = pf_need(pf, &ch[0], &n);
    if (!d) return;
    d[2] = 0x20;                          /* 8192 bytes of stack */
    d[7] = 3;                             /* 3 s */
    d[11] = 16;                           /* Poor */
    d[12] = d[13] = d[14] = d[15] = 0xFF; /* emboss -1,-1,1,1 */
    d[17] = d[19] = 1;
    d[25] = 25;
    d[27] = d[29] = 1;
    d[33] = 2;                            /* graphics memory */
}

#ifndef AP_NO_GUI
#include "fsquery.h"
#include <dos/dosextens.h>
#include <dos/filehandler.h>

#define CATALOG "sys/gbprefs.catalog"          /* Ghostbuster V2.1's, by its numbers */
static int tr_done;
static const char *quality_lab[] = { "Bad", "Poor", "Good", "Best", NULL };
static const LONG quality_lab_id[] = { 28, 29, 30, 31, 0 };
static const char *border_lab[] = { "No Border", "Small", "Mid", "Large", NULL };
static const LONG border_lab_id[] = { 32, 33, 34, 35, 0 };
static const char *mem_lab[] = { "Graphics Memory", "Other Memory", NULL };
static const LONG mem_lab_id[] = { 44, 45, 0 };
static const char *title_lab[] = { "Show TitleBar", "No TitleBar", "Flip TitleBar", NULL };
static const LONG title_lab_id[] = { 100, 101, 102, 0 };
static const char *mode_lab[3] = { "Always Show", "Show If Valid", "Never Show" };
static const LONG mode_lab_id[] = { 1, 2, 3, 0 };

#define MAXDEV 64
struct Dev { char dev[40], shown[48]; int mode, mode0, disk, vol; };
static struct Dev devs[MAXDEV];
static int ndev;
static Object *dlist, *border_c, *chk[3];
static Bind *emboss_b, *borderless_b, *chk_b[3];
static Page *pg;
static int shown;               /* the devices are scanned once the page is first shown (Page.on_show) */
static int devs_write(Page *p, int env, int changed);

static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

static struct Dev *dev_find(const char *name)
{
    int i;
    for (i = 0; i < ndev; i++)
        if (!strcmp(devs[i].dev, name)) return &devs[i];   /* strcmp, as Ghostbuster (0x3744) */
    return NULL;
}

static struct Dev *dev_add(const char *name, int mode)
{
    struct Dev *d = dev_find(name);
    if (d || ndev >= MAXDEV || strlen(name) >= sizeof(devs[0].dev)) return d;
    d = &devs[ndev++];
    snprintf(d->dev, sizeof(d->dev), "%s", name);
    d->mode = d->mode0 = mode;
    d->disk = d->vol = 0;
    d->shown[0] = 0;
    return d;
}

/* every running device of the DosList (dol_Task set) that is a file system, in DosList order (scan 0x2f46,
 * IsFileSystem 0x3060; here asked with a time limit, fsquery.h: bug 7), then the devices of the file (WBGB sets
 * the mode; a device only in WBHD is Show If Valid, 0x2974); a mounted volume shows its name, found by its
 * handler (0x30ae: by the handler task's name, bug 6); case-sensitive names, no Lock, no sort */
static void devs_fill(Page *p, int keep)
{
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o = 12;
    struct DosList *dl;
    char names[MAXDEV][40];
    struct MsgPort *tasks[MAXDEV];
    int nn = 0, i;
    /* the scan (a WBNC read clears the list and scans first, 0x2858; a disk change scans on top) */
    dl = LockDosList(LDF_DEVICES | LDF_READ);
    while ((dl = NextDosEntry(dl, LDF_DEVICES)) != NULL && nn < MAXDEV) {
        const UBYTE *bn = (const UBYTE *)BADDR(dl->dol_Name);
        if (!dl->dol_Task || !bn || bn[0] >= 38) continue;
        memcpy(names[nn], bn + 1, bn[0]);
        names[nn][bn[0]] = ':';
        names[nn][bn[0] + 1] = 0;
        tasks[nn] = dl->dol_Task;
        nn++;
    }
    UnLockDosList(LDF_DEVICES | LDF_READ);
    if (!keep) ndev = 0;
    for (i = 0; i < nn; i++) {
        struct Dev *d = dev_find(names[i]);
        if (!d) {
            if (fsq_ask(tasks[i], 1000) != 1) continue;          /* scanned, not a file system: left out */
            if (!(d = dev_add(names[i], 0))) continue;
        }
        d->disk = 1;
    }
    /* then the file's chunks: WBHD = Show If Valid (an Always Show raised), WBGB sets the mode */
    while (!keep && f && o + 8 <= n) {
        u32 len = be32(f + o + 4);
        const u8 *c = f + o + 8;
        if (o + 8 + len > n) break;
        if (!memcmp(f + o, "WBGB", 4) && len > 4) {
            char t[40];
            struct Dev *d;
            int m = be32(c) <= 2 ? (int)be32(c) : 0;              /* bug 4: another value kept raw */
            snprintf(t, sizeof(t), "%.*s", (int)(len - 4), (const char *)c + 4);
            if ((d = dev_add(t, m)) != NULL) d->mode = d->mode0 = m;
        } else if (!memcmp(f + o, "WBHD", 4) && len > 0) {
            char t[40];
            struct Dev *d;
            snprintf(t, sizeof(t), "%.*s", (int)len, (const char *)c);
            if ((d = dev_find(t)) != NULL) { if (d->mode == 0) d->mode = d->mode0 = 1; }
            else dev_add(t, 1);
        }
        o += 8 + len + (len & 1);
    }
    /* the volume of each device, by its handler task */
    for (i = 0; i < ndev; i++) {
        int k;
        struct MsgPort *task = NULL;
        snprintf(devs[i].shown, sizeof(devs[i].shown), "%s", devs[i].dev);
        devs[i].vol = 0;
        for (k = 0; k < nn; k++) if (!strcmp(names[k], devs[i].dev)) task = tasks[k];
        if (!task) continue;
        dl = LockDosList(LDF_VOLUMES | LDF_READ);
        while ((dl = NextDosEntry(dl, LDF_VOLUMES)) != NULL)
            if (dl->dol_Task == task) {
                const UBYTE *vn = (const UBYTE *)BADDR(dl->dol_Name);
                if (vn && vn[0] < 46) {
                    memcpy(devs[i].shown, vn + 1, vn[0]);
                    devs[i].shown[vn[0]] = ':';
                    devs[i].shown[vn[0] + 1] = 0;
                    devs[i].vol = 1;
                }
                break;
            }
        UnLockDosList(LDF_VOLUMES | LDF_READ);
    }
    /* then the list is sorted: LBM_SORT, column 0, forward, no hook (0x1bd0 and the other scans); listbrowser.gadget
     * 45.12 merge sort 0x7648 (stable), default compare 0x78a2-0x78e4: utility Strnicmp over the shorter of the two
     * texts (equal prefixes keep their order). V4 25.11: Save writes the devices in this order */
    for (i = 1; i < ndev; i++) {
        struct Dev t = devs[i];
        int j = i, la = strlen(t.shown);
        while (j > 0) {
            int lb = strlen(devs[j - 1].shown);
            if (Strnicmp((STRPTR)devs[j - 1].shown, (STRPTR)t.shown, la < lb ? la : lb) <= 0) break;
            devs[j] = devs[j - 1];
            j--;
        }
        devs[j] = t;
    }
}

static LONG ddisp_func(register struct Hook *h __asm("a0"), register char **array __asm("a2"),
                       register struct Dev *d __asm("a1"))
{
    (void)h;
    if (d) {
        array[0] = d->shown;
        array[1] = (char *)mode_lab[d->mode];
    }
    return 0;
}
static struct Hook ddisp_hook = { { NULL, NULL }, (APTR)ddisp_func, NULL, NULL };

static void devs_show(Page *p, int keep);
static void wb_show(Page *p);

HOOK(dclick_func)                        /* a click: the next mode, (mode + 1) % 3 (0x212c) */
{
    LONG a = MUIV_List_Active_Off;
    (void)h; (void)o; (void)args;
    get(dlist, MUIA_List_Active, &a);
    if (a < 0 || a >= ndev) return 0;
    devs[a].mode = (devs[a].mode + 1) % 3;
    DoMethod(dlist, MUIM_List_Redraw, a);
    nnset(dlist, MUIA_List_Active, MUIV_List_Active_Off);   /* no cursor, and the next click counts */
    if (pg) devs_write(pg, 0, 1);
    return 0;
}
HOOKDEF(dclick_hook, dclick_func);

/* Border Size: Borderless, else the emboss size */
HOOK(border_func)
{
    LONG v = (LONG)args[0];
    char t[8];
    (void)h; (void)o;
    value_set(borderless_b, v == 0 ? "Yes" : "No");
    snprintf(t, sizeof(t), "%ld", (long)(v ? v : 1));
    value_set(emboss_b, t);
    return 0;
}
HOOKDEF(border_hook, border_func);

/* the "No ..." checkboxes keep their keys' Yes/No */
HOOK(chk_func)
{
    int i = (int)args[0];
    (void)h; (void)o;
    value_set(chk_b[i], args[1] ? "Yes" : "No");
    if (i == 0) set(chk[1], MUIA_Disabled, args[1] != 0);    /* No Colour Icons ghosts No NewIcons (0x21b8) */
    return 0;
}
HOOKDEF(chk_hook, chk_func);

static Object *cyc(Page *p, int k, const char *const *labels)
{
    Object *o = CycleObject, MUIA_Cycle_Entries, labels, MUIA_CycleChain, 1, End;
    bind(p, keys[k].name, o, AD_CYCLE, NULL);
    return o;
}

/* [x] label, the box before its label as in the editor */
static Object *chk_row(Page *p, int k, int i, const char *label)
{
    chk[i] = MUI_MakeObject(MUIO_Checkmark, NULL);
    if (k == K_MAGIC) bind(p, keys[k].name, chk[i], AD_CHECK, NULL);
    else {
        chk_b[i] = bind(p, keys[k].name, NULL, AD_VALUE, NULL);
        DoMethod(chk[i], MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&chk_hook, i, MUIV_TriggerValue);
    }
    return HGroup, Child, chk[i], Child, LLabel1(label), Child, HSpace(0), End;
}

static Object *num_box(Page *p, int k, const char *title, const char *unit)
{
    Object *s = int_string(10);           /* INTEGER_MaxChars 10 (0xe1c, 0xf8a) */
    bind(p, keys[k].name, s, AD_STRING, NULL);
    return HGroup, GroupFrameT(title), Child, stepper(s), Child, Label1(unit), End;
}

static void list_show(void)
{
    int i;
    DoMethod(dlist, MUIM_List_Clear);
    for (i = 0; i < ndev; i++) DoMethod(dlist, MUIM_List_InsertSingle, (ULONG)&devs[i], MUIV_List_Insert_Bottom);
}

/* a disk inserted or removed: the devices scanned again, the list kept (0x2664) */
static struct MUI_CustomClass *disk_mcc;
struct DiskData { struct MUI_EventHandlerNode ehn; int added; };
static ULONG disk_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"), register Msg msg __asm("a1"))
{
    struct DiskData *d = INST_DATA(cl, obj);
    switch (msg->MethodID) {
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        d->ehn.ehn_Object = obj;
        d->ehn.ehn_Class = cl;
        d->ehn.ehn_Events = IDCMP_DISKINSERTED | IDCMP_DISKREMOVED;
        DoMethod(_win(obj), MUIM_Window_AddEventHandler, (ULONG)&d->ehn);
        d->added = 1;
        return TRUE;
    case MUIM_Cleanup:
        if (d->added) { DoMethod(_win(obj), MUIM_Window_RemEventHandler, (ULONG)&d->ehn); d->added = 0; }
        break;
    case MUIM_HandleEvent:
        if (pg && shown) devs_show(pg, 1);
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static Object *page(Page *p)
{
    Object *gauge = MUI_MakeObject(MUIO_Checkmark, NULL), *icons;
    pg = p;
    p->on_show = wb_show;
    p->wintitle = TR(22, "Workbench Preferences - GhostBuster Edition");
    if (!tr_done) {             /* the lists in the catalog's language, once */
        TRL(quality_lab, quality_lab_id);
        TRL(border_lab, border_lab_id);
        TRL(mem_lab, mem_lab_id);
        TRL(title_lab, title_lab_id);
        TRL(mode_lab, mode_lab_id);
        tr_done = 1;
    }
    dlist = ListObject, InputListFrame, MUIA_List_Format, "BAR,", MUIA_List_DisplayHook, (ULONG)&ddisp_hook, End;
    DoMethod(dlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&dclick_hook);
    emboss_b = bind(p, keys[K_EMBOSS].name, NULL, AD_VALUE, NULL);
    borderless_b = bind(p, keys[K_BORDERLESS].name, NULL, AD_VALUE, NULL);
    border_c = CycleObject, MUIA_Cycle_Entries, border_lab, MUIA_CycleChain, 1, End;
    DoMethod(border_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&border_hook, MUIV_TriggerValue);
    bind(p, keys[K_NOGAUGE].name, gauge, AD_CHECK, NULL);
    icons = VGroup, GroupFrameT(TR(25, "Icons")),
        Child, chk_row(p, K_NOCOLOR, 0, TR(26, "No Colour Icons")),
        Child, chk_row(p, K_NONEW, 1, TR(27, "No NewIcons")),
        Child, chk_row(p, K_MAGIC, 2, TR(43, "Set MagicWB Colours")),
        Child, ColGroup(2),
            Child, Label1(TR(36, "Quality:")), Child, cyc(p, K_QUALITY, quality_lab),
            Child, Label1(TR(37, "Border Size:")), Child, border_c,
            Child, Label1(TR(46, "Images in:")), Child, cyc(p, K_MEM, mem_lab),
            End,
        Child, VSpace(0),
        End;
    if (!disk_mcc) disk_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Rectangle, NULL, sizeof(struct DiskData),
                                                    (APTR)disk_dispatch);
    return VGroup,
        disk_mcc ? Child : TAG_IGNORE, disk_mcc ? NewObject(disk_mcc->mcc_Class, NULL, MUIA_FixHeight, 0, MUIA_VertWeight, 0, TAG_DONE) : NULL,
        Child, HGroup,
            Child, VGroup, GroupFrameT(TR(40, "Hidden Devices")), Child, listview(dlist), End,
            Child, icons,
            End,
        Child, HGroup,
            Child, VGroup, GroupFrameT(TR(47, "Appearance")),
                Child, HGroup, Child, Label1(TR(103, "TitleBar:")), Child, cyc(p, K_TITLE, title_lab), End,
                Child, HGroup, Child, Label1(TR(49, "No Volume Gauge")), Child, gauge,   /* the 3.9 editor's English text reads "Guage" (user 28.11.2026: fixed) */ Child, HSpace(0), End,
                End,
            Child, VGroup,
                Child, num_box(p, K_STACK, TR(41, "Stack Size"), TR(39, "KB")),
                Child, num_box(p, K_DELAY, TR(42, "Keyboard Selection Delay"), TR(38, "s")),
                End,
            End,
        End;
}

/* the devices from the file and the DosList, shown; the page's file gets them (the ENVARC rule: Save As) */
static void devs_show(Page *p, int keep)
{
    devs_fill(p, keep);
    list_show();
    devs_write(p, 0, 0);
}

/* the first time the page shows: the device scan Ghostbuster makes when it reads the file at its start */
static void wb_show(Page *p)
{
    if (shown) return;
    shown = 1;
    devs_show(p, 0);
}

/* the gadgets from the values (0x23b4), after every file read, Reset To Defaults, Last Saved, Restore; the
 * devices scanned again (a WBNC read empties the list and scans, 0x2858) once the page has been shown */
static void after(Page *p)
{
    u32 n = 0;
    const u8 *d = pf_find(&p->st.pf, &ch[0], &n);
    long e = atol(value_get(emboss_b));
    int i;
    if (shown) devs_show(p, 0);
    /* Borderless (any value) = No Border; else MaxX 1..3, anything else Small (0x2926) */
    nnset(border_c, MUIA_Cycle_Active, str_ieq(value_get(borderless_b), "Yes") ? 0 : e >= 1 && e <= 3 ? e : 1);
    /* the "No" boxes are 1 - the word (0x289c): checked unless the word is 1 */
    for (i = 0; i < 2; i++)
        nnset(chk[i], MUIA_Selected, d && n >= 40 ? s16v(d + (i ? 26 : 28)) != 1 : 0);
    get(chk[0], MUIA_Selected, &n);
    set(chk[1], MUIA_Disabled, n != 0);       /* No Colour Icons ghosts No NewIcons (0x21b8, 0x23b4) */
}

/* the page's file with the devices: the other chunks kept, then a WBHD per device workbench.library hides, then
 * Ghostbuster's WBGB for every device and its mode (writer 0x2d86). The WBHD rule of the ENV: file (env 1, Use
 * and Save, 0x2d8e): Never Show, and Show If Valid without a volume in it; of ENVARC: and Save As (env 0, 0x2de8):
 * Show If Valid and Never Show (bug 8: Save writes the two files with the two rules; the module too, by
 * Module.before_file). */
static int devs_write(Page *p, int env, int changed)
{
    const u8 *f = p->st.pf.data;
    u32 n = p->st.pf.len, o, size = 12, w;
    u8 *nb;
    int i;
    if (!f) return 1;
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4);
        if (memcmp(f + o, "WBGB", 4) && memcmp(f + o, "WBHD", 4)) size += 8 + len + (len & 1);
        o += 8 + len + (len & 1);
    }
    for (i = 0; i < ndev; i++) {
        u32 l = strlen(devs[i].dev) + 1;
        size += 8 + 4 + l + ((4 + l) & 1);
        size += 8 + l + (l & 1);
    }
    if (!(nb = malloc(size))) return 0;
    memcpy(nb, "FORM", 4);
    memcpy(nb + 8, "PREF", 4);
    w = 12;
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4), all = 8 + len + (len & 1);
        if (memcmp(f + o, "WBGB", 4) && memcmp(f + o, "WBHD", 4)) { memcpy(nb + w, f + o, all); w += all; }
        o += all;
    }
    for (i = 0; i < ndev; i++) {
        u32 l = strlen(devs[i].dev) + 1;
        if (devs[i].mode == 0 || (env && devs[i].mode == 1 && devs[i].vol)) continue;
        memcpy(nb + w, "WBHD", 4);
        nb[w + 4] = 0; nb[w + 5] = 0; nb[w + 6] = (u8)(l >> 8); nb[w + 7] = (u8)l;
        memcpy(nb + w + 8, devs[i].dev, l);
        w += 8 + l;
        if (l & 1) nb[w++] = 0;
    }
    for (i = 0; i < ndev; i++) {
        u32 l = strlen(devs[i].dev) + 1 + 4;
        memcpy(nb + w, "WBGB", 4);
        nb[w + 4] = 0; nb[w + 5] = 0; nb[w + 6] = (u8)(l >> 8); nb[w + 7] = (u8)l;
        nb[w + 8] = nb[w + 9] = nb[w + 10] = 0; nb[w + 11] = (u8)devs[i].mode;
        memcpy(nb + w + 12, devs[i].dev, l - 4);
        w += 8 + l;
        if (l & 1) nb[w++] = 0;
    }
    nb[4] = (u8)((w - 8) >> 24); nb[5] = (u8)((w - 8) >> 16); nb[6] = (u8)((w - 8) >> 8); nb[7] = (u8)(w - 8);
    if (!pf_take(&p->st.pf, nb, w)) return 0;
    if (changed) p->st.changed = 1;
    return 1;
}

/* Use and Save, before each file (0x2254: flag 1 for ENV:, 0 for ENVARC:): that file's WBHD rule (the WBNC is kept
 * as Ghostbuster writes it by wb_after_load and the key hooks) */
static int wb_file(struct ModState *st, int arc)
{
    return shown && pg && st == &pg->st ? devs_write(pg, !arc, 0) : 1;
}

static void wb_exit(void)
{
    pg = NULL;
    shown = 0;
    if (disk_mcc) { MUI_DeleteCustomClass(disk_mcc); disk_mcc = NULL; }
}

#endif

static const Module mod = {
    .name = "Workbench_OS39", .title = "Workbench", .version = "0.10", .kind = MK_IFF,
    /* Save: ENV (0x2256) then ENVARC (0x2266), both written whatever the first gave; Restore reads ENV again
     * (0x2036); no protection bits; PRHD never read, only its place (0x281c); a WBNC read empties the device
     * list (0x2858) */
    .mflags = MF_ENVFIRST | MF_NOSTOP | MF_NOPROTECT | MF_RESTORE_ENV | MF_ICON_PREF | MF_PRHD_ANY | MF_KEEP_RESET
              | MF_AFTERLOAD | MF_EXT, .xflags = XF_PRHD_FIRST | XF_PRHD_SHORT, .after_load = wb_after_load,
    .keep_ids = wb_keep, .catalog = "sys/gbprefs.catalog", .cat_load = 23, .cat_save = 24, .txt_load = "Load Workbench Preferences", .txt_save = "Save Workbench Preferences", .file = "workbench.prefs",
    .editor = "SYS:Prefs/Workbench",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page), .wintitle = "Workbench Preferences - GhostBuster Edition", .after = AFTER(after), .exit = EXIT(wb_exit),
#ifndef AP_NO_GUI
    .before_file = wb_file,              /* ENV: and ENVARC: with their own WBHD rule (bug 8) */
#endif
};

AP_INFO_OS("Renaud Schweingruber",
        "Workbench Preferences clone Ghostbuster V2.1 (Matthew Allatt)",
        "Workbench settings (workbench.prefs): icons, title bar, borders, image quality and which devices are shown.",
           "AmigaOS 3.9")
AP_MODULE(mod, Workbench_OS39, "0.10 (27.12.2026)")
