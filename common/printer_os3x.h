/* printer_os3x.h - printer.prefs as AmigaOS 3.0 Prefs/Printer 39.1 and AmigaOS 3.1 Prefs/Printer 40.1 edit it.
 * Two binaries with the same file handling, defaults, window and gadgets; they differ only in how they lock the
 * PRINTERS: directories (P3_OS 30: a DoPkt LOCATE_OBJECT, 31: DupLock) and in GTLV_MakeVisible (3.1 only).
 * Included by Printer_OS30.c and Printer_OS31.c, which define P3_OS and add their descriptor.
 * P3_OS 314 (Printer_OS314.c): AmigaOS 3.1.4 Prefs/Printer 45.3 (11.9.2018), the same file handling, defaults,
 * limits and commands as 40.1 (checked in 45.3's code, docs/printer-os314-spec-2026-11-24.md), the file named
 * "Printer.prefs", a framed window and two more catalog texts (8031, 8032).
 * P3_OS 323 (Printer_OS323.c): AmigaOS 3.2.3 Prefs/Printer 47.14 (22.3.2025), the same file, defaults, reader,
 * writer and limits as 45.3 (checked in 47.14's code, docs/printer-os323-spec-2026-11-24.md), a font-scaled
 * window, and the Printer Port frame with a third port entry "Custom": an output device of DEVS: (PUNT
 * pu_DeviceName) or netprint (Port 2), and the Device Unit gadget always shown. Its offsets are in 47.14's code
 * hunk and marked "47.14 0x...".
 * Offsets "0x..." are in the code hunk (hunk 0) of 40.1, "data 0x..." in its data hunk (hunk 1); 39.1 has the
 * same code at the same offsets up to 0x1152 and +-4 bytes after it. docs/printer-os31-os30-spec-2026-11-24.md
 * has the whole analysis. */

/* ---- printer.prefs (FORM PREF: PRHD 6 + PTXT 64 + PUNT 56, the writer 0x2662 + 0x14be) ---------------- */

/* the editor writes PTXT then PUNT and reads only PRHD, PTXT and PUNT (stop chunks, data 0x1dc) */
enum { P3_PTXT, P3_PUNT };
static const PChunkSel p3_ch[] = {
    [P3_PTXT] = { PF_ID('P','T','X','T'), 64, 0, 0, 0 },
    [P3_PUNT] = { PF_ID('P','U','N','T'), 56, 0, 0, 0 },
};

/* the cycle gadgets store their index (0x1c3c): Port byte 46, the others words; Paper Format index 5 is
 * PS_EURO_A4 (9) (0x1ca8, 0x181e). Key names as Printer_OS39's (the same file, the same CLI) */
#if P3_OS == 323
/* 47.14: Port 2 = netprint.device, set when "netprint" is entered as the device (47.14 0x2336) */
static const char *const p3_port_names[] = { "Parallel", "Serial", "Netprint", NULL };
#else
static const char *const p3_port_names[] = { "Parallel", "Serial", NULL };
#endif
static const char *const p3_ptype_names[] = { "Continuous", "Single", NULL };
static const char *const p3_psize_names[] = { "USLetter", "USLegal", "NarrowTractor", "WideTractor", "Custom", "A4",
                                              NULL };
static const s32 p3_psize_vals[] = { 0, 1, 2, 3, 4, 9 };
static const char *const p3_pitch_names[] = { "Pica", "Elite", "Fine", NULL };
static const char *const p3_spacing_names[] = { "6LPI", "8LPI", NULL };
static const char *const p3_quality_names[] = { "Draft", "Letter", NULL };

#define P3T(o) .chunk = P3_PTXT, .off = (o)
static const Key p3_keys[] = {
    /* the listview copies the file name of the entry clicked (0x1c7a) */
    { .name = "Driver", .label = "Printer Type", .type = KT_STR, P3T(16), .size = 30, .min = NOR,
      .help = "Driver file in PRINTERS:" },
    { .name = "Port", .label = "Printer Port", .type = KT_ENUM, P3T(46), .size = 1, .names = p3_port_names,
      .min = NOR },
    { .name = "PaperType", .label = "Paper Type", .type = KT_ENUM, P3T(48), .size = 2, .names = p3_ptype_names,
      .min = NOR },
    { .name = "PaperFormat", .label = "Paper Format", .type = KT_ENUM, P3T(50), .size = 2,
      .names = p3_psize_names, .values = p3_psize_vals, .min = NOR },
    /* the integer gadgets (GTIN_MaxChars 3, 0x18d2): length below 1 -> 1 (0x1afe), left margin 0 .. right
     * margin (0x1b32, 0x1b44), right margin left margin .. (0x1b7c); 999 = three digits */
    { .name = "PaperLength", .label = "Paper Length (lines)", .type = KT_INT, P3T(52), .size = 2, .min = 1,
      .max = 999 },
    { .name = "Pitch", .label = "Print Pitch", .type = KT_ENUM, P3T(54), .size = 2, .names = p3_pitch_names,
      .min = NOR },
    { .name = "Spacing", .label = "Print Spacing", .type = KT_ENUM, P3T(56), .size = 2, .names = p3_spacing_names,
      .min = NOR },
    { .name = "LeftMargin", .label = "Left Margin (characters)", .type = KT_INT, P3T(58), .size = 2, .min = 0,
      .max = 999, .help = "At most the right margin" },
    { .name = "RightMargin", .label = "Right Margin (characters)", .type = KT_INT, P3T(60), .size = 2, .min = 0,
      .max = 999, .help = "At least the left margin" },
    { .name = "Quality", .label = "Print Quality", .type = KT_ENUM, P3T(62), .size = 2, .names = p3_quality_names,
      .min = NOR },
#if P3_OS == 323
    /* 47.14: the "Device Unit:" gadget is always there (table 47.14 0x1612), 0..255 with a beep (47.14 0x2652);
     * the device's name without ".device" (pu_DeviceName, 47.14 0x2508), "" = parallel.device or serial.device
     * by Port; the page checks a name as the editor does (spec section 5), the CLI writes it as given */
    { .name = "PortUnit", .label = "Device Unit", .type = KT_INT, .chunk = P3_PUNT, .off = 16, .size = 4, .min = 0,
      .max = 255, .help = "Unit of the output device" },
    { .name = "PortDevice", .label = "Output device", .type = KT_STR, .chunk = P3_PUNT, .off = 24, .size = 32,
      .min = NOR, .help = "Custom output device of DEVS:, without .device (empty: by Printer Port)" },
#else
    /* the "Device Unit:" integer gadget (pu_UnitNum, 0..255 with a beep, 0x1ba2), shown only with the UNIT
     * switch or tool type (0x10f8, 0x1a7e): here a CLI/ARexx key, not on the page */
    { .name = "PortUnit", .label = "Device Unit", .type = KT_INT, .chunk = P3_PUNT, .off = 16, .size = 4, .min = 0,
      .max = 255, .help = "The editor's hidden Device Unit gadget (UNIT switch)" },
#endif
};

