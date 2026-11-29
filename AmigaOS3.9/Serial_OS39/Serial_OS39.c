/* Serial - Serial.prefs: unit 0 settings; page like the installed Serial editor ("Serial V1.0", Dirk Tietke, MUI,
 * Blitz Basic). Offsets: its code hunk 0; docs/serial-os39-spec-2026-11-24.md. */
#include "kit.h"

/* ---- Serial (serial.prefs, SERL) ---------------------------------------- */

static const char *const hshake_names[] = { "XON", "RTS", "None", NULL };
static const char *const parity_names[] = { "None", "Even", "Odd", "Mark", "Space", NULL };

static const PChunkSel serl_ch[] = { { PF_ID('S','E','R','L'), 34, 0, 0, 0 } };
static const Key serl_keys[] = {
    /* the number gadgets take digits only, 9 at most (0x40f6, 0x4148): 0..999999999 */
    { .name = "BaudRate", .label = "Baud rate", .type = KT_INT, .off = 16, .size = 4, .min = 0, .max = 999999999 },
    { .name = "InputBuffer", .label = "Input buffer (bytes)", .type = KT_INT, .off = 20, .size = 4, .min = 0, .max = 999999999 },
    { .name = "Handshake", .label = "Handshaking", .type = KT_ENUM, .off = 28, .size = 1, .names = hshake_names, .min = NOR },
    { .name = "Parity", .label = "Parity", .type = KT_ENUM, .off = 30, .size = 1, .names = parity_names, .min = NOR },
    { .name = "BitsPerChar", .label = "Bits per character", .type = KT_INT, .off = 31, .size = 1, .min = 7, .max = 8 },
    { .name = "StopBits", .label = "Stop bits", .type = KT_INT, .off = 32, .size = 1, .min = 1, .max = 2 },
};

/* Serial V1.0's defaults (its 0xfb0): 9600, buffer 512, XON/XOFF, 8N1 */
static void serial_init(PFile *pf)
{
    u8 *d = pf_need(pf, &serl_ch[0], NULL);
    if (!d) return;
    d[18] = 0x25; d[19] = 0x80;        /* 9600 */
    d[22] = 2;                          /* InputBuffer 512 */
    d[26] = 2;                          /* OutputBuffer 512 */
    d[28] = 0; d[30] = 0; d[31] = 8; d[32] = 1;   /* XON/XOFF, no parity, 8 bits, 1 stop */
}

/* what Serial V1.0 writes (0xc72): a cleared buffer (0xc94) with the six gadget values, OutputBuffer 512 (0xe60) and
 * nothing else; its Unit0Map 1 (0xdf4) goes into the freed property of the last read instead (bug 1). Done after
 * every read so that Save/Use from the page or the CLI write those bytes. */
