/* serial_os3x.h - serial.prefs as AmigaOS 3.0 and 3.1 Prefs/Serial 39.1 edit it (one binary, the same MD5 in
 * Workbench 39.29 and 40.42). Included by Serial_OS30.c and Serial_OS31.c, which add only their descriptor.
 * Offsets "0x..." are in the editor's code hunk (hunk 0, 9120 bytes), "data 0x..." in its data hunk (hunk 1);
 * docs/serial-os31-os30-spec-2026-11-24.md has the whole analysis.
 * SERIAL_OS 314 (Serial_OS314.c): AmigaOS 3.1.4 Prefs/Serial 45.3, the same file handling and defaults (checked
 * in its code, docs/serial-os314-spec-2026-11-24.md), ten baud rates and a framed page; nothing else changes.
 * SERIAL_OS 35 (Serial_OS35.c): AmigaOS 3.5 Prefs/Serial 44.12, a ReAction editor with the same SERL, defaults
 * (data 0x2b8), slider tables (data 0x2dc, 0x2fc) and keys; it does not turn Unit0Map 0 into 1, checks the PRHD
 * version, clears e on ENVARC/Save As only, shows the Default Unit gadget (1..255) always and has its own page
 * (docs/serial-os35-spec-2026-11-24.md; offsets there are in its hunk 1, data = hunk 2).
 * SERIAL_OS 323 (Serial_OS323.c): AmigaOS 3.2.3 Prefs/Serial 47.8, the file handling, defaults, keys, tables and
 * frames of 45.3 (checked in its code, docs/serial-os323-spec-2026-11-24.md): it shares every SERIAL_OS 314 part. */
#ifndef SERIAL_OS
#define SERIAL_OS 31
#endif
#define SERIAL3_314 (SERIAL_OS == 314 || SERIAL_OS == 323)     /* 45.3 and 47.8 */

/* ---- serial.prefs (FORM PREF: PRHD 6 + SERL 34, the editor's write at 0x226e / 0x1254) ---------------- */

/* struct SerialPrefs: Reserved[3] 0-11, Unit0Map 12, BaudRate 16, InputBuffer 20, OutputBuffer 24,
 * InputHandshake 28, OutputHandshake 29, Parity 30, BitsPerChar 31, StopBits 32, pad 33 */
static const PChunkSel serl_ch[] = { { PF_ID('S','E','R','L'), 34, 0, 0, 0 } };

/* the mx gadgets store their index (0x193c, 0x1946): HSHAKE_XON 0, RTS 1, NONE 2; PARITY_NONE..SPACE 0..4;
 * the key names are those of Serial_OS39 (same file, same CLI) */
static const char *const s3_hs_names[] = { "XON", "RTS", "None", NULL };
static const char *const s3_par_names[] = { "None", "Even", "Odd", "Mark", "Space", NULL };

