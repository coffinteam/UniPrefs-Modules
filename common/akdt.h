/* akdt.h - the shared frame of the akDatatypes MUI prefs editors (akGIF, akSVG 43.2, Achim Stegemann):
 * ENV:Datatypes/<name>.prefs, one "KEY=VALUE\n" line per setting, cycles and a slider in two columns.
 * docs/akdt-spec-2026-11-23.md. Included by akGIF.c and akSVG.c (one module each), MK_ACTION.
 *
 * Original bugs not copied (spec section 5): 1 the last character of every line cut (only the line end
 * removed here); 2/3/5 start-up details (n/a); 4 write failures silent, quits anyway, Datatypes drawers
 * never made (reported, drawer made); 6 depth loaded without range check (clamped). Added as every
 * UniPrefs page: Reset To Defaults, Last Saved (ENVARC), Restore (ENV), Open, Save As (the editors have none).
 */

typedef struct {
    const char *label, *key;
    const char *const *entries;          /* cycle texts, NULL = slider */
    const char *const *values;           /* file words by index */
    int def;                             /* default index / value */
    int pdef;                            /* value given by the parser to an unknown word */
    int min, max;                        /* slider */
} AkRow;

#ifndef AP_NO_GUI
static const AkRow *ak_rows;
static int ak_n, ak_val[8], ak_snapv[8], ak_built;
static const char *ak_env, *ak_arc;
static Object *ak_obj[8];

static void ak_defaults(int *v) { int i; for (i = 0; i < ak_n; i++) v[i] = ak_rows[i].def; }

/* the reader (GIF 0x5fc): every line, the first key found takes it (FindToolType: key case ignored) */
static int ak_read(const char *path, int *v)
{
    BPTR f = Open((STRPTR)path, MODE_OLDFILE);
    char buf[100];
    if (!f) return 0;
    while (FGets(f, (STRPTR)buf, sizeof buf)) {
        int l = (int)strlen(buf), i;
        char *eq;
        while (l && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) buf[--l] = 0;      /* bug 1 */
        if (!(eq = strchr(buf, '='))) continue;
        *eq = 0;
        for (i = 0; i < ak_n; i++) {
            const AkRow *r = &ak_rows[i];
            if (Stricmp((STRPTR)buf, (STRPTR)r->key)) continue;
            if (!r->entries) {           /* strtol, clamped to the slider (bug 6) */
                long x = strtol(eq + 1, NULL, 10);
                v[i] = x < r->min ? r->min : x > r->max ? r->max : (int)x;
            } else {
                int k;
                v[i] = r->pdef;
                for (k = 0; r->values[k]; k++) if (!strcmp(eq + 1, r->values[k])) { v[i] = k; break; }
            }
            break;
        }
    }
    Close(f);
    return 1;
}

static int ak_write(const char *path, const int *v)
{
    char dir[64], *c;
    BPTR f;
    int i, ok = 1;
    snprintf(dir, sizeof dir, "%s", path);         /* bug 4: ENV:Datatypes / ENVARC:Datatypes made */
    if ((c = (char *)PathPart((STRPTR)dir)) != NULL) { *c = 0; if (dir[0]) { BPTR l = CreateDir((STRPTR)dir); if (l) UnLock(l); } }
    if (!(f = Open((STRPTR)path, MODE_NEWFILE))) return 0;
    for (i = 0; i < ak_n && ok; i++) {
        if (ak_rows[i].entries) ok = FPrintf(f, (STRPTR)"%s=%s\n", (ULONG)ak_rows[i].key, (ULONG)ak_rows[i].values[v[i]]) >= 0;
        else ok = FPrintf(f, (STRPTR)"%s=%lu\n", (ULONG)ak_rows[i].key, (ULONG)v[i]) >= 0;
    }
    if (!Close(f)) ok = 0;
    return ok;
}

static void ak_show(void)
{
    int i;
    for (i = 0; i < ak_n; i++)
        nnset(ak_obj[i], ak_rows[i].entries ? MUIA_Cycle_Active : MUIA_Numeric_Value, ak_val[i]);
}

