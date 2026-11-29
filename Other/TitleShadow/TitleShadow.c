/* TitleShadow - ENV:titleshadow.prefs ("TSP1": a 6-byte header, then one 48-byte record per public screen); page
 * like TitleShadowPrefs 1.0 (24.09.2001, Peter Gordon, Amiga E + EasyGUI). docs/titleshadow-spec-2026-11-24.md has
 * the editor's behaviour with its code offsets (hunk 0 of SYS:Prefs/TitleShadow, 34720 bytes).
 * tsh_parse/tsh_build are host-tested: the target's file is built again byte for byte.
 *
 * Original bugs not copied (spec section 7): 1 more than 20 screens overflow the editor's record table (at most
 * 20, Add refused); 2 a truncated last record is copied from beyond the file (only whole records); 3 header byte 4,
 * the new record's name tail and byte 47 are uninitialised memory (byte 4 and byte 47 kept as read, else 0, the
 * name tail 0); 4 pen changes lost when another screen is selected before Save/Use (each record keeps its own);
 * 5 with Custom Pens off at start the active/inactive pens are replaced by the screen's FILLTEXTPEN on Save
 * (stored values kept); 6 Del enabled but doing nothing on the first entry, and ghosted after Add + select (ghosted
 * exactly while the first entry is selected); 7 a file with no record leaves an empty list (the defaults);
 * 8 FindPort without Forbid and the reply never taken (Forbid/Permit, GetMsg); 9 write errors silent (reported);
 * 10 Test then Cancel keeps the tested settings (the host's Use keeps the window; nothing to undo).
 */
#include "kit.h"

#define TSH_MAX 20                       /* the editor's record table: 960 bytes on its stack (0x5b2e) */
#define TSH_REC 48

typedef struct {
    u8 b4;                               /* header byte 4: never set by the editor (bug 3), kept as read */
    int n;
    u8 r[TSH_MAX][TSH_REC];
} TSPrefs;

/* record: name[40] (NUL-terminated, at most 39 characters), +40 UWORD shadow types (high byte Active, low byte
 * Inactive: 0 None, 1 Normal, 2 Outline, 3 Funky), +42 UWORD flags (bit 0 Custom Pens?, bit 1 Birdie mode),
 * +44 Active Pen, +45 Inactive Pen, +46 Shadow Pen, +47 unused */
enum { TR_TYPES = 40, TR_FLAGS = 42, TR_APEN = 44, TR_IPEN = 45, TR_SPEN = 46 };

/* one record's defaults (0x786e): types 0x0101 (Normal, Normal), flags 0, pens 2, 2, 1 */
static void tsh_default_rec(u8 *r, const char *name)
{
    memset(r, 0, TSH_REC);
    snprintf((char *)r, 40, "%s", name);
    r[TR_TYPES] = 1; r[TR_TYPES + 1] = 1;
    r[TR_APEN] = 2; r[TR_IPEN] = 2; r[TR_SPEN] = 1;
}

/* the editor's start (0x5ba4): "TSP1", one record "Workbench" */
void tsh_defaults(TSPrefs *t)
{
    memset(t, 0, sizeof *t);
    t->n = 1;
    tsh_default_rec(t->r[0], "Workbench");
}

/* the loader (0x717c): 0 = read, 1 = not a TitleShadow file (TSP0 = TitleShadowPrefs' older format) */
int tsh_parse(TSPrefs *t, const u8 *b, u32 len)
{
    u32 p;
    int i, cnt;
    if (len >= 12 && !memcmp(b, "TSP0", 4)) {
        /* 0x724e: one set of values for all screens (+4 types, +6 flags, +8..+10 pens, +11 count), then the
         * names from +14, each the next at strlen + 3 */
        memset(t, 0, sizeof *t);
        cnt = b[11];
        for (p = 14, i = 0; p < len && i < cnt && i < TSH_MAX; i++) {
            u32 l = 0;
            while (p + l < len && b[p + l]) l++;
            memset(t->r[i], 0, TSH_REC);
            memcpy(t->r[i], b + p, l > 39 ? 39 : l);
            memcpy(t->r[i] + TR_TYPES, b + 4, 4);
            memcpy(t->r[i] + TR_APEN, b + 8, 3);
            p += l + 3;
        }
        t->n = i;
    } else if (len >= 6 && !memcmp(b, "TSP1", 4)) {
        /* 0x73b4: count at +5, the records from +6 (bugs 1, 2: at most 20, whole records only) */
        memset(t, 0, sizeof *t);
        t->b4 = b[4];
        cnt = b[5];
        for (p = 6, i = 0; p + TSH_REC <= len && i < cnt && i < TSH_MAX; i++, p += TSH_REC) memcpy(t->r[i], b + p, TSH_REC);
        t->n = i;
    } else return 1;
    if (!t->n) tsh_defaults(t);          /* bug 7 */
    return 0;
}

