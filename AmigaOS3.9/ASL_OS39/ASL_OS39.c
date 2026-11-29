/* ASL - asl.prefs: file requester position, size and sorting, as AmigaOS 3.9 AslPrefs 45.9 (26.04.01) edits it.
 * Offsets "0x..." are in its code hunk (hunk 0), "data 0x..." in its data hunk (hunk 1);
 * docs/asl-os39-spec-2026-11-24.md has the whole analysis. */
#include "kit.h"

/* ---- ASL (asl.prefs, "ASL ") -------------------------------------------- */

static const char *const sortby_names[] = { "Name", "Date", "Size", NULL };
static const char *const sortdrw_names[] = { "First", "Mix", "Last", NULL };
static const char *const sortord_names[] = { "Ascending", "Descending", NULL };
static const char *const aslpos_names[] = { "Default", "CenterWindow", "CenterScreen", "WindowRelative",
                                            "ScreenRelative", "UnderMouse", NULL };
static const char *const aslsize_names[] = { "Default", "Relative", NULL };

static const PChunkSel asl_ch[] = { { PF_ID('A','S','L',' '), 26, 0, 0, 0 } };
static const Key asl_keys[] = {
    { .name = "SortBy", .label = "Sort files by", .type = KT_ENUM, .off = 16, .size = 1, .names = sortby_names, .min = NOR },
    { .name = "Drawers", .label = "Drawers", .type = KT_ENUM, .off = 17, .size = 1, .names = sortdrw_names, .min = NOR },
    { .name = "Order", .label = "Order", .type = KT_ENUM, .off = 18, .size = 1, .names = sortord_names, .min = NOR },
    { .name = "Position", .label = "Window position", .type = KT_ENUM, .off = 19, .size = 1, .mask = 0x0F,
      .names = aslpos_names, .min = NOR },
    { .name = "Size", .label = "Window size", .type = KT_ENUM, .off = 19, .size = 1, .mask = 0x10,
      .names = aslsize_names, .min = NOR },
    { .name = "Override", .label = "Override programs", .type = KT_BOOL, .off = 19, .size = 1, .mask = 0x40, .min = NOR,
      .help = "Position and size apply even when a program asks for others" },
    /* the ranges of AslPrefs 45.9's gadgets (integer 0..2048 0x1428-0x1430 and 0x13d0-0x13d8, slider and
     * integer 25..100 0x1168-0x1172, 0x11d2-0x11dc); the words are shown signed (movea.w, 0x1fac, 0x1fe2) */
    { .name = "Left", .label = "Left offset", .type = KT_INT, .off = 20, .size = 2, .flags = KF_SIGNED, .min = 0,
      .max = 2048 },
    { .name = "Top", .label = "Top offset", .type = KT_INT, .off = 22, .size = 2, .flags = KF_SIGNED, .min = 0,
      .max = 2048 },
    { .name = "Width", .label = "Width (%)", .type = KT_INT, .off = 24, .size = 1, .min = 25, .max = 100 },
    { .name = "Height", .label = "Height (%)", .type = KT_INT, .off = 25, .size = 1, .min = 25, .max = 100 },
};

/* AslPrefs 45.9's defaults (data 0x0-0x19, Reset To Defaults 0x1e38): all zero but width 40 %, height 80 % */
static void asl_init(PFile *pf)
{
    u8 *d = pf_need(pf, &asl_ch[0], NULL);
    if (!d) return;
    d[24] = 40; d[25] = 80;             /* relative width, height */
}

#ifndef AP_NO_GUI

/* ---- ASL ---------------------------------------------------------------- */

#define CATALOG "Sys/prefs.catalog"            /* AslPrefs 45.9's, by its numbers */
static int tr_done;
/* the texts of AslPrefs 45.9, in its order (position values 0-5) */
static const char *pos_lab[] = { "Default", "Center in window", "Center on screen", "Top left of window",
                                 "Top left of screen", "Mouse pointer", NULL };
