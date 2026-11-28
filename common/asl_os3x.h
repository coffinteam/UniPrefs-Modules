/* asl_os3x.h - the Asl editor of AmigaOS 3.1.4 (Prefs/Asl 45.4, 29.4.2018) and of AmigaOS 3.2.3 (Prefs/Asl 47.7,
 * 22.3.2025), shared by ASL_OS314 and ASL_OS323. The two editors have the same file code, defaults, value ranges,
 * gadget actions and ghosting (checked in each binary): docs/asl-os314-spec-2026-11-24.md and
 * docs/asl-os323-spec-2026-11-24.md. The offsets "0x..." in the comments below are those of 45.4 (code hunk 0);
 * the 47.7 equivalents (its single code hunk): defaults 0x1378, "ASL " reader 0x15c6, writer 0x1610, window
 * gadgets 0x1966, gadget actions 0x1eaa and 0x1c70, Position 0x1ef6, Size 0x1f56, Override 0x1fc2.
 *
 * Include it after kit.h. It gives the chunk (a4_ch), the keys (a4_keys), the defaults (a4_init) and the page
 * (a4_page, a4_after, a4_exit); each module has its own descriptor. */
#ifndef ASL_OS3X_H
#define ASL_OS3X_H


/* ---- ASL.prefs (FORM PREF: PRHD 6 + "ASL " 26, the writer 0x2694 + 0x1066) ---------------------------------
 * struct AslPrefs: Reserved[4] 0-15, SortBy 16, SortDrawers 17, SortOrder 18, SizePosition 19 (position bits
 * 0-3, size bit 4, override bit 6), RelativeLeft 20 (word), RelativeTop 22 (word), RelativeWidth 24,
 * RelativeHeight 25. The editor reads the chunk with ReadChunkBytes(26) straight into its settings (0x103c). */
static const char *const a4_sortby_names[] = { "Name", "Date", "Size", NULL };
static const char *const a4_sortdrw_names[] = { "First", "Mix", "Last", NULL };
static const char *const a4_sortord_names[] = { "Ascending", "Descending", NULL };
static const char *const a4_pos_names[] = { "Default", "CenterWindow", "CenterScreen", "WindowRelative",
                                            "ScreenRelative", "UnderMouse", NULL };
static const char *const a4_size_names[] = { "Default", "Relative", NULL };

static const PChunkSel a4_ch[] = { { PF_ID('A','S','L',' '), 26, 0, 0, 0 } };

/* the Position cycle sets byte 19 = code | (old & 0x70) (0x1b7e, 0x1bd4): bit 7 is lost; the Size cycle sets
 * byte 19 = code << 4 | (old & 0x4F) (0x1be2, 0x1c4a): bits 5 and 7 are lost. The key engine changes only the
 * masked bits; these hooks (run only when the value really changed, as a cycle GADGETUP) drop the others. */
static int a4_bits(ModState *st, u8 keep)
{
    u8 *d = pf_find(&st->pf, &a4_ch[0], NULL);
    if (d) d[19] &= keep;
    return 0;
}
static int a4_pos_hook(ModState *st, const Key *k, char *err, int errlen)
{
    (void)k; (void)err; (void)errlen;
    return a4_bits(st, 0x7F);
}
static int a4_size_hook(ModState *st, const Key *k, char *err, int errlen)
{
    (void)k; (void)err; (void)errlen;
    return a4_bits(st, 0x5F);
}

/* key names as ASL_OS39's (the same file layout, the same CLI) */
static const Key a4_keys[] = {
    { .name = "SortBy", .label = "Sort by", .type = KT_ENUM, .off = 16, .size = 1, .names = a4_sortby_names,
      .min = NOR },
    { .name = "Drawers", .label = "Sort drawers", .type = KT_ENUM, .off = 17, .size = 1, .names = a4_sortdrw_names,
      .min = NOR },
    { .name = "Order", .label = "Sort order", .type = KT_ENUM, .off = 18, .size = 1, .names = a4_sortord_names,
      .min = NOR },
    { .name = "Position", .label = "Position", .type = KT_ENUM, .off = 19, .size = 1, .mask = 0x0F,
      .names = a4_pos_names, .min = NOR, .hook = a4_pos_hook },
    { .name = "Size", .label = "Size", .type = KT_ENUM, .off = 19, .size = 1, .mask = 0x10, .names = a4_size_names,
      .min = NOR, .hook = a4_size_hook },
    { .name = "Override", .label = "Override application", .type = KT_BOOL, .off = 19, .size = 1, .mask = 0x40,
      .min = NOR, .help = "Position and size apply even when a program asks for others" },
    /* the integer gadgets: left/top 0..2048 (0x191c-0x192c, 0x196a-0x197a), width/height 25..100 (slider
     * GTSL_Min/Max 0x1702-0x170c, integer clamp 0x19f0-0x1a08, 0x1a96-0x1aae); the editor shows the left and top
     * words signed (ext.l, 0x160c) */
    { .name = "Left", .label = "Left edge", .type = KT_INT, .off = 20, .size = 2, .flags = KF_SIGNED, .min = 0,
      .max = 2048 },
    { .name = "Top", .label = "Top edge", .type = KT_INT, .off = 22, .size = 2, .flags = KF_SIGNED, .min = 0,
      .max = 2048 },
    { .name = "Width", .label = "Width (%)", .type = KT_INT, .off = 24, .size = 1, .min = 25, .max = 100 },
    { .name = "Height", .label = "Height (%)", .type = KT_INT, .off = 25, .size = 1, .min = 25, .max = 100 },
};