static const Key serl_keys[] = {
    /* the page gives only the eight levels of each slider; the field holds any ULONG, and a value of no level
     * read from a file is kept (the editor keeps it too until its slider moves), so the CLI takes any value of
     * the field's range, like Serial_OS39 */
    { .name = "BaudRate", .label = "Baud Rate", .type = KT_INT, .off = 16, .size = 4, .min = 1, .max = 0x7FFFFFFF,
      .help = "The editor's slider: 110, 300, 1200, 2400, 4800, 9600, 19200 or 31250" },
    { .name = "InputBuffer", .label = "Input Buffer Size", .type = KT_INT, .off = 20, .size = 4, .min = 0,
      .max = 0x7FFFFFFF, .help = "The editor's slider: 512, 1024, 2048 ... 65536" },
    { .name = "Handshake", .label = "Handshaking", .type = KT_ENUM, .off = 28, .size = 1, .names = s3_hs_names,
      .min = NOR },
    { .name = "Parity", .label = "Parity", .type = KT_ENUM, .off = 30, .size = 1, .names = s3_par_names, .min = NOR },
    { .name = "BitsPerChar", .label = "Bits/Char", .type = KT_INT, .off = 31, .size = 1, .min = 7, .max = 8 },
    { .name = "StopBits", .label = "Stop Bits", .type = KT_INT, .off = 32, .size = 1, .min = 1, .max = 2 },
#if SERIAL_OS == 35
    /* 44.12: the integer gadget is always on the page (INTEGER_Minimum 1, Maximum 255, data 0x10c8); a 0 read
     * from a file is kept (0x2130 only shows it), so the field's 0 stays settable */
    { .name = "Unit0Map", .label = "Default Unit", .type = KT_INT, .off = 12, .size = 4, .min = 0, .max = 255,
      .help = "The editor's Default Unit gadget: 1..255" },
#else
    /* the "Default Unit:" integer gadget (0x196e: 0..255, a beep and the limit outside), shown only with the
     * UNIT switch or tool type (0x1114, 0x1892): here a CLI/ARexx key, not on the page */
    { .name = "Unit0Map", .label = "Default Unit", .type = KT_INT, .off = 12, .size = 4, .min = 0, .max = 255,
      .help = "The editor's hidden Default Unit gadget (UNIT switch)" },
#endif
};

/* the editor's defaults (0x1164): Unit0Map 1, 9600 baud, buffers 512/512, XON/XOFF both ways, no parity,
 * 8 bits, 1 stop bit; Reserved and the pad byte 0 (MEMF_CLEAR, 0x8e) */
/* the editor reads Unit0Map 0 as 1 after every load (0x1240), in its page and with FROM ... USE/SAVE alike
 * (V4 24.11: 3.1 and 3.0 Serial FROM a file with 0 write 1); its only way back to 0 is the hidden UNIT gadget
 * (44.12 has no such step: its SERL handler 0x2468 copies the 34 bytes as read) */
#if SERIAL_OS != 35
static void serial3_after_load(PFile *pf)
{
    u8 *d = pf_find(pf, &serl_ch[0], NULL);
    if (d && !d[12] && !d[13] && !d[14] && !d[15]) d[15] = 1;
}
#endif

