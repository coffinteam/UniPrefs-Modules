/* locale_os3x.h - the AmigaOS 3.0 and AmigaOS 3.1 Locale editor (Prefs/Locale 39.1, 22720 bytes, one binary
 * in both releases), shared by the modules Locale_OS31 and Locale_OS30. Include it after kit.h.
 *
 * docs/locale-os31-os30-spec-2026-11-24.md has every fact with its offset: C: = code hunk 0, D: = data
 * hunk 1 of the load file. In short: ENV:Sys/locale.prefs, FORM PREF, PRHD (six zero bytes, D:0x1f4),
 * LCLE of 860 bytes (struct LocalePrefs, C:0x1848); Save writes ENVARC: then ENV:, Use ENV: (C:0x9b2, 0x9e0).
 *
 * Original bugs not copied (spec section 8): 1 a country not in the list is replaced by the first one of the
 * list, capitalised, without its country data (C:0x1748): here the file's country stays and nothing is
 * selected; 2 a country whose file fails to load is taken anyway (C:0x2374): here it is refused and the
 * country stays; 3 a country file without a CTRY chunk changes the name only: refused too; 4 names of 30
 * (languages) or 32 (countries) characters or more overflow the field (C:0x2284, 0x237c): refused (beep);
 * 5 the map is drawn 318 columns wide (C:0x3022): all 320 here; 6 a click is tested one atlas row above
 * the one drawn (C:0x3244 vs 0x2fe0) and on one column too many (C:0x3228): the row drawn, w columns;
 * 7 "English" listed twice when LOCALE:Languages has english.language (C:0x1194): once.
 *
 * The AmigaOS 3.1.4 editor (Prefs/Locale 45.2, module Locale_OS314) is the same program rebuilt: define
 * L3_OS as 314 before the include. It differs in the file name (ENV:Sys/Locale.prefs), where its data sit
 * (hunk 1) and how the chosen zone is drawn; docs/locale-os314-spec-2026-11-24.md.
 *
 * The AmigaOS 3.2.3 editor (Prefs/Locale 47.14, module Locale_OS323) is 45.2 on the AmigaOS 3.2 prefs
 * framework: define L3_OS as 323. Over 45.2 it changes where its data sit (hunk 1 at 0, 0x8bc, 0x1cc8), the
 * catalog number of "Error accessing file" (29, 28 being the AmigaGuide text) and the size of the time zone
 * text (60 bytes); docs/locale-os323-spec-2026-11-24.md.
 */

#ifndef L3_OS
#define L3_OS 31
#endif
#if L3_OS == 314 || L3_OS == 323
#define L3_FILE "Locale.prefs"          /* 45.2: "ENV:Sys/Locale.prefs" (C:0x6f2), "ENVARC:Sys/Locale.prefs" (C:0x73e);
                                           47.14: C:0x95c, C:0x9a8 */
#else
#define L3_FILE "locale.prefs"
#endif

#define L3_EDITOR "SYS:Prefs/Locale"
#define L3_LCLE   860                   /* sizeof(struct LocalePrefs), C:0x17e6, 0x188c */
#define L3_CTRY   504                   /* sizeof(struct CountryPrefs), C:0x1954 */
#define L3_CDATA  356                   /* offsetof(struct LocalePrefs, lp_CountryData) */
#define L3_NZONES 33                    /* C:0x179e, 0x3272 */

/* ---- the time zone table, the map and the zone shapes (modules/common/locale_map.h, tools/locale_map.py) --
 * D:0x21dc, 33 records { atlas x, map x, width, minutes west } (8 bytes each); the world map, 320 x 173, one
 * plane, ByteRun1 by columns (D:0x4a4); the zone shapes, 2320 x 173, one plane, same packing (D:0xd98). The
 * bytes are copied exactly from Locale 39.1's data hunk 1 (the same bytes are in 44.x, 45.2 and 47.14), so
 * nothing is read from SYS:Prefs/Locale. */
#define L3_MAP_BPR 40                   /* D:0xd60: BytesPerRow 40, Rows 173 */
#define L3_ATL_BPR 290                  /* D:0x21a4: BytesPerRow 290, Rows 173 */
#define L3_ROWS    173