/* the editor's defaults (InitEdData 0xfb8): width 40 %, height 80 %, all the rest 0 (its state is AllocVec
 * MEMF_CLEAR, 0x8c; byte 18 is not cleared there but is 0 from that allocation) */
static void a4_init(PFile *pf)
{
    u8 *d = pf_need(pf, &a4_ch[0], NULL);
    if (!d) return;
    memset(d, 0, 26);
    d[24] = 40;
    d[25] = 80;
}

#ifndef AP_NO_GUI

#define CATALOG "Sys/prefs.catalog"            /* the editor's (0x684), by its numbers (built-in table 0x1cd4) */
static int a4_tr_done;
/* the cycle labels (0x10f4-0x11f4), in the order of the values */
static const char *a4_pos_lab[] = { "Default", "Center in window", "Center on screen", "Top left of window",
                                    "Top left of screen", "Mouse pointer", NULL };
static const LONG a4_pos_id[] = { 51005, 51006, 51007, 51008, 51009, 51010, 0 };
static const char *a4_size_lab[] = { "Default", "Relative", NULL };
static const LONG a4_size_id[] = { 51014, 51015, 0 };
static const char *a4_sortby_lab[] = { "Name", "Date", "Size", NULL };
static const LONG a4_sortby_id[] = { 51023, 51024, 51025, 0 };
static const char *a4_sortdrw_lab[] = { "First", "Mix", "Last", NULL };
static const LONG a4_sortdrw_id[] = { 51027, 51028, 51029, 0 };
static const char *a4_sortord_lab[] = { "Ascend", "Descend", NULL };
static const LONG a4_sortord_id[] = { 51031, 51032, 0 };

/* 0 left, 1 top, 2 width, 3 height: the integer gadgets; the sliders of width and height */
static Object *a4_num[4], *a4_sl[2], *a4_pct[2], *a4_pos, *a4_size;
static const LONG a4_min[4] = { 0, 0, 25, 25 }, a4_max[4] = { 2048, 2048, 100, 100 };

static LONG a4_get(Object *s)
{
    LONG v = 0;
    get(s, MUIA_String_Integer, &v);
    return v;
}

/* Return in an integer gadget (0x18e4): the value clamped to its range with a DisplayBeep when it had to be
 * (0x1b12), the slider set to it, and the gadget activated again (ActivateGadget 0x1b0e, while not ghosted) */
HOOK(a4_num_func)
{
    int i = (int)args[0];
    LONG v = a4_get(a4_num[i]), w = v < a4_min[i] ? a4_min[i] : v > a4_max[i] ? a4_max[i] : v;
    (void)h; (void)o;
    if (w != v) {
        char b[12];
        snprintf(b, sizeof(b), "%ld", (long)w);
        nnset(a4_num[i], MUIA_String_Contents, (ULONG)b);
        DisplayBeep(NULL);
    }
    if (i >= 2) set(a4_sl[i - 2], MUIA_Numeric_Value, w);
    if (win) set(win, MUIA_Window_ActiveObject, (ULONG)a4_num[i]);
    return 0;
}
HOOKDEF(a4_num_hook, a4_num_func);

static Object *a4_numfield(Page *p, const char *key, int i, int chars)
{
    Object *s = int_string(chars + 1);   /* GTIN_MaxChars: 4 for left/top, 3 for the percentages */
    a4_num[i] = s;
    set(s, MUIA_CycleChain, 1);
    bind(p, key, s, AD_STRING, NULL);
    DoMethod(s, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&a4_num_hook, i);
    return s;
}

/* width/height: a slider 25..100 without level display (GTSL_MaxLevelLen 0), the integer gadget and "%" right of
 * it (catalog 51016, PLACETEXT_RIGHT, data 0x342/0x372) */
