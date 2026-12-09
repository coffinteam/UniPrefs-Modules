/* locale_os3x9.h - the AmigaOS 3.9 Locale editor (Prefs/Locale 44.18) and its predecessor of AmigaOS 3.5
 * (Prefs/Locale 44.16), shared by the modules Locale_OS39 and Locale_OS35. Include it after kit.h.
 *
 * The two binaries are one program: hunk 0 and the data hunk 2 are byte-identical apart from three
 * relocated pointers, and the code hunk 1 is the same instruction for instruction except the $VER string
 * and one tag: 44.18 creates the map image with BITMAP_Masking TRUE (44.18 C:0x204a), 44.16 without
 * (44.16 C:0x2044), which does not change this page (the map is blitted opaque here).
 * The offsets below are 44.18's; 44.16's code offsets are the same below C:0x1dc9 and 0xe lower from
 * C:0x2052 on (C:0x316e here = 44.16 C:0x3160); data offsets are the same.
 * Every fact checked in 44.16: docs/locale-os35-spec-2026-11-24.md.
 *
 * Use: L9_MODULE_FIELDS in the Module descriptor.
 * L9_V4418 (defined by Locale_OS39 before kit.h) selects what the 44.18 audit fixed
 * (docs/locale-os39-spec-2026-11-24.md): the country file errors and their texts, a refused country put
 * back, the zone text's width. The same code is in 44.16, so Locale_OS35 may define it too; it does not
 * yet.
 */

/* ---- Locale (locale.prefs, LCLE) ---------------------------------------- */

static int hook_country(ModState *st, const Key *k, char *err, int errlen);

static const PChunkSel locale_ch[] = { { PF_ID('L','C','L','E'), 860, 0, 0, 0 } };
static const Key locale_keys[] = {
    { .name = "Country", .label = "Country", .type = KT_STR, .off = 16, .size = 32, .min = NOR,
      .hook = hook_country, .help = "Name of a file in LOCALE:Countries (without .country)" },
    { .name = "Languages", .label = "Preferred languages", .type = KT_STRLIST, .off = 48, .size = 30, .count = 10,
      .min = NOR, .help = "In order, e.g. francais,deutsch; empty = English" },
    { .name = "GMTOffset", .label = "Time zone (minutes west of GMT)", .type = KT_INT, .off = 348, .size = 4,
      .flags = KF_SIGNED, .min = -1440, .max = 1440, .help = "-60 = one hour east of GMT" },
};

#define LCLE_COUNTRYDATA 356    /* offsetof(struct LocalePrefs, lp_CountryData) */
#define CTRY_SIZE        504    /* sizeof(struct CountryPrefs) */

#ifdef L9_V4418
/* 44.18's texts for a country file it cannot use (C:0x1000, H0:0x458 table): catalog 4 "Error in file\n%s"
 * with the path, then "\n" and the DOS error (Fault), when the file does not open (C:0xc98); catalog 5
 * "Error in IFF file\n%s" for any other read error (C:0xc5e). A catalog text with another format than one
 * %s is not used (the built-in English instead). */
static const char *l9_fmt(long id, const char *def)
{
#ifdef AP_NO_GUI
    (void)id;
    return def;
#else
    const char *f = cat_str("Sys/prefs.catalog", id, def), *p;
    int n = 0;
    for (p = f; (p = strchr(p, '%')) != NULL; p++, n++)
        if (p[1] != 's') return def;
    return n == 1 ? f : def;
#endif
}
static void l9_err_file(char *err, int errlen, const char *path)
{
    size_t n;
    snprintf(err, errlen, l9_fmt(4, "Error in file\n%s"), path);
    n = strlen(err);
    if (n + 2 >= (size_t)errlen) return;
    err[n++] = '\n';
#ifdef AP_NO_GUI
    snprintf(err + n, errlen - n, "object not found");
#else
    Fault(IoErr(), NULL, (STRPTR)(err + n), (LONG)(errlen - n));
#endif
}
#endif

/* The Locale editor copies the CTRY chunk of LOCALE:Countries/<name>.country
 * into lp_CountryData; the name alone would leave the old country's formats. */