#ifndef AP_NO_GUI
#include "locale_map.h"
#define l3_tab locale_zone_tab
static const u8 *l3_table(void) { return l3_tab; }
static int l3_field(const u8 *t, int i, int f) { return (int)(short)((t[i * 8 + f * 2] << 8) | t[i * 8 + f * 2 + 1]); }
static int l3_zone_of(LONG west)
{
    const u8 *t = l3_table();
    int i;
    if (!t) return -1;
    for (i = 0; i < L3_NZONES; i++) if (l3_field(t, i, 3) == west) return i;
    return -1;
}
#endif

/* ---- keys ------------------------------------------------------------------------------------------------ */

static int l3_hook_country(ModState *st, const Key *k, char *err, int errlen);
static int l3_hook_gmt(ModState *st, const Key *k, char *err, int errlen);

static const PChunkSel l3_chunks[] = { { PF_ID('L','C','L','E'), L3_LCLE, 0, 0, 0 } };
static const Key l3_keys[] = {
    /* lp_CountryName[32]: the name of LOCALE:Countries/<name>.country as the file is named (C:0x2374) */
    { .name = "Country", .label = "Country", .type = KT_STR, .off = 16, .size = 32, .min = NOR,
      .hook = l3_hook_country, .help = "Name of a file in LOCALE:Countries (without .country)" },
    /* lp_PreferredLanguages[10][30] (C:0x146e, 0x2270) */
    { .name = "Languages", .label = "Preferred Languages", .type = KT_STRLIST, .off = 48, .size = 30, .count = 10,
      .min = NOR, .help = "In order, e.g. deutsch,francais; empty = English" },
    /* lp_GMTOffset, minutes west of GMT: one of the 33 zones of D:0x21dc, -780 (13 hours east) .. 660 */
    { .name = "GMTOffset", .label = "Time Zone (minutes west of GMT)", .type = KT_INT, .off = 348, .size = 4,
      .flags = KF_SIGNED, .min = -780, .max = 660, .hook = l3_hook_gmt, .help = "-60 = one hour east of GMT" },
};

/* a country chosen: its file read at once into lp_CountryData, as the editor does (C:0x2302): an IFF FORM
 * PREF whose CTRY chunk gives 504 bytes (C:0x1922); a longer chunk gives its first 504. A missing file,
 * another file or a short chunk is refused and nothing changes (the editor took the name anyway: bug 2). */
static int l3_hook_country(ModState *st, const Key *k, char *err, int errlen)
{
    char name[40], path[96];
    static const PChunkSel ctry = { PF_ID('C','T','R','Y'), 0, 0, 0, 0 };
    PFile cf;
    u8 *buf, *src, *dst;
    u32 len, sz;
    if (key_get(st, k, name, sizeof(name))) return 20;
    snprintf(path, sizeof(path), "LOCALE:Countries/%s.country", name);
    if (!io_load(path, &buf, &len)) {
        snprintf(err, errlen, "Country: %s not found", path);
        return 10;
    }
    pf_init(&cf);
    if (!pf_take(&cf, buf, len) || !(src = pf_find(&cf, &ctry, &sz)) || sz < L3_CTRY) {
        pf_free(&cf);
        snprintf(err, errlen, "Country: %s has no country data", path);
        return 10;
    }
    dst = pf_need(&st->pf, &st->m->chunks[k->chunk], &sz);
    if (!dst || sz < L3_CDATA + L3_CTRY) {
        pf_free(&cf);
        snprintf(err, errlen, "Country: locale chunk too short");
        return 20;
    }
    memcpy(dst + L3_CDATA, src, L3_CTRY);
    pf_free(&cf);
    return 0;
}

/* the editor only ever stores one of its 33 zones (a file with another value shows GMT, C:0x1772): the same
 * values are refused here (the table of locale_map.h); in the CLI-only build the range -780..660 alone */
static int l3_hook_gmt(ModState *st, const Key *k, char *err, int errlen)
{
#ifndef AP_NO_GUI
    char v[16];
    if (!key_get(st, k, v, sizeof(v)) && l3_table() && l3_zone_of(strtol(v, NULL, 10)) < 0) {
        snprintf(err, errlen, "GMTOffset: %s is not one of the editor's time zones", v);
        return 10;
    }
#else
    (void)st; (void)k; (void)err; (void)errlen;
#endif
    return 0;
}

/* the editor's defaults (C:0x146e-0x15f4, on a cleared 860-byte block): united_states, 300 minutes west,
 * the US country data; lp_PreferredLanguages empty, lp_Flags 0, cp_CalendarType 0 */
static void l3_put(u8 *d, int off, const char *t) { memcpy(d + off, t, strlen(t) + 1); }