static Object *a4_pct_row(Page *p, const char *key, int i)
{
    Object *s = slider(25, 100, 1), *n = a4_numfield(p, key, 2 + i, 3),
           *l = Label1(TR(51016, "%"));
    a4_sl[i] = s;
    a4_pct[i] = l;
    set(s, MUIA_CycleChain, 1);
    DoMethod(s, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (ULONG)n, 3, MUIM_NoNotifySet, MUIA_String_Integer,
             MUIV_TriggerValue);
    set(n, MUIA_HorizWeight, 0);
    return HGroup, Child, s, Child, n, Child, l, End;
}

/* the ghosting (0x15b4-0x15da at window build, 0x1b84-0x1bcc, 0x1bea-0x1c42 on a change): left and top only for a
 * position "top left of window/screen" (3, 4), the width and height gadgets only for a relative size */
static void a4_ghost(LONG pos, LONG size)
{
    int i, offp = !(pos == 3 || pos == 4), offs = size != 1;
    set(a4_num[0], MUIA_Disabled, offp);
    set(a4_num[1], MUIA_Disabled, offp);
    for (i = 0; i < 2; i++) {
        set(a4_sl[i], MUIA_Disabled, offs);
        set(a4_num[2 + i], MUIA_Disabled, offs);
        set(a4_pct[i], MUIA_Disabled, offs);
    }
}

HOOK(a4_cyc_func)
{
    LONG pos = 0, size = 0;
    (void)h; (void)o; (void)args;
    get(a4_pos, MUIA_Cycle_Active, &pos);
    get(a4_size, MUIA_Cycle_Active, &size);
    a4_ghost(pos, size);
    return 0;
}
HOOKDEF(a4_cyc_hook, a4_cyc_func);

static void a4_after(Page *p)
{
    (void)p;
    a4_cyc_func(&a4_cyc_hook, NULL, NULL);
}

static Object *a4_labcycle(Page *p, const char *key, const char **lab)
{
    Object *c = cycle(p, key, lab);
    set(c, MUIA_CycleChain, 1);
    return c;
}

/* the window of 0x10c0 (632 x 180, topaz 8): the "General" box on the left (Position, Left edge, Top edge, Size,
 * Width, Height, Override application), the "File Requester" box on the right (Sort by, Sort drawers, Sort
 * order), both titled at their top edge (0x1350); the buttons at y 163 are UniPrefs' own */
static Object *a4_page(Page *p)
{
    Object *ov;
    p->wintitle = TR(51000, "ASL Preferences");
    if (!a4_tr_done) {
        TRL(a4_pos_lab, a4_pos_id);
        TRL(a4_size_lab, a4_size_id);
        TRL(a4_sortby_lab, a4_sortby_id);
        TRL(a4_sortdrw_lab, a4_sortdrw_id);
        TRL(a4_sortord_lab, a4_sortord_id);
        a4_tr_done = 1;
    }
    a4_pos = a4_labcycle(p, "Position", a4_pos_lab);
    a4_size = a4_labcycle(p, "Size", a4_size_lab);
    DoMethod(a4_pos, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&a4_cyc_hook);
    DoMethod(a4_size, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&a4_cyc_hook);
    ov = check_row(p, "Override", TR(51019, "Override application"));
    return HGroup,
        Child, VGroup, GroupFrameT(TR(51021, "General")),
            Child, ColGroup(2),
                Child, Label1(TR(51004, "Position:")), Child, a4_pos,
                Child, Label2(TR(51011, "Left edge:")), Child, HGroup, Child, HSpace(0),
                    Child, a4_numfield(p, "Left", 0, 4), End,
                Child, Label2(TR(51012, "Top edge:")), Child, HGroup, Child, HSpace(0),
                    Child, a4_numfield(p, "Top", 1, 4), End,
                Child, Label1(TR(51013, "Size:")), Child, a4_size,
                Child, Label1(TR(51017, "Width:")), Child, a4_pct_row(p, "Width", 0),
                Child, Label1(TR(51018, "Height:")), Child, a4_pct_row(p, "Height", 1),
                Child, HSpace(0), Child, ov,
                End,
            Child, VSpace(0),
            End,
        Child, VGroup, GroupFrameT(TR(51020, "File Requester")),
            Child, ColGroup(2),
                Child, Label1(TR(51022, "Sort by:")), Child, a4_labcycle(p, "SortBy", a4_sortby_lab),
                Child, Label1(TR(51026, "Sort drawers:")), Child, a4_labcycle(p, "Drawers", a4_sortdrw_lab),
                Child, Label1(TR(51030, "Sort order:")), Child, a4_labcycle(p, "Order", a4_sortord_lab),
                End,
            Child, VSpace(0),
            End,
        End;
}

static void a4_exit(void)
{
    int i;
    for (i = 0; i < 4; i++) a4_num[i] = NULL;
    a4_sl[0] = a4_sl[1] = a4_pct[0] = a4_pct[1] = a4_pos = a4_size = NULL;
}

#endif

#endif /* ASL_OS3X_H */
