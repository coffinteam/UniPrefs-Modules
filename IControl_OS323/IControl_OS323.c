/* IControl_OS323 - AmigaOS 3.2.3 Prefs/IControl 47.23: IControl.prefs, an ICTL chunk of 38 bytes (the 28 of
 * AmigaOS 3.1.4 plus ic_Version, ic_VersionMagic, the pointer hover byte, a pad byte and ic_GUIGeometry[4]) and one
 * IEXC chunk per entry of the exception list (a relocatable tag list: PRG or SCR name and its compatibility flags).
 * Offsets h0+ are in the editor's code hunk 0 (20332 bytes); a4+ is its data hunk 2 (12 bytes + 2312 cleared by the
 * start-up code h0+0x1e..0x36). Spec: docs/icontrol-os323-spec-2026-11-24.md.
 */
#include "kit.h"

#define ICTL_LEN 38
#define ID_IEXC  PF_ID('I','E','X','C')
static const PChunkSel ch[] = { { PF_ID('I','C','T','L'), ICTL_LEN, 0, 0, 0 } };
static const u32 ic_keep[] = { ID_IEXC, 0 };   /* written after ICTL, one per entry in list order (0x1a8c) */

static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static void put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

/* InitEdData (0x138c, defaults at a4+1400): ic_Reserved zero, TimeOut 50, MetaDrag 0x40 (LEFT AMIGA), Flags
 * 0x8000001E (VERSIONED, Avoid Flicker, Text Gadget Filter, Menu Snap, Mode Promotion), keys N M V B, ic_Version 2,
 * VersionMagic 0, hover flags 0 (andi #-32 at a4+1432, sluggishness bits zero), pad and GUIGeometry zero */
static void ic_defaults(u8 *d)
{
    memset(d, 0, ICTL_LEN);
    d[17] = 50;
    d[19] = 0x40;
    put32(d + 20, 0x8000001EUL);
    d[24] = 'N'; d[25] = 'M'; d[26] = 'V'; d[27] = 'B';
    d[29] = 2;
}

/* the writer (0x1a1e) writes ic_GUIGeometry[3] (the square look's size) only while "Square Proportional Look" is
 * chosen (0x2100 returns 4: ICF_CORRECT_RATIO and ICF_RATIO_8_9), else 0 (0x1a44..0x1a48) */
static int ic_square(const u8 *d)
{
    u32 f = be32(d + 20);
    return (f & 0x20) && ((f >> 17) & 3) == 3;
}

static void sq_fix(u8 *d)
{
    if (!ic_square(d)) d[37] = 0;
}

static int sq_hook(ModState *st, const Key *k, char *err, int errlen)
{
    u32 n = 0;
    u8 *d = pf_find(&st->pf, &ch[0], &n);
    (void)k; (void)err; (void)errlen;
    if (d && n >= ICTL_LEN) sq_fix(d);
    return 0;
}

static const char *const follow_names[] = { "ActiveWindow", "WindowUnderPointer", NULL };
static const char *const ratio_names[] = { "9:7", "9:8", "1:1", "Square", NULL };

static const Key keys[] = {
    /* Screen Drag: ic_MetaDrag bits (handler 0x2526, ids 14..17: bit 0, 3, 4, 6 of a4+1457) */
    { .name = "DragShift", .label = "SHIFT", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x01, .min = NOR },
    { .name = "DragCtrl", .label = "CTRL", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x08, .min = NOR },
    { .name = "DragAlt", .label = "ALT", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x10, .min = NOR },
    { .name = "DragLAmiga", .label = "LEFT AMIGA", .type = KT_BOOL, .off = 18, .size = 2, .mask = 0x40, .min = NOR },
    /* Screens: ic_Flags bits 3, 1, 4, 2 (ids 19, 18, 21, 20) */
    { .name = "MenuSnap", .label = "Menu Snap", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 3, .min = NOR },
    { .name = "AvoidFlicker", .label = "Avoid Flicker", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 1, .min = NOR },
    { .name = "ModePromote", .label = "Mode Promotion", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 4, .min = NOR,
      .help = "Shown by the editor on AGA machines only" },
    { .name = "TextFilter", .label = "Text Gadget Filter", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 2,
      .min = NOR },
    /* Windows: ICF_OFFSCRNWIN bit 15 (id 22), ICF_MORESIZEGADGETS bit 16 (id 25) */
    { .name = "OffScreen", .label = "Can Move Off-screen", .type = KT_BOOL, .off = 20, .size = 4, .mask = 1u << 15,
      .min = NOR },
    { .name = "SizeAllSides", .label = "Resizable From All Sides", .type = KT_BOOL, .off = 20, .size = 4,
      .mask = 1u << 16, .min = NOR, .help = "Takes effect on new windows only" },
    /* Mouse Interaction: the hover byte (+32): flags bits 0-4, sluggishness bits 5-7 (ids 23, 24, 26) */
    { .name = "PointerFollows", .label = "Pointer Depends On", .type = KT_ENUM, .off = 32, .size = 1, .mask = 0x02,
      .names = follow_names, .min = NOR },
    { .name = "ScrollWheel", .label = "Scroll Wheel Enabled", .type = KT_BOOL, .off = 32, .size = 1, .mask = 0x01,
      .min = NOR },
    { .name = "HoverLag", .label = "Pointer Hover Max Lag (1/10 s)", .type = KT_INT, .off = 32, .size = 1, .mask = 0xE0,
      .min = 0, .max = 7 },
    /* Appearance Settings: Right/Bottom Window Borders = ICF_CORRECT_RATIO (bit 5) and the ratio (bits 17-18),
     * MX id 28; the square look's size ic_GUIGeometry[3] (cycle id 29); Title Bar Extra Height
     * ic_GUIGeometry[0] / [1] 0..16 (sliders ids 30, 31) */
    { .name = "SizedGadgets", .label = "Border gadgets sized (not Legacy Look)", .type = KT_BOOL, .off = 20, .size = 4,
      .mask = 1u << 5, .min = NOR, .hook = sq_hook },
    { .name = "GadgetRatio", .label = "Border gadget ratio", .type = KT_ENUM, .off = 20, .size = 4, .mask = 3u << 17,
      .names = ratio_names, .min = NOR, .hook = sq_hook },
    { .name = "TitleExtraScreen", .label = "Title Bar Extra Height, screens (pixels)", .type = KT_INT, .off = 34,
      .size = 1, .min = 0, .max = 16 },
    { .name = "TitleExtraWindow", .label = "Title Bar Extra Height, windows (pixels)", .type = KT_INT, .off = 35,
      .size = 1, .min = 0, .max = 16 },
    { .name = "SquareSize", .label = "Square look size (64 50%, 85 67%, 96 75%, 128 100%)", .type = KT_INT, .off = 37,
      .size = 1, .min = 0, .max = 255, .hook = sq_hook,
      .help = "Written only with GadgetRatio Square and SizedGadgets Yes, else 0" },
};
enum { K_SHIFT, K_CTRL, K_ALT, K_LAMIGA, K_SNAP, K_FLICKER, K_PROMOTE, K_FILTER, K_OFFSCREEN, K_SIZEALL, K_FOLLOW,
       K_WHEEL, K_LAG, K_SIZED, K_RATIO, K_XSCREEN, K_XWINDOW, K_SQUARE };