/* the editor's defaults (0x138a): driver "generic", parallel, continuous, Narrow Tractor, 66 lines, pica, 6 lpi,
 * margins 5 and 75, draft; Reserved, the pad byte and the whole PUNT 0 (state AllocVec MEMF_CLEAR, 0x8e) */
static void printer3_init(PFile *pf)
{
    u8 *t = pf_need(pf, &p3_ch[P3_PTXT], NULL), *u;
    if (t) {
        memset(t, 0, 64);
        memcpy(t + 16, "generic", 7);
        t[51] = 2;                          /* PaperSize PS_N_TRACTOR */
        t[53] = 66;                         /* PaperLength */
        t[59] = 5;                          /* LeftMargin */
        t[61] = 75;                         /* RightMargin */
    }
    if ((u = pf_need(pf, &p3_ch[P3_PUNT], NULL)) != NULL) memset(u, 0, 56);
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's (0x6fc), by its numbers (table data 0x3dc) */
#if P3_OS == 323
#define P3_LASTID 8035                         /* 47.14 (built-in table 47.14 0x297a): 8003-8035, its catalogs too */
#elif P3_OS == 314
#define P3_LASTID 8032                         /* 45.3 (built-in table 0x1e84): 8003-8032, its catalogs too */
#else
#define P3_LASTID 8030
#endif
#include <dos/exall.h>
#include <dos/dosextens.h>
#if P3_OS == 323
#include <devices/newstyle.h>
#endif

/* 8003-8030 of the AmigaOS 3.0/3.1 prefs.catalog are this editor's texts; the AmigaOS 3.9 catalog gives those
 * numbers to Printer 45.x's texts (8003 "Printer Device Unit:", 8009 "Printer Type", 8010 "Parallel"...) and
 * has 8031-8102, which no 3.0/3.1 catalog has. Such a catalog is not the editor's: the built-in English then.
 * 8000-8002 (window and requester titles) mean the same in both */
static int p3_word(const u8 *d, int o) { return (int)(short)(d[o] << 8 | d[o + 1]); }

static int p3_catok = -1;
static const char *p3_tr(LONG id, const char *s)
{
    if (id <= 8002) return TR(id, s);
    if (p3_catok < 0)                   /* 3.1.4's catalogs have 8031-8032 (its texts), none has 8043 or 8099 */
        p3_catok = (P3_LASTID > 8030 || !cat_str(CATALOG, 8031, NULL)) && !cat_str(CATALOG, 8043, NULL) &&
                   !cat_str(CATALOG, 8099, NULL);
    return p3_catok ? TR(id, s) : s;
}

/* a label without the spaces the editor puts before its colon to line the colons up (8010-8012) */
static const char *p3_label(char *buf, int len, LONG id, const char *def)
{
    char *c;
    snprintf(buf, len, "%s", p3_tr(id, def));
    if ((c = strrchr(buf, ':')) != NULL && !c[1])
        while (c > buf && c[-1] == ' ') { memmove(c - 1, c, 2); c--; }
    return buf;
}

static const char *p3_port_lab[P3_OS == 323 ? 4 : 3], *p3_ptype_lab[3], *p3_psize_lab[7], *p3_pitch_lab[4], *p3_spacing_lab[3],
                  *p3_quality_lab[3];
static Object *p3_len, *p3_lm, *p3_rm;

/* PRINTERS:, every directory of the assign (0x1152): ExAll ED_TYPE, files not matching ~(#?.info), sorted with
 * Stricmp (a new name goes before the first entry not below it), duplicates kept */
static LONG p3_cmp_func(register struct Hook *h __asm("a0"), register char *b __asm("a2"),
                        register char *a __asm("a1"))
{
    (void)h;
    return Stricmp((STRPTR)a, (STRPTR)b);
}
static struct Hook p3_cmp_hook = { { NULL, NULL }, (APTR)p3_cmp_func, NULL, NULL };

static void p3_drivers(Object *lst)
{
    struct DevProc *dp = NULL;
    struct ExAllControl *eac;
    UBYTE pat[40];
    UBYTE *buf;
    if (ParsePatternNoCase((STRPTR)"~(#?.info)", pat, sizeof(pat)) < 0) return;
    if (!(eac = (struct ExAllControl *)AllocDosObject(DOS_EXALLCONTROL, NULL))) return;
    if (!(buf = AllocVec(512, MEMF_ANY))) { FreeDosObject(DOS_EXALLCONTROL, eac); return; }
    eac->eac_MatchString = (STRPTR)pat;
    set(lst, MUIA_List_CompareHook, (ULONG)&p3_cmp_hook);
    while ((dp = GetDeviceProc((STRPTR)"PRINTERS:", dp)) != NULL) {
        BPTR l;
#if P3_OS == 30
        /* 39.1 (0x11c2): ACTION_LOCATE_OBJECT on the handler with an empty name (also a plain device) */
        static ULONG empty_bstr = 0;
        l = (BPTR)DoPkt(dp->dvp_Port, ACTION_LOCATE_OBJECT, dp->dvp_Lock, MKBADDR(&empty_bstr), SHARED_LOCK, 0, 0);
#else
        l = DupLock(dp->dvp_Lock);         /* 40.1 (0x11e6) */
#endif
        if (l) {
            int more;
            eac->eac_LastKey = 0;
            do {
                struct ExAllData *ed;
                more = ExAll(l, (struct ExAllData *)buf, 512, ED_TYPE, eac);
                if (!more && IoErr() != ERROR_NO_MORE_ENTRIES) break;
                if (!eac->eac_Entries) continue;
                for (ed = (struct ExAllData *)buf; ed; ed = ed->ed_Next)
                    if (ed->ed_Type < 0)
                        DoMethod(lst, MUIM_List_InsertSingle, (ULONG)ed->ed_Name, MUIV_List_Insert_Sorted);
            } while (more);
            UnLock(l);
        }
    }
    FreeVec(buf);
    FreeDosObject(DOS_EXALLCONTROL, eac);
}

static LONG p3_num(Object *s)
{
    char *t = NULL;
    get(s, MUIA_String_Contents, &t);
    return t ? strtol(t, NULL, 10) : 0;
}

static void p3_setnum(Object *s, LONG v)
{
    char b[12];
    snprintf(b, sizeof(b), "%ld", (long)v);
    nnset(s, MUIA_String_Contents, (ULONG)b);
}

/* Return in an integer gadget (0x1aba): the editor's limits; a value out of them is set to the limit with a
 * DisplayBeep and the gadget stays active, else the next one is (length -> left -> right -> length) */
HOOK(p3_int_func)
{
    int i = (int)args[0];
    Object *s = i == 0 ? p3_len : i == 1 ? p3_lm : p3_rm, *next = i == 0 ? p3_lm : i == 1 ? p3_rm : p3_len;
    LONG v = p3_num(s), w = v;
    (void)h; (void)o;
    if (i == 0 && v < 1) w = 1;
    if (i == 1) { if (v < 0) w = 0; else if (v > p3_num(p3_rm)) w = p3_num(p3_rm); }
    if (i == 2 && v < p3_num(p3_lm)) w = p3_num(p3_lm);
    if (w != v) {
        p3_setnum(s, w);
        DisplayBeep(NULL);
        next = s;
    }
    if (win) set(win, MUIA_Window_ActiveObject, (ULONG)next);
    return 0;
}
HOOKDEF(p3_int_hook, p3_int_func);

static Object *p3_int(Page *p, const char *key, Object **o, int i)
{
    *o = int_string(4);                  /* three characters (GTIN_MaxChars 3) */
    bind(p, key, *o, AD_STRING, NULL);
    set(*o, MUIA_HorizWeight, 0);
    DoMethod(*o, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&p3_int_hook, i);
    return *o;
}

static Object *p3_cycle(Page *p, const char *key, const char **lab, const LONG *ids, const char *const *def)
{
    int i;
    for (i = 0; def[i]; i++) lab[i] = p3_tr(ids[i], def[i]);
    lab[i] = NULL;
    return cycle(p, key, lab);
}

#if P3_OS == 314
/* 45.3's window (0x13d2: 610 x 197, topaz 8): four etched frames with a centred title (drawn by 0x1922/0x1ae4):
 * left "Printer Type" (8003, 123 high) around the driver listview (data 0x2d2: 20, 18, 210 x 106) and "Printer
 * Port" (8004, 31 high) around the Port cycle without a label (data 0x332: 20, 152, 210 x 14); right "Print
 * quality" (8031, 62 high) around Pitch, Spacing, Quality (x 412, y 18/34/50, 176 wide) and "Paper settings" (8032,
 * 92 high) around Paper Type, Paper Format (y 90/106) and the three integer gadgets (x 544, y 122/138/154);
 * Save/Use/Cancel at y 180 (UniPrefs' own row) */
static Object *printer3_page(Page *p)
{
    static const char *const d_port[] = { "Parallel", "Serial", NULL };
    static const LONG i_port[] = { 8013, 8014 };
    static const char *const d_ptype[] = { "Continuous", "Single", NULL };
    static const LONG i_ptype[] = { 8016, 8015 };
    static const char *const d_psize[] = { "U.S. Letter", "U.S. Legal", "Narrow Tractor", "Wide Tractor", "Custom",
                                           "DIN A4", NULL };
    static const LONG i_psize[] = { 8017, 8018, 8019, 8020, 8021, 8022 };
    static const char *const d_pitch[] = { "Pica (10 cpi)", "Elite (12 cpi)", "Fine (15-17 cpi)", NULL };
    static const LONG i_pitch[] = { 8023, 8024, 8025 };
    static const char *const d_spacing[] = { "6 Lines Per Inch", "8 Lines Per Inch", NULL };
    static const LONG i_spacing[] = { 8026, 8027 };
    static const char *const d_quality[] = { "Draft", "Letter", NULL };
    static const LONG i_quality[] = { 8028, 8029 };
    static char lb[8][64];
    Object *drivers = str_list(), *port, *pitch, *spacing, *quality, *ptype, *psize;
    p->wintitle = TR(8000, "Printer Preferences");
    p3_drivers(drivers);
    bind(p, "Driver", drivers, AD_LIST, NULL);
    port = p3_cycle(p, "Port", p3_port_lab, i_port, d_port);
    pitch = p3_cycle(p, "Pitch", p3_pitch_lab, i_pitch, d_pitch);
    spacing = p3_cycle(p, "Spacing", p3_spacing_lab, i_spacing, d_spacing);
    quality = p3_cycle(p, "Quality", p3_quality_lab, i_quality, d_quality);
    ptype = p3_cycle(p, "PaperType", p3_ptype_lab, i_ptype, d_ptype);
    psize = p3_cycle(p, "PaperFormat", p3_psize_lab, i_psize, d_psize);
    return HGroup,
        Child, VGroup, MUIA_HorizWeight, 100,
            Child, VGroup, GroupFrameT(p3_tr(8003, "Printer Type")), Child, listview(drivers), End,
            Child, VGroup, GroupFrameT(p3_tr(8004, "Printer Port")), Child, port, End,
            End,
        Child, VGroup, MUIA_HorizWeight, 150,
            Child, ColGroup(2), GroupFrameT(p3_tr(8031, "Print quality")),
                Child, Label1(p3_label(lb[0], 64, 8007, "Print Pitch:")), Child, pitch,
                Child, Label1(p3_label(lb[1], 64, 8008, "Print Spacing:")), Child, spacing,
                Child, Label1(p3_label(lb[2], 64, 8009, "Print Quality:")), Child, quality,
                End,
            Child, VGroup, GroupFrameT(p3_tr(8032, "Paper settings")),
                Child, ColGroup(2),
                    Child, Label1(p3_label(lb[3], 64, 8005, "Paper Type:")), Child, ptype,
                    Child, Label1(p3_label(lb[4], 64, 8006, "Paper Format:")), Child, psize,
                    End,
                Child, ColGroup(3),
                    Child, HSpace(0),
                    Child, Label2(p3_label(lb[5], 64, 8010, "Paper Length (lines)     :")),
                    Child, p3_int(p, "PaperLength", &p3_len, 0),
                    Child, HSpace(0),
                    Child, Label2(p3_label(lb[6], 64, 8011, "Left Margin (characters):")),
                    Child, p3_int(p, "LeftMargin", &p3_lm, 1),
                    Child, HSpace(0),
                    Child, Label2(p3_label(lb[7], 64, 8012, "Right Margin (characters):")),
                    Child, p3_int(p, "RightMargin", &p3_rm, 2),
                    End,
                End,
            Child, VSpace(0),
            End,
        End;
}
#elif P3_OS == 323
/* 47.14's window (47.14 0x1ad2): GadTools 47 grid layout (NG_GRIDLAYOUT, positions in quarters of a cell of the
 * system font, table 47.14 0x14da), inner 76 x 23 cells (608 x 184 with topaz 8, 47.14 0x1ad6); four GadTools 47
 * bevel boxes with a headline (BBFT_CTXTFRAME, 47.14 0x217c): left "Printer Type" (8003, cells 1,1 29 x 11.25)
 * around the driver listview (2.25,2 26.5 x 9.5) and "Printer Port" (8004, 1,13 29 x 7.25) around the Port cycle
 * without a label (Parallel/Serial/Custom 8013/8014/8033, 2.25,14 26.5 wide), under it a file button (glyph.image,
 * 2.25,16 2.5 wide) left of the device string (5.25,16 23.5 wide, 27 characters) and the "Device Unit:" integer
 * (8030, 23.25,18 5.5 wide, 3 digits); right "Print quality" (8031, 31,1 44 x 7.25) around Pitch, Spacing,
 * Quality (51.5, y 2/4/6, 22 wide) and "Paper settings" (8032, 31,9 44 x 11.25) around Paper Type, Paper Format
 * (y 10/12) and the three integer gadgets (68, y 14/16/18); Save/Use/Cancel at y 20.75 (UniPrefs' own row) */
static Object *p3_portc, *p3_dev, *p3_devbtn, *p3_unit;
static Bind *p3_port_b, *p3_dev_b, *p3_unit_b;
static struct FileRequester *p3_fr;

static int p3_port_now(void)                   /* the Port byte the page holds */
{
    const char *v = value_get(p3_port_b);
    int i;
    for (i = 0; p3_port_names[i]; i++)
        if (!Stricmp((STRPTR)v, (STRPTR)p3_port_names[i])) return i;
    return (int)strtol(v, NULL, 10);
}

/* the Printer Port frame from the values (47.14 0x1f32-0x2100): the cycle shows Custom while a device is set, else
 * the Port byte (bug 2 of the spec: a Port above 2 is shown as Custom, whose gadgets 47.14 enables for it); the
 * string shows "netprint" for Port 2, else the device; string and file button ghosted for Parallel and Serial
 * without a device, the unit for Parallel without a device */
static void p3_port_show(void)
{
    int port = p3_port_now(), cus = value_get(p3_dev_b)[0] != 0;
    nnset(p3_portc, MUIA_Cycle_Active, cus || port > 2 ? 2 : port);
    nnset(p3_dev, MUIA_String_Contents, (ULONG)(port == 2 ? "netprint" : value_get(p3_dev_b)));
    set(p3_dev, MUIA_Disabled, port <= 1 && !cus);
    set(p3_devbtn, MUIA_Disabled, port <= 1 && !cus);
    set(p3_unit, MUIA_Disabled, port < 1 && !cus);
    p3_setnum(p3_unit, strtol(value_get(p3_unit_b), NULL, 10));
}

/* the cycle (47.14 0x2832): Parallel or Serial = that Port, no device, string, button (and for Parallel the unit)
 * ghosted; Custom = the string activated, the values unchanged until a device is entered */
HOOK(p3_portc_func)
{
    LONG i = (LONG)args[0];
    (void)h; (void)o;
    set(p3_dev, MUIA_Disabled, i < 2);
    set(p3_devbtn, MUIA_Disabled, i < 2);
    set(p3_unit, MUIA_Disabled, i < 1);
    if (i < 2) {
        value_set(p3_port_b, p3_port_names[i]);
        value_set(p3_dev_b, "");
    } else if (win) set(win, MUIA_Window_ActiveObject, (ULONG)p3_dev);
    return 0;
}
HOOKDEF(p3_portc_hook, p3_portc_func);

/* devices 47.14 refuses as output (47.14 0x23ae-0x244a) */
static const char *const p3_nodev[] = { "gameport", "timer", "keyboard", "input", "ramdrive", "trackdisk", "audio",
                                        "console", "clipboard", "printer", NULL };

/* the device opened on the unit (47.14 0x244e-0x253c): NSCMD_DEVICEQUERY says serial (11) or parallel (12), any
 * other type is refused; a device without the query is serial when "ser" is in its name (case counts). 1 = taken */
static int p3_query(const char *name, LONG unit, int *port)
{
    char full[40];
    UBYTE q[16];
    struct MsgPort *mp;
    struct IOStdReq *io;
    int ok = 0;
    snprintf(full, sizeof(full), "%s.device", name);
    if (!(mp = CreateMsgPort())) return 0;
    if ((io = (struct IOStdReq *)CreateIORequest(mp, 192)) != NULL) {
        if (!OpenDevice((STRPTR)full, (ULONG)unit, (struct IORequest *)io, 0)) {
            memset(q, 0, sizeof(q));
            io->io_Command = NSCMD_DEVICEQUERY;
            io->io_Data = q;
            io->io_Length = sizeof(q);
            if (!DoIO((struct IORequest *)io)) {
                int type = q[8] << 8 | q[9];
                if (type == NSDEVTYPE_SERIAL || type == NSDEVTYPE_PARALLEL) {
                    *port = type == NSDEVTYPE_SERIAL;
                    ok = 1;
                }
            } else {
                *port = strstr(full, "ser") != NULL;
                ok = 1;
            }
            CloseDevice((struct IORequest *)io);
        }
        DeleteIORequest((struct IORequest *)io);
    }
    DeleteMsgPort(mp);
    return ok;
}

/* the device string (47.14 0x225c), on Return or a file chosen (user = 1: a refused name beeps and the string is
 * activated again; a taken one refreshes the frame) and before Save and Use (user = 0, silent): nothing while it
 * is ghosted; empty = no device; else the file part without ".device" (shown so), then "netprint" = Port 2,
 * "parallel"/"serial" = Port 0/1 without a device, "usb..." = Parallel on "usbparallel", 16 characters or more or
 * a system device = refused, any other the device query above (on the unit shown, bug 7) */
static void p3_dev_check(int user)
{
    char *s = NULL, name[40];
    int n, port = 0, take = 0, bad = 0;
    LONG dis = 0;
    get(p3_dev, MUIA_Disabled, &dis);
    if (dis) return;
    get(p3_dev, MUIA_String_Contents, &s);
    if (!s || !*s) {
        value_set(p3_dev_b, "");
        take = 1;
    } else {
        snprintf(name, sizeof(name), "%s", (char *)FilePart((STRPTR)s));
        n = (int)strlen(name);
        if (n > 7 && !Stricmp((STRPTR)(name + n - 7), (STRPTR)".device")) name[n -= 7] = 0;
        nnset(p3_dev, MUIA_String_Contents, (ULONG)name);
        if (!Stricmp((STRPTR)name, (STRPTR)"netprint")) {
            value_set(p3_port_b, p3_port_names[2]);
            value_set(p3_dev_b, "");
        } else if (!Stricmp((STRPTR)name, (STRPTR)"parallel") || !Stricmp((STRPTR)name, (STRPTR)"serial")) {
            value_set(p3_port_b, p3_port_names[name[0] == 's' || name[0] == 'S']);
            value_set(p3_dev_b, "");
            take = 1;
        } else if (!Strnicmp((STRPTR)name, (STRPTR)"usb", 3)) {
            value_set(p3_port_b, p3_port_names[0]);
            value_set(p3_dev_b, "usbparallel");
            take = 1;
        } else {
            int i;
            bad = n >= 16;
            for (i = 0; !bad && p3_nodev[i]; i++) bad = !Stricmp((STRPTR)name, (STRPTR)p3_nodev[i]);
            if (!bad && p3_query(name, p3_num(p3_unit), &port)) {
                value_set(p3_port_b, p3_port_names[port]);
                value_set(p3_dev_b, name);
                take = 1;
            } else bad = 1;
        }
    }
    if (!user) return;
    if (bad) {
        DisplayBeep(NULL);
        if (win) set(win, MUIA_Window_ActiveObject, (ULONG)p3_dev);
    } else if (take) p3_port_show();
}

HOOK(p3_dev_func)
{
    (void)h; (void)o; (void)args;
    p3_dev_check(1);
    return 0;
}
HOOKDEF(p3_dev_hook, p3_dev_func);

/* the file button (47.14 0x26e8): the requester made with the window (47.14 0x1d3e: title 8035, drawer DEVS:,
 * #?.device accepted, no icons, kept while the window is open), the file the string names; a file chosen goes
 * into the string, which is activated and checked */
HOOK(p3_devreq_func)
{
    static UBYTE pat[40];
    char *s = NULL, name[40], init[48];
    int n;
    (void)h; (void)o; (void)args;
    get(p3_dev, MUIA_String_Contents, &s);
    snprintf(name, sizeof(name), "%s", s ? (char *)FilePart((STRPTR)s) : "");
    n = (int)strlen(name);
    if (n > 7 && !Stricmp((STRPTR)(name + n - 7), (STRPTR)".device")) name[n - 7] = 0;
    snprintf(init, sizeof(init), "%s.device", name);
    if (!p3_fr) {
        ParsePatternNoCase((STRPTR)"#?.device", pat, sizeof(pat));
        p3_fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)p3_tr(8035, "Select Output Device"),
                                        ASLFR_InitialDrawer, (ULONG)"DEVS:", ASLFR_AcceptPattern, (ULONG)pat,
                                        ASLFR_RejectIcons, TRUE, TAG_DONE);
        if (!p3_fr) return 0;
    }
    set(app, MUIA_Application_Sleep, TRUE);
    n = MUI_AslRequestTags(p3_fr, ASLFR_Window, (ULONG)_window(win), ASLFR_InitialFile, (ULONG)init, TAG_DONE);
    set(app, MUIA_Application_Sleep, FALSE);
    if (n) {
        nnset(p3_dev, MUIA_String_Contents, (ULONG)p3_fr->fr_File);
        set(win, MUIA_Window_ActiveObject, (ULONG)p3_dev);
        p3_dev_check(1);
    }
    return 0;
}
HOOKDEF(p3_devreq_hook, p3_devreq_func);