static int hook_country(ModState *st, const Key *k, char *err, int errlen)
{
    char name[40], path[96];
    static const PChunkSel ctry = { PF_ID('C','T','R','Y'), 0, 0, 0, 0 };
#ifdef L9_V4418
    static const PChunkSel prhd = { PF_ID('P','R','H','D'), 0, 0, 0, 0 };
#endif
    PFile cf;
    u8 *buf, *src, *dst;
    u32 len, sz;
    if (key_get(st, k, name, sizeof(name))) return 20;
    snprintf(path, sizeof(path), "LOCALE:Countries/%s.country", name);
    if (!io_load(path, &buf, &len)) {
#ifdef L9_V4418
        l9_err_file(err, errlen, path);
#else
        snprintf(err, errlen, "Country: %s not found", path);
#endif
        return 10;
    }
    pf_init(&cf);
#ifdef L9_V4418
    /* 44.18 reads the country file with its prefs reader (C:0x32f8 -> C:0xb02): FORM PREF, a PRHD of
     * of 6 bytes, version 0 (C:0xc16-0xc26), a CTRY of at least 504 bytes (C:0x30fa); otherwise "Error in IFF file" */
    if (!pf_take(&cf, buf, len) || ((src = pf_find(&cf, &prhd, &sz)) != NULL && (sz < 6 || src[0]))
        || !(src = pf_find(&cf, &ctry, &sz)) || sz < CTRY_SIZE) {
        pf_free(&cf);
        snprintf(err, errlen, l9_fmt(5, "Error in IFF file\n%s"), path);
        return 10;
    }
#else
    if (!pf_take(&cf, buf, len) || !(src = pf_find(&cf, &ctry, &sz)) || sz < CTRY_SIZE) {
        pf_free(&cf);
        snprintf(err, errlen, "Country: %s has no country data", path);
        return 10;
    }
#endif
    dst = pf_need(&st->pf, &st->m->chunks[k->chunk], &sz);
    if (!dst || sz < LCLE_COUNTRYDATA + CTRY_SIZE) {
        pf_free(&cf);
        snprintf(err, errlen, "Country: locale chunk too short");
        return 20;
    }
    memcpy(dst + LCLE_COUNTRYDATA, src, CTRY_SIZE);
    pf_free(&cf);
    return 0;
}

/* Locale 44.18's defaults (its data 0x2b8, 860 bytes): united_states, GMT +300 minutes west, the US
 * country data (its CountryCode, a run-time address there, written as 'USA') */
static void put_s(u8 *d, int off, const char *t) { memcpy(d + off, t, strlen(t) + 1); }

static void locale_init(PFile *pf)
{
    u8 *d = pf_need(pf, &locale_ch[0], NULL);
    if (!d) return;
    put_s(d, 16, "united_states");
    d[350] = 300 >> 8; d[351] = 300 & 0xff;               /* lp_GMTOffset */
    d += 356;                                               /* lp_CountryData */
    d[16] = 'U'; d[17] = 'S'; d[18] = 'A';                  /* cp_CountryCode */
    d[23] = 1;                                              /* cp_TelephoneCode */
    d[24] = 1;                                              /* cp_MeasuringSystem */
    put_s(d, 25, "%A %B %e %Y %Q:%M %p");
    put_s(d, 105, "%A %B %e %Y");
    put_s(d, 145, "%Q:%M %p");
    put_s(d, 185, "%m/%d/%y %Q:%M %p");
    put_s(d, 265, "%m/%d/%y");
    put_s(d, 305, "%Q:%M %p");
    put_s(d, 345, ".");                                     /* cp_DecimalPoint */
    put_s(d, 355, ",");
    put_s(d, 365, ",");
    d[375] = 3; d[385] = 3;                                 /* cp_Grouping, cp_FracGrouping */
    put_s(d, 395, ".");                                     /* cp_MonDecimalPoint */
    put_s(d, 405, ",");
    put_s(d, 415, ",");
    d[425] = 3; d[435] = 3;
    d[445] = 2; d[446] = 2;                                 /* cp_MonFracDigits, cp_MonIntFracDigits */
    put_s(d, 447, "$");                                     /* cp_MonCS */
    put_s(d, 467, "USD");                                   /* cp_MonIntCS */
    d[488] = 1;                                             /* cp_MonPositiveSignPos */
    put_s(d, 490, "-");                                     /* cp_MonNegativeSign */
    d[501] = 1;                                             /* cp_MonNegativeSignPos */
}

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */

/* ---- Locale ------------------------------------------------------------- */