static void init(PFile *pf)
{
    u32 n;
    u8 *d = pf_need(pf, &ch[0], &n);
    if (d) ic_defaults(d);
}

/* ---- the exception list (IEXC chunks) ---------------------------------------------------------------------- */

typedef struct { u8 type; u32 flags; char name[256]; } Exc;   /* the list node (0x2b5e: 274 bytes, name 255) */

/* the characters that make a name a pattern (h0+0x1662, 0x2b06): its tag is then PRG 0x80008002 / SCR 0x80008004 */
static int exc_pattern(const char *s)
{
    for (; *s; s++)
        if (strchr("*~[]#?()|%'", *s)) return 1;
    return 0;
}

static int lc(int c)
{
    c &= 0xFF;
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) c += 32;
    return c;
}

static int exc_same(const char *a, const char *b)   /* utility.library Stricmp (0x190a), Latin-1 */
{
    while (*a && lc(*a) == lc(*b)) a++, b++;
    return lc(*a) == lc(*b);
}

/* one IEXC chunk (reader 0x17e8): the tag list with the data of the tags with bit 15 set relative to the chunk;
 * 0x80008001/2 a program name, 0x80008003/4 a screen name, 0x80000005 the flags; the last of each wins. The module
 * stays inside the chunk (bug 2) and refuses a chunk without a name (the editor's IFF error 4, 0x1958) */
static int exc_parse(const u8 *d, u32 n, Exc *e)
{
    u32 o, name = 0xFFFFFFFFUL, i;
    memset(e, 0, sizeof(*e));
    for (o = 0; o + 8 <= n; o += 8) {
        u32 tag = be32(d + o), v = be32(d + o + 4);
        if (!tag) break;
        if (tag == 0x80000005UL) e->flags = v;
        else if (tag == 0x80008001UL || tag == 0x80008002UL) e->type = 1, name = v;
        else if (tag == 0x80008003UL || tag == 0x80008004UL) e->type = 2, name = v;
    }
    if (!e->type || name >= n) return 0;
    for (i = 0; i < 255 && name + i < n && d[name + i]; i++) e->name[i] = (char)d[name + i];   /* 0x4f54: 255 */
    e->name[i] = 0;
    return i > 0;
}

/* the writer (0x1a94): { name tag, 24 }, { 0x80000005, flags }, { TAG_DONE, 0 }, the name and its NUL */
static u32 exc_build(const Exc *e, u8 *out)
{
    u32 l = strlen(e->name) + 1, tag = e->type == 1 ? 0x80008001UL : 0x80008003UL;
    if (exc_pattern(e->name)) tag++;
    put32(out, tag);
    put32(out + 4, 24);
    put32(out + 8, 0x80000005UL);
    put32(out + 12, e->flags);
    memset(out + 16, 0, 8);
    memcpy(out + 24, e->name, l);
    return 24 + l;
}

/* the list of a file, as the reader builds it: in file order, an entry of the same kind and name (Stricmp) gets
 * the flags of the later one ORed in (0x18f0..0x1942) */
static int exc_read(const PFile *pf, Exc **list)
{
    const u8 *f = pf->data;
    u32 n = pf->len, o = 12;
    int cnt = 0, cap = 0, i;
    Exc e;
    *list = NULL;
    while (f && o + 8 <= n) {
        u32 len = be32(f + o + 4);
        if (o + 8 + len > n) break;
        if (be32(f + o) == ID_IEXC && exc_parse(f + o + 8, len, &e)) {
            for (i = 0; i < cnt; i++)
                if ((*list)[i].type == e.type && exc_same((*list)[i].name, e.name)) break;
            if (i < cnt) (*list)[i].flags |= e.flags;
            else {
                if (cnt == cap) {
                    Exc *nl = realloc(*list, (cap = cap ? cap * 2 : 8) * sizeof(Exc));
                    if (!nl) break;
                    *list = nl;
                }
                (*list)[cnt++] = e;
            }
        }
        o += 8 + len + (len & 1);
    }
    return cnt;
}