static void serial3_init(PFile *pf)
{
    u8 *d = pf_need(pf, &serl_ch[0], NULL);
    if (!d) return;
    memset(d, 0, 34);
    d[15] = 1;                          /* Unit0Map 1 */
    d[18] = 0x25; d[19] = 0x80;         /* BaudRate 9600 */
    d[22] = 2;                          /* InputBuffer 512 */
    d[26] = 2;                          /* OutputBuffer 512 */
    d[31] = 8; d[32] = 1;               /* 8 bits, 1 stop bit */
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* Serial 39.1's catalog and numbers (table data 0x3b4) */

/* the two slider tables (data 0x372, data 0x392): the only values its sliders give */
#if SERIAL3_314
/* 45.3 data 0x372: ten rates (38400 and 57600 added, its lookup 0x1372 scans ten) but GTSL_Max stays 7 (0x17de):
 * bug 1 of docs/serial-os314-spec-2026-11-24.md; the page offers the ten */
static const char *const s3_baud_names[] = { "110", "300", "1200", "2400", "4800", "9600", "19200", "31250", "38400",
                                             "57600", NULL };
static const s32 s3_baud_vals[] = { 110, 300, 1200, 2400, 4800, 9600, 19200, 31250, 38400, 57600 };
#define S3_NBAUD 10
#else
static const char *const s3_baud_names[] = { "110", "300", "1200", "2400", "4800", "9600", "19200", "31250", NULL };
static const s32 s3_baud_vals[] = { 110, 300, 1200, 2400, 4800, 9600, 19200, 31250 };
#define S3_NBAUD 8
#endif
static const int s3_nlev[2] = { S3_NBAUD, 8 };
static const char *const s3_buf_names[] = { "512", "1024", "2048", "4096", "8192", "16384", "32768", "65536", NULL };
static const s32 s3_buf_vals[] = { 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536 };

static const char *s3_hs_lab[] = { "XON/XOFF", "RTS/CTS", "None", NULL };
static const LONG s3_hs_id[] = { 11010, 11011, 11012, 0 };
static const char *s3_par_lab[] = { "None", "Even", "Odd", "Mark", "Space", NULL };
static const LONG s3_par_id[] = { 11013, 11014, 11015, 11016, 11017, 0 };
static const char *const s3_bits_lab[] = { "7", "8", NULL };     /* 0x137c: built-in, not translated */
static const char *const s3_stop_lab[] = { "1", "2", NULL };
#if SERIAL_OS == 35
/* 44.12 takes them from the catalog (resource data 0xf20, 0x105c): 11020/11021 "7"/"8", 11018/11019 "1"/"2" */
static const char *s35_bits_tr[] = { "7", "8", NULL };
static const LONG s35_bits_id[] = { 11020, 11021, 0 };
static const char *s35_stop_tr[] = { "1", "2", NULL };
static const LONG s35_stop_id[] = { 11018, 11019, 0 };
static Object *s35_unit;
#endif
static int s3_tr_done;

static Bind *s3_b[2];                     /* BaudRate, InputBuffer: AD_VALUE, shown by our slider + text */
static Object *s3_sl[2], *s3_tx[2];
static const s32 *const s3_vals[2] = { s3_baud_vals, s3_buf_vals };
static const char *const *const s3_names[2] = { s3_baud_names, s3_buf_names };

/* a slider level chosen: the table value (0x190c, 0x1924) and its text */
HOOK(s3_level_func)
{
    int i = (int)args[0];
    LONG lv = (LONG)args[1];
    (void)h; (void)o;
    if (i < 0 || i > 1 || lv < 0 || lv >= s3_nlev[i]) return 0;
    value_set(s3_b[i], s3_names[i][lv]);
    if (s3_tx[i]) set(s3_tx[i], MUIA_Text_Contents, (ULONG)s3_names[i][lv]);
    return 0;
}
HOOKDEF(s3_level_hook, s3_level_func);

/* the value read shows as it is; the slider takes its level, or the nearest level for a value of no level
 * (the editor shows level 0, 110 baud / 512 bytes, there: bug 1 of the spec) */
static void serial3_after(Page *p)
{
    int i, k, best;
    (void)p;
    for (i = 0; i < 2; i++) {
        const char *v = s3_b[i] ? value_get(s3_b[i]) : "";
        long n = strtol(v, NULL, 10), d, bd = -1;
        best = 0;
        for (k = 0; k < s3_nlev[i]; k++) {
            d = n - s3_vals[i][k];
            if (d < 0) d = -d;
            if (bd < 0 || d < bd) { bd = d; best = k; }
        }
        if (s3_sl[i]) nnset(s3_sl[i], MUIA_Numeric_Value, best);
        if (s3_tx[i]) set(s3_tx[i], MUIA_Text_Contents, (ULONG)v);
    }
}

/* a slider row: the label (its catalog text without the spaces the editor pads it with for its level
 * display), the level as "%7lu" right-aligned, the slider (0..7, GTSL_Max 7, 0x16d0) */
static Object *s3_slider_row(Page *p, int i, const char *key, Object **lab, LONG id, const char *def)
{
    static char buf[2][64];
    char *e;
    snprintf(buf[i], sizeof(buf[i]), "%s", TR(id, def));
#if SERIAL_OS == 35
    (void)e;                            /* 44.12's label.image shows the catalog text as it is */
    *lab = Label2(buf[i]);
    s3_b[i] = bind(p, key, NULL, AD_VALUE, NULL);
    s3_tx[i] = text_fixed("000,000");   /* read-only button, BUTTON_DomainString "000,000", right-justified */
#else
    for (e = buf[i] + strlen(buf[i]); e > buf[i] && e[-1] == ' '; ) *--e = 0;
    *lab = Label2(buf[i]);
    s3_b[i] = bind(p, key, NULL, AD_VALUE, NULL);
    s3_tx[i] = text_fixed("0000000");
#endif
    s3_sl[i] = slider(0, s3_nlev[i] - 1, 1);
    if (s3_sl[i]) {
        set(s3_sl[i], MUIA_CycleChain, 1);
        DoMethod(s3_sl[i], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&s3_level_hook, i, MUIV_TriggerValue);
    }
    return HGroup, Child, s3_tx[i], Child, s3_sl[i], End;
}

#if SERIAL3_314 || SERIAL_OS == 35
/* 45.3's window (0x1140: 548 x 178, topaz 8): a "Basic Settings" frame (11018, drawn by 0x140a/0x1640) around the
 * two sliders (data 0x2ca, 0x2e2: x 352, y 22 and 38, 150 x 14), below it four frames side by side titled
 * Handshaking, Parity, Bits/Char, Stop Bits (11005-11008, 83 high) holding the mx gadgets (y 78), Save/Use/Cancel
 * at y 161 (UniPrefs' own row); the UNIT frame "Default Unit" (11009) is not on the page (Unit0Map key) */
static Object *s3_box(Page *p, const char *key, LONG id, const char *def, const char *const *labels,
                      const char *const *vals)
{
    return VGroup, GroupFrameT(TR(id, def)),
        Child, HGroup, Child, HSpace(0), Child, radio(p, key, NULL, labels, vals, 0), Child, HSpace(0), End,
        Child, VSpace(0),
        End;
}
#endif

#if SERIAL3_314
static Object *serial3_page(Page *p)
{
    Object *l0, *l1, *r0, *r1;
    p->wintitle = TR(11000, "Serial Preferences");
    if (!s3_tr_done) { TRL(s3_hs_lab, s3_hs_id); TRL(s3_par_lab, s3_par_id); s3_tr_done = 1; }
    r0 = s3_slider_row(p, 0, "BaudRate", &l0, 11003, "Baud Rate:        ");
    r1 = s3_slider_row(p, 1, "InputBuffer", &l1, 11004, "Input Buffer Size:        ");
    return VGroup,
        Child, ColGroup(2), GroupFrameT(TR(11018, "Basic Settings")),
            Child, l0, Child, r0,
            Child, l1, Child, r1,
            End,
        Child, HGroup,
            Child, s3_box(p, "Handshake", 11005, "Handshaking", (const char *const *)s3_hs_lab, NULL),
            Child, s3_box(p, "Parity", 11006, "Parity", (const char *const *)s3_par_lab, NULL),
            Child, s3_box(p, "BitsPerChar", 11007, "Bits/Char", s3_bits_lab, s3_bits_lab),
            Child, s3_box(p, "StopBits", 11008, "Stop Bits", s3_stop_lab, s3_stop_lab),
            End,
        Child, VSpace(0),
        End;
}
#elif SERIAL_OS == 35
/* the Default Unit gadget acknowledged: integer.gadget keeps it in INTEGER_Minimum 1 .. INTEGER_Maximum 255
 * (resource data 0x10c8); 0x2348 stores the gadget's number in Unit0Map */
HOOK(s35_unit_func)
{
    LONG v = 0, w;
    (void)h; (void)o; (void)args;
    if (!s35_unit) return 0;
    get(s35_unit, MUIA_String_Integer, &v);
    w = v < 1 ? 1 : v > 255 ? 255 : v;
    if (w != v) {
        char b[12];
        snprintf(b, sizeof(b), "%ld", (long)w);
        set(s35_unit, MUIA_String_Contents, (ULONG)b);
    }
    return 0;
}
HOOKDEF(s35_unit_hook, s35_unit_func);

/* 44.12's window: a ReAction resource (data 0x1408, tree at data 0x3d8) in a sizeable window titled 11000.
 * Top (data 0x460, centred vertically): the two slider rows, right-aligned (data 0x4bc: a space gadget, then
 * the rows): label (11003/11004), the level as a borderless read-only number, the slider (0..7, 150 wide).
 * Below (data 0x9c0, two even halves): Handshaking + Parity side by side (data 0xa24), and Bits/Char + Stop Bits
 * side by side above the "Default Unit:" integer gadget (data 0xda0). Each set of radio buttons sits centred in
 * a labelled bar frame (LAYOUT_BevelStyle BVS_SBAR_VERT, 11005-11008). A bar, then Save/Use/Cancel (25-27,
 * UniPrefs' own row). */
static Object *serial3_page(Page *p)
{
    Object *l0, *l1, *r0, *r1, *lu;
    p->wintitle = TR(11000, "Serial Preferences");
    if (!s3_tr_done) {
        TRL(s3_hs_lab, s3_hs_id); TRL(s3_par_lab, s3_par_id);
        TRL(s35_bits_tr, s35_bits_id); TRL(s35_stop_tr, s35_stop_id);
        s3_tr_done = 1;
    }
    r0 = s3_slider_row(p, 0, "BaudRate", &l0, 11003, "Baud Rate:");
    r1 = s3_slider_row(p, 1, "InputBuffer", &l1, 11004, "Input Buffer Size:");
    lu = Label2(TR(11009, "Default Unit:"));
    s35_unit = int_string(5);           /* INTEGER_MaxChars 5 */
    if (s35_unit) {
        set(s35_unit, MUIA_CycleChain, 1);
        bind(p, "Unit0Map", s35_unit, AD_STRING, NULL);
        DoMethod(s35_unit, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 2,
                 MUIM_CallHook, (ULONG)&s35_unit_hook);
    }
    return VGroup,
        Child, VSpace(0),
        Child, HGroup,
            Child, HSpace(0),
            Child, ColGroup(2), MUIA_HorizWeight, 0,
                Child, l0, Child, r0,
                Child, l1, Child, r1,
                End,
            End,
        Child, HGroup, MUIA_Group_SameWidth, TRUE,
            Child, HGroup, MUIA_Group_SameWidth, TRUE,
                Child, s3_box(p, "Handshake", 11005, "Handshaking", (const char *const *)s3_hs_lab, NULL),
                Child, s3_box(p, "Parity", 11006, "Parity", (const char *const *)s3_par_lab, NULL),
                End,
            Child, VGroup,
                Child, HGroup, MUIA_Group_SameWidth, TRUE,
                    Child, s3_box(p, "BitsPerChar", 11007, "Bits/Char", (const char *const *)s35_bits_tr,
                                  s3_bits_lab),
                    Child, s3_box(p, "StopBits", 11008, "Stop Bits", (const char *const *)s35_stop_tr,
                                  s3_stop_lab),
                    End,
                Child, HGroup, Child, lu, Child, s35_unit, End,
                End,
            End,
        Child, VSpace(0),
        End;
}
#else
/* one mx column: its title (catalog, drawn by 0x1598 above the buttons) and the buttons */
static Object *s3_mx(Page *p, const char *key, LONG id, const char *def, const char *const *labels,
                     const char *const *vals)
{
    return VGroup, MUIA_HorizWeight, 0,
        Child, TextObject, MUIA_Text_Contents, (ULONG)TR(id, def), End,
        Child, radio(p, key, NULL, labels, vals, 0),
        Child, VSpace(0),
        End;
}

/* the window of 0x12c0 (470 x 143, topaz 8): two sliders at y 5 and 17, four mx gadgets at y 51 with their
 * titles above, Save/Use/Cancel at y 126 (UniPrefs' own row) */
static Object *serial3_page(Page *p)
{
    Object *l0, *l1, *r0, *r1;
    p->wintitle = TR(11000, "Serial Preferences");
    if (!s3_tr_done) { TRL(s3_hs_lab, s3_hs_id); TRL(s3_par_lab, s3_par_id); s3_tr_done = 1; }
    r0 = s3_slider_row(p, 0, "BaudRate", &l0, 11003, "Baud Rate:        ");
    r1 = s3_slider_row(p, 1, "InputBuffer", &l1, 11004, "Input Buffer Size:        ");
    return VGroup,
        Child, ColGroup(2),
            Child, l0, Child, r0,
            Child, l1, Child, r1,
            End,
        Child, VSpace(4),
        Child, HGroup,
            Child, HSpace(0),
            Child, s3_mx(p, "Handshake", 11005, "Handshaking", (const char *const *)s3_hs_lab, NULL),
            Child, HSpace(0),
            Child, s3_mx(p, "Parity", 11006, "Parity", (const char *const *)s3_par_lab, NULL),
            Child, HSpace(0),
            Child, s3_mx(p, "BitsPerChar", 11007, "Bits/Char", s3_bits_lab, s3_bits_lab),
            Child, HSpace(0),
            Child, s3_mx(p, "StopBits", 11008, "Stop Bits", s3_stop_lab, s3_stop_lab),
            Child, HSpace(0),
            End,
        Child, VSpace(0),
        End;
}
#endif

static void serial3_exit(void)
{
    s3_b[0] = s3_b[1] = NULL;
    s3_sl[0] = s3_sl[1] = s3_tx[0] = s3_tx[1] = NULL;
#if SERIAL_OS == 35
    s35_unit = NULL;
#endif
}
#endif

/* what the two descriptors share: the editor's file handling (spec "Load and save"): Save = ENVARC then ENV,
 * stops at the first failure (0x9c2); Use = ENV (0x9f0); Restore = the state at start-up (0xa6c); Last
 * Saved without the file = an error, nothing changed (0xa58); a SERL shorter than 34 bytes = an IFF error
 * (0x11c8); file requester titles 11001/11002 (0x1064, 0x109c) */
#if SERIAL3_314
#define SERIAL3_FILE "Serial.prefs"     /* 45.3 opens "ENV:Sys/Serial.prefs" (0x6f6, 0x742): the name it creates */
#else
#define SERIAL3_FILE "serial.prefs"
#endif
#if SERIAL_OS == 35
/* 44.12: ENV:Sys/serial.prefs / ENVARC:Sys/serial.prefs (0x25b8, 0x25cd); its reader 0xb02 refuses a PRHD whose
 * version byte is not 0 (0xc22) and a short SERL (0x2492, an IFF error); its writer 0xcbc clears e on ENVARC
 * and Save As files only (0xdcc: mode != 0), not on ENV:; no fix-up after a load */
#define SERIAL3_FLAGS MF_SIZE_ERROR | MF_EXT
#define SERIAL3_XFLAGS XF_F35_READER
#define SERIAL3_AFTERLOAD
#else
#define SERIAL3_FLAGS MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_AFTERLOAD | MF_EXT
#define SERIAL3_XFLAGS XF_OS3X_READER
#define SERIAL3_AFTERLOAD , .after_load = serial3_after_load
#endif
#define SERIAL3_COMMON \
    .kind = MK_IFF, .file = SERIAL3_FILE, .editor = "SYS:Prefs/Serial", \
    .mflags = SERIAL3_FLAGS, .xflags = SERIAL3_XFLAGS, \
    .cat_load = 11001, .cat_save = 11002, .txt_load = "Load Serial Preferences", \
    .txt_save = "Save Serial Preferences", \
    .chunks = serl_ch, .nchunks = SIZEOF(serl_ch), .keys = serl_keys, .nkeys = SIZEOF(serl_keys), \
    .init = serial3_init, \
    .page = PAGE(serial3_page), .wintitle = "Serial Preferences", .after = AFTER(serial3_after), \
    .exit = EXIT(serial3_exit) SERIAL3_AFTERLOAD