static void l3_init(PFile *pf)
{
    u8 *d = pf_need(pf, &l3_chunks[0], NULL);
    if (!d) return;
    memset(d, 0, L3_LCLE);
    l3_put(d, 16, "united_states");                         /* C:0x14a4 */
    d[350] = 300 >> 8; d[351] = 300 & 0xff;                 /* lp_GMTOffset, C:0x14b0 */
    d += L3_CDATA;
    d[16] = 'U'; d[17] = 'S'; d[18] = 'A';                  /* cp_CountryCode 0x55534100, C:0x14bc */
    d[23] = 1;                                              /* cp_TelephoneCode 1, C:0x14c6 */
    d[24] = 1;                                              /* cp_MeasuringSystem 1, C:0x14ca */
    l3_put(d, 25, "%A %B %e %Y %Q:%M %p");                  /* cp_DateTimeFormat, C:0x14d4 */
    l3_put(d, 105, "%A %B %e %Y");                          /* cp_DateFormat */
    l3_put(d, 145, "%Q:%M %p");                             /* cp_TimeFormat */
    l3_put(d, 185, "%m/%d/%y %Q:%M %p");                    /* cp_ShortDateTimeFormat */
    l3_put(d, 265, "%m/%d/%y");                             /* cp_ShortDateFormat */
    l3_put(d, 305, "%Q:%M %p");                             /* cp_ShortTimeFormat */
    l3_put(d, 345, ".");                                    /* cp_DecimalPoint, C:0x151c */
    l3_put(d, 355, ",");                                    /* cp_GroupSeparator */
    l3_put(d, 365, ",");                                    /* cp_FracGroupSeparator */
    d[375] = 3;                                             /* cp_Grouping "\3" */
    d[385] = 3;                                             /* cp_FracGrouping */
    l3_put(d, 395, ".");                                    /* cp_MonDecimalPoint */
    l3_put(d, 405, ",");                                    /* cp_MonGroupSeparator */
    l3_put(d, 415, ",");                                    /* cp_MonFracGroupSeparator */
    d[425] = 3;                                             /* cp_MonGrouping */
    d[435] = 3;                                             /* cp_MonFracGrouping */
    d[445] = 2; d[446] = 2;                                 /* cp_MonFracDigits, cp_MonIntFracDigits, C:0x1594 */
    l3_put(d, 447, "$");                                    /* cp_MonCS; cp_MonSmallCS "" */
    l3_put(d, 467, "USD");                                  /* cp_MonIntCS; cp_MonPositiveSign "" */
    d[488] = 1;                                             /* cp_MonPositiveSignPos, C:0x15d4 */
    l3_put(d, 490, "-");                                    /* cp_MonNegativeSign */
    d[501] = 1;                                             /* cp_MonNegativeSignPos, C:0x15ee */
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the editor's (C:0x220), by its numbers */

/* ---- the world map: the editor's own drawing (C:0x2f7e) and click (C:0x3156) ---------------------------- */

static u8 *l3_mapc, *l3_atlc;           /* unpacked planes, chip memory */
static int l3_map_tried;
static struct BitMap l3_mapbm, l3_atlbm;

/* ByteRun1 packed column by column (C:0x2dc0): each byte goes one row down, a column after Rows bytes */
static int l3_unpack(const u8 *s, const u8 *end, u8 *dst, int bpr, int rows)
{
    LONG n = (LONG)bpr * rows;
    int row = 0, col = 0;
    while (n > 0 && s < end) {
        signed char c = (signed char)*s++;
        LONG k;
        if (c >= 0) {
            for (k = c + 1; k > 0 && s < end && n > 0; k--, n--) {
                dst[row * bpr + col] = *s++;
                if (++row >= rows) { row = 0; col++; }
            }
        } else if (c != -128) {
            u8 b = s < end ? *s++ : 0;
            for (k = 1 - c; k > 0 && n > 0; k--, n--) {
                dst[row * bpr + col] = b;
                if (++row >= rows) { row = 0; col++; }
            }
        }
    }
    return n <= 0;
}

static void l3_map_load(void)
{
    if (l3_map_tried) return;
    l3_map_tried = 1;
    if ((l3_mapc = AllocVec(L3_MAP_BPR * L3_ROWS, MEMF_CHIP | MEMF_CLEAR)) != NULL &&
        (l3_atlc = AllocVec(L3_ATL_BPR * L3_ROWS, MEMF_CHIP | MEMF_CLEAR)) != NULL &&
        l3_unpack(locale_map_packed, locale_map_packed + LOCALE_MAP_PACKED_LEN, l3_mapc, L3_MAP_BPR, L3_ROWS) &&
        l3_unpack(locale_atlas_packed, locale_atlas_packed + LOCALE_ATLAS_PACKED_LEN, l3_atlc, L3_ATL_BPR, L3_ROWS)) {
        /* the map: one plane, the others NULL = zeros, so its pixels are pens 0 and 1 (D:0xd60) */
        InitBitMap(&l3_mapbm, 8, L3_MAP_BPR * 8, L3_ROWS);
        l3_mapbm.Planes[0] = l3_mapc;
        /* the zone shapes: depth 2, both planes the same data (C:0x2f36) */
        InitBitMap(&l3_atlbm, 2, L3_ATL_BPR * 8, L3_ROWS);
        l3_atlbm.Planes[0] = l3_atlbm.Planes[1] = l3_atlc;
    } else {
        if (l3_mapc) { FreeVec(l3_mapc); l3_mapc = NULL; }
        if (l3_atlc) { FreeVec(l3_atlc); l3_atlc = NULL; }
    }
}

#define L3_MW 320                       /* the map gadget's inside: 320 x 172 (bevel 324 x 176, C:0x1ff4) */
#define L3_MH 172

struct L3Map { struct MUI_EventHandlerNode ehn; int added; LONG west; };
static struct MUI_CustomClass *l3_map_mcc;
static Bind *l3_tz;
static Object *l3_tzt, *l3_mapo;
static void l3_tz_show(void);

static void l3_map_draw(Object *obj, struct L3Map *d)
{
    struct RastPort *rp = _rp(obj);
    LONG x = _mleft(obj), y = _mtop(obj);
    int z, one = GetBitMapAttr(rp->BitMap, BMA_DEPTH) == 1;
    ULONG mask = rp->Mask;
    if (!l3_mapc) return;
    /* the map from source row scroll + 1 (scroll 0: the MUI page shows the whole map), minterm 0xC0 */
    BltBitMapRastPort(&l3_mapbm, 0, 1, rp, x, y, L3_MW, L3_MH, 0xC0);
    if ((z = l3_zone_of(d->west)) < 0) return;
#if L3_OS == 314 || L3_OS == 323
    /* 45.2 (C:0x2e24, 0x2eba): the shape XORed (0x60) into bit-planes 0 and 1 at any depth, so the map's
     * pens 0 and 1 become 3 and 2; 47.14 XORs it into a two-plane copy of the map (write mask 3, C:0x39ce,
     * 0x3ad4) and copies that (0xC0, C:0x3b20): the same pens */
    (void)one;
    SetWriteMask(rp, 3);
    BltBitMapRastPort(&l3_atlbm, l3_field(l3_tab, z, 0), 1, rp, x + l3_field(l3_tab, z, 1), y,
                      l3_field(l3_tab, z, 2), L3_MH, 0x60);
#else
    /* the zone: its shape into bit-plane 1 only (pens 2 and 3), on a one-plane screen inverted (0x60) */
    if (!one) SetWriteMask(rp, 2);
    BltBitMapRastPort(&l3_atlbm, l3_field(l3_tab, z, 0), 1, rp, x + l3_field(l3_tab, z, 1), y,
                      l3_field(l3_tab, z, 2), L3_MH, one ? 0x60 : 0xC0);
#endif
    SetWriteMask(rp, mask);
}

static ULONG l3_map_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                             register Msg msg __asm("a1"))
{
    struct L3Map *d = INST_DATA(cl, obj);
    switch (msg->MethodID) {
    case MUIM_AskMinMax: {
        struct MUI_MinMax *mm;
        DoSuperMethodA(cl, obj, msg);                /* first: MUI 3.8 sets MinMaxInfo in the call */
        mm = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
        mm->MinWidth += L3_MW; mm->DefWidth += L3_MW; mm->MaxWidth += L3_MW;
        mm->MinHeight += L3_MH; mm->DefHeight += L3_MH; mm->MaxHeight += L3_MH;
        return 0;
    }
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (((struct MUIP_Draw *)msg)->flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE)) l3_map_draw(obj, d);
        return 0;
    case MUIM_Show:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        if (!d->added) {
            d->ehn.ehn_Object = obj;
            d->ehn.ehn_Class = cl;
            d->ehn.ehn_Events = IDCMP_MOUSEBUTTONS;
            DoMethod(_win(obj), MUIM_Window_AddEventHandler, (ULONG)&d->ehn);
            d->added = 1;
        }
        return TRUE;
    case MUIM_Hide:
    case MUIM_Cleanup:
        if (d->added) { DoMethod(_win(obj), MUIM_Window_RemEventHandler, (ULONG)&d->ehn); d->added = 0; }
        break;
    case MUIM_HandleEvent: {
        struct IntuiMessage *im = ((struct MUIP_HandleEvent *)msg)->imsg;
        LONG mx, my;
        int i;
        if (!im || im->Class != IDCMP_MOUSEBUTTONS || im->Code != SELECTDOWN || !l3_atlc) return 0;
        mx = im->MouseX - _mleft(obj);
        my = im->MouseY - _mtop(obj);
        if (mx < 0 || my < 0 || mx >= L3_MW || my >= L3_MH) return 0;
        /* the first zone (table order) whose shape has the pixel; outside every shape nothing (C:0x3204) */
        for (i = 0; i < L3_NZONES; i++) {
            int zx = l3_field(l3_tab, i, 1), zw = l3_field(l3_tab, i, 2), ax = l3_field(l3_tab, i, 0) + (int)(mx - zx);
            if (mx < zx || mx >= zx + zw) continue;
            if ((l3_atlc[(my + 1) * L3_ATL_BPR + ax / 8] >> (7 - ax % 8)) & 1) {
                char v[16];
                snprintf(v, sizeof(v), "%d", l3_field(l3_tab, i, 3));
                if (l3_tz) value_set(l3_tz, v);
                l3_tz_show();
                return MUI_EventHandlerRC_Eat;
            }
        }
        return 0;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

/* ---- the time zone text (C:0x1cda): "Time Zone: " in the text pen, the value in the highlight pen,
 * centred; hours and minutes of lp_GMTOffset both without sign, "GMT" for 0 ----------------------------- */

static LONG l3_west(void)
{
    const char *v = l3_tz ? value_get(l3_tz) : NULL;
    return v ? strtol(v, NULL, 10) : 0;
}

/* RawDoFmt, as the editor formats (C:0x3280): its catalogs' formats (e.g. "%lD") behave the same */
static void l3_fmt(char *out, const char *fmt, ULONG a, ULONG b)
{
    ULONG args[2];
    args[0] = a; args[1] = b;
    RawDoFmt((STRPTR)fmt, args, (void (*)(void))"\x16\xc0\x4e\x75", out);   /* move.b d0,(a3)+; rts */
}

static void l3_tz_show(void)
{
    static char line[200];
    char val[120];
    LONG w = l3_west(), h = w / 60, m = w - h * 60;
    if (h < 0) h = -h;
    if (m < 0) m = -m;
    val[0] = 0;
    /* the catalog's texts are short (40 characters in the shipped catalogs); kept inside val */
    if (m) {
        const char *f = TR(4009, "%ld Hours, %ld Minutes from GMT");
        if (strlen(f) < 80) l3_fmt(val, f, (ULONG)h, (ULONG)m);
    } else if (h) {
        const char *f = TR(4008, "%ld Hours from GMT");
        if (strlen(f) < 80) l3_fmt(val, f, (ULONG)h, 0);
    } else
        snprintf(val, sizeof(val), "%s", TR(4010, "GMT"));
#if L3_OS == 323
    val[59] = 0;                        /* 47.14: VSNPrintf / Strncpy into 60 bytes (C:0x2194, 0x21ea) */
#endif
    snprintf(line, sizeof(line), MUIX_C MUIX_PT "%s" MUIX_PH "%s", TR(4007, "Time Zone: "), val);
    if (l3_tzt) set(l3_tzt, MUIA_Text_Contents, (ULONG)line);
    if (l3_mapo) {
        struct L3Map *d = INST_DATA(l3_map_mcc->mcc_Class, l3_mapo);
        d->west = w;
        MUI_Redraw(l3_mapo, MADF_DRAWOBJECT);
    }
}

/* ---- languages and countries ----------------------------------------------------------------------------- */

static Bind *l3_lang, *l3_ctry;
static Object *l3_avail, *l3_ctryl, *l3_clear;
static Page *l3_pg;

/* "Svenska\tsvenska": the first character in upper case as utility.library's ToUpper (C:0x11c0), the file's
 * own name kept as the value (the editor keeps the first character in ln_Pri, C:0x11ae) */
static const char *l3_line(const char *v, int spaces)
{
    static char line[240];
    unsigned char *c = (unsigned char *)line;
    snprintf(line, sizeof(line), "%s\t%s", v, v);
    if ((*c >= 'a' && *c <= 'z') || (*c >= 0xE0 && *c <= 0xFE && *c != 0xF7)) *c -= 0x20;
    if (spaces)                  /* a country shown with spaces for '_' (user 28.11.2026); the value keeps them */
        for (; *c && *c != '\t'; c++) if (*c == '_') *c = ' ';
    return line;
}

/* a drawer's #?<suffix> files (any case, files only, C:0x1118: ExAll + ParsePatternNoCase), sorted with
 * Stricmp; "english" added first for the languages (C:0x19f4) */
static void l3_fill(Object *l, const char *dir, const char *suffix, const char *first)
{
    BPTR lock;
    struct FileInfoBlock *fib;
    size_t sl = strlen(suffix);
    if (first) DoMethod(l, MUIM_List_InsertSingle, (ULONG)l3_line(first, 0), MUIV_List_Insert_Sorted);
    if (!(lock = Lock((STRPTR)dir, ACCESS_READ))) return;
    if ((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
        if (Examine(lock, fib))
            while (ExNext(lock, fib)) {
                char name[108];
                size_t n;
                if (fib->fib_DirEntryType > 0) continue;
                snprintf(name, sizeof(name), "%s", (char *)fib->fib_FileName);
                n = strlen(name);
                if (n <= sl || Stricmp((STRPTR)(name + n - sl), (STRPTR)suffix)) continue;
                name[n - sl] = 0;
                if (first && !Stricmp((STRPTR)name, (STRPTR)first)) continue;      /* bug 7 */
                DoMethod(l, MUIM_List_InsertSingle, (ULONG)l3_line(name, !first), MUIV_List_Insert_Sorted);
            }
        FreeDosObject(DOS_FIB, fib);
    }
    UnLock(lock);
}

/* a click on an available language adds it at the end (gadget 12, C:0x220a); one already there, an 11th,
 * or one too long for the field beeps */
HOOK(l3_add_func)
{
    LONG n = 0, i, a = MUIV_List_Active_Off;
    char *e = NULL;
    (void)h; (void)args;
    if (!l3_lang) return 0;
    get(o, MUIA_List_Active, &a);
    if (a < 0) return 0;
    DoMethod(o, MUIM_List_GetEntry, a, (ULONG)&e);
    nnset(o, MUIA_List_Active, MUIV_List_Active_Off);      /* so that the same line can be clicked again */
    if (!e) return 0;
    get(l3_lang->o, MUIA_List_Entries, &n);
    for (i = 0; i < n; i++) {
        char *x = NULL;
        DoMethod(l3_lang->o, MUIM_List_GetEntry, i, (ULONG)&x);
        if (x && str_ieq(x, e)) { DisplayBeep(NULL); return 0; }
    }
    if (n >= l3_lang->k->count || strlen(e) >= (size_t)l3_lang->k->size) { DisplayBeep(NULL); return 0; }   /* bug 4 */
    DoMethod(l3_lang->o, MUIM_List_InsertSingle, (ULONG)l3_line(e, 0), MUIV_List_Insert_Bottom);
    return 0;
}
HOOKDEF(l3_add_hook, l3_add_func);

/* Clear Languages ghosted while the list is empty (C:0x20a4) */
HOOK(l3_count_func)
{
    (void)h; (void)o;
    if (l3_clear) set(l3_clear, MUIA_Disabled, (LONG)args[0] == 0);
    return 0;
}
HOOKDEF(l3_count_hook, l3_count_func);

/* a country chosen (gadget 15, C:0x2302): its file read at once; an error shows the editor's requester
 * (C:0x29f8: "Program Error", the message, "OK") and the country stays as it was (bug 2) */
static int l3_quiet;

/* "Error accessing file": 28 in 39.1 and 45.2; 29 in 47.14 (C:0x3498 adds 23 to error 6; 28 is its AmigaGuide
 * text), whose catalogs follow */
#if L3_OS == 323
#define L3_EACCESS 29
#else
#define L3_EACCESS 28
#endif

/* the editor's error texts are numbers 22, 27 and 28 of the AmigaOS 3.0/3.1 prefs.catalog; the AmigaOS 3.9
 * catalog gives those numbers other texts (26 "_Use", 27 "_Cancel", 28 "OK"). A catalog whose 27 and 28 are
 * not the two formats (one and two %s) is not the editor's: its built-in English is used then */
static int l3_nfmt(const char *f)
{
    int n = 0;
    for (; *f; f++) if (f[0] == '%' && f[1] == 's') n++;
    return n;
}

/* the list shows the country of the settings again (none when it is not in the list) */
static void l3_ctry_reselect(const Key *k)
{
    char cur[40];
    LONG n = 0, i, a = MUIV_List_Active_Off;
    if (key_get(&l3_pg->st, k, cur, sizeof(cur))) return;
    get(l3_ctryl, MUIA_List_Entries, &n);
    for (i = 0; i < n; i++) {
        char *e = NULL;
        DoMethod(l3_ctryl, MUIM_List_GetEntry, i, (ULONG)&e);
        if (e && str_ieq(e, cur)) { a = i; break; }
    }
    l3_quiet = 1;
    set(l3_ctryl, MUIA_List_Active, a);
    l3_quiet = 0;
}

HOOK(l3_ctry_func)
{
    char *file = NULL, err[200], msg[300], path[96];
    u8 old[32], *f;
    const Key *k;
    BPTR lk;
    (void)h; (void)o; (void)args;
    if (l3_quiet || !l3_pg || !l3_ctry) return 0;
    DoMethod(l3_ctryl, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&file);
    if (!file) return 0;
    if (!(k = key_find(l3_pg->m, "Country"))) return 0;
    if (strlen(file) >= (size_t)k->size) {                                  /* bug 4 */
        DisplayBeep(NULL);
        l3_ctry_reselect(k);
        return 0;
    }
    if ((f = key_field(&l3_pg->st, k, 32)) != NULL) memcpy(old, f, 32);
    if (key_set(&l3_pg->st, k, file, err, sizeof(err))) {
        if (f && (f = key_field(&l3_pg->st, k, 32)) != NULL) memcpy(f, old, 32);   /* the name back, bytes as read */
        snprintf(path, sizeof(path), "LOCALE:Countries/%s.country", file);
        static const char e27[] = "Error processing IFF file\n%s", e28[] = "Error accessing file\n%s,\n%s";
        const char *f27, *f28;
        char fault[100];
        int own;
        lk = Lock((STRPTR)path, ACCESS_READ);
        if (lk) UnLock(lk);                                                 /* read, but not a country file */
        else Fault(IoErr(), NULL, (STRPTR)fault, sizeof(fault));            /* before the catalog is read */
        f27 = TR(27, e27);
        f28 = TR(L3_EACCESS, e28);
        own = l3_nfmt(f27) == 1 && l3_nfmt(f28) == 2;
        if (!own) { f27 = e27; f28 = e28; }
        if (lk) snprintf(msg, sizeof(msg), f27, path);
        else snprintf(msg, sizeof(msg), f28, path, fault);
        MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)(own ? TR(22, "OK") : "OK"), (STRPTR)"%s", (ULONG)msg);
        l3_ctry_reselect(k);                                                /* the old country shown again */
        return 0;
    }
    free(l3_ctry->init);                           /* taken: Save has nothing more to set */
    l3_ctry->init = NULL;
    if ((l3_ctry->init = malloc(strlen(file) + 1)) != NULL) strcpy(l3_ctry->init, file);
    return 0;
}
HOOKDEF(l3_ctry_hook, l3_ctry_func);

/* every refresh (C:0x2020): a time zone not in the table becomes GMT (C:0x1772); a country not in the
 * list stays as it is, nothing selected (bug 1) */
static void l3_after(Page *p)
{
    l3_pg = p;
    if (l3_tz && l3_table() && l3_zone_of(l3_west()) < 0) value_set(l3_tz, "0");
    l3_tz_show();
}

/* the map's bevel has GT_VisualInfo only, so it is raised, in 39.1 as in 45.2 (docs/locale-os314-spec) */
#define L3_MAPFRAME MUIA_Frame, MUIV_Frame_Button

static Object *l3_label(const char *t) { return TextObject, MUIA_Text_PreParse, (ULONG)"\33c", MUIA_Text_Contents, (ULONG)t, End; }

/* the window of C:0x1976, gadgets of D:0x28a-0x34c: Available Languages and Country on the left,
 * Preferred Languages with Clear Languages on the right, the time zone line and the map below them
 * (the screen-height variant with a 79-line map and a scroller, C:0x1a64, is not needed in MUI) */
static Object *l3_page(Page *p)
{
    Object *avail, *pref, *ctry, *map = NULL, *tzt, *bclear, *g;
    p->wintitle = TR(4000, "Locale Preferences");
    l3_pg = p;
    if (!l3_map_mcc)
        l3_map_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, sizeof(struct L3Map), (APTR)l3_map_dispatch);
    l3_map_load();
    avail = flaglist_new("-");                     /* plain lists: the editor shows no flags */
    pref = flaglist_new("-");
    ctry = flaglist_new("-");
    if (!avail || !pref || !ctry) return NULL;
    l3_avail = avail;
    l3_ctryl = ctry;
    l3_fill(avail, "LOCALE:Languages", ".language", "english");
    l3_fill(ctry, "LOCALE:Countries", ".country", NULL);
    l3_lang = bind(p, "Languages", pref, AD_LANGS, avail);
    l3_ctry = bind(p, "Country", ctry, AD_LIST, NULL);
    l3_tz = bind(p, "GMTOffset", NULL, AD_VALUE, NULL);
    tzt = TextObject, MUIA_Text_PreParse, (ULONG)"\33c", MUIA_Text_Contents, (ULONG)"", End;
    /* 45.2 draws a plain (raised) bevel box: DrawBevelBoxA with GT_VisualInfo only (C:0x1dd6) */
    if (l3_map_mcc) map = NewObject(l3_map_mcc->mcc_Class, NULL, L3_MAPFRAME, MUIA_Background, MUII_BACKGROUND, TAG_DONE);
    l3_tzt = tzt;
    l3_mapo = map;
    g = HGroup,
        Child, VGroup,
            Child, VGroup, MUIA_VertWeight, 30,
                Child, l3_label(TR(4003, "Available Languages")), Child, listview(avail), End,
            Child, VGroup,
                Child, l3_label(TR(4006, "Country")), Child, listview(ctry), End,
            End,
        Child, VGroup,
            Child, HGroup, MUIA_VertWeight, 30,
                Child, VGroup, Child, l3_label(TR(4004, "Preferred Languages")), Child, listview(pref), End,
                Child, VGroup, Child, VSpace(0), Child, bclear = SimpleButton(TR(4005, "Clear Languages")),
                    Child, VSpace(0), Child, VSpace(0), Child, VSpace(0), End,
                End,
            Child, tzt,
            Child, map ? map : VSpace(0),
            End,
        End;
    if (!g) return NULL;
    DoMethod(avail, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&l3_add_hook);
    DoMethod(ctry, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&l3_ctry_hook);
    DoMethod(bclear, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)pref, 1, MUIM_List_Clear);
    l3_clear = bclear;
    set(bclear, MUIA_Disabled, TRUE);
    DoMethod(pref, MUIM_Notify, MUIA_List_Entries, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&l3_count_hook, MUIV_TriggerValue);
    return g;
}