/* the file with its IEXC chunks replaced by the list (the other chunks kept in place): 1 = done */
static int exc_write(PFile *pf, const Exc *list, int cnt)
{
    const u8 *f = pf->data;
    u32 n = pf->len, o, size = 12, w;
    u8 *nb;
    int i;
    if (!f || n < 12) return 0;
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4);
        if (o + 8 + len > n) break;
        if (be32(f + o) != ID_IEXC) size += 8 + len + (len & 1);
        o += 8 + len + (len & 1);
    }
    for (i = 0; i < cnt; i++) size += 8 + 26 + strlen(list[i].name);
    if (!(nb = malloc(size))) return 0;
    memcpy(nb, f, 12);
    w = 12;
    for (o = 12; o + 8 <= n; ) {
        u32 len = be32(f + o + 4), all = 8 + len + (len & 1);
        if (o + 8 + len > n) break;
        if (be32(f + o) != ID_IEXC) {
            u32 c = o + all <= n ? all : n - o;
            memcpy(nb + w, f + o, c);
            if (c < all) nb[w + c] = 0;
            w += all;
        }
        o += all;
    }
    for (i = 0; i < cnt; i++) {
        u32 l = exc_build(&list[i], nb + w + 8);
        put32(nb + w, ID_IEXC);
        put32(nb + w + 4, l);
        w += 8 + l;
        if (l & 1) nb[w++] = 0;                  /* PopChunk's pad byte */
    }
    put32(nb + 4, w - 8);
    if (w == n && !memcmp(nb, f, n)) { free(nb); return 1; }
    return pf_take(pf, nb, w);
}

/* what the editor does with every file it reads (start-up, FROM, Open..., Last Saved): ReadChunkBytes(min(size, 38))
 * over its data (0x1834; a shorter chunk keeps the values before it, here the defaults: bug 1), the writer's fixed
 * fields (0x1a2c..0x1a38: ICF_VERSIONED, ic_Version 2, VersionMagic 0) and GUIGeometry[3], and the list rebuilt as
 * the editor writes it */
static void after_load(PFile *pf)
{
    u32 n = 0;
    u8 def[ICTL_LEN], *d = pf_find(pf, &ch[0], &n);
    Exc *list;
    int cnt;
    if (d && n != ICTL_LEN) {
        ic_defaults(def);
        if (n > ICTL_LEN) n = ICTL_LEN;
        if ((d = pf_resize(pf, &ch[0], ICTL_LEN)) != NULL) memcpy(d + n, def + n, ICTL_LEN - n);
    }
    if (d) {
        d[20] |= 0x80;
        d[28] = 0; d[29] = 2; d[30] = 0; d[31] = 0;
        sq_fix(d);
    }
    cnt = exc_read(pf, &list);
    exc_write(pf, list, cnt);            /* no IEXC before and none now: the file as it was */
    free(list);
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"     /* the editor's (h0+0x956), by its numbers (table h0+0x3b3c..0x43ac) */

/* a 3.5/3.9 prefs.catalog gives 2015 and 2016 other texts (the 1:1 aspect warning, "OK|Cancel"); no 3.2.3 catalog
 * has 2016: such a catalog is not the editor's, its built-in English is used then */
static int catok = -1;
static const char *T(LONG id, const char *s)
{
    if (catok < 0) catok = cat_str(CATALOG, 2016, NULL) == NULL;
    return catok ? TR(id, s) : s;
}

/* a GadTools level format ("0.%1lu s", "%2ld pixels") with one number */
static void fmt1(char *out, int len, const char *f, long v)
{
    const char *p = strchr(f, '%'), *q;
    int w = 0;
    if (!p) { snprintf(out, len, "%s", f); return; }
    for (q = p + 1; *q >= '0' && *q <= '9'; q++) w = w * 10 + (*q - '0');
    if (*q == 'l') q++;
    if (*q) q++;
    snprintf(out, len, "%.*s%*ld%s", (int)(p - f), f, w, v, q);
}

static Page *pg;
static Object *hover_s, *hover_t;
static const char *follow_lab[3], *ratio_lab[6], *sq_lab[5], *type_lab[3], *kind_lab[3], *border_lab[5];
static Bind *b_sized, *b_ratio, *b_xs, *b_xw, *b_sq;
static Object *aw, *aw_mx, *aw_sq, *aw_s[2], *aw_t[2];        /* Appearance Settings (0x307a) */
static Object *ew, *ew_list, *ew_minus, *ew_type, *ew_up, *ew_down, *ew_str, *ew_tb, *ew_bd;   /* 0x33d4 */
static Exc *ex;
static int nex, capex;
static char (*lines)[300];
static int noted, ex_loaded;
static char lagfmt[80], xfmt[2][40];

#include "icontrol_art.h"
static const ULONG key_cols[6] = { 0xAAAAAAAAUL, 0xAAAAAAAAUL, 0xAAAAAAAAUL, 0, 0, 0 };

/* the two key images (Image structs h0+0x163a / 0x164e: 12 x 8 and 12 x 7, one plane, PlanePick 1): UniPrefs'
 * own key caps (common/icontrol_art.h, from tools/icontrol_art.py), shared with IControl_OS30/31/314: nothing is
 * read from SYS:Prefs/IControl */
static Object *key_image(int k)
{
    static const u8 h[2] = { 8, 7 }, off[2] = { 0, 16 };
    return MUI_NewObject((STRPTR)MUIC_Bodychunk, MUIA_FixWidth, 12, MUIA_FixHeight, h[k],
                         MUIA_Bitmap_Width, 12, MUIA_Bitmap_Height, h[k], MUIA_Bodychunk_Depth, 1,
                         MUIA_Bodychunk_Body, (ULONG)(ic_art_keys + off[k]), MUIA_Bodychunk_Compression, 0,
                         MUIA_Bodychunk_Masking, 0, MUIA_Bitmap_SourceColors, (ULONG)key_cols,
                         MUIA_Bitmap_Transparent, 0, TAG_DONE);
}

static Object *check(Page *p, int k)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, keys[k].name, c, AD_CHECK, NULL);
    return c;
}