static const LONG pos_lab_id[] = { 25006, 25007, 25008, 25010, 25011, 25009, 0 };
static const char *size_lab[] = { "Default", "Relative", NULL };
static const LONG size_lab_id[] = { 25013, 25012, 0 };
static const char *sortby_lab[] = { "Name", "Date", "Size", NULL };
static const LONG sortby_lab_id[] = { 25016, 25017, 25018, 0 };
static const char *sortdrw_lab[] = { "First", "Mix", "Last", NULL };
static const LONG sortdrw_lab_id[] = { 25020, 25021, 25022, 0 };
static const char *sortord_lab[] = { "Ascend", "Descend", NULL };
static const LONG sortord_lab_id[] = { 25024, 25025, 0 };

/* the size rows count only for a relative size: slider, field and "%" ghosted otherwise */
static Object *pct_n[2], *pct_s[2], *pct_l[2];

/* a number field as AslPrefs' integer gadgets: digits only */
static Object *num_field(int len)
{
    return StringObject, StringFrame, MUIA_String_Accept, "0123456789", MUIA_String_MaxLen, len,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_CycleChain, 1, End;
}

/* slider 25..100, integer field without arrows, "%": each follows the other */
static Object *pct_row(Page *p, const char *key, int i)
{
    Object *s = slider(25, 100, 1), *n = num_field(4), *l = Label1("%");
    pct_n[i] = n;
    pct_s[i] = s;
    pct_l[i] = l;
    set(s, MUIA_HorizWeight, 80);
    bind(p, key, s, AD_SLIDER, NULL);
    DoMethod(s, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (ULONG)n, 3, MUIM_NoNotifySet, MUIA_String_Integer, MUIV_TriggerValue);
    DoMethod(n, MUIM_Notify, MUIA_String_Integer, MUIV_EveryTime, (ULONG)s, 3, MUIM_Set, MUIA_Numeric_Value, MUIV_TriggerValue);
    set(n, MUIA_HorizWeight, 100);
    return HGroup, Child, s, Child, n, Child, l, End;
}

/* LeftEdge and TopEdge count only for a relative position: ghosted otherwise */
static Object *asl_left, *asl_top, *asl_pos;
HOOK(pos_func)
{
    LONG v = (LONG)args[0], rel = v == 3 || v == 4;
    (void)h; (void)o;
    set(asl_left, MUIA_Disabled, !rel);
    set(asl_top, MUIA_Disabled, !rel);
    return 0;
}
HOOKDEF(pos_hook, pos_func);

static Object *asl_size, *sortby_c, *sortdrw_c, *sortord_c;
HOOK(size_func)
{
    LONG rel = (LONG)args[0] == 1;
    (void)h; (void)o;
    int i;
    for (i = 0; i < 2; i++) {
        set(pct_n[i], MUIA_Disabled, !rel);
        set(pct_s[i], MUIA_Disabled, !rel);
        set(pct_l[i], MUIA_Disabled, !rel);
    }
    return 0;
}
HOOKDEF(size_hook, size_func);

/* every write from the window (Save, Use, Save As: 0x1baa, 0x1dc8) first collects the gadgets (0x214e):
 * byte 19 = (Size ? 0x10 : 0) | Position | (Override ? 0x40 : 0), so bits 5 and 7 are lost; the gadgets cannot
 * show them, so they are dropped as soon as the page shows (the CLI writes the bytes as read) */
static void asl_after(Page *p)
{
    static const PChunkSel c = { PF_ID('A','S','L',' '), 26, 0, 0, 0 };
    u8 *d = pf_find(&p->st.pf, &c, NULL);
    LONG v = 0;
    ULONG a[1];
    if (d) d[19] &= 0x5F;
    get(asl_pos, MUIA_Cycle_Active, &v);
    a[0] = (ULONG)v;
    pos_func(&pos_hook, NULL, a);
    v = 0;
    get(asl_size, MUIA_Cycle_Active, &v);
    a[0] = (ULONG)v;
    size_func(&size_hook, NULL, a);
}