/* the writer (0x7030): the 6-byte header (count = the list's length), then the records */
u8 *tsh_build(const TSPrefs *t, u32 *len)
{
    u8 *b = malloc(6 + TSH_MAX * TSH_REC);
    int i;
    if (!b) return NULL;
    memcpy(b, "TSP1", 4);
    b[4] = t->b4;
    b[5] = (u8)t->n;
    for (i = 0; i < t->n; i++) memcpy(b + 6 + i * TSH_REC, t->r[i], TSH_REC);
    *len = 6 + (u32)t->n * TSH_REC;
    return b;
}

#ifdef AP_NO_GUI
/* host tests: a file read and built again (0 = the same bytes); the defaults as written */
int tsh_roundtrip(const u8 *b, u32 len, int *screens)
{
    static TSPrefs t;
    u8 *o;
    u32 ol;
    int d;
    if (tsh_parse(&t, b, len)) return 1;
    *screens = t.n;
    if (!(o = tsh_build(&t, &ol))) return 2;
    d = ol != len ? 3 : memcmp(o, b, len) ? 4 : 0;
    free(o);
    return d;
}

u8 *tsh_default_file(u32 *len)
{
    static TSPrefs t;
    tsh_defaults(&t);
    return tsh_build(&t, len);
}

u8 *tsh_rebuild(const u8 *b, u32 len, u32 *olen, int *screens)
{
    static TSPrefs t;
    if (tsh_parse(&t, b, len)) return NULL;
    *screens = t.n;
    return tsh_build(&t, olen);
}
#endif

#ifndef AP_NO_GUI
#define ENVFILE "env:titleshadow.prefs"          /* the editor's own spelling (0x79e7, 0x7a53) */
#define ARCFILE "envarc:titleshadow.prefs"

static TSPrefs *tp;
static u8 *snap;                         /* the file as last read or written */
static u32 snaplen;
static int cur, quiet;
static Object *lst, *b_del, *addpop, *addlist, *cy_act, *cy_ina, *c_custom, *c_birdie, *sl[3], *view[5];
static struct MUI_CustomClass *view_mcc;

static const char *const types[] = { "None", "Normal", "Outline", "Funky", NULL };   /* 0x844e */

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)"TitleShadow Preferences", (STRPTR)"OK", (STRPTR)"%s", (ULONG)t);
}

static void remember(void)
{
    free(snap);
    snap = tsh_build(tp, &snaplen);
}

/* ---- the swatches and previews: view[0..2] = Shadow, Active, Inactive pen; view[3], view[4] = the previews
 * Active and Inactive (the editor's preview plugin, 0x51ba) ---- */

struct ViewData { int role, shown; };

static int text_pen(Object *obj, int active)
{
    const u8 *r = tp->r[cur];
    if (r[TR_FLAGS + 1] & 1) return r[active ? TR_APEN : TR_IPEN];
    return _dri(obj)->dri_Pens[FILLTEXTPEN];      /* 0x6d94: no custom pens = the screen's title text pen */
}

static void draw_preview(Object *obj, int active)
{
    static const signed char off[4][6][2] = {      /* shadow positions per type, before the text (0x5364) */
        { { 99, 0 } },
        { { 1, 1 }, { 99, 0 } },
        { { 0, 1 }, { 0, -1 }, { -1, 0 }, { 1, 0 }, { 99, 0 } },
        { { 0, 1 }, { 0, -1 }, { -1, 0 }, { 1, 0 }, { 2, 2 }, { 99, 0 } },
    };
    struct RastPort *rp = _rp(obj);
    struct TextFont *f = _font(obj);
    const u8 *r = tp->r[cur];
    const char *t = active ? "Active" : "Inactive";      /* 0x7a06, 0x79fd */
    int len = (int)strlen(t), type = active ? r[TR_TYPES] : r[TR_TYPES + 1], x, y, k;
    SetAPen(rp, 0);
    RectFill(rp, _mleft(obj), _mtop(obj), _mright(obj), _mbottom(obj));
    SetFont(rp, f);
    SetDrMd(rp, JAM1);
    x = _mleft(obj) + _mwidth(obj) / 2 - TextLength(rp, (STRPTR)t, len) / 2;
    y = _mtop(obj) + _mheight(obj) / 2 - f->tf_YSize / 2 + f->tf_Baseline;
    if (type <= 3) {
        SetAPen(rp, r[TR_SPEN]);
        for (k = 0; off[type][k][0] != 99; k++) { Move(rp, x + off[type][k][0], y + off[type][k][1]); Text(rp, (STRPTR)t, len); }
    }
    SetAPen(rp, text_pen(obj, active));
    Move(rp, x, y);
    Text(rp, (STRPTR)t, len);
}