/* the Device Unit gadget (47.14 0x2652): below 0 = 0, above 255 = 255; on Return with a beep (the gadget stays
 * where it is), else silently as before a command (47.14 0x26de) */
static void p3_unit_apply(int user)
{
    LONG v = p3_num(p3_unit), w = v < 0 ? 0 : v > 255 ? 255 : v;
    char b[12];
    if (user && w != v) {
        p3_setnum(p3_unit, w);
        DisplayBeep(NULL);
    }
    snprintf(b, sizeof(b), "%ld", (long)w);
    value_set(p3_unit_b, b);
}
HOOK(p3_unit_func)
{
    (void)h; (void)o;
    p3_unit_apply((int)args[0]);
    return 0;
}
HOOKDEF(p3_unit_hook, p3_unit_func);

static void p3_closing(Page *p)
{
    (void)p;
    if (p3_fr) MUI_FreeAslRequest(p3_fr);
    p3_fr = NULL;
}

static Object *printer3_page(Page *p)
{
    static const char *const d_port[] = { "Parallel", "Serial", "Custom", NULL };
    static const LONG i_port[] = { 8013, 8014, 8033 };
    static const char *const d_ptype[] = { "Continuous", "Single", NULL };
    static const LONG i_ptype[] = { 8016, 8015 };
    static const char *const d_psize[] = { "U.S. Letter", "U.S. Legal", "Narrow Tractor", "Wide Tractor", "Custom",
                                           "DIN A4", NULL };
    static const LONG i_psize[] = { 8017, 8018, 8019, 8020, 8021, 8022 };
    static const char *const d_pitch[] = { "Pica (10 cpi)", "Elite (12 cpi)", "Fine (15-17 cpi)", NULL };
    static const LONG i_pitch[] = { 8023, 8024, 8025 };
    static const char *const d_spacing[] = { "6 Lines Per Inch", "8 Lines Per Inch", NULL };
    static const LONG i_spacing[] = { 8026, 8027 };
    static const char *const d_quality[] = { "Draft", "Letter", NULL };
    static const LONG i_quality[] = { 8028, 8029 };
    static char lb[9][64];
    Object *drivers = str_list(), *pitch, *spacing, *quality, *ptype, *psize;
    int i;
    p->wintitle = TR(8000, "Printer Preferences");
    p->closing = p3_closing;
    p3_drivers(drivers);
    bind(p, "Driver", drivers, AD_LIST, NULL);
    for (i = 0; d_port[i]; i++) p3_port_lab[i] = p3_tr(i_port[i], d_port[i]);
    p3_port_lab[i] = NULL;
    p3_portc = CycleObject, MUIA_Cycle_Entries, (ULONG)p3_port_lab, MUIA_CycleChain, 1, End;
    p3_dev = StringObject, StringFrame, MUIA_String_MaxLen, 27, MUIA_CycleChain, 1, End;
    p3_devbtn = PopButton(MUII_PopFile);
    p3_unit = int_string(4);                   /* three digits (GTIN_MaxChars 3, 47.14 0x2058) */
    p3_port_b = bind(p, "Port", NULL, AD_VALUE, NULL);
    p3_dev_b = bind(p, "PortDevice", NULL, AD_VALUE, NULL);
    p3_unit_b = bind(p, "PortUnit", NULL, AD_VALUE, NULL);
    if (!p3_portc || !p3_dev || !p3_devbtn || !p3_unit) return NULL;
    set(p3_unit, MUIA_HorizWeight, 0);
    set(p3_devbtn, MUIA_CycleChain, 1);
    DoMethod(p3_portc, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&p3_portc_hook, MUIV_TriggerValue);
    DoMethod(p3_dev, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&p3_dev_hook);
    DoMethod(p3_devbtn, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
             (ULONG)&p3_devreq_hook);
    DoMethod(p3_unit, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&p3_unit_hook, 1);
    DoMethod(p3_unit, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&p3_unit_hook, 0);
    pitch = p3_cycle(p, "Pitch", p3_pitch_lab, i_pitch, d_pitch);
    spacing = p3_cycle(p, "Spacing", p3_spacing_lab, i_spacing, d_spacing);
    quality = p3_cycle(p, "Quality", p3_quality_lab, i_quality, d_quality);
    ptype = p3_cycle(p, "PaperType", p3_ptype_lab, i_ptype, d_ptype);
    psize = p3_cycle(p, "PaperFormat", p3_psize_lab, i_psize, d_psize);
    return HGroup,
        Child, VGroup, MUIA_HorizWeight, 100,
            Child, VGroup, GroupFrameT(p3_tr(8003, "Printer Type")), Child, listview(drivers), End,
            Child, VGroup, GroupFrameT(p3_tr(8004, "Printer Port")),
                Child, p3_portc,
                Child, HGroup, MUIA_Group_Spacing, 0, Child, p3_devbtn, Child, p3_dev, End,
                Child, HGroup,
                    Child, HSpace(0),
                    Child, Label2(p3_label(lb[8], 64, 8030, "Device Unit:")),
                    Child, p3_unit,
                    End,
                End,
            End,
        Child, VGroup, MUIA_HorizWeight, 150,
            Child, ColGroup(2), GroupFrameT(p3_tr(8031, "Print quality")),
                Child, Label1(p3_label(lb[0], 64, 8007, "Print Pitch:")), Child, pitch,
                Child, Label1(p3_label(lb[1], 64, 8008, "Print Spacing:")), Child, spacing,
                Child, Label1(p3_label(lb[2], 64, 8009, "Print Quality:")), Child, quality,
                End,
            Child, VGroup, GroupFrameT(p3_tr(8032, "Paper settings")),
                Child, ColGroup(2),
                    Child, Label1(p3_label(lb[3], 64, 8005, "Paper Type:")), Child, ptype,
                    Child, Label1(p3_label(lb[4], 64, 8006, "Paper Format:")), Child, psize,
                    End,
                Child, ColGroup(3),
                    Child, HSpace(0),
                    Child, Label2(p3_label(lb[5], 64, 8010, "Paper Length (lines)     :")),
                    Child, p3_int(p, "PaperLength", &p3_len, 0),
                    Child, HSpace(0),
                    Child, Label2(p3_label(lb[6], 64, 8011, "Left Margin (characters):")),
                    Child, p3_int(p, "LeftMargin", &p3_lm, 1),
                    Child, HSpace(0),
                    Child, Label2(p3_label(lb[7], 64, 8012, "Right Margin (characters):")),
                    Child, p3_int(p, "RightMargin", &p3_rm, 2),
                    End,
                End,
            Child, VSpace(0),
            End,
        End;
}