static void serial_after_load(PFile *pf)
{
    u8 *d = pf_find(pf, &serl_ch[0], NULL);
    if (d) {
        memset(d, 0, 16);                     /* Reserved, Unit0Map */
        d[24] = d[25] = 0; d[26] = 2; d[27] = 0;   /* OutputBuffer 512 */
        d[29] = 0;                            /* OutputHandshake */
        d[33] = 0;
    }
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* Serial V1.0 takes these texts from it by these numbers */

/* ---- Serial ------------------------------------------------------------- */

/* the presets of Serial V1.0 (0x187a, 0x18e2) */
static const char *const baud_rates[] = { "2400", "4800", "9600", "12000", "14400", "16800", "19200", "28800",
                                          "33600", "64000", "76800", "115200", "230400", NULL };
static const char *const buf_sizes[] = { "512", "1024", "2048", "4096", "8192", "16384", "32768", "65536",
                                         "131072", "262144", NULL };
static const char *hs_lab[] = { "XON/XOFF", "RTS/CTS", "None", NULL };
static const char *par_lab[] = { "None", "Even", "Odd", "Mark", "Space", NULL };
static const LONG par_lab_id[] = { 11013, 11014, 11015, 11016, 11017, 0 };
static const char *const bits_val[] = { "7", "8", NULL };
static const char *const stop_val[] = { "1", "2", NULL };
static const char *bits_lab[3], *stop_lab[3];
static char bits_pad[48], stop_pad[48];
static int tr_done;

/* its number fields (0x4098): MUIO_String with MaxLen 10 (9 digits), digits only, a MUIO_PopButton */
static Object *pop_number(Page *p, const char *key, const char *const *choices)
{
    Object *s = StringObject, StringFrame, MUIA_String_MaxLen, 10, MUIA_String_Accept, "0123456789",
        MUIA_CycleChain, 1, End;
    Object *pop = PoplistObject,
        MUIA_Popstring_String, s,
        MUIA_Popstring_Button, PopButton(MUII_PopUp),
        MUIA_Poplist_Array, choices,
        End;
    bind(p, key, s, AD_STRING, NULL);
    return pop;
}

/* its radios (0x4214): MUIO_Radio, a group frame with the title, in the cycle chain */
static Object *radio_framed(Page *p, const char *key, const char *title, const char *const *labels,
                            const char *const *vals)
{
    Object *r = radio(p, key, title, labels, vals, 0);
    if (r) set(r, MUIA_CycleChain, 1);
    return r;
}

/* its labels (0x4318): a plain Text, no frame, window background, SetMin, as wide as the Input Buffer Size label
 * (0x2186, 0x21aa) */
static Object *label_text(const char *text, const char *width)
{
    return TextObject, MUIA_Background, MUII_WindowBack, MUIA_Frame, MUIV_Frame_None, MUIA_Text_Contents, text,
        MUIA_Text_SetMin, TRUE, MUIA_FixWidthTxt, width, End;
}

/* a label from the catalog, cut at its first ':' as Serial V1.0 cuts it (0x1ebc, 0x1f1c; bug 5) */
static const char *cut_label(LONG id, const char *def)
{
    static char buf[2][64];
    static int n;
    char *b = buf[n++ & 1], *c;
    snprintf(b, 64, "%s", TR(id, def));
    if ((c = strchr(b, ':')) != NULL) *c = 0;
    return b;
}

/* the page (0x1ebc..0x2272): two framed column groups on the group background (0x39de: 0x212e, 0x2154); the first
 * of 2 columns: label, number; the second of 8: each radio followed by an empty Rectangle (0x42a2) */
static Object *page_serial(Page *p)
{
    static char ibs[64];                       /* kept: MUIA_FixWidthTxt is read at every layout */
    const char *bits_t, *stop_t;
    p->wintitle = TR(11000, "Serial Preferences");
    bits_t = TR(11007, "Bits/Char");
    stop_t = TR(11008, "Stopbits");
    if (!tr_done) {
        TRL(par_lab, par_lab_id);
        /* "7" and "1" padded with as many spaces as the title's length + 3 (0x177a, 0x17fa) */
        snprintf(bits_pad, sizeof(bits_pad), "7%*s", (int)strlen(bits_t) + 3, "");
        snprintf(stop_pad, sizeof(stop_pad), "1%*s", (int)strlen(stop_t) + 3, "");
        bits_lab[0] = bits_pad; bits_lab[1] = "8";
        stop_lab[0] = stop_pad; stop_lab[1] = "2";
        tr_done = 1;
    }
    snprintf(ibs, sizeof(ibs), "%s", cut_label(11004, "Input Buffer Size:"));
    return VGroup,
        Child, ColGroup(2), GroupFrame, MUIA_Background, MUII_GroupBack,
            Child, label_text(cut_label(11003, "Baud Rate:"), ibs), Child, pop_number(p, "BaudRate", baud_rates),
            Child, label_text(ibs, ibs), Child, pop_number(p, "InputBuffer", buf_sizes),
            End,
        Child, ColGroup(8), GroupFrame, MUIA_Background, MUII_GroupBack,
            Child, radio_framed(p, "Handshake", TR(11005, "Handshaking"), hs_lab, NULL),
            Child, RectangleObject, End,
            Child, radio_framed(p, "Parity", TR(11006, "Parity"), par_lab, NULL),
            Child, RectangleObject, End,
            Child, radio_framed(p, "BitsPerChar", bits_t, bits_lab, bits_val),
            Child, RectangleObject, End,
            Child, radio_framed(p, "StopBits", stop_t, stop_lab, stop_val),
            Child, RectangleObject, End,
            End,
        End;
}

#endif

static const Module mod = {
    .name = "Serial_OS39", .title = "Serial", .version = "0.7", .kind = MK_IFF,
    .mflags = MF_ENVFIRST | MF_NOSTOP | MF_NOPROTECT | MF_RESTORE_ENV | MF_MISS_DEF | MF_NOICON | MF_ASL_PLAIN | MF_PRHD_ANY
              | MF_AFTERLOAD | MF_EXT, .xflags = XF_PRHD_SHORT, /* PRHD found by FindProp, never looked at (0xa72) */
    .cat_load = 11001, .cat_save = 11002, .txt_load = "Load Serial Preferences", .txt_save = "Save Serial Preferences", .file = "Serial.prefs",
    .editor = "SYS:Prefs/Serial",
    .chunks = serl_ch, .nchunks = SIZEOF(serl_ch),
    .keys = serl_keys, .nkeys = SIZEOF(serl_keys),
    .init = serial_init,
    .categories = AP_CATEGORY_OS39,      /* a base AmigaOS editor: that category only */
    .page = PAGE(page_serial), .wintitle = "Serial Preferences",
    .after_load = serial_after_load,
};

AP_INFO_OS("Renaud Schweingruber",
        "Serial V1.0 (Dirk Tietke)",
        "Serial port unit 0: baud rate, buffer size, data bits, parity, stop bits and handshake (Serial.prefs).",
           "AmigaOS 3.9")
AP_MODULE(mod, Serial_OS39, "0.7 (25.11.2026)")