static ULONG view_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"), register Msg msg __asm("a1"))
{
    struct ViewData *d = INST_DATA(cl, obj);
    switch (msg->MethodID) {
    case OM_NEW:
        if (!(obj = (Object *)DoSuperMethodA(cl, obj, msg))) return 0;
        d = INST_DATA(cl, obj);
        d->role = (int)GetTagData(TAG_USER + 1, 0, ((struct opSet *)msg)->ops_AttrList);
        return (ULONG)obj;
    case MUIM_AskMinMax: {
        struct MUI_MinMax *mm;
        int h = _font(obj) ? _font(obj)->tf_YSize : 8;
        DoSuperMethodA(cl, obj, msg);
        mm = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
        if (d->role < 3) {
            mm->MinWidth += 2 * h; mm->DefWidth += 2 * h; mm->MaxWidth += 2 * h;
            mm->MinHeight += h; mm->DefHeight += h; mm->MaxHeight += h;
        } else {                         /* 0x5186: the text's width + 16, the font's height + 2 */
            int w = 8 * 8 + 16;
            if (_font(obj)) {
                struct RastPort rp;
                InitRastPort(&rp);
                SetFont(&rp, _font(obj));
                w = TextLength(&rp, (STRPTR)"Inactive", 8) + 16;
            }
            mm->MinWidth += w; mm->DefWidth += w; mm->MaxWidth += MUI_MAXMAX;
            mm->MinHeight += h + 2; mm->DefHeight += h + 2; mm->MaxHeight += h + 2;
        }
        return 0;
    }
    case MUIM_Show: d->shown = 1; break;
    case MUIM_Hide: d->shown = 0; break;
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (tp && (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT)) {
            if (d->role < 3) {
                static const int at[3] = { TR_SPEN, TR_APEN, TR_IPEN };
                SetAPen(_rp(obj), tp->r[cur][at[d->role]]);
                RectFill(_rp(obj), _mleft(obj), _mtop(obj), _mright(obj), _mbottom(obj));
            } else draw_preview(obj, d->role == 3);
        }
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static void redraw(void)
{
    int i;
    for (i = 0; i < 5; i++)
        if (view[i] && ((struct ViewData *)INST_DATA(view_mcc->mcc_Class, view[i]))->shown) MUI_Redraw(view[i], MADF_DRAWOBJECT);
}

/* ---- showing the values ---- */

static void fill_list(void)
{
    int i;
    set(lst, MUIA_List_Quiet, TRUE);
    DoMethod(lst, MUIM_List_Clear);
    for (i = 0; i < tp->n; i++) {        /* the name as at most 39 characters, whatever the file holds */
        char nm[40];
        snprintf(nm, sizeof nm, "%.39s", (const char *)tp->r[i]);
        DoMethod(lst, MUIM_List_InsertSingle, (ULONG)nm, MUIV_List_Insert_Bottom);
    }
    set(lst, MUIA_List_Quiet, FALSE);
}

static void show_rec(void)               /* 0x7494 without moving the window (spec 5.2) */
{
    const u8 *r;
    int custom;
    if (cur >= tp->n) cur = 0;
    r = tp->r[cur];
    custom = r[TR_FLAGS + 1] & 1;
    quiet = 1;
    nnset(lst, MUIA_List_Active, cur);
    nnset(cy_act, MUIA_Cycle_Active, r[TR_TYPES] <= 3 ? r[TR_TYPES] : 0);
    nnset(cy_ina, MUIA_Cycle_Active, r[TR_TYPES + 1] <= 3 ? r[TR_TYPES + 1] : 0);
    nnset(c_custom, MUIA_Selected, custom);
    nnset(c_birdie, MUIA_Selected, (r[TR_FLAGS + 1] >> 1) & 1);
    nnset(sl[0], MUIA_Numeric_Value, r[TR_SPEN]);
    nnset(sl[1], MUIA_Numeric_Value, r[TR_APEN]);
    nnset(sl[2], MUIA_Numeric_Value, r[TR_IPEN]);
    set(sl[1], MUIA_Disabled, !custom);  /* 0x60d0: the Change buttons ghosted without Custom Pens */
    set(sl[2], MUIA_Disabled, !custom);
    set(b_del, MUIA_Disabled, cur == 0); /* bug 6 */
    quiet = 0;
    redraw();
}

static void show_all(void)
{
    fill_list();
    show_rec();
}

/* ---- the gadgets ---- */

enum { G_LIST, G_ACT, G_INA, G_CUSTOM, G_BIRDIE, G_SPEN, G_APEN, G_IPEN, G_DEL };

HOOK(gad_func)
{
    int g = (int)args[0];
    LONG v = 0;
    u8 *r;
    (void)h;
    if (quiet || !tp) return 0;
    r = tp->r[cur];
    switch (g) {
    case G_LIST: get(o, MUIA_List_Active, &v); if (v >= 0 && v < tp->n) { cur = (int)v; show_rec(); } return 0;
    case G_ACT: get(o, MUIA_Cycle_Active, &v); r[TR_TYPES] = (u8)v; break;          /* 0x6ebe */
    case G_INA: get(o, MUIA_Cycle_Active, &v); r[TR_TYPES + 1] = (u8)v; break;
    case G_CUSTOM:                                                                  /* 0x6766 */
        get(o, MUIA_Selected, &v);
        if (v) r[TR_FLAGS + 1] |= 1; else r[TR_FLAGS + 1] &= 0xfe;
        set(sl[1], MUIA_Disabled, !v);
        set(sl[2], MUIA_Disabled, !v);
        break;
    case G_BIRDIE:                                                                  /* 0x683e */
        get(o, MUIA_Selected, &v);
        if (v) r[TR_FLAGS + 1] |= 2; else r[TR_FLAGS + 1] &= 0xfd;
        return 0;
    case G_SPEN: get(o, MUIA_Numeric_Value, &v); r[TR_SPEN] = (u8)v; break;
    case G_APEN: get(o, MUIA_Numeric_Value, &v); r[TR_APEN] = (u8)v; break;
    case G_IPEN: get(o, MUIA_Numeric_Value, &v); r[TR_IPEN] = (u8)v; break;
    case G_DEL: {                                                                   /* 0x75f8 */
        if (cur <= 0 || tp->n < 2) return 0;
        memmove(tp->r[cur], tp->r[cur + 1], (size_t)(tp->n - cur - 1) * TSH_REC);
        tp->n--;
        cur = 0;
        show_all();
        return 0;
    }
    }
    redraw();
    return 0;
}
HOOKDEF(gad_hook, gad_func);

/* Add: the open public screens (0x68ca); a name already listed is not added again (case counts), the new
 * screen takes the first entry's values (0x6af6) */
static LONG addopen_func(register struct Hook *h __asm("a0"), register Object *lvo __asm("a2"),
                         register Object *str __asm("a1"))
{
    struct List *l;
    struct Node *n;
    (void)h; (void)lvo; (void)str;
    set(addlist, MUIA_List_Quiet, TRUE);
    DoMethod(addlist, MUIM_List_Clear);
    if ((l = LockPubScreenList()) != NULL) {
        for (n = l->lh_Head; n->ln_Succ; n = n->ln_Succ)
            DoMethod(addlist, MUIM_List_InsertSingle, (ULONG)n->ln_Name, MUIV_List_Insert_Bottom);   /* copied */
        UnlockPubScreenList();
    }
    set(addlist, MUIA_List_Quiet, FALSE);
    nnset(addlist, MUIA_List_Active, MUIV_List_Active_Off);
    return TRUE;
}
static LONG addclose_func(register struct Hook *h __asm("a0"), register Object *lvo __asm("a2"),
                          register Object *str __asm("a1"))
{
    char *name = NULL, nm[40], have[40];
    int i;
    (void)h; (void)lvo; (void)str;
    DoMethod(addlist, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (ULONG)&name);
    if (!name || !tp) return 0;
    snprintf(nm, sizeof nm, "%.39s", name);  /* StrCopy(rec, name, 40): at most 39 characters (0x6aee) */
    for (i = 0; i < tp->n; i++) {
        snprintf(have, sizeof have, "%.39s", (const char *)tp->r[i]);
        if (!strcmp(have, nm)) return 0;
    }
    if (tp->n >= TSH_MAX) { DisplayBeep(NULL); return 0; }                      /* bug 1 */
    memset(tp->r[tp->n], 0, TSH_REC);
    memcpy(tp->r[tp->n], nm, strlen(nm));
    memcpy(tp->r[tp->n] + TR_TYPES, tp->r[0] + TR_TYPES, 7);
    tp->n++;
    fill_list();
    show_rec();
    return 0;
}
static struct Hook addopen_hook = { { NULL, NULL }, (APTR)addopen_func, NULL, NULL };
static struct Hook addclose_hook = { { NULL, NULL }, (APTR)addclose_func, NULL, NULL };

/* ---- files ---- */

static int load(const char *path, int quiet_missing)
{
    u8 *b = NULL;
    u32 len = 0;
    int rc;
    if (!io_load(path, &b, &len)) {
        if (!quiet_missing) say("The file could not be read.");
        return 1;
    }
    rc = tsh_parse(tp, b, len);
    free(b);
    if (rc) { if (!quiet_missing) say("This is not a TitleShadow preferences file."); return 1; }
    cur = 0;
    return 0;
}

static const char *write_to(const char *path)
{
    static char m[120];
    u8 *b;
    u32 len;
    BPTR f;
    LONG w = -1;
    if (!(b = tsh_build(tp, &len))) return "Out of memory";
    if ((f = Open((STRPTR)path, MODE_NEWFILE)) != 0) { w = Write(f, b, (LONG)len); Close(f); }
    free(b);
    if (w != (LONG)len) { snprintf(m, sizeof m, "%s could not be written.", path); return m; }   /* bug 9 */
    return NULL;
}

/* tell the running TitleShadow (0x6494): an empty message to "TSPORT", wait for the reply (bug 8) */
static void notify(void)
{
    struct MsgPort *port, *rp;
    struct Message msg;
    if (!(rp = CreateMsgPort())) return;
    memset(&msg, 0, sizeof msg);
    msg.mn_Node.ln_Type = NT_MESSAGE;
    msg.mn_ReplyPort = rp;
    msg.mn_Length = sizeof msg;          /* 20 */
    Forbid();
    if ((port = FindPort((STRPTR)"TSPORT")) != NULL) PutMsg(port, &msg);
    Permit();
    if (port) { WaitPort(rp); GetMsg(rp); }
    DeleteMsgPort(rp);
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    const char *m;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: if (load(path, 0) == 0) show_all(); return 0;                   /* Open... */
    case 1: if ((m = write_to(path)) != NULL) { say(m); return 1; } return 0;   /* Save As... */
    case 2: tsh_defaults(tp); cur = 0; show_all(); return 0;                /* Reset To Defaults: the start values */
    case 3: if (load(ARCFILE, 0) == 0) show_all(); return 0;                /* Last Saved */
    case 4: if (load(ENVFILE, 1) != 0) tsh_defaults(tp); cur = 0; show_all(); return 0;   /* Restore: as at start */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p)
{
    u8 *b;
    u32 len;
    int d;
    (void)p;
    if (!tp || !(b = tsh_build(tp, &len))) return 0;
    d = !snap || len != snaplen || memcmp(b, snap, len);
    free(b);
    return d;
}

/* Save (0x5d98): envarc, then env and the message; Use (0x5db8): env and the message */
static const char *write_ts(Page *p, int archive)
{
    const char *m;
    if (!tp || (!p->shown && !pending(p))) return NULL;
    if (archive && (m = write_to(ARCFILE)) != NULL) return m;
    if ((m = write_to(ENVFILE)) != NULL) return m;
    remember();
    notify();
    return NULL;
}

static void watch(Object *o, ULONG attr, int g)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
}

static Object *check(const char *label, int g, Object **out)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    *out = c;
    watch(c, MUIA_Selected, g);
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(0), End;
}