/* Save/Use: TZONE follows the zone when the user agrees (tzone.h) */
#include "tzone.h"
static int l3_before(Page *p) { return tz_follow(l3_west(), p->saving); }

/* after the window is gone: forget the objects, free the map and the table, the class */
static void l3_exit(void)
{
    l3_lang = l3_ctry = l3_tz = NULL;
    l3_avail = l3_ctryl = l3_clear = l3_tzt = l3_mapo = NULL;
    l3_pg = NULL;
    if (l3_map_mcc) { MUI_DeleteCustomClass(l3_map_mcc); l3_map_mcc = NULL; }
    if (l3_mapc) { FreeVec(l3_mapc); l3_mapc = NULL; }
    if (l3_atlc) { FreeVec(l3_atlc); l3_atlc = NULL; }
    l3_map_tried = 0;
}
#endif

/* the descriptor's fields shared by both modules: the file, the keys, the menus' requester titles
 * (cat 4001/4002, C:0x1066), a short LCLE chunk an IFF error (C:0x17f4) */
#define L3_MODULE_FIELDS \
    .title = "Locale", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_PROTECT_ENV | MF_PRHD_ANY | MF_EXT, .xflags = XF_OS3X_READER, .file = L3_FILE, \
    .cat_load = 4001, .cat_save = 4002, .txt_load = "Load Locale Preferences", .txt_save = "Save Locale Preferences", \
    .editor = L3_EDITOR, .chunks = l3_chunks, .nchunks = SIZEOF(l3_chunks), \
    .keys = l3_keys, .nkeys = SIZEOF(l3_keys), .init = l3_init, \
    .page = PAGE(l3_page), .wintitle = "Locale Preferences", .after = AFTER(l3_after), .exit = EXIT(l3_exit), \
    .before_write = BEFORE(l3_before)