/* ---- the list's window ---------------------------------------------------------------------------------------- */

static void sync(void)
{
    if (pg && ex_loaded && exc_write(&pg->st.pf, ex, nex)) pg->st.changed = 1;
}

static LONG ex_active(void)
{
    LONG a = MUIV_List_Active_Off;
    if (ew_list) get(ew_list, MUIA_List_Active, &a);
    return a >= 0 && a < nex ? a : -1;
}

/* the gadgets of the chosen entry, ghosted without one (0x3812) */
static void ex_gadgets(int activate)
{
    LONG a = ex_active();
    Exc *e = a >= 0 ? &ex[a] : NULL;
    if (!ew) return;
    set(ew_minus, MUIA_Disabled, !e);
    nnset(ew_type, MUIA_Cycle_Active, e ? e->type - 1 : 0);
    set(ew_type, MUIA_Disabled, !e);
    set(ew_up, MUIA_Disabled, !e || a == 0);
    set(ew_down, MUIA_Disabled, !e || a == nex - 1);
    nnset(ew_str, MUIA_String_Contents, (ULONG)(e ? e->name : ""));
    set(ew_str, MUIA_Disabled, !e);
    nnset(ew_tb, MUIA_Selected, e && (e->flags & 1));
    set(ew_tb, MUIA_Disabled, !e);
    nnset(ew_bd, MUIA_Radio_Active, e ? (e->flags & 6) >> 1 : 0);
    set(ew_bd, MUIA_Disabled, !e);
    if (activate && e) set(ew, MUIA_Window_ActiveObject, (ULONG)ew_str);
}

/* the listview (callback 0x2f2e): "PRG" (2038) or "SCR" (2039) in a 5-character column, "- ", the name */
static void ex_show(LONG active, int activate)
{
    int i;
    if (!ew_list) return;
    set(ew_list, MUIA_List_Quiet, TRUE);
    DoMethod(ew_list, MUIM_List_Clear);
    for (i = 0; i < nex; i++) {
        snprintf(lines[i], sizeof(lines[i]), "%-5s- %s", ex[i].type == 1 ? type_lab[0] : ex[i].type == 2 ?
                 type_lab[1] : "???", ex[i].name);
        DoMethod(ew_list, MUIM_List_InsertSingle, (ULONG)lines[i], MUIV_List_Insert_Bottom);
    }
    set(ew_list, MUIA_List_Quiet, FALSE);
    nnset(ew_list, MUIA_List_Active, active >= 0 && active < nex ? active : MUIV_List_Active_Off);
    ex_gadgets(activate);
}

static int ex_room(void)
{
    if (nex < capex) return 1;
    {
        int nc = capex ? capex * 2 : 16;
        Exc *n = realloc(ex, nc * sizeof(Exc));
        char (*l)[300] = realloc(lines, nc * sizeof(*lines));
        if (n) ex = n;
        if (l) lines = l;
        if (!n || !l) return 0;
        capex = nc;
    }
    return 1;
}

static void ex_load(Page *p)
{
    Exc *l;
    int i, n = exc_read(&p->st.pf, &l);
    nex = 0;
    for (i = 0; i < n && ex_room(); i++) ex[nex++] = l[i];
    free(l);
    ex_loaded = 1;
    ex_show(0, 0);                       /* GTLV_Selected 0 (0x3444) */
}