static Bind *lang_bind, *tz_bind, *ctry_bind;
static Object *avail_l, *ctry_l;
static Page *lpg;

/* "Svenska\tsvenska": shown with a capital, stored as the file is named */
static const char *lang_line(const char *v)
{
    static char line[80];
    unsigned char *c = (unsigned char *)line;
    snprintf(line, sizeof(line), "%s\t%s", v, v);
    if ((*c >= 'a' && *c <= 'z') || (*c >= 0xE0 && *c <= 0xFE && *c != 0xF7)) *c -= 0x20;
    return line;
}

/* a click on a language adds it (gadget 16, 0x316e); one already there, or an 11th, beeps */
HOOK(lang_add_func)
{
    LONG n = 0, i, a = MUIV_List_Active_Off;
    char *e = NULL;
    (void)h; (void)args;
    if (!lang_bind) return 0;
    get(o, MUIA_List_Active, &a);
    if (a < 0) return 0;
    DoMethod(o, MUIM_List_GetEntry, a, (ULONG)&e);
    nnset(o, MUIA_List_Active, MUIV_List_Active_Off);      /* so that the same line can be clicked again */
    if (!e) return 0;
    get(lang_bind->o, MUIA_List_Entries, &n);
    for (i = 0; i < n; i++) {
        char *x = NULL;
        DoMethod(lang_bind->o, MUIM_List_GetEntry, i, (ULONG)&x);
        if (x && str_ieq(x, e)) { DisplayBeep(NULL); return 0; }
    }
    if (n >= lang_bind->k->count) { DisplayBeep(NULL); return 0; }
    DoMethod(lang_bind->o, MUIM_List_InsertSingle, (ULONG)lang_line(e), MUIV_List_Insert_Bottom);
    return 0;
}
HOOKDEF(lang_add_hook, lang_add_func);

/* Clear Languages: ghosted while there is nothing to clear, as the original */
static Object *clear_btn;
HOOK(lang_count_func)
{
    (void)h; (void)o;
    if (clear_btn) set(clear_btn, MUIA_Disabled, (LONG)args[0] == 0);
    return 0;
}
HOOKDEF(lang_count_hook, lang_count_func);

/* the languages as the original lists them: #?.language (any case), capital first, the file name
 * stored, and "English" always there (0x37d8) */