/* after a file, Reset To Defaults, Last Saved or Restore: the Printer Port frame from the values */
static void printer3_after(Page *p)
{
    (void)p;
    if (p3_portc) p3_port_show();
}

/* a key set to text unless it holds it already (a Port above 2 is not a name: left alone) */
static void p3_put(Page *p, const char *key, const char *text)
{
    const Key *k = key_find(p->m, key);
    char v[48], err[100];
    if (k && !key_get(&p->st, k, v, sizeof(v)) && strcmp(v, text)) key_set(&p->st, k, text, err, sizeof(err));
}
#else
/* the window of 0x155a (556 x 176, topaz 8): the driver listview on the left (8, 18, 204 x 130, title 8003
 * above), the six cycle gadgets (x 372, 176 wide) and the three integer gadgets (x 504) on the right, the
 * buttons at y 159 (UniPrefs' own row) */
static Object *printer3_page(Page *p)
{
    static const char *const d_port[] = { "Parallel", "Serial", NULL };
    static const LONG i_port[] = { 8013, 8014 };
    static const char *const d_ptype[] = { "Continuous", "Single", NULL };
    static const LONG i_ptype[] = { 8016, 8015 };
    static const char *const d_psize[] = { "U.S. Letter", "U.S. Legal", "Narrow Tractor", "Wide Tractor", "Custom",
                                           "DIN A4", NULL };
    static const LONG i_psize[] = { 8017, 8018, 8019, 8020, 8021, 8022 };
    static const char *const d_pitch[] = { "Pica (10 cpi)", "Elite (12 cpi)", "Fine (15-17 cpi)", NULL };
    static const LONG i_pitch[] = { 8023, 8024, 8025 };
    static const char *const d_spacing[] = { "6 Lines Per Inch", "8 Lines Per Inch", NULL };
    static const LONG i_spacing[] = { 8026, 8027 };
    static const char *const d_quality[] = { "Draft", "Letter", NULL };
    static const LONG i_quality[] = { 8028, 8029 };
    static char lb[9][64];
    Object *drivers = str_list(), *port, *pitch, *spacing, *quality, *ptype, *psize;
    p->wintitle = TR(8000, "Printer Preferences");
    p3_drivers(drivers);
    bind(p, "Driver", drivers, AD_LIST, NULL);
    port = p3_cycle(p, "Port", p3_port_lab, i_port, d_port);
    pitch = p3_cycle(p, "Pitch", p3_pitch_lab, i_pitch, d_pitch);
    spacing = p3_cycle(p, "Spacing", p3_spacing_lab, i_spacing, d_spacing);
    quality = p3_cycle(p, "Quality", p3_quality_lab, i_quality, d_quality);
    ptype = p3_cycle(p, "PaperType", p3_ptype_lab, i_ptype, d_ptype);
    psize = p3_cycle(p, "PaperFormat", p3_psize_lab, i_psize, d_psize);
    return HGroup,
        Child, VGroup, MUIA_HorizWeight, 100,
            Child, TextObject, MUIA_Text_Contents, (ULONG)p3_tr(8003, "Printer Type"), MUIA_Text_PreParse,
                (ULONG)"\33c", End,
            Child, listview(drivers),
            End,
        Child, VGroup, MUIA_HorizWeight, 150,
            Child, ColGroup(2),
                Child, Label1(p3_label(lb[0], 64, 8004, "Printer Port:")), Child, port,
                Child, VSpace(2), Child, VSpace(2),
                Child, Label1(p3_label(lb[1], 64, 8007, "Print Pitch:")), Child, pitch,
                Child, Label1(p3_label(lb[2], 64, 8008, "Print Spacing:")), Child, spacing,
                Child, Label1(p3_label(lb[3], 64, 8009, "Print Quality:")), Child, quality,
                Child, VSpace(2), Child, VSpace(2),
                Child, Label1(p3_label(lb[4], 64, 8005, "Paper Type:")), Child, ptype,
                Child, Label1(p3_label(lb[5], 64, 8006, "Paper Format:")), Child, psize,
                End,
            Child, VSpace(0),
            Child, ColGroup(3),
                Child, HSpace(0),
                Child, Label2(p3_label(lb[6], 64, 8010, "Paper Length (lines)     :")),
                Child, p3_int(p, "PaperLength", &p3_len, 0),
                Child, HSpace(0),
                Child, Label2(p3_label(lb[7], 64, 8011, "Left Margin (characters):")),
                Child, p3_int(p, "LeftMargin", &p3_lm, 1),
                Child, HSpace(0),
                Child, Label2(p3_label(lb[8], 64, 8012, "Right Margin (characters):")),
                Child, p3_int(p, "RightMargin", &p3_rm, 2),
                End,
            End,
        End;
}
#endif