/* ids 33..41 of the handler 0x2526 */
HOOK(ex_func)
{
    int id = (int)args[0], i;
    LONG a = ex_active();
    char *s = NULL;
    Exc t;
    (void)h; (void)o;
    switch (id) {
    case 33:                             /* a click in the list */
        ex_gadgets(1);
        return 0;
    case 34:                             /* "+": "<< New >>" (2042), PRG, after the chosen entry (0x2776) */
        if (!ex_room()) return 0;
        i = nex ? a + 1 : 0;
        memmove(&ex[i + 1], &ex[i], (nex - i) * sizeof(Exc));
        memset(&ex[i], 0, sizeof(Exc));
        snprintf(ex[i].name, sizeof(ex[i].name), "%s", T(2042, "<< New >>"));
        ex[i].type = 1;
        nex++;
        sync();
        ex_show(i, 1);
        return 0;
    case 35:                             /* "-": the entry, the next one chosen (the previous for the last) */
        if (a < 0) return 0;
        memmove(&ex[a], &ex[a + 1], (nex - a - 1) * sizeof(Exc));
        nex--;
        if (a == nex && a > 0) a--;
        sync();
        ex_show(a, 1);
        return 0;
    case 37:                             /* up (0x284c) */
    case 38:                             /* down (0x289a) */
        i = id == 37 ? a - 1 : a + 1;
        if (a < 0 || i < 0 || i >= nex) return 0;
        t = ex[a]; ex[a] = ex[i]; ex[i] = t;
        sync();
        ex_show(i, 1);
        return 0;
    }
    if (a < 0) return 0;
    switch (id) {
    case 36:                             /* Program Name / Screen Name: type code + 1 (0x2830) */
        get(ew_type, MUIA_Cycle_Active, &i);
        ex[a].type = (u8)(i + 1);
        break;
    case 39:                             /* the name; empty: the old one shown again (0x28e4) */
        get(ew_str, MUIA_String_Contents, &s);
        if (s && *s) snprintf(ex[a].name, sizeof(ex[a].name), "%s", s);
        else nnset(ew_str, MUIA_String_Contents, (ULONG)ex[a].name);
        break;
    case 40:                             /* Use Compatible Title Bar Height: bit 0 (0x2966) */
        get(ew_tb, MUIA_Selected, &i);
        ex[a].flags = (ex[a].flags & ~1UL) | (i ? 1 : 0);
        break;
    case 41:                             /* Use Compatible Window Borders: bits 1-2 = the choice (0x2986) */
        get(ew_bd, MUIA_Radio_Active, &i);
        ex[a].flags = (ex[a].flags & ~6UL) | ((u32)(i & 3) << 1);
        break;
    }
    sync();
    ex_show(a, 0);
    return 0;
}
HOOKDEF(ex_hook, ex_func);

static Object *arrow(LONG img)
{
    return ImageObject, ButtonFrame, MUIA_Image_Spec, img, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Background, MUII_ButtonBack, MUIA_CycleChain, 1, MUIA_Weight, 0, End;
}

static void note(Object *o, ULONG attr, int id)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ex_hook, id);
}

/* "Manage Exceptions..." (0x33d4): window 2058 "Compatibility Settings", 310 x 81 grid units, centred on the
 * editor's; Exception List (2037) on the left, Window Title Bar (2060) and Use Compatible Window Borders (2044) on
 * the right (bevel boxes 0x3748) */
HOOK(ew_func)
{
    Object *plus;
    (void)h; (void)o; (void)args;
    if (!ew) {
        ew_list = ListObject, InputListFrame, MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
            MUIA_List_DestructHook, MUIV_List_DestructHook_String, End;
        plus = MUI_MakeObject(MUIO_Button, (ULONG)T(2035, "+"));
        ew_minus = MUI_MakeObject(MUIO_Button, (ULONG)T(2036, "-"));
        ew_type = CycleObject, MUIA_Cycle_Entries, kind_lab, MUIA_CycleChain, 1, End;
        ew_up = arrow(MUII_ArrowUp);
        ew_down = arrow(MUII_ArrowDown);
        ew_str = StringObject, StringFrame, MUIA_String_MaxLen, 256, MUIA_CycleChain, 1, End;
        ew_tb = MUI_MakeObject(MUIO_Checkmark, NULL);
        ew_bd = RadioObject, MUIA_Radio_Entries, border_lab, MUIA_CycleChain, 1, End;
        ew = WindowObject, MUIA_Window_Title, T(2058, "Compatibility Settings"), MUIA_Window_ID, MAKE_ID('I','C','E','X'),
            WindowContents, HGroup,
                Child, VGroup, GroupFrameT(T(2037, "Exception List")),
                    Child, ListviewObject, MUIA_Listview_List, ew_list, MUIA_CycleChain, 1, End,
                    Child, HGroup, Child, plus, Child, ew_minus, Child, ew_type, Child, ew_up, Child, ew_down, End,
                    Child, ew_str,
                    End,
                Child, VGroup,
                    Child, HGroup, GroupFrameT(T(2060, "Window Title Bar")),
                        Child, ew_tb, Child, LLabel1(T(2043, "Use Compatible Title Bar Height")), Child, HSpace(0), End,
                    Child, HGroup, GroupFrameT(T(2044, "Use Compatible Window Borders")),
                        Child, ew_bd, Child, HSpace(0), End,
                    Child, VSpace(0),
                    End,
                End,
            End;
        if (!ew) return 0;
        DoMethod(app, OM_ADDMEMBER, (ULONG)ew);
        DoMethod(ew, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, MUIV_Notify_Self, 3, MUIM_Set, MUIA_Window_Open, FALSE);
        note(ew_list, MUIA_List_Active, 33);
        DoMethod(plus, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ex_hook, 34);
        DoMethod(ew_minus, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ex_hook, 35);
        note(ew_type, MUIA_Cycle_Active, 36);
        DoMethod(ew_up, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ex_hook, 37);
        DoMethod(ew_down, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ex_hook, 38);
        note(ew_str, MUIA_String_Acknowledge, 39);
        note(ew_tb, MUIA_Selected, 40);
        note(ew_bd, MUIA_Radio_Active, 41);
        if (pg) ex_load(pg);
    }
    set(ew, MUIA_Window_Open, TRUE);
    return 0;
}
HOOKDEF(ew_hook, ew_func);

/* ---- Appearance Settings ---------------------------------------------------------------------------------------- */

