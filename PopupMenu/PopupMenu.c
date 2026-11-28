/* PopupMenu - ENV:PopupMenu.cfg (raw "PMNU" structure, not IFF) for popupmenu.library; page like
 * PopupMenuPrefs_MUI 0.9.1 (18.12.99, Henrik Isaksson). docs/popupmenu-spec-2026-11-24.md has the editor's
 * behaviour with its code offsets (C:x = code hunk 0, D:x = data hunk 1).
 *
 * The file is the editor's 912-byte structure ('PMNU', UWORD 13, UWORD 0, then the settings), followed for the
 * two MagicMenu image sets by their image block, then "\n$VER: PopupMenuPrefs_MUI 0.9.1 (18.12.99)\n" and the
 * text popupmenu.library's LVO -126 returns. The two image sets (table + block) and the colour tables are copied
 * from the editor (popupmenu_sets.h, pm_cols); the pictures are UniPrefs' own (tools/popupmenu_art.py ->
 * popupmenu_art.h). After each ENV: write the library's LVO -132 is called (no arguments), as the editor does.
 * pm_parse/pm_fix/pm_build are pure and host-tested.
 *
 * Original bugs not copied (spec section 7): 1 two words written from gadgets never created (kept as read);
 * 2 System and No Images swapped when a file is read back; 3 Load... takes any file, with no 'PMNU' check;
 * 4 Load... replaces what Cancel puts back; 5 colours not shown again after Load...; 6 the toggle groups can be
 * left with nothing selected; 7 Cancel rewrites ENV: (creates it with defaults when there was none);
 * 8 a failed write quits silently; 9 a short file leaves stack garbage in the structure;
 * 10 "V5 or higher" message while V9 is asked.
 */
#include "kit.h"

#define PM_SIZE 0x390
#define PM_SET8 1217        /* D:0x2e  = 600-byte table + 64 + 553 bytes of images ('8': MagicMenu2 8 pixels) */
#define PM_SET1 1493        /* D:0x4f0 = 600-byte table + 64 + 829 bytes of images ('1': MagicMenu2 11 pixels) */
#define PM_TABLE 600

/* field offsets in the structure (C:0x2a0 defaults, C:0xf56 gadgets -> structure, C:0x1394 back) */
enum {
    O_VER = 0x04, O_DELAY = 0x0a, O_SAMEH = 0x0e, O_SEPOLD = 0x10, O_SELITEM = 0x12, O_ZERO18 = 0x18,
    O_DRIPENS = 0x1a, O_PENS = 0x1c, O_ZEROC4 = 0xc4, O_IMGB = 0xc6, O_IMGA = 0xca, O_IMGC = 0xce,
    O_SHADOWS = 0xd2, O_WINDOWS = 0xd4, O_PREC = 0xd6, O_BORDER = 0xda, O_IMGD = 0xdc, O_IMGNAME = 0xe0,
    O_TABLE = 0x110, O_STICKY = 0x368, O_TFLAGS = 0x36a, O_REALSH = 0x36c, O_XSPACE = 0x36e, O_YSPACE = 0x36f,
    O_XOFF = 0x370, O_YOFF = 0x371, O_IFLAGS = 0x372, O_APPEAR = 0x374, O_MODE = 0x376, O_INTER = 0x37a,
    O_TDISP = 0x37b, O_SHR = 0x37c
};
#define IMGNAME_LEN 48
#define STYLE_MASK 0x1487u   /* 1 centred, 2 underlined, 4 bold, 0x80 shadowed, 0x400 embossed, 0x1000 outlined */

static u32 g32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static u16 g16(const u8 *b) { return (u16)(b[0] << 8 | b[1]); }
static void p32(u8 *b, u32 v) { b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }
static void p16(u8 *b, u16 v) { b[0] = (u8)(v >> 8); b[1] = (u8)v; }

/* the palette's defaults (D:0x14a8: pen 2..9, 32-bit R, G, B), copied into the structure by every Save */
static const u32 pm_defpens[8][3] = {
    { 0, 0, 0 }, { 0xffffffffUL, 0xffffffffUL, 0xffffffffUL }, { 0, 0, 0 }, { 0xffffffffUL, 0, 0 },
    { 0, 0, 0 }, { 0x88888888UL, 0x88888888UL, 0x88888888UL }, { 0xffffffffUL, 0xffffffffUL, 0 }, { 0, 0, 0 }
};

/* image set: 0 System, 1 MagicMenu2 8 pixels, 2 MagicMenu2 11 pixels, 3 <User>, 4 No Images (C:0x1000) */
void pm_set_image(u8 *s, int i)
{
    static const char user[18] = "User: <No images>";   /* D:0x1848, 18 bytes with the NUL (C:0x1086) */
    u32 a = 100, b = 101, c = 102, d = 103;
    switch (i) {
    case 0: s[O_IMGNAME] = 's'; a = 0; b = 50; c = 0; d = 4; break;
    case 1: s[O_IMGNAME] = '8'; break;
    case 2: s[O_IMGNAME] = '1'; break;
    case 3: memcpy(s + O_IMGNAME, user, sizeof user); break;
    default: s[O_IMGNAME] = 'n'; a = b = c = d = 50; break;
    }
    p32(s + O_IMGA, a); p32(s + O_IMGB, b); p32(s + O_IMGC, c); p32(s + O_IMGD, d);
}