HOOK(ak_gad_func)
{
    int i = (int)args[0];
    LONG v = 0;
    (void)h;
    get(o, ak_rows[i].entries ? MUIA_Cycle_Active : MUIA_Numeric_Value, &v);
    ak_val[i] = (int)v;
    return 0;
}
HOOKDEF(ak_gad_hook, ak_gad_func);

static void ak_say(const char *path)
{
    MUI_Request(app, win, 0, NULL, (STRPTR)"OK", (STRPTR)"Cannot write %s.", (ULONG)path);
}

static LONG ak_fileop(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                      register char *path __asm("a1"))
{
    int v[8];
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: memcpy(v, ak_val, sizeof v); if (ak_read(path, v)) { memcpy(ak_val, v, sizeof v); ak_show(); } return 0;
    case 1: if (!ak_write(path, ak_val)) { ak_say(path); return 1; } return 0;
    case 2: ak_defaults(ak_val); ak_show(); return 0;
    case 3: ak_defaults(ak_val); ak_read(ak_arc, ak_val); ak_show(); return 0;
    case 4: ak_defaults(ak_val); ak_read(ak_env, ak_val); ak_show(); return 0;
    }
    return 1;
}
static struct Hook ak_fileop_hook[5];

static int ak_pending(Page *p) { (void)p; return ak_built && memcmp(ak_val, ak_snapv, sizeof ak_val); }

/* Save: ENVARC then ENV; Use: ENV (GIF 0x85c) */
static const char *ak_write_page(Page *p, int archive)
{
    static char m[120];
    if (!ak_built || (!p->shown && !ak_pending(p))) return NULL;
    if (archive && !ak_write(ak_arc, ak_val)) { snprintf(m, sizeof m, "Cannot write %s.", ak_arc); return m; }
    if (!ak_write(ak_env, ak_val)) { snprintf(m, sizeof m, "Cannot write %s.", ak_env); return m; }
    memcpy(ak_snapv, ak_val, sizeof ak_val);
    return NULL;
}

/* the page: two columns, label | gadget (GIF 0x82); start: ENV only, else the gadgets' defaults */
static Object *ak_page(Page *p, const AkRow *rows, int n, const char *env, const char *arc, const char *title)
{
    Object *g;
    int i;
    ak_rows = rows; ak_n = n; ak_env = env; ak_arc = arc;
    p->wintitle = title;
    ak_defaults(ak_val);
    ak_read(env, ak_val);
    memcpy(ak_snapv, ak_val, sizeof ak_val);
    for (i = 0; i < 5; i++) {
        ak_fileop_hook[i].h_Entry = (APTR)ak_fileop;
        ak_fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &ak_fileop_hook[i];
    }
    p->pending = ak_pending;
    g = ColGroup(2), MUIA_Frame, MUIV_Frame_Group, MUIA_Background, MUII_GroupBack, End;
    if (!g) return NULL;
    for (i = 0; i < n; i++) {
        const AkRow *r = &rows[i];
        ak_obj[i] = r->entries
            ? CycleObject, MUIA_Cycle_Entries, r->entries, MUIA_CycleChain, 1, End
            : SliderObject, MUIA_Numeric_Min, r->min, MUIA_Numeric_Max, r->max, MUIA_CycleChain, 1, End;
        DoMethod(ak_obj[i], MUIM_Notify, r->entries ? MUIA_Cycle_Active : MUIA_Numeric_Value, MUIV_EveryTime,
                 MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ak_gad_hook, i);
        DoMethod(g, OM_ADDMEMBER, (ULONG)MUI_MakeObject(MUIO_Label, (ULONG)r->label, MUIO_Label_SingleFrame));
        DoMethod(g, OM_ADDMEMBER, (ULONG)ak_obj[i]);
    }
    ak_built = 1;
    ak_show();
    return VGroup, Child, g, Child, VSpace(0), End;
}

static void ak_exit(void) { ak_built = 0; }
#else
#define ak_exit NULL
#define ak_write_page NULL
#endif