/* the MX (0x2100): 0 Legacy Look (no ICF_CORRECT_RATIO), else 1 + the ratio */
static int ratio_choice(void)
{
    int i;
    if (!str_ieq(value_get(b_sized), "Yes")) return 0;
    for (i = 0; i < 4; i++) if (str_ieq(value_get(b_ratio), ratio_names[i])) return i + 1;
    return 1;
}

/* the cycle (0x2140): 64 50%, 85 67%, 96 75%, anything else 100% */
static int sq_choice(void)
{
    long v = atol(value_get(b_sq));
    return v == 64 ? 0 : v == 85 ? 1 : v == 96 ? 2 : 3;
}

static void aw_show(void)
{
    char t[60];
    int i;
    if (!aw) return;
    nnset(aw_mx, MUIA_Radio_Active, ratio_choice());
    nnset(aw_sq, MUIA_Cycle_Active, sq_choice());
    set(aw_sq, MUIA_Disabled, ratio_choice() != 4);
    for (i = 0; i < 2; i++) {
        long v = atol(value_get(i ? b_xw : b_xs));
        nnset(aw_s[i], MUIA_Numeric_Value, v);
        fmt1(t, sizeof(t), xfmt[i], v);
        set(aw_t[i], MUIA_Text_Contents, (ULONG)t);
    }
}

HOOK(aw_change)
{
    static const char *const sq_vals[4] = { "64", "85", "96", "128" };
    int what = (int)args[0];
    LONG v = (LONG)args[1];
    char t[12];
    (void)h; (void)o;
    if (what == 0) {                     /* MX 28 (0x29c4): Legacy clears bit 5 only; the others set it and the
                                            ratio; Square makes a size of 0 128 (0x2a44) */
        if (v == 0) value_set(b_sized, "No");
        else if (v >= 1 && v <= 4) {
            value_set(b_sized, "Yes");
            value_set(b_ratio, ratio_names[v - 1]);
            if (v == 4 && atol(value_get(b_sq)) == 0) value_set(b_sq, "128");
        }
    } else if (what == 1) {              /* cycle 29 (0x2aae) */
        if (v >= 0 && v <= 3) value_set(b_sq, sq_vals[v]);
    } else {                             /* sliders 30, 31 (0x2ae4): the level as it moves (GA_Immediate) */
        snprintf(t, sizeof(t), "%ld", (long)v);
        value_set(what == 2 ? b_xs : b_xw, t);
    }
    aw_show();
    return 0;
}
HOOKDEF(aw_hook, aw_change);

/* "Appearance Settings..." (0x307a): window 2033, 310 x 81 grid units with a close gadget, centred on the editor's;
 * Right/Bottom Window Borders (2049) and Title Bar Extra Height (2050) side by side, Compatibility Settings (2058)
 * below (bevel boxes 0x2c42) */
HOOK(aw_func)
{
    Object *ex_b;
    int i;
    (void)h; (void)o; (void)args;
    if (!aw) {
        aw_mx = RadioObject, MUIA_Radio_Entries, ratio_lab, MUIA_CycleChain, 1, End;
        aw_sq = CycleObject, MUIA_Cycle_Entries, sq_lab, MUIA_CycleChain, 1, End;
        for (i = 0; i < 2; i++) {
            aw_s[i] = slider(0, 16, 1);
            aw_t[i] = TextObject, MUIA_Text_PreParse, (ULONG)"\33r", End;
        }
        ex_b = MUI_MakeObject(MUIO_Button, (ULONG)T(2059, "Manage Exceptions..."));
        aw = WindowObject, MUIA_Window_Title, T(2033, "Appearance Settings"), MUIA_Window_ID, MAKE_ID('I','C','A','P'),
            WindowContents, VGroup,
                Child, HGroup,
                    Child, VGroup, GroupFrameT(T(2049, "Right/Bottom Window Borders")),
                        Child, HGroup, Child, aw_mx, Child, HSpace(0), End,
                        Child, aw_sq,
                        End,
                    Child, VGroup, GroupFrameT(T(2050, "Title Bar Extra Height")),
                        Child, ColGroup(2), Child, aw_t[0], Child, aw_s[0], Child, aw_t[1], Child, aw_s[1], End,
                        Child, VSpace(0),
                        End,
                    End,
                Child, HGroup, GroupFrameT(T(2058, "Compatibility Settings")),
                    Child, HSpace(0), Child, ex_b, Child, HSpace(0), End,
                End,
            End;
        if (!aw) return 0;
        DoMethod(app, OM_ADDMEMBER, (ULONG)aw);
        DoMethod(aw, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, MUIV_Notify_Self, 3, MUIM_Set, MUIA_Window_Open, FALSE);
        DoMethod(aw_mx, MUIM_Notify, MUIA_Radio_Active, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&aw_hook, 0, MUIV_TriggerValue);
        DoMethod(aw_sq, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                 (ULONG)&aw_hook, 1, MUIV_TriggerValue);
        for (i = 0; i < 2; i++)
            DoMethod(aw_s[i], MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
                     (ULONG)&aw_hook, 2 + i, MUIV_TriggerValue);
        DoMethod(ex_b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&ew_hook);
        aw_show();
    }
    set(aw, MUIA_Window_Open, TRUE);
    return 0;
}
HOOKDEF(aw_open_hook, aw_func);