/* Save and Use read the integer gadgets first (0x922 -> 0x1c06) with the limits of Return, in the order length,
 * left, right; the editor checks the left margin against the right margin it had before (bug 4 of the spec):
 * here the two new values are compared */
static int printer3_before(Page *p)
{
    u8 *t = pf_find(&p->st.pf, &p3_ch[P3_PTXT], NULL);
    int len, lm, rm;
    if (!t) return 1;
    len = p3_word(t, 52); lm = p3_word(t, 58); rm = p3_word(t, 60);
    if (len < 1) len = 1;
    if (lm < 0) lm = 0;
    if (lm > rm) lm = rm;
    if (rm < lm) rm = lm;
    t[52] = (u8)(len >> 8); t[53] = (u8)len;
    t[58] = (u8)(lm >> 8); t[59] = (u8)lm;
    t[60] = (u8)(rm >> 8); t[61] = (u8)rm;
    if (p3_len) p3_setnum(p3_len, len);
    if (p3_lm) p3_setnum(p3_lm, lm);
    if (p3_rm) p3_setnum(p3_rm, rm);
#if P3_OS == 323
    /* 47.14 (47.14 0x26ac): then the device string (silent) and the unit; the unit is read first here, so that
     * the device is opened on the unit shown (bug 7) */
    if (p3_unit) {
        p3_unit_apply(0);
        p3_put(p, "PortUnit", value_get(p3_unit_b));
    }
    if (p3_dev) {
        p3_dev_check(0);
        p3_put(p, "Port", value_get(p3_port_b));
        p3_put(p, "PortDevice", value_get(p3_dev_b));
    }
#endif
    return 1;
}