/* C:0x1528, with bug 2 fixed: 's' = System, 'n' = No Images (the editor showed them swapped) */
int pm_image(const u8 *s)
{
    switch (s[O_IMGNAME]) {
    case '8': return 1;
    case '1': return 2;
    case 'U': return 3;
    case 'n': return 4;
    default: return 0;
    }
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* what one pass through the editor's gadgets makes of a structure (C:0x1394 then C:0xf56): booleans 0/1,
 * sliders in their ranges, toggles to a shown value, style words with their constant bits, image ids */
void pm_fix(u8 *s)
{
    static const int bools[] = { O_SAMEH, O_SEPOLD, O_DRIPENS, O_SHADOWS, O_WINDOWS, O_STICKY, O_REALSH };
    u32 i;
    long pr;
    p32(s + O_DELAY, (u32)clampi((int)(s32)g32(s + O_DELAY), 0, 10));
    for (i = 0; i < SIZEOF(bools); i++) p16(s + bools[i], g16(s + bools[i]) != 0);
    if (s[O_SELITEM] > 2) s[O_SELITEM] = 2;              /* no toggle shown: the editor wrote 2 */
    if (g16(s + O_BORDER) > 5) p16(s + O_BORDER, 0);      /* no toggle shown: the editor wrote 0 */
    p16(s + O_ZERO18, 0);
    p16(s + O_ZEROC4, 0);
    pm_set_image(s, pm_image(s));
    pr = (long)(s32)g32(s + O_PREC);                      /* D:0x1612 {-1, 0, 16, 32}; else the cycle's 0 */
    if (pr != 0 && pr != 16 && pr != 32) p32(s + O_PREC, 0xffffffffUL);
    p16(s + O_TFLAGS, (u16)(0x8040 | (g16(s + O_TFLAGS) & STYLE_MASK)));
    p16(s + O_IFLAGS, (u16)(0x8000 | (g16(s + O_IFLAGS) & STYLE_MASK)));
    if (g16(s + O_APPEAR) > 1) p16(s + O_APPEAR, 0);      /* OPEN: MUI with an out-of-range Cycle_Active */
    if (s[O_MODE] > 2) s[O_MODE] = 0;
    for (i = O_XSPACE; i <= O_YOFF; i++) s[i] = (u8)clampi(s[i], 0, 10);
    s[O_INTER] = (u8)clampi(s[O_INTER], 0, 10);
    s[O_TDISP] = (u8)(signed char)clampi((signed char)s[O_TDISP], -5, 5);
    for (i = O_SHR; i < O_SHR + 3; i++) s[i] = (u8)(signed char)clampi((signed char)s[i], -100, 100);
}

/* a new structure as the editor starts without a file and writes it unchanged: the data hunk's
 * 'PMNU', 13 (D:0xac6), C:0x2a0's values, the palette's colours and the gadgets' pass (pm_fix) */
void pm_defaults(u8 *s)
{
    int i, k;
    memset(s, 0, PM_SIZE);
    memcpy(s, "PMNU", 4);
    p16(s + O_VER, 13);
    s[O_SELITEM] = 1;                                     /* Raised */
    p16(s + O_DRIPENS, 1);
    p32(s + O_IMGB, 1); p32(s + O_IMGC, 2); p32(s + O_IMGD, 4);
    p16(s + O_WINDOWS, 1);
    p16(s + O_BORDER, 4);
    s[O_XSPACE] = 2; s[O_YSPACE] = 2;
    s[O_INTER] = 4;
    s[O_SHR] = s[O_SHR + 1] = s[O_SHR + 2] = 0xf0;        /* -16 % */
    for (i = 0; i < 8; i++)
        for (k = 0; k < 3; k++) p32(s + O_PENS + (i + 2) * 12 + k * 4, pm_defpens[i][k]);
    p32(s + O_PREC, 0);                                   /* Image: the cycle shows entry 1 for 0 */
    pm_fix(s);
}

/* the first 912 bytes of a file (C:0x4de, C:0xc0e): 'PMNU' required; bug 9: a short file is completed
 * from the defaults. 0 = read, -1 = not a PopupMenu file */
int pm_parse(const u8 *b, u32 len, u8 *s)
{
    if (len < 4 || memcmp(b, "PMNU", 4)) return -1;
    pm_defaults(s);
    memcpy(s, b, len < PM_SIZE ? len : PM_SIZE);
    return 0;
}

/* the file as C:0x338 writes it: header, set table (into the structure too, as the editor does), structure,
 * image block, then "\n%s\n%s" of the editor's $VER string and the library's text. set8/set1 are the data
 * hunk's 1217/1493 bytes; NULL when the needed one is not at hand (then no file) */
u8 *pm_build(u8 *s, const u8 *set8, const u8 *set1, const char *libtext, u32 *olen)
{
    static const char ver[] = "$VER: PopupMenuPrefs_MUI 0.9.1 (18.12.99)";   /* D:0x0 via D:0x2a */
    const u8 *set = NULL;
    u32 blk = 0, tl, n;
    u8 *o;
    memcpy(s, "PMNU", 4);
    p16(s + O_VER, 13);
    p16(s + 6, 0);
    if (s[O_IMGNAME] == '8') { set = set8; blk = PM_SET8 - PM_TABLE; if (!set) return NULL; }
    if (s[O_IMGNAME] == '1') { set = set1; blk = PM_SET1 - PM_TABLE; if (!set) return NULL; }
    if (set) memcpy(s + O_TABLE, set, PM_TABLE);
    if (!libtext) libtext = "";
    tl = 1 + (u32)strlen(ver) + 1 + (u32)strlen(libtext);
    n = PM_SIZE + blk + tl;
    if (!(o = malloc(n + 1))) return NULL;
    memcpy(o, s, PM_SIZE);
    if (set) memcpy(o + PM_SIZE, set + PM_TABLE, blk);
    snprintf((char *)o + PM_SIZE + blk, tl + 1, "\n%s\n%s", ver, libtext);
    *olen = n;
    return o;
}

/* host tests: a file read, passed through the gadgets and written as the editor writes it */
u8 *pm_rebuild(const u8 *b, u32 len, const u8 *set8, const u8 *set1, const char *libtext, u32 *olen)
{
    u8 s[PM_SIZE];
    if (pm_parse(b, len, s)) return NULL;
    pm_fix(s);
    return pm_build(s, set8, set1, libtext, olen);
}
u8 *pm_default_file(const char *libtext, u32 *olen)
{
    u8 s[PM_SIZE];
    pm_defaults(s);
    return pm_build(s, NULL, NULL, libtext, olen);
}

#ifndef AP_NO_GUI

#include "popupmenu_art.h"
#include "popupmenu_sets.h"

#define ENVFILE "ENV:PopupMenu.cfg"
#define ARCFILE "ENVARC:PopupMenu.cfg"

static struct Library *PMBase;
static u8 cur[PM_SIZE], start[PM_SIZE];
static u8 *start_file;              /* ENV:PopupMenu.cfg as it was at start (Test undone with it) */
static u32 start_len;
static int start_had, tested, built, quiet;
static const u8 *const set8 = pm_set8, *const set1 = pm_set1;

/* popupmenu.library: LVO -126 returns the text the editor writes at the end of the file (C:0x43a),
 * LVO -132 is called with no arguments after ENV: was written (C:0x5254, 0x5268, 0x52c0, 0x5458) */
static const char *pm_text(void)
{
    register const char *r __asm("d0");
    register struct Library *b __asm("a6") = PMBase;
    __asm volatile("jsr -126(a6)" : "=r"(r) : "r"(b) : "d1", "a0", "a1", "memory");
    return r;
}
static void pm_reload(void)
{
    register struct Library *b __asm("a6") = PMBase;
    __asm volatile("jsr -132(a6)" : : "r"(b) : "d0", "d1", "a0", "a1", "memory");
}

static void tell(const char *s)
{
    MUI_Request(app, win, 0, (STRPTR)"PopupMenu", (STRPTR)"OK", (STRPTR)"%s", (ULONG)s);
}

/* ---- gadgets ------------------------------------------------------------------------------- */

static Object *lv, *pages, *pal_box, *pal, *c_dri, *sl_delay, *c_sameh, *c_shadows, *c_sticky, *cy_img, *b_load;
static Object *t_border[6], *t_sel[3], *t_sep[2], *sl_sp[6], *c_title[6], *c_item[6], *cy_mode, *cy_appear;
static Object *cy_prec, *c_windows, *c_realsh, *g_shint, *sl_sh[3];
static struct MUI_Palette_Entry pal_e[9];
static const char *pal_names[9];

/* the Info page (the editor's text at D:0x1944, in UniPrefs' words) */
#define PM_INFO "\33cPopupMenu Preferences, version 0.9\n\n" \
                "\xa9 1998-2000 Henrik Isaksson\n" \
                "E-mail: popupmenu@boing.nu\n" \
                "Web site: popupmenu.amiga.tm"

static const u16 style_bit[6] = { 1, 0x80, 2, 0x1000, 4, 0x400 };    /* the Text page's order (0x2ee4-0x32ae) */
static const int sp_off[6] = { O_XSPACE, O_YSPACE, O_XOFF, O_YOFF, O_INTER, O_TDISP };

static LONG getv(Object *o, ULONG a) { LONG v = 0; get(o, a, &v); return v; }

static void pens_to_entries(void)
{
    int i;
    for (i = 0; i < 8; i++) {
        pal_e[i].mpe_ID = i + 2;
        pal_e[i].mpe_Red = g32(cur + O_PENS + (i + 2) * 12);
        pal_e[i].mpe_Green = g32(cur + O_PENS + (i + 2) * 12 + 4);
        pal_e[i].mpe_Blue = g32(cur + O_PENS + (i + 2) * 12 + 8);
        pal_e[i].mpe_Group = i + 1;
    }
    pal_e[8].mpe_ID = MUIV_Palette_Entry_End;
}
static void entries_to_pens(void)          /* C:0xe72, done by every Save/Use/Test (C:0x1100) */
{
    int i;
    for (i = 0; i < 8; i++) {
        p32(cur + O_PENS + (i + 2) * 12, pal_e[i].mpe_Red);
        p32(cur + O_PENS + (i + 2) * 12 + 4, pal_e[i].mpe_Green);
        p32(cur + O_PENS + (i + 2) * 12 + 8, pal_e[i].mpe_Blue);
    }
}
static Object *new_palette(void)
{
    return MUI_NewObject((STRPTR)MUIC_Palette, MUIA_Palette_Entries, (ULONG)pal_e, MUIA_Palette_Names, (ULONG)pal_names,
                         MUIA_Palette_Groupable, TRUE, MUIA_Disabled, g16(cur + O_DRIPENS) != 0, TAG_DONE);
}
/* bug 5: the palette shows the colours of each new state (Open, Reset, Last Saved, Restore) */
static void palette_again(void)
{
    Object *n;
    pens_to_entries();
    if (!pal_box || !(n = new_palette())) return;
    DoMethod(pal_box, MUIM_Group_InitChange);
    DoMethod(pal_box, OM_REMMEMBER, (ULONG)pal);
    MUI_DisposeObject(pal);
    DoMethod(pal_box, OM_ADDMEMBER, (ULONG)(pal = n));
    DoMethod(pal_box, MUIM_Group_ExitChange);
}

static void radio_show(Object **t, int n, int v)
{
    int i;
    for (i = 0; i < n; i++) nnset(t[i], MUIA_Selected, i == v);
}

static void show(void)                     /* C:0x1394 */
{
    int i;
    u16 tf = g16(cur + O_TFLAGS), itf = g16(cur + O_IFLAGS);
    quiet = 1;
    nnset(sl_delay, MUIA_Numeric_Value, (LONG)g32(cur + O_DELAY));
    nnset(c_sameh, MUIA_Selected, g16(cur + O_SAMEH) != 0);
    radio_show(t_sep, 2, g16(cur + O_SEPOLD) ? 1 : 0);
    radio_show(t_sel, 3, cur[O_SELITEM]);
    nnset(c_dri, MUIA_Selected, g16(cur + O_DRIPENS) != 0);
    nnset(c_sticky, MUIA_Selected, g16(cur + O_STICKY) != 0);
    nnset(cy_img, MUIA_Cycle_Active, pm_image(cur));
    set(b_load, MUIA_Disabled, pm_image(cur) != 3);
    nnset(c_shadows, MUIA_Selected, g16(cur + O_SHADOWS) != 0);
    nnset(c_windows, MUIA_Selected, g16(cur + O_WINDOWS) != 0);
    {
        s32 pr = (s32)g32(cur + O_PREC);
        nnset(cy_prec, MUIA_Cycle_Active, pr == 0 ? 1 : pr == 16 ? 2 : pr == 32 ? 3 : 0);
    }
    radio_show(t_border, 6, g16(cur + O_BORDER));
    for (i = 0; i < 6; i++) {
        nnset(c_title[i], MUIA_Selected, (tf & style_bit[i]) != 0);
        nnset(c_item[i], MUIA_Selected, (itf & style_bit[i]) != 0);
    }
    nnset(c_realsh, MUIA_Selected, g16(cur + O_REALSH) != 0);
    set(g_shint, MUIA_Disabled, g16(cur + O_REALSH) == 0);
    for (i = 0; i < 6; i++) nnset(sl_sp[i], MUIA_Numeric_Value, i == 5 ? (LONG)(signed char)cur[sp_off[i]] : (LONG)cur[sp_off[i]]);
    for (i = 0; i < 3; i++) nnset(sl_sh[i], MUIA_Numeric_Value, (LONG)(signed char)cur[O_SHR + i]);
    nnset(cy_appear, MUIA_Cycle_Active, g16(cur + O_APPEAR));
    nnset(cy_mode, MUIA_Cycle_Active, cur[O_MODE]);
    quiet = 0;
}

enum { G_DELAY, G_SAMEH, G_DRI, G_SHADOWS, G_STICKY, G_IMG, G_LOAD, G_BORDER = 10, G_SEL = 20, G_SEP = 30,
       G_SP = 40, G_TITLE = 50, G_ITEM = 60, G_MODE = 70, G_APPEAR, G_PREC, G_WINDOWS, G_REALSH, G_SH = 80, G_TEST = 90 };

static void set16(int off, int v) { p16(cur + off, (u16)v); }

/* a toggle of a group pressed: the others off (0x4820-0x5118); bug 6: pressing the selected one keeps it */
static void toggle(Object **t, int n, int k, int on, int off, int width)
{
    int i;
    if (!on) { nnset(t[k], MUIA_Selected, TRUE); return; }
    for (i = 0; i < n; i++) if (i != k) nnset(t[i], MUIA_Selected, FALSE);
    if (width == 1) cur[off] = (u8)k; else set16(off, k);
}

static void style(int base, Object **c, int k, int on)
{
    u16 f = g16(cur + base);
    if (on) {
        f |= style_bit[k];
        if (k == 1 || k == 3 || k == 5) {            /* Shadowed, Outlined, Embossed exclude each other (0x4f08-0x5118) */
            int i;
            for (i = 1; i < 6; i += 2)
                if (i != k) { f &= (u16)~style_bit[i]; nnset(c[i], MUIA_Selected, FALSE); }
        }
    } else f &= (u16)~style_bit[k];
    p16(cur + base, f);
}

static const char *write_pm(Page *p, int archive);

HOOK(gad_func)
{
    int g = (int)args[0];
    LONG v;
    (void)h;
    if (quiet) return 0;
    v = g == G_IMG || g == G_MODE || g == G_APPEAR || g == G_PREC ? getv(o, MUIA_Cycle_Active)
      : (g >= G_SP && g < G_SP + 6) || (g >= G_SH && g < G_SH + 3) || g == G_DELAY ? getv(o, MUIA_Numeric_Value)
      : getv(o, MUIA_Selected);
    if (g >= G_BORDER && g < G_BORDER + 6) toggle(t_border, 6, g - G_BORDER, v, O_BORDER, 2);
    else if (g >= G_SEL && g < G_SEL + 3) toggle(t_sel, 3, g - G_SEL, v, O_SELITEM, 1);
    else if (g >= G_SEP && g < G_SEP + 2) toggle(t_sep, 2, g - G_SEP, v, O_SEPOLD, 2);
    else if (g >= G_SP && g < G_SP + 6) cur[sp_off[g - G_SP]] = (u8)v;
    else if (g >= G_TITLE && g < G_TITLE + 6) style(O_TFLAGS, c_title, g - G_TITLE, v);
    else if (g >= G_ITEM && g < G_ITEM + 6) style(O_IFLAGS, c_item, g - G_ITEM, v);
    else if (g >= G_SH && g < G_SH + 3) cur[O_SHR + g - G_SH] = (u8)v;
    else switch (g) {
    case G_DELAY: p32(cur + O_DELAY, (u32)v); break;
    case G_SAMEH: set16(O_SAMEH, v != 0); break;
    case G_DRI: set16(O_DRIPENS, v != 0); set(pal, MUIA_Disabled, v != 0); break;   /* 0x4612 */
    case G_SHADOWS: set16(O_SHADOWS, v != 0); break;
    case G_STICKY: set16(O_STICKY, v != 0); break;
    case G_IMG: pm_set_image(cur, (int)v); set(b_load, MUIA_Disabled, v != 3); break;   /* 0x4672-0x475e */
    case G_LOAD: tell("This function is not implemented yet!"); break;                  /* 0x520c */
    case G_MODE: cur[O_MODE] = (u8)v; break;
    case G_APPEAR: set16(O_APPEAR, (int)v); break;
    case G_PREC: { static const s32 t[4] = { -1, 0, 16, 32 }; p32(cur + O_PREC, (u32)t[v & 3]); break; }
    case G_WINDOWS: set16(O_WINDOWS, v != 0); break;
    case G_REALSH: set16(O_REALSH, v != 0); set(g_shint, MUIA_Disabled, v == 0); break;  /* 0x47c0 */
    case G_TEST: {                                                                       /* 0x5248 */
        const char *e = write_pm(NULL, -1);
        if (e) tell(e);
        break;
    }
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

static void watch(Object *o, ULONG attr, int g)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
}

static Object *check(const char *label, const char *help, int g, Object **out)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    *out = c;
    if (help) set(c, MUIA_ShortHelp, (ULONG)help);
    set(c, MUIA_CycleChain, 1);
    watch(c, MUIA_Selected, g);
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(0), End;
}

static Object *bar(const char *t)
{
    return RectangleObject, MUIA_Rectangle_HBar, TRUE, MUIA_Rectangle_BarTitle, (ULONG)t, MUIA_FixHeightTxt, (ULONG)t, End;
}

/* the pictures (C:0x54a4, 0x5584, 0x5664, 0x571e): UniPrefs' own, pm_pics in popupmenu_art.h. Their colour
 * tables (32-bit R, G, B) are copied from PopupMenuPrefs_MUI 0.9.1 (SYS:Prefs/PopupMenu, DATA hunk 1): 0x3424
 * (4 colours, pictures 0-5), 0x4508 (6-11), 0x5608 (12-14), 0x5caa (15-16, the same as 0x4508). */
#define PMC16(c0r, c0g, c0b, c1r, c1g, c1b, c2r, c2g, c2b, c3r, c3g, c3b, c4r, c4g, c4b) \
    { c0r, c0g, c0b, c1r, c1g, c1b, c2r, c2g, c2b, c3r, c3g, c3b, c4r, c4g, c4b, \
      0x9e9e9e9eUL, 0xa2a2a2a2UL, 0xffffffffUL, 0xb6b6b6b6UL, 0xb6b6b6b6UL, 0, 0xbabababaUL, 0xbabababaUL, \
      0xb2b2b2b2UL, 0xffffffffUL, 0xffffffffUL, 0, 0xcacacacaUL, 0, 0, 0xdfdfdfdfUL, 0, 0, 0xffffffffUL, 0, 0, \
      0, 0xdfdfdfdfUL, 0, 0, 0xcacacacaUL, 0xcacacacaUL, 0, 0x65656565UL, 0xffffffffUL, 0, 0, 0xaaaaaaaaUL }
static const ULONG pm_cols0[12] = { 0xaaaaaaaaUL, 0xaeaeaeaeUL, 0xaeaeaeaeUL, 0xffffffffUL, 0xffffffffUL, 0xffffffffUL,
                                    0, 0x65656565UL, 0xffffffffUL, 0, 0, 0 };
static const ULONG pm_cols1[48] = PMC16(0xaaaaaaaaUL, 0xaeaeaeaeUL, 0xaeaeaeaeUL, 0xd2d2d2d2UL, 0xd2d2d2d2UL,
                                        0xd2d2d2d2UL, 0x79797979UL, 0x79797979UL, 0x79797979UL, 0xffffffffUL,
                                        0xffffffffUL, 0xffffffffUL, 0, 0, 0);
static const ULONG pm_cols2[48] = PMC16(0x8a8a8a8aUL, 0x8a8a8a8aUL, 0x8a8a8a8aUL, 0x7d7d7d7dUL, 0x75757575UL,
                                        0xffffffffUL, 0, 0xffffffffUL, 0xffffffffUL, 0xffffffffUL, 0xffffffffUL,
                                        0xffffffffUL, 0, 0, 0);
static const ULONG *const pm_cols[4] = { pm_cols0, pm_cols1, pm_cols2, pm_cols1 };

static Object *picture(int k, const char *alt)
{
    static const u8 w[4] = { 157, 51, 121, 75 }, hgt[4] = { 39, 51, 21, 6 }, dep[4] = { 2, 4, 4, 4 };
    int c = k < 6 ? 0 : k < 12 ? 1 : k < 15 ? 2 : 3;
    (void)alt;                           /* the name the editor's text stood for when its picture was missing */
    return MUI_NewObject((STRPTR)MUIC_Bodychunk, MUIA_FixWidth, w[c], MUIA_FixHeight, hgt[c],
                         MUIA_Bitmap_Width, w[c], MUIA_Bitmap_Height, hgt[c], MUIA_Bodychunk_Depth, dep[c],
                         MUIA_Bodychunk_Body, (ULONG)pm_pics[k], MUIA_Bodychunk_Compression, 1,
                         MUIA_Bodychunk_Masking, 2, MUIA_Bitmap_SourceColors, (ULONG)pm_cols[c],
                         MUIA_Bitmap_Transparent, 0, TAG_DONE);
}

static Object *tbutton(int k, const char *alt, int g, Object **out)
{
    Object *b = GroupObject, MUIA_Frame, MUIV_Frame_Button, MUIA_InputMode, MUIV_InputMode_Toggle,
        Child, picture(k, alt), End;
    *out = b;
    watch(b, MUIA_Selected, g);
    return b;
}

static Object *sp_slider(int i)
{
    Object *s = SliderObject, MUIA_Numeric_Min, i == 5 ? -5 : 0, MUIA_Numeric_Max, i == 5 ? 5 : 10,
        MUIA_Numeric_Default, i == 5 ? 0 : 2, MUIA_CycleChain, 1, End;
    sl_sp[i] = s;
    watch(s, MUIA_Numeric_Value, G_SP + i);
    return s;
}

static Object *styles(const char *title, Object **c, int g)
{
    static const char *lab[6] = { "Centered", "Shadowed", "Underlined", "Outlined", "Bold", "Embossed" };
    Object *grp = ColGroup(4), MUIA_Frame, MUIV_Frame_Group, MUIA_FrameTitle, (ULONG)title, End;
    int i;
    for (i = 0; i < 6; i++) {
        c[i] = MUI_MakeObject(MUIO_Checkmark, NULL);
        set(c[i], MUIA_CycleChain, 1);
        watch(c[i], MUIA_Selected, g + i);
        DoMethod(grp, OM_ADDMEMBER, (ULONG)c[i]);
        DoMethod(grp, OM_ADDMEMBER, (ULONG)LLabel1(lab[i]));
    }
    return grp;
}

static Object *shslider(int i)
{
    Object *s = SliderObject, MUIA_Numeric_Min, -100, MUIA_Numeric_Max, 100, MUIA_Numeric_Default, -16,
        MUIA_Numeric_Format, (ULONG)"%ld %%", MUIA_CycleChain, 1, End;
    sl_sh[i] = s;
    watch(s, MUIA_Numeric_Value, G_SH + i);
    return s;
}

/* ---- files ----------------------------------------------------------------------------------- */

static int load_file(const char *path, u8 *s, int say)
{
    u8 *b = NULL;
    u32 len = 0;
    int ok = io_load(path, &b, &len) && pm_parse(b, len, s) == 0;
    free(b);
    if (!ok && say) tell("This is not a PopupMenu preferences file.");   /* bug 3 */
    if (ok) pm_fix(s);
    return ok;
}

static int save_file(const char *path)       /* C:0x338: the gadgets' pass first (C:0xf56) */
{
    u8 *b;
    u32 l;
    BPTR f;
    LONG w = -1;
    const char *t = PMBase ? pm_text() : NULL;
    entries_to_pens();
    pm_fix(cur);
    if (!(b = pm_build(cur, set8, set1, t, &l))) return 0;
    if ((f = Open((STRPTR)path, MODE_NEWFILE)) != 0) { w = Write(f, b, (LONG)l); Close(f); }
    free(b);
    return w == (LONG)l;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    u8 s[PM_SIZE];
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: if (load_file(path, s, 1)) { memcpy(cur, s, PM_SIZE); palette_again(); show(); } return 0;   /* Load... (0x5398) */
    case 1: if (!save_file(path)) { tell("The file could not be written."); return 1; } return 0;          /* Save as... (0x530c) */
    case 2: pm_defaults(cur); palette_again(); show(); return 0;
    case 3: if (load_file(ARCFILE, s, 1)) { memcpy(cur, s, PM_SIZE); palette_again(); show(); } return 0;
    case 4: {                                 /* Restore: as at start; a Test undone (Cancel, 0x519c) */
        memcpy(cur, start, PM_SIZE);
        palette_again();
        show();
        if (tested) {
            if (start_had) { BPTR f = Open((STRPTR)ENVFILE, MODE_NEWFILE); if (f) { Write(f, start_file, (LONG)start_len); Close(f); } }
            else DeleteFile((STRPTR)ENVFILE);
            tested = 0;
            if (PMBase) pm_reload();
        }
        return 0;
    }
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p)
{
    u8 s[PM_SIZE];
    (void)p;
    if (!built) return 0;
    entries_to_pens();
    memcpy(s, cur, PM_SIZE);
    pm_fix(s);
    return tested || memcmp(s, start, PM_SIZE) != 0;
}

/* Save: ENVARC then ENV (0xb9c); Use and Test: ENV (0x53c, 0x558); then the library told (bug 8: errors shown) */
static const char *write_pm(Page *p, int archive)
{
    static char m[160];
    if (!built || (p && !p->shown && !pending(p))) return NULL;
    if (archive == 1 && !save_file(ARCFILE)) { snprintf(m, sizeof m, "%s could not be written.", ARCFILE); return m; }
    if (!save_file(ENVFILE)) { snprintf(m, sizeof m, "%s could not be written.", ENVFILE); return m; }
    if (PMBase) pm_reload();
    if (archive >= 0) {                    /* written: the new start for Restore and a later Test */
        memcpy(start, cur, PM_SIZE);
        tested = 0;
        free(start_file); start_file = NULL;
        start_had = io_load(ENVFILE, &start_file, &start_len);
    } else tested = 1;
    return NULL;
}

/* the window closes without Save or Use after a Test: ENV: as it was (0x519c, 0x5458) */
static void closing(Page *p)
{
    if (tested) fileop_func(&fileop_hook[4], p, NULL);
}

static Object *page(Page *p)
{
    static const char *list[10] = { "Info", "Colours", "Misc.", "Images", "Borders", "Spacing", "Text", "Pulldown",
                                    "Advanced", NULL };
    static const char *imgs[6] = { " System", "MagicMenu2 8 pixels", "MagicMenu2 11 pixels", "<User>", "No Images", NULL };
    static const char *modes[4] = { "Always pulldown", "Always popup", "Position dependent", NULL };
    static const char *appear[3] = { "Screenbar", "Windowbar", NULL };
    static const char *prec[5] = { "Exact", "Image", "Icon", "GUI", NULL };
    static const char *bname[6] = { "Button Frame", "MacicMenu2 Frame", "Thick button Frame", "Double borders (Ridge)",
                                    "Double borders (DropBox)", "Intuition border" };
    static const char *sname[3] = { "Normal", "Raised", "Recessed" };
    static const char *spname[6] = { "Horizontal space", "Vertical spacing", "Horizontal offset", "Vertical offset",
                                     "Intermediate spacing", "Text displacement" };
    static const int sppic[6] = { 3, 2, 1, 0, 4, 5 };   /* pictures 4, 3, 2, 1, 5, 6 above the sliders (0x2928-0x2c72) */
    static const char *pnames[9] = { "Text", "Bright Edges", "Dark Edges", "Active Item Background", "Active Item Text",
                                     "Background", "Menu Titles", "Text Shadow/Outline", NULL };
    Object *g, *l, *gb, *gs, *gsp, *b_test;
    int i;

    p->wintitle = "PopupMenu Settings";
    if (!PMBase) PMBase = OpenLibrary((STRPTR)"popupmenu.library", 9);   /* C:0xd68 */
    if (!PMBase) {                                                     /* bug 10: V9 named */
        p->nosave = 1;
        return TextObject, MUIA_Text_Contents, (ULONG)"Could not open popupmenu.library V9 or higher!", End;
    }

    /* start: ENV (C:0xbd6), the editor's defaults when it is missing or not a PopupMenu file */
    pm_defaults(start);
    free(start_file); start_file = NULL;
    start_had = io_load(ENVFILE, &start_file, &start_len);
    if (start_had) load_file(ENVFILE, start, 0);
    memcpy(cur, start, PM_SIZE);
    tested = 0;
    for (i = 0; i < 8; i++) pal_names[i] = pnames[i];
    pal_names[8] = NULL;
    pens_to_entries();

    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->closing = closing;

    l = str_list();
    for (i = 0; list[i]; i++) DoMethod(l, MUIM_List_InsertSingle, (ULONG)list[i], MUIV_List_Insert_Bottom);
    lv = listview(l);
    set(lv, MUIA_Weight, 25);

    pal = new_palette();
    pal_box = VGroup, Child, pal, End;
    sl_delay = SliderObject, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 10, MUIA_CycleChain, 1,
        MUIA_ShortHelp, (ULONG)"How long time to wait before opening a submenu.", End;
    watch(sl_delay, MUIA_Numeric_Value, G_DELAY);
    cy_img = CycleObject, MUIA_Cycle_Entries, imgs, MUIA_CycleChain, 1, End;
    watch(cy_img, MUIA_Cycle_Active, G_IMG);
    b_load = SimpleButton("Load image file...");
    watch(b_load, MUIA_Pressed, G_LOAD);
    cy_mode = CycleObject, MUIA_Cycle_Entries, modes, MUIA_CycleChain, 1, End;
    watch(cy_mode, MUIA_Cycle_Active, G_MODE);
    cy_appear = CycleObject, MUIA_Cycle_Entries, appear, MUIA_CycleChain, 1,
        MUIA_ShortHelp, (ULONG)"Where you want the menu\nto show up.", End;
    watch(cy_appear, MUIA_Cycle_Active, G_APPEAR);
    cy_prec = CycleObject, MUIA_Cycle_Entries, prec, MUIA_CycleChain, 1,
        MUIA_ShortHelp, (ULONG)"What precision to use when obtaining pens.", End;
    watch(cy_prec, MUIA_Cycle_Active, G_PREC);
    b_test = SimpleButton("Test");
    set(b_test, MUIA_ShortHelp, (ULONG)"Test the settings without saving and exiting.");
    watch(b_test, MUIA_Pressed, G_TEST);

    gb = HGroup, End;
    for (i = 0; i < 6; i++) DoMethod(gb, OM_ADDMEMBER, (ULONG)tbutton(6 + i, bname[i], G_BORDER + i, &t_border[i]));
    gs = HGroup, End;
    for (i = 0; i < 3; i++) DoMethod(gs, OM_ADDMEMBER, (ULONG)tbutton(12 + i, sname[i], G_SEL + i, &t_sel[i]));
    gsp = ColGroup(2), End;
    for (i = 0; i < 6; i += 2) {
        DoMethod(gsp, OM_ADDMEMBER, (ULONG)picture(sppic[i], spname[i]));
        DoMethod(gsp, OM_ADDMEMBER, (ULONG)picture(sppic[i + 1], spname[i + 1]));
        DoMethod(gsp, OM_ADDMEMBER, (ULONG)sp_slider(i));
        DoMethod(gsp, OM_ADDMEMBER, (ULONG)sp_slider(i + 1));
    }
    g_shint = ColGroup(2), MUIA_ShortHelp,
        (ULONG)"Theese sliders let you set the colour and\nintensity of the shadows in 'Real shadow' mode.",
        Child, Label2("R"), Child, shslider(0),
        Child, Label2("G"), Child, shslider(1),
        Child, Label2("B"), Child, shslider(2), End;

    pages = PageGroup,
        Child, VGroup, Child, TextObject, MUIA_Text_Contents, (ULONG)PM_INFO, End, Child, VSpace(0), End,
        Child, VGroup,
            Child, bar("Colours"), Child, pal_box,
            Child, check("Use DrawInfo pens", "Use default screen pens.", G_DRI, &c_dri), End,
        Child, VGroup,
            Child, bar("Miscallenous"),
            Child, HGroup, Child, Label2("Delay for submenus:"), Child, sl_delay, End,
            Child, check("Same Height", "Make all items the same height.", G_SAMEH, &c_sameh),
            Child, check("Menu shadows", "Give the menus shadows.", G_SHADOWS, &c_shadows),
            Child, check("Sticky", "\"Sticky mouse button\" mode.", G_STICKY, &c_sticky),
            Child, VSpace(0), End,
        Child, VGroup,
            Child, bar("Images"), Child, cy_img, Child, b_load, Child, VSpace(0), End,
        Child, VGroup,
            Child, bar("Menu Border"), Child, gb,
            Child, bar("Selected item"), Child, gs,
            Child, bar("Separators"),
            Child, HGroup,
                Child, tbutton(16, "New Look", G_SEP, &t_sep[0]), Child, Label1("New Look"),
                Child, tbutton(15, "Old Look", G_SEP + 1, &t_sep[1]), Child, Label1("Old Look"), End,
            Child, VSpace(0), End,
        Child, VGroup, Child, bar("Spacing"), Child, gsp, Child, VSpace(0), End,
        Child, VGroup,
            Child, bar("Text styles"),
            Child, styles("Menu Titles", c_title, G_TITLE),
            Child, styles("Menu Items", c_item, G_ITEM), Child, VSpace(0), End,
        Child, VGroup,
            Child, bar("Pulldown menus"),
            Child, ColGroup(2),
                Child, Label1("Mode"), Child, cy_mode,
                Child, Label1("Appear at"), Child, cy_appear, End,
            Child, VSpace(0), End,
        Child, VGroup,
            Child, bar("Advanced settings"),
            Child, HGroup, Child, Label1("Colour matching precision"), Child, cy_prec, End,
            Child, check("Use windows", "Use Windows - Use windows for the menus. Will make them non-blocking.",
                         G_WINDOWS, &c_windows),
            Child, check("Real shadows", "Real shadows - Looks better, but is slower.", G_REALSH, &c_realsh),
            Child, bar("Shadow intensity"), Child, g_shint, Child, VSpace(0), End,
        End;
    DoMethod(l, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, (ULONG)pages, 3, MUIM_Set, MUIA_Group_ActivePage,
             MUIV_TriggerValue);                                                          /* 0x478e */
    set(l, MUIA_List_Active, 0);
    g = VGroup,
        Child, HGroup, Child, lv, Child, pages, End,
        Child, HGroup, Child, HSpace(0), Child, b_test, End,
        End;
    built = g != NULL;
    if (built) show();
    return g;
}

static void ex(void)
{
    built = 0;
    pal = pal_box = NULL;
    free(start_file); start_file = NULL;
    if (PMBase) { CloseLibrary(PMBase); PMBase = NULL; }
}

#endif

static const Module mod = {
    .name = "PopupMenu", .title = "PopupMenu", .version = "0.6", .kind = MK_ACTION, .editor = "SYS:Prefs/PopupMenu",
    .categories = AP_CATEGORY_INPUT,
    .page = PAGE(page), .wintitle = "PopupMenu Settings", .exit = EXIT(ex),
    .write = WRITE(write_pm),
};

AP_INFO("Renaud Schweingruber",
        "PopupMenuPrefs_MUI 0.9.1 (Henrik Isaksson)",
        "Settings of popupmenu.library (ENV:PopupMenu.cfg): colours, borders, images, spacing, text and behaviour of pop-up menus.")
AP_MODULE(mod, PopupMenu, "0.6 (28.11.2026)")