/* the hover slider's level text, "Pointer Hover Max Lag: 0.%1lu s" (2026, GTSL_LevelFormat at 0x2398) */
HOOK(lag_func)
{
    char t[100];
    (void)h; (void)o;
    fmt1(t, sizeof(t), lagfmt, (long)args[0]);
    set(hover_t, MUIA_Text_Contents, (ULONG)t);
    return 0;
}
HOOKDEF(lag_hook, lag_func);

static void labels(void)
{
    follow_lab[0] = T(2022, "Active Window");          /* GTCY_Labels a4+2090 (0x1c14) */
    follow_lab[1] = T(2021, "Window Under Pointer");
    ratio_lab[0] = T(2027, "Legacy Look");             /* GTMX_Labels a4+2242 */
    ratio_lab[1] = T(2028, "18x14 (9:7)");
    ratio_lab[2] = T(2029, "18x16 (9:8)");
    ratio_lab[3] = T(2030, "18x18 (1:1)");
    ratio_lab[4] = T(2053, "Square Proportional Look");
    sq_lab[0] = T(2054, "50% Of Title Bar");           /* GTCY_Labels a4+2266 */
    sq_lab[1] = T(2055, "67% Of Title Bar");
    sq_lab[2] = T(2056, "75% Of Title Bar");
    sq_lab[3] = T(2057, "100% Of Title Bar");
    type_lab[0] = T(2038, "PRG");                      /* the list's columns */
    type_lab[1] = T(2039, "SCR");
    kind_lab[0] = T(2040, "Program Name");             /* GTCY_Labels a4+2286 (cycle id 36) */
    kind_lab[1] = T(2041, "Screen Name");
    border_lab[0] = T(2045, "Never");                  /* GTMX_Labels a4+2298 */
    border_lab[1] = T(2046, "Only Those Without Gadgets");
    border_lab[2] = T(2047, "Only Those With Gadgets");
    border_lab[3] = T(2048, "Always");
    snprintf(lagfmt, sizeof(lagfmt), "%s", T(2026, "Pointer Hover Max Lag: 0.%1lu s"));
    snprintf(xfmt[0], sizeof(xfmt[0]), "%s", T(2051, "Screen: %2ld pixels"));
    snprintf(xfmt[1], sizeof(xfmt[1]), "%s", T(2052, "Window: %2ld pixels"));
}

/* the window (0x1bfe: 310 x 92 grid units, gadget table h0+0x14a2, bevel boxes 0x1f48): Screens and Windows on top,
 * Screen Drag and Mouse Interaction below, then Save / Use / Cancel */
static Object *page(Page *p)
{
    static const char *pc_lab[3];
    Object *screens, *windows, *drag, *mouse, *ap_b, *pc;
    pg = p;
    p->wintitle = T(2000, "IControl Preferences");
    labels();
    pc_lab[0] = follow_lab[0];
    pc_lab[1] = follow_lab[1];
    /* the Appearance values, shown by the window of their own */
    b_sized = bind(p, keys[K_SIZED].name, NULL, AD_VALUE, NULL);
    b_ratio = bind(p, keys[K_RATIO].name, NULL, AD_VALUE, NULL);
    b_xs = bind(p, keys[K_XSCREEN].name, NULL, AD_VALUE, NULL);
    b_xw = bind(p, keys[K_XWINDOW].name, NULL, AD_VALUE, NULL);
    b_sq = bind(p, keys[K_SQUARE].name, NULL, AD_VALUE, NULL);      /* last: its hook sees the new ratio */
    /* Screens (4, 5; w 118, h 36): checkboxes x 104 with their text on the left (table h0+0x154a); Mode
     * Promotion only with GFXF_AA_ALICE (0x2288) */
    screens = ColGroup(2), End;
    DoMethod(screens, OM_ADDMEMBER, (ULONG)Label1(T(2009, "Menu Snap:")));
    DoMethod(screens, OM_ADDMEMBER, (ULONG)check(p, K_SNAP));
    DoMethod(screens, OM_ADDMEMBER, (ULONG)Label1(T(2007, "Avoid Flicker:")));
    DoMethod(screens, OM_ADDMEMBER, (ULONG)check(p, K_FLICKER));
    if (GfxBase->ChipRevBits0 & GFXF_AA_ALICE) {
        DoMethod(screens, OM_ADDMEMBER, (ULONG)Label1(T(2011, "Mode Promotion:")));
        DoMethod(screens, OM_ADDMEMBER, (ULONG)check(p, K_PROMOTE));
    }
    DoMethod(screens, OM_ADDMEMBER, (ULONG)Label1(T(2010, "Text Gadget Filter:")));
    DoMethod(screens, OM_ADDMEMBER, (ULONG)check(p, K_FILTER));
    /* Windows (126, 5; w 180): checkboxes x 288, Appearance Settings... x 150 w 132 */
    ap_b = MUI_MakeObject(MUIO_Button, (ULONG)T(2034, "Appearance Settings..."));
    DoMethod(ap_b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&aw_open_hook);
    windows = VGroup, GroupFrameT(T(2031, "Windows")),
        Child, ColGroup(2),
            Child, Label1(T(2015, "Can Move Off-screen:")), Child, check(p, K_OFFSCREEN),
            Child, Label1(T(2024, "Resizable From All Sides:")), Child, check(p, K_SIZEALL),
            End,
        Child, HGroup, Child, HSpace(0), Child, ap_b, Child, HSpace(0), End,
        Child, VSpace(0),
        End;
    /* Screen Drag (4, 45; w 68): checkboxes x 54; the SHIFT and Amiga key images x 42 (DrawImage 0x1f8e), CTRL and
     * ALT their text on the left */
    drag = VGroup, GroupFrameT(T(2012, "Screen Drag")),
        Child, ColGroup(2),
            Child, HGroup, Child, HSpace(0), Child, key_image(0), End, Child, check(p, K_SHIFT),
            Child, Label1(T(2004, "CTRL")), Child, check(p, K_CTRL),
            Child, Label1(T(2005, "ALT")), Child, check(p, K_ALT),
            Child, HGroup, Child, HSpace(0), Child, key_image(1), End, Child, check(p, K_LAMIGA),
            End,
        Child, VSpace(0),
        End;
    /* Mouse Interaction (76, 45; w 230): Pointer Depends On: cycle x 191 w 110, Scroll Wheel Enabled: x 288, the
     * hover slider x 251 w 50 (0..7) with its level text on the left */
    pc = CycleObject, MUIA_Cycle_Entries, pc_lab, MUIA_CycleChain, 1, End;
    bind(p, keys[K_FOLLOW].name, pc, AD_CYCLE, NULL);
    hover_s = slider(0, 7, 1);
    bind(p, keys[K_LAG].name, hover_s, AD_SLIDER, NULL);
    hover_t = TextObject, MUIA_Text_PreParse, (ULONG)"\33r", End;
    DoMethod(hover_s, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&lag_hook, MUIV_TriggerValue);
    mouse = VGroup, GroupFrameT(T(2032, "Mouse Interaction")),
        Child, ColGroup(2),
            Child, Label1(T(2020, "Pointer Depends On:")), Child, pc,
            Child, Label1(T(2023, "Scroll Wheel Enabled:")), Child, HGroup, Child, check(p, K_WHEEL), Child, HSpace(0), End,
            Child, hover_t, Child, hover_s,
            End,
        Child, VSpace(0),
        End;
    return VGroup,
        Child, HGroup,
            Child, VGroup, GroupFrameT(T(2017, "Screens")), Child, screens, Child, VSpace(0), End,
            Child, windows,
            End,
        Child, HGroup, Child, drag, Child, mouse, End,
        End;
}