static Object *mkview(int role)
{
    return view[role] = NewObject(view_mcc->mcc_Class, NULL, TextFrame, MUIA_Background, MUII_BACKGROUND,
                                  TAG_USER + 1, role, TAG_DONE);
}

static Object *pen_row(int i, int g)
{
    sl[i] = slider(0, 255, 0);
    set(sl[i], MUIA_CycleChain, 1);
    watch(sl[i], MUIA_Numeric_Value, g);
    return HGroup, Child, mkview(i), Child, sl[i], End;
}

static Object *page(Page *p)
{
    Object *addbtn;
    int i;
    p->wintitle = "TitleShadow Preferences 1.0";          /* 0x7a37 */
    if (!tp && !(tp = malloc(sizeof *tp))) return NULL;
    /* start (0x5bf8): ENV, else the defaults; ENVARC is never read at start */
    cur = 0;
    if (load(ENVFILE, 1) != 0) tsh_defaults(tp);
    remember();
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    if (!view_mcc) view_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, sizeof(struct ViewData), (APTR)view_dispatch);
    if (!view_mcc) return NULL;

    lst = ListObject, InputListFrame, MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String, End;
    watch(lst, MUIA_List_Active, G_LIST);
    addbtn = SimpleButton("Add");                          /* 0x84ec */
    addlist = ListObject, InputListFrame, MUIA_List_AdjustWidth, TRUE, MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String, End;
    addpop = PopobjectObject, MUIA_Popstring_Button, addbtn,
        MUIA_Popobject_StrObjHook, &addopen_hook, MUIA_Popobject_ObjStrHook, &addclose_hook,
        MUIA_Popobject_Object, ListviewObject, MUIA_Listview_List, addlist, End,
        End;
    DoMethod(addlist, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, (ULONG)addpop, 2, MUIM_Popstring_Close, TRUE);
    b_del = SimpleButton("Del");                           /* 0x84da */
    DoMethod(b_del, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, G_DEL);
    cy_act = CycleObject, MUIA_Cycle_Entries, types, MUIA_CycleChain, 1, End;
    watch(cy_act, MUIA_Cycle_Active, G_ACT);
    cy_ina = CycleObject, MUIA_Cycle_Entries, types, MUIA_CycleChain, 1, End;
    watch(cy_ina, MUIA_Cycle_Active, G_INA);

    return HGroup,
        Child, VGroup, GroupFrameT("Public Screens"),      /* 0x851c */
            Child, ListviewObject, MUIA_Listview_List, lst, MUIA_CycleChain, 1, End,
            Child, HGroup, MUIA_Group_SameSize, TRUE, Child, addpop, Child, b_del, End,
            End,
        Child, VGroup,
            Child, ColGroup(2), GroupFrameT("Shadow Type"),     /* 0x7a2b */
                Child, Label1("Active"), Child, cy_act,         /* 0x8444 */
                Child, Label1("Inactive"), Child, cy_ina,       /* 0x83ee */
                End,
            Child, check("Custom Pens?", G_CUSTOM, &c_custom),  /* 0x83b4 */
            Child, ColGroup(2),
                Child, Label1("Shadow Pen"), Child, pen_row(0, G_SPEN),     /* 0x7a20 */
                Child, Label1("Active Pen"), Child, pen_row(1, G_APEN),     /* 0x7a15 */
                Child, Label1("Inactive Pen"), Child, pen_row(2, G_IPEN),   /* 0x7a6c */
                End,
            Child, check("Birdie mode", G_BIRDIE, &c_birdie),   /* 0x8272 */
            Child, HGroup, GroupFrameT("Preview"),              /* 0x7a0d */
                Child, mkview(3), Child, mkview(4),
                End,
            Child, VSpace(0),
            End,
        End;
}

static void after(Page *p)
{
    (void)p;
    if (tp) show_all();
}

static void ex(void)
{
    int i;
    for (i = 0; i < 5; i++) view[i] = NULL;
    lst = addlist = addpop = b_del = NULL;
    free(tp); tp = NULL;
    free(snap); snap = NULL;
    if (view_mcc) { MUI_DeleteCustomClass(view_mcc); view_mcc = NULL; }
}

#endif

static const Module mod = {
    .name = "TitleShadow", .title = "TitleShadow", .version = "0.3", .kind = MK_ACTION,
    .editor = "SYS:Prefs/TitleShadow",
    .categories = AP_CATEGORY_LOOK,
    .page = PAGE(page), .wintitle = "TitleShadow Preferences 1.0", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_ts),
};

AP_INFO("Renaud Schweingruber",
        "TitleShadowPrefs 1.0 (Peter Gordon)",
        "Settings of the TitleShadow commodity (ENV:titleshadow.prefs): title bar text shadow and pens of each public screen.")
AP_MODULE(mod, TitleShadow, "0.3 (25.11.2026)")