static void fill_languages(Object *l)
{
    BPTR lock = Lock((STRPTR)"LOCALE:Languages", ACCESS_READ);
    struct FileInfoBlock *fib;
    DoMethod(l, MUIM_List_InsertSingle, (ULONG)lang_line("english"), MUIV_List_Insert_Sorted);
    if (!lock) return;
    if ((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
        if (Examine(lock, fib))
            while (ExNext(lock, fib)) {
                char name[108];
                size_t n;
                if (fib->fib_DirEntryType > 0) continue;
                snprintf(name, sizeof(name), "%s", (char *)fib->fib_FileName);
                n = strlen(name);
                if (n <= 9 || Stricmp((STRPTR)(name + n - 9), (STRPTR)".language")) continue;
                name[n - 9] = 0;
                if (!Stricmp((STRPTR)name, (STRPTR)"english")) continue;
                DoMethod(l, MUIM_List_InsertSingle, (ULONG)lang_line(name), MUIV_List_Insert_Sorted);
            }
        FreeDosObject(DOS_FIB, fib);
    }
    UnLock(lock);
}

/* the 33 zones of Locale 44.18 (data 0x2388), minutes west of GMT, when its table cannot be read */
static const LONG tz_west[33] = { 660, 600, 540, 480, 420, 360, 300, 240, 210, 180, 120, 60, 0, -60, -120,
                                  -180, -210, -240, -270, -300, -330, -360, -390, -420, -480, -540, -570,
                                  -600, -660, -690, -720, -750, -780 };

static int nzones(void) { return zones_count() ? zones_count() : 33; }
static LONG zone_west(int i) { return zones_count() ? -zones_east(i) : tz_west[i]; }

static int zone_index(LONG west)
{
    int i;
    for (i = 0; i < nzones(); i++) if (zone_west(i) == west) return i;
    return -1;
}

/* the zone buttons step through the zones and wrap around (0x3328, 0x33c0) */
HOOK(tz_func)
{
    LONG dir = (LONG)args[0];
    int i, n = nzones();
    (void)h; (void)o;
    if (!tz_bind) return 0;
    i = zone_index(tz_bind->val);
    if (i < 0) i = zone_index(0);
    i = (i + (dir > 0 ? 1 : n - 1)) % n;
    tz_bind->val = zone_west(i);
    bind_refresh(tz_bind);
    return 0;
}
HOOKDEF(tz_hook, tz_func);

/* a click on the map */
HOOK(map_func)
{
    (void)h; (void)o;
    if (!tz_bind) return 0;
    tz_bind->val = -(LONG)args[0];
    bind_refresh(tz_bind);
    return 0;
}
HOOKDEF(map_hook, map_func);

/* a country chosen (gadget 10, 0x3294): its file read at once; on an error the message now and the
 * country as it was (the editor takes the name anyway, a bug; without L9_V4418 the name stayed changed
 * in the state, so Save wrote it with the old country data) */
static int ctry_quiet;
HOOK(ctry_func)
{
    char *file = NULL, err[200];             /* a flag list entry starts with its value: the file */
    const Key *k;
    (void)h; (void)o; (void)args;
    if (ctry_quiet || !lpg || !ctry_bind) return 0;
    DoMethod(ctry_l, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&file);
    if (!file) return 0;
    if (!(k = key_find(lpg->m, "Country"))) return 0;
#ifdef L9_V4418
    /* bug 2 not copied: the name of a country that was refused is put back, and the list shows the
     * country as it was, so that Save/Use do not write the new name over the old country data */
    {
        u8 old[32], *f = key_field(&lpg->st, k, 32);
        if (f) memcpy(old, f, 32);
        if (key_set(&lpg->st, k, file, err, sizeof(err))) {
            LONG n = 0, i, a = MUIV_List_Active_Off;
            if (f && (f = key_field(&lpg->st, k, 32)) != NULL) memcpy(f, old, 32);
            MUI_Request(app, win, 0, (STRPTR)cat_str(CATALOG, 1, "Program Error"), (STRPTR)cat_str(CATALOG, 28, "OK"),
                        (STRPTR)"%s", (ULONG)err);
            get(ctry_l, MUIA_List_Entries, &n);
            for (i = 0; ctry_bind->init && i < n; i++) {
                char *e = NULL;
                DoMethod(ctry_l, MUIM_List_GetEntry, i, (ULONG)&e);
                if (e && !strcmp(e, ctry_bind->init)) { a = i; break; }
            }
            ctry_quiet = 1;
            set(ctry_l, MUIA_List_Active, a);
            ctry_quiet = 0;
            return 0;
        }
    }
#else
    if (key_set(&lpg->st, k, file, err, sizeof(err))) {
        MUI_Request(app, win, 0, (STRPTR)cat_str(CATALOG, 1, "Program Error"), (STRPTR)cat_str(CATALOG, 28, "OK"),
                    (STRPTR)"%s", (ULONG)err);
        return 0;
    }
#endif
    free(ctry_bind->init);                         /* taken: Save has nothing more to set */
    ctry_bind->init = NULL;
    if ((ctry_bind->init = malloc(strlen(file) + 1)) != NULL) strcpy(ctry_bind->init, file);
    return 0;
}
HOOKDEF(ctry_hook, ctry_func);

/* every refresh: an unknown time zone becomes GMT (0x261c); a country not in the list shows the
 * first one, the data unchanged (0x300a) */
static void locale_after(Page *p)
{
    LONG a = MUIV_List_Active_Off;
    lpg = p;
    if (tz_bind && zone_index(tz_bind->val) < 0) {
        tz_bind->val = 0;
        bind_refresh(tz_bind);
    }
    if (ctry_l && ctry_bind) {
        get(ctry_l, MUIA_List_Active, &a);
        if (a < 0) {
            char *line = NULL;
            ctry_quiet = 1;
            set(ctry_l, MUIA_List_Active, 0);
            ctry_quiet = 0;
            DoMethod(ctry_l, MUIM_List_GetEntry, 0, (ULONG)&line);
            if (line) {                            /* not a change: the shown one is not taken */
                free(ctry_bind->init);
                if ((ctry_bind->init = malloc(strlen(line) + 1)) != NULL) strcpy(ctry_bind->init, line);
            }
        }
    }
}

static Object *page_locale(Page *p)
{
    /* language lists without flags, as the original's (0x37d6) */
    Object *avail = flaglist_new("-"), *pref = flaglist_new("-"), *ctry = flaglist_new("Countries");
    p->wintitle = TR(4000, "Locale Preferences");
    Object *tzt, *bl, *br, *bclear, *map, *g;
    avail_l = avail;
    ctry_l = ctry;
    fill_languages(avail);
    fill_dir(ctry, "LOCALE:Countries", ".country", 1);
    lang_bind = bind(p, "Languages", pref, AD_LANGS, avail);
    ctry_bind = bind(p, "Country", ctry, AD_LIST, NULL);
#ifdef L9_V4418
    /* gadget 9 of 44.18's GUI resource: a read-only button, no bevel, transparent, its width that of
     * catalog 4011 (BUTTON_DomainString, D:0x2c0a -> D:0x3132 -> H0:0x416) */
    tzt = TextObject, MUIA_Text_PreParse, "\33c", MUIA_FixWidthTxt,
          (ULONG)TR(4011, "Time Zone: 12 Hours, 30 Minutes from GMT"), End;
#else
    tzt = TextObject, MUIA_Text_PreParse, "\33c", MUIA_FixWidthTxt, "Time Zone: -12 Hours, 45 Minutes from GMT", End;
#endif
    map = art_new(ART_MAP, TextFrame, TAG_DONE);
    tz_bind = bind(p, "GMTOffset", tzt, AD_TZ, tzt);
    if (tz_bind) tz_bind->aux2 = map;
    g = HGroup,
        Child, VGroup, MUIA_Weight, 60,
            Child, VGroup, GroupFrameT(TR(4003, "Available Languages")), Child, listview(avail), End,
            Child, VGroup, GroupFrameT(TR(4006, "Country")), MUIA_Weight, 300, Child, listview(ctry), End,
            End,
        Child, VGroup,
            Child, HGroup,
                Child, VGroup, GroupFrameT(TR(4004, "Preferred Languages")), Child, listview(pref), End,
                Child, VGroup, Child, bclear = SimpleButton(TR(4005, "Clear Languages")), Child, VSpace(0), End,
                End,
            Child, HGroup,
                Child, bl = SimpleButton("<"),
                Child, tzt,
                Child, br = SimpleButton(">"),
                End,
            Child, HGroup, Child, HSpace(0), Child, map, Child, HSpace(0), End,
            Child, VSpace(0),
            End,
        End;
    if (!g) return NULL;
    DoMethod(avail, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&lang_add_hook);
    /* the original's list opens scrolled to its end (measured on the V4 23.11, twice); pushed: after layout */
    DoMethod(app, MUIM_Application_PushMethod, (ULONG)avail, 2, MUIM_List_Jump, MUIV_List_Jump_Bottom);
    DoMethod(ctry, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&ctry_hook);
    DoMethod(bclear, MUIM_Notify, MUIA_Pressed, FALSE, (ULONG)pref, 1, MUIM_List_Clear);
    clear_btn = bclear;
    set(bclear, MUIA_Disabled, TRUE);
    DoMethod(pref, MUIM_Notify, MUIA_List_Entries, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&lang_count_hook, MUIV_TriggerValue);
    DoMethod(bl, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tz_hook, (ULONG)-1);
    DoMethod(br, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&tz_hook, 1);
    if (map) DoMethod(map, MUIM_Notify, ARTA_Value, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
                      (ULONG)&map_hook, MUIV_TriggerValue);
    return g;
}

/* Save/Use: TZONE follows the zone when the user agrees (tzone.h) */
#include "tzone.h"
static int locale_before(Page *p) { return tz_bind ? tz_follow(tz_bind->val, p->saving) : 1; }

#endif

#define L9_MODULE_FIELDS \
    .title = "Locale", .kind = MK_IFF, .mflags = MF_SIZE_ERROR | MF_EXT, .xflags = XF_F35_READER, .cat_load = 4001, .cat_save = 4002, .txt_load = "Load Locale Preferences", \
    .txt_save = "Save Locale Preferences", .file = "locale.prefs", .editor = "SYS:Prefs/Locale", \
    .chunks = locale_ch, .nchunks = SIZEOF(locale_ch), .keys = locale_keys, .nkeys = SIZEOF(locale_keys), \
    .init = locale_init, .page = PAGE(page_locale), .wintitle = "Locale Preferences", .after = AFTER(locale_after), \
    .before_write = BEFORE(locale_before)