/* after every file read, Reset To Defaults, Restore: the windows of their own show the values again */
static void after(Page *p)
{
    char t[100];
    LONG v = 0;
    get(hover_s, MUIA_Numeric_Value, &v);
    fmt1(t, sizeof(t), lagfmt, v);
    set(hover_t, MUIA_Text_Contents, (ULONG)t);
    aw_show();
    ex_load(p);                          /* the list as the file has it (shown when its window exists) */
}

/* Save / Use (0x1b82): once a run, a note (2025) when Resizable From All Sides differs from the start-up copy */
static int before(Page *p)
{
    u32 n = 0, m = 0;
    u8 *d = pf_find(&p->st.pf, &ch[0], &n), *s = p->start_ok ? pf_find(&p->start.pf, &ch[0], &m) : NULL;
    sync();
    if (!noted && d && s && n >= ICTL_LEN && m >= ICTL_LEN && (d[21] & 1) != (s[21] & 1)) {
        MUI_Request(app, win, 0, (STRPTR)T(2000, "IControl Preferences"), (STRPTR)T(22, "OK"),
                    (STRPTR)T(2025, "Please note: Window resizing from all corners\nonly takes effect on new windows"));
        noted = 1;
    }
    return 1;
}

static void ex_exit(void)
{
    aw = ew = NULL;                      /* went with the application */
    ew_list = NULL;
    pg = NULL;
    free(ex);
    free(lines);
    ex = NULL;
    lines = NULL;
    nex = capex = 0;
    ex_loaded = 0;
    noted = 0;
    catok = -1;
}

#endif

/* an ICTL of 0 bytes: success, nothing taken */
AP_CHUNK_MIN(ic323_check, 0, 1)

static const Module mod = {
    /* "ENV:Sys/IControl.prefs" (h0+0x968), "ENVARC:Sys/IControl.prefs" (h0+0x9b6) */
    .name = "IControl_OS323", .title = "IControl", .version = "0.3", .kind = MK_IFF, .file = "IControl.prefs",
    .editor = "SYS:Prefs/IControl",
    .chunks = ch, .nchunks = SIZEOF(ch), .keys = keys, .nkeys = SIZEOF(keys), .init = init, .keep_ids = ic_keep,
    /* ReadChunkBytes(min(size, 38)) (0x1834), any PRHD (0x4dae), SetProtection(name, FIBF_EXECUTE) on every file
     * written (0x4e90), the list emptied by every read (0x1980) */
    .mflags = MF_VARCHUNKS | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT | MF_AFTERLOAD | MF_KEEP_RESET, .xflags = XF_OS3X_READER, .check_chunk = ic323_check,
    .after_load = after_load,
    .cat_load = 2001, .cat_save = 2002, .txt_load = "Load IControl Preferences", .txt_save = "Save IControl Preferences",
    .categories = AP_CATEGORY_OS323,     /* an editor of AmigaOS 3.2.3: that category only */
    .page = PAGE(page), .after = AFTER(after), .before_write = BEFORE(before), .exit = EXIT(ex_exit),
    .wintitle = "IControl Preferences",
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.2.3 IControl 47.23",
           "Intuition settings of AmigaOS 3.2.3 (IControl.prefs): screen drag, menu snap, off-screen windows, pointer hover, border gadget look and the exception list.",
           "AmigaOS 3.2.3")
AP_MODULE(mod, IControl_OS323, "0.3 (28.11.2026)")