static void printer3_exit(void)
{
    p3_len = p3_lm = p3_rm = NULL;
#if P3_OS == 323
    p3_portc = p3_dev = p3_devbtn = p3_unit = NULL;
    p3_port_b = p3_dev_b = p3_unit_b = NULL;
#endif
}
#endif

#if P3_OS == 314 || P3_OS == 323
#define P3_FILE "Printer.prefs"         /* 45.3 opens "ENV:Sys/Printer.prefs" (0x6fe, 0x74a), 47.14 too (47.14 0x1696,
                                         * 0x16ac, unit 0): the name it creates */
#else
#define P3_FILE "printer.prefs"
#endif

/* what the descriptors share: the editor's file handling (spec "Commands"): Save = ENVARC then ENV, stops
 * at the first failure (0x9ce); Use = ENV (0x9fc); Restore = the state after start-up (0xa74); Reset To Defaults
 * = 0x138a's values (0xa48); a PTXT shorter than 64 or a PUNT shorter than 56 bytes = an IFF error (0x1416);
 * file requester titles 8001/8002 (0x1046, 0x107e) */
#ifndef P3_XFLAGS
#define P3_XFLAGS 0                          /* more xflags of the including module (3.2.3: its units) */
#endif
#define PRINTER3_COMMON \
    .kind = MK_IFF, .file = P3_FILE, .editor = "SYS:Prefs/Printer", \
    .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER | P3_XFLAGS, \
    .cat_load = 8001, .cat_save = 8002, .txt_load = "Load Printer Preferences", \
    .txt_save = "Save Printer Preferences", \
    .chunks = p3_ch, .nchunks = SIZEOF(p3_ch), .keys = p3_keys, .nkeys = SIZEOF(p3_keys), \
    .init = printer3_init, \
    .page = PAGE(printer3_page), .wintitle = "Printer Preferences", \
    .before_write = BEFORE(printer3_before), .exit = EXIT(printer3_exit)