static Object *page_asl(Page *p)
{
    Object *left = num_field(5), *top = num_field(5);
    p->wintitle = TR(25000, "ASL preferences");
    if (!tr_done) {             /* the lists in the catalog's language, once */
        TRL(pos_lab, pos_lab_id);
        TRL(size_lab, size_lab_id);
        TRL(sortby_lab, sortby_lab_id);
        TRL(sortdrw_lab, sortdrw_lab_id);
        TRL(sortord_lab, sortord_lab_id);
        tr_done = 1;
    }
    asl_left = left;
    asl_top = top;
    bind(p, "Left", left, AD_STRING, NULL);
    bind(p, "Top", top, AD_STRING, NULL);
    asl_pos = cycle(p, "Position", pos_lab);
    DoMethod(asl_pos, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&pos_hook, MUIV_TriggerValue);
    asl_size = cycle(p, "Size", size_lab);
    DoMethod(asl_size, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&size_hook, MUIV_TriggerValue);
    {   /* the underlined letters activate their gadgets, as ReAction's labels do */
        static const struct { LONG id; const char *def; } k[6] = {
            { 25005, "_Position" }, { 25004, "_LeftEdge" }, { 25003, "T_opEdge" },
            { 25015, "Sort _by" }, { 25019, "Sort dr_awers" }, { 25023, "Sort o_rder" } };
        Object *o[6];
        int i;
        o[0] = asl_pos; o[1] = left; o[2] = top;
        o[3] = sortby_c = cycle(p, "SortBy", sortby_lab);
        o[4] = sortdrw_c = cycle(p, "Drawers", sortdrw_lab);
        o[5] = sortord_c = cycle(p, "Order", sortord_lab);
        for (i = 0; i < 6; i++) {
            const char *t = strchr(TR(k[i].id, k[i].def), '_');
            if (t && t[1]) set(o[i], MUIA_ControlChar, ToLower((UBYTE)t[1]));
        }
    }
    return VGroup,
        Child, ColGroup(2),
            Child, Label1(TR(25005, "_Position")), Child, asl_pos,
            Child, Label2(TR(25004, "_LeftEdge")), Child, stepper(left),
            Child, Label2(TR(25003, "T_opEdge")), Child, stepper(top),
            Child, Label1(TR(25014, "Size")), Child, asl_size,
            Child, Label1(TR(25001, "Width")), Child, pct_row(p, "Width", 0),
            Child, Label1(TR(25002, "Height")), Child, pct_row(p, "Height", 1),
            Child, HSpace(0), Child, check_row(p, "Override", TR(25029, "Override")),
            End,
        Child, VGroup, GroupFrameT(TR(25026, "Filerequester")),
            Child, ColGroup(2),
                Child, Label1(TR(25015, "Sort _by")), Child, sortby_c,
                Child, Label1(TR(25019, "Sort dr_awers")), Child, sortdrw_c,
                Child, Label1(TR(25023, "Sort o_rder")), Child, sortord_c,
                End,
            End,
        Child, VSpace(0),
        End;
}

#endif

/* the file handling (docs/asl-os39-spec-2026-11-24.md section 5): Save = ENVARC then ENV, the second even after
 * a failure (0x1baa); no SetProtection anywhere (writer 0x24be); Restore reads ENV again (0x1e16); Create
 * Icons: GetIconTagList default "PREF", PutIconTagList NotifyWorkbench, default tool "Asl" (0x2604-0x2674);
 * the reader (0x2350) stops only on "ASL ": any PRHD or none (MF_PRHD_ANY); a short chunk ends in an error
 * (ReadChunkBytes(26) short, then end of file = error 212, 0x241a-0x2450: MF_SIZE_ERROR) */
static const Module mod = {
    .name = "ASL_OS39", .title = "ASL", .version = "0.7", .kind = MK_IFF,
    .mflags = MF_NOSTOP | MF_NOPROTECT | MF_RESTORE_ENV | MF_ICON_PREF | MF_PRHD_ANY | MF_EXT, .xflags = XF_NEED_CHUNK | XF_CHUNK_FIRST | XF_PRHD_SHORT, .icon_tool = "Asl", .cat_load = 25027, .cat_save = 25028, .txt_load = "Load ASL preferences", .txt_save = "Save ASL preferences", .file = "asl.prefs",
    .editor = "SYS:Prefs/ASL",
    .chunks = asl_ch, .nchunks = SIZEOF(asl_ch),
    .keys = asl_keys, .nkeys = SIZEOF(asl_keys),
    .init = asl_init,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page_asl), .after = AFTER(asl_after), .wintitle = "ASL preferences",
};

AP_INFO_OS("Renaud Schweingruber",
        "AmigaOS 3.9 AslPrefs 45.9",
        "ASL file requester settings (asl.prefs): its position, size and how the files are sorted.",
           "AmigaOS 3.9")
AP_MODULE(mod, ASL_OS39, "0.7 (25.11.2026)")
