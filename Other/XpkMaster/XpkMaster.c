/* XpkMaster - ENV:xpkmaster.prefs (IFF FORM PREF: PRHD, XPKM, XPKT...); page like XpkMaster 1.31 (SDI),
 * its catalog xpkmasterprefs.catalog by its numbers. docs/xpkmaster-spec-2026-11-23.md has the editor's
 * behaviour with its code offsets. A list of entries with variable chunks: an MK_ACTION module with its own
 * file code (xpk_parse/xpk_build, host-tested on the target's file: byte-identical round trip).
 *
 * Original bugs not copied (spec section 7): 1 dead menus (the host's work; Load Add... added to Project);
 * 2 a failed or refused write deletes the prefs file (checked before writing, the file kept); 4 Reset leaves
 * Timeout and checkboxes stale; 5 chunk sizes/offsets not checked; 6 the default entry's name editable but
 * never saved (its name field is ghosted); 7 out of memory quits; 8 unbounded path copies; 9 library
 * requester accepts "xpk" without ".library", case rules differ (any case, "xpk"/"xex" + 4 + ".library");
 * 10 a refused value stays in its gadget (the stored value shown again); 13 a file with only PRHD keeps
 * the current settings (the defaults then). 3 (CLI USE/SAVE) does not apply; 11 and 12 are file/text
 * behaviour kept (the file stays what the editor writes).
 */
#include "kit.h"

#define XPK_MAXE 256                    /* entries kept (the target's file has 27) */

typedef struct {
    char name[50], npat[50], fpat[100];
    char id[5];                          /* 4 characters, "" = none */
    u16 mode;
    u32 chunk, pack;                     /* pack: 0 pack, 1 do not pack, 2 return error */
} XEnt;

typedef struct {
    u32 flags, timeout;
    int n;
    XEnt e[XPK_MAXE];
} XPrefs;

static u32 xb32(const u8 *b) { return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static void xp32(u8 *b, u32 v) { b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }

/* the editor's defaults (0x27a4): Timeout 120, Use XEX + Auto password, one "«default»" entry, return error */
void xpk_defaults(XPrefs *x, const char *defname)
{
    memset(x, 0, sizeof *x);
    x->timeout = 120;
    x->flags = 6;
    x->n = 1;
    snprintf(x->e[0].name, sizeof x->e[0].name, "%s", defname);
    x->e[0].pack = 2;
}

/* type data (28 bytes) -> entry (0x1330): bit0 do not pack, bit1 or no ID return error, else pack */
static void td_read(XEnt *e, const u8 *t)
{
    u32 f = xb32(t);
    memcpy(e->id, t + 4, 4);
    e->id[4] = 0;
    e->chunk = xb32(t + 8);
    e->mode = (u16)(t[12] << 8 | t[13]);
    e->pack = (f & 1) ? 1 : ((f & 2) || !e->id[0]) ? 2 : 0;
}
static void td_write(const XEnt *e, u8 *t)
{
    memset(t, 0, 28);
    if (e->pack == 1) { xp32(t, 1); return; }
    if (e->pack == 2) { xp32(t, 2); return; }
    memcpy(t + 4, e->id, strlen(e->id) < 4 ? strlen(e->id) : 4);
    xp32(t + 8, e->chunk);
    t[12] = (u8)(e->mode >> 8); t[13] = (u8)e->mode;
}

/* a NUL-terminated string at off of a chunk of len bytes, at most max-1 kept (bug 5: bounds checked) */
static void cstr(char *dst, int max, const u8 *c, u32 len, u32 off)
{
    u32 i = 0;
    dst[0] = 0;
    if (!off || off >= len) return;
    while (off + i < len && c[off + i] && (int)i < max - 1) { dst[i] = (char)c[off + i]; i++; }
    dst[i] = 0;
}

/* parse a file: add = 0 replaces (defaults first, bug 13), 1 adds its XPKT entries after *cur (Load Add).
 * 0 = fine, 1 = not an XpkMaster IFF file, 2 = version too high (loaded anyway) */
int xpk_parse(XPrefs *x, const u8 *b, u32 len, int add, int *cur, const char *newname, const char *defname)
{
    u32 pos = 12, end;
    int rc = 0, seen_m = 0, at = cur ? *cur : 0;
    if (len < 12 || memcmp(b, "FORM", 4) || memcmp(b + 8, "PREF", 4)) return 1;
    end = 8 + xb32(b + 4);
    if (end > len) end = len;
    if (!add) xpk_defaults(x, defname);
    while (pos + 8 <= end) {
        const u8 *c = b + pos + 8;
        u32 id = xb32(b + pos), sz = xb32(b + pos + 4);
        if (pos + 8 + sz > end) break;
        if (id == PF_ID('P','R','H','D')) {
            if (sz >= 1 && c[0] > 0) rc = 2;
        } else if (id == PF_ID('X','P','K','M') && !add && !seen_m && sz >= 14) {
            u32 to = xb32(c + 8);
            seen_m = 1;
            x->flags = xb32(c + 4);
            x->timeout = (u32)(c[12] << 8 | c[13]);
            if (to && to + 28 <= sz) td_read(&x->e[0], c + to);
        } else if (id == PF_ID('X','P','K','T') && sz >= 20 && x->n < XPK_MAXE) {
            XEnt *e;
            u32 to = xb32(c + 16);
            int k;
            if (add) {                  /* after the current entry, file order kept */
                at++;
                for (k = x->n; k > at; k--) x->e[k] = x->e[k - 1];
            } else at = x->n;
            x->n++;
            e = &x->e[at];
            memset(e, 0, sizeof *e);
            cstr(e->name, sizeof e->name, c, sz, xb32(c + 4));
            if (!e->name[0]) snprintf(e->name, sizeof e->name, "%s", newname);
            cstr(e->npat, sizeof e->npat, c, sz, xb32(c + 8));
            cstr(e->fpat, sizeof e->fpat, c, sz, xb32(c + 12));
            if (to && to + 28 <= sz) td_read(e, c + to);
            else e->pack = 2;
        }
        pos += 8 + sz + (sz & 1);
    }
    if (cur) *cur = at;
    return rc;
}

/* the entry that stops a write (0x1670, 0x1752, 0x177c): -1 none; *what 0 Library Name, 1 File Pattern */
int xpk_check(const XPrefs *x, int *what)
{
    int i;
    for (i = 0; i < x->n; i++) {
        if (x->e[i].pack == 0 && !x->e[i].id[0]) { *what = 0; return i; }
        if (i && !x->e[i].npat[0] && !x->e[i].fpat[0]) { *what = 1; return i; }
    }
    return -1;
}

static u8 *put_chunk(u8 *o, const char *id, const u8 *d, u32 sz)
{
    memcpy(o, id, 4);
    xp32(o + 4, sz);
    memcpy(o + 8, d, sz);
    o += 8 + sz;
    if (sz & 1) *o++ = 0;
    return o;
}

/* the file as the editor writes it (0x189a): malloc'd, its length in *len */
u8 *xpk_build(const XPrefs *x, u32 *len)
{
    u32 max = 12 + 14 + 50 + (u32)x->n * (8 + 48 + 200 + 1);
    u8 *b = malloc(max), *o, c[256];
    int i;
    if (!b) return NULL;
    o = b + 12;
    memset(c, 0, 6);
    o = put_chunk(o, "PRHD", c, 6);
    memset(c, 0, 42);
    xp32(c + 4, x->flags);
    xp32(c + 8, 14);
    c[12] = (u8)(x->timeout >> 8); c[13] = (u8)x->timeout;
    td_write(&x->e[0], c + 14);
    o = put_chunk(o, "XPKM", c, 42);
    for (i = 1; i < x->n; i++) {
        const XEnt *e = &x->e[i];
        u32 p = 48, f = 0;
        memset(c, 0, sizeof c);
        if (e->npat[0]) { f |= 1; xp32(c + 8, p); strcpy((char *)c + p, e->npat); p += (u32)strlen(e->npat) + 1; }
        if (e->fpat[0]) { f |= 2; xp32(c + 12, p); strcpy((char *)c + p, e->fpat); p += (u32)strlen(e->fpat) + 1; }
        if (e->name[0]) { xp32(c + 4, p); strcpy((char *)c + p, e->name); p += (u32)strlen(e->name) + 1; }
        xp32(c, f);
        xp32(c + 16, 20);
        td_write(e, c + 20);
        o = put_chunk(o, "XPKT", c, p);
    }
    memcpy(b, "FORM", 4);
    xp32(b + 4, (u32)(o - b) - 8);
    memcpy(b + 8, "PREF", 4);
    *len = (u32)(o - b);
    return b;
}

#ifdef AP_NO_GUI
/* host test: parse a file, build it again; 0 = the same bytes, else what differs */
int xpk_roundtrip(const u8 *b, u32 len, int *entries)
{
    static XPrefs x;
    u8 *o;
    u32 ol;
    int rc = xpk_parse(&x, b, len, 0, NULL, "new", "default"), d;
    *entries = x.n;
    if (rc == 1) return 1;
    if (!(o = xpk_build(&x, &ol))) return 2;
    d = ol != len ? 3 : memcmp(o, b, len) ? 4 : 0;
    free(o);
    return d;
}
#endif

#ifndef AP_NO_GUI
#define CATALOG "xpkmasterprefs.catalog"
#define ENVFILE "ENV:xpkmaster.prefs"
#define ARCFILE "ENVARC:xpkmaster.prefs"

static XPrefs *xp;                       /* the page's values */
static u8 *snap;                         /* the file as last read or written: changes not written yet */
static u32 snaplen;
static int cur, quiet;
static Object *s_name, *lv, *lst, *s_npat, *s_fpat, *s_lib, *b_lib, *s_mode, *s_chunk, *cy_pack, *c_xfd, *c_xex,
              *c_pw, *s_to;

static const char *defname(void) { return TR(421, "\253default\273"); }
static const char *newname(void) { return TR(422, "\253new\273"); }

static void say(const char *t)
{
    MUI_Request(app, win, 0, (STRPTR)TR(426, "Program Error"), (STRPTR)TR(433, "OK"), (STRPTR)"%s", (ULONG)t);
}

/* a file into xp (add 0 replace, 1 Load Add); 0 = done; a missing ENV/ENVARC file is silent (0x15d2) */
static int load(const char *path, int add, int quiet_missing)
{
    u8 *b = NULL;
    u32 len = 0;
    char msg[300];
    int rc;
    if (!io_load(path, &b, &len)) {
        char why[80];
        if (quiet_missing) return 1;
        Fault(IoErr(), NULL, (STRPTR)why, sizeof why);
        snprintf(msg, sizeof msg, TR(427, "Error accessing file\n%s\n%s"), path, why);
        say(msg);
        return 1;
    }
    rc = xpk_parse(xp, b, len, add, &cur, newname(), defname());
    free(b);
    if (rc == 1) { say(TR(430, "Error processing IFF file")); return 1; }
    if (rc == 2) say(TR(429, "Prefs file version to high,\nloaded data may be incomplete."));
    if (!add) cur = 0;
    return 0;
}

static void remember(void)
{
    free(snap);
    snap = xpk_build(xp, &snaplen);
}

/* ---- the page ------------------------------------------------------------------------------- */

static void fill_list(void)
{
    int i;
    set(lst, MUIA_List_Quiet, TRUE);
    DoMethod(lst, MUIM_List_Clear);
    for (i = 0; i < xp->n; i++) DoMethod(lst, MUIM_List_InsertSingle, (ULONG)xp->e[i].name, MUIV_List_Insert_Bottom);
    set(lst, MUIA_List_Quiet, FALSE);
}

/* an integer gadget shows 0 as "0" (MUIA_String_Integer 0 leaves it empty) */
static const char *num_txt(int k, u32 v)
{
    static char t[3][12];
    snprintf(t[k], sizeof t[k], "%lu", (unsigned long)v);
    return t[k];
}

static void show_entry(void)             /* refresh (0x1d76) */
{
    XEnt *e = &xp->e[cur];
    quiet = 1;
    nnset(lst, MUIA_List_Active, cur);
    nnset(s_name, MUIA_String_Contents, (ULONG)e->name);
    nnset(s_npat, MUIA_String_Contents, (ULONG)e->npat);
    nnset(s_fpat, MUIA_String_Contents, (ULONG)e->fpat);
    nnset(s_lib, MUIA_String_Contents, (ULONG)e->id);
    nnset(s_mode, MUIA_String_Contents, (ULONG)num_txt(0, e->mode));
    nnset(s_chunk, MUIA_String_Contents, (ULONG)num_txt(1, e->chunk));
    nnset(cy_pack, MUIA_Cycle_Active, e->pack);
    set(s_name, MUIA_Disabled, cur == 0);            /* bug 6 */
    set(s_npat, MUIA_Disabled, cur == 0);
    set(s_fpat, MUIA_Disabled, cur == 0);
    set(s_lib, MUIA_Disabled, e->pack != 0);
    set(b_lib, MUIA_Disabled, e->pack != 0);
    set(s_mode, MUIA_Disabled, e->pack != 0);
    set(s_chunk, MUIA_Disabled, e->pack != 0);
    quiet = 0;
}

static void show_all(void)               /* bug 4: the globals too, every time */
{
    quiet = 1;
    nnset(c_xfd, MUIA_Selected, !!(xp->flags & 1));
    nnset(c_xex, MUIA_Selected, !!(xp->flags & 2));
    nnset(c_pw, MUIA_Selected, !!(xp->flags & 4));
    nnset(s_to, MUIA_String_Contents, (ULONG)num_txt(2, xp->timeout));
    quiet = 0;
    if (cur >= xp->n) cur = xp->n - 1;
    fill_list();
    show_entry();
}

/* 4 characters A-Z a-z 0-9, upper-cased (0x12bc); 0 = refused */
static int set_id(XEnt *e, const char *t)
{
    char id[5];
    int i;
    for (i = 0; i < 4; i++) {
        char ch = t[i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))) return 0;
        id[i] = (ch >= 'a' && ch <= 'z') ? (char)(ch - 32) : ch;
    }
    id[4] = 0;
    strcpy(e->id, id);
    return 1;
}

enum { G_NAME, G_LIST, G_NEW, G_DEL, G_UP, G_DOWN, G_NPAT, G_FPAT, G_LIB, G_MODE, G_CHUNK, G_PACK, G_XFD, G_XEX,
       G_PW, G_TO };

static void refuse(Object *o)            /* DisplayBeep, the gadget active again, its stored value back (bug 10) */
{
    DisplayBeep(NULL);
    show_entry();
    quiet = 1;
    nnset(s_to, MUIA_String_Contents, (ULONG)num_txt(2, xp->timeout));
    quiet = 0;
    set(win, MUIA_Window_ActiveObject, (ULONG)o);
}

HOOK(gad_func)
{
    int g = (int)args[0], k;
    XEnt *e = &xp->e[cur], t;
    LONG v = 0;
    (void)h;
    if (quiet) return 0;
    switch (g) {
    case G_NAME:
        get(o, MUIA_String_Contents, &v);
        snprintf(e->name, sizeof e->name, "%s", (char *)v);
        DoMethod(lst, MUIM_List_Redraw, cur);
        break;
    case G_LIST:
        get(o, MUIA_List_Active, &v);
        if (v >= 0 && v < xp->n && v != cur) { cur = (int)v; show_entry(); }
        break;
    case G_NEW:                          /* a copy of the default entry named "«new»", after the current one */
        if (xp->n >= XPK_MAXE) { DisplayBeep(NULL); break; }
        t = xp->e[0];
        snprintf(t.name, sizeof t.name, "%s", newname());
        for (k = xp->n; k > cur + 1; k--) xp->e[k] = xp->e[k - 1];
        xp->e[++cur] = t;
        xp->n++;
        fill_list(); show_entry();
        break;
    case G_DEL:
        if (cur == 0) break;
        for (k = cur; k < xp->n - 1; k++) xp->e[k] = xp->e[k + 1];
        xp->n--;
        if (cur >= xp->n) cur = xp->n - 1;
        fill_list(); show_entry();
        break;
    case G_UP:
        if (cur <= 1) break;
        t = xp->e[cur]; xp->e[cur] = xp->e[cur - 1]; xp->e[cur - 1] = t; cur--;
        fill_list(); show_entry();
        break;
    case G_DOWN:
        if (cur == 0 || cur >= xp->n - 1) break;
        t = xp->e[cur]; xp->e[cur] = xp->e[cur + 1]; xp->e[cur + 1] = t; cur++;
        fill_list(); show_entry();
        break;
    case G_NPAT: get(o, MUIA_String_Contents, &v); snprintf(e->npat, sizeof e->npat, "%s", (char *)v); break;
    case G_FPAT: get(o, MUIA_String_Contents, &v); snprintf(e->fpat, sizeof e->fpat, "%s", (char *)v); break;
    case G_LIB:
        get(o, MUIA_String_Contents, &v);
        if (!set_id(e, (char *)v)) refuse(o);
        else nnset(o, MUIA_String_Contents, (ULONG)e->id);
        break;
    case G_MODE:
        get(o, MUIA_String_Integer, &v);
        if (v < 0 || v > 100) refuse(o); else e->mode = (u16)v;
        break;
    case G_CHUNK:
        get(o, MUIA_String_Integer, &v);
        if (v < 0) refuse(o); else e->chunk = (u32)v;
        break;
    case G_PACK: get(o, MUIA_Cycle_Active, &v); e->pack = (u32)v; show_entry(); break;
    case G_XFD: case G_XEX: case G_PW:
        get(o, MUIA_Selected, &v);
        k = g == G_XFD ? 1 : g == G_XEX ? 2 : 4;
        if (v) xp->flags |= (u32)k; else xp->flags &= ~(u32)k;
        break;
    case G_TO:
        get(o, MUIA_String_Integer, &v);
        if (v < 0 || v > 65535) refuse(o); else xp->timeout = (u32)v;
        break;
    }
    return 0;
}
HOOKDEF(gad_hook, gad_func);

/* the library button (0x1ad8): LIBS:compressors, "(xpk|xex)????.library" (bug 9: any case, ".library" needed) */
HOOK(lib_func)
{
    struct FileRequester *fr;
    XEnt *e = &xp->e[cur];
    char init[24];
    (void)h; (void)o; (void)args;
    snprintf(init, sizeof init, "%s%s.library", e->id[0] == 'X' ? "xex" : "xpk", e->id);
    fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)TR(423, "Select xpk or xex library"),
                                 ASLFR_InitialDrawer, (ULONG)"LIBS:compressors", ASLFR_InitialFile, (ULONG)init,
                                 ASLFR_InitialPattern, (ULONG)"(xpk|xex)????.library", TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE)) {
        const char *f = (const char *)fr->fr_File;
        if (strlen(f) == 15 && (!Strnicmp((STRPTR)f, (STRPTR)"xpk", 3) || !Strnicmp((STRPTR)f, (STRPTR)"xex", 3)) &&
            !Stricmp((STRPTR)f + 7, (STRPTR)".library") && set_id(e, f + 3))
            show_entry();
        else DisplayBeep(NULL);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    return 0;
}
HOOKDEF(lib_hook, lib_func);

/* Load Add... (Project, M): a file's entries added after the current one, XPKM ignored */
HOOK(add_func)
{
    struct FileRequester *fr;
    char path[300];
    int ok;
    (void)h; (void)o; (void)args;
    fr = MUI_AllocAslRequestTags(ASL_FileRequest, ASLFR_TitleText, (ULONG)TR(424, "Load XpkMaster preferences"),
                                 ASLFR_InitialDrawer, (ULONG)"SYS:Prefs/Presets", TAG_DONE);
    if (!fr) return 0;
    set(app, MUIA_Application_Sleep, TRUE);
    ok = MUI_AslRequestTags(fr, ASLFR_Window, (ULONG)_window(win), TAG_DONE) && fr->fr_File[0];
    if (ok) {
        snprintf(path, sizeof path, "%s", (char *)fr->fr_Drawer);
        AddPart((STRPTR)path, fr->fr_File, sizeof path);
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(fr);
    if (ok && load(path, 1, 0) == 0) show_all();
    return 0;
}
HOOKDEF(add_hook, add_func);

/* write a file; 0 = done, else a message (bug 2: checked first, nothing deleted) */
static const char *write_to(const char *path)
{
    static char msg[300];
    int what, i = xpk_check(xp, &what);
    u8 *b;
    u32 len;
    BPTR f;
    LONG n;
    if (i >= 0) {
        snprintf(msg, sizeof msg, TR(431, "%s of entry %ld (%s)\nis illegal, cannot save."),
                 what ? TR(472, "File Pattern") : TR(473, "Library Name"), (long)(i + 1), xp->e[i].name);
        return msg;
    }
    if (!(b = xpk_build(xp, &len))) return "Out of memory";
    if (!(f = Open((STRPTR)path, MODE_NEWFILE))) {
        char why[80];
        free(b);
        Fault(IoErr(), NULL, (STRPTR)why, sizeof why);
        snprintf(msg, sizeof msg, TR(427, "Error accessing file\n%s\n%s"), path, why);
        return msg;
    }
    n = Write(f, b, (LONG)len);
    Close(f);
    free(b);
    if (n != (LONG)len) return TR(430, "Error processing IFF file");
    return NULL;
}

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    const char *m;
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: if (load(path, 0, 0) == 0) show_all(); return 0;          /* Open... */
    case 1:                                                            /* Save As...: UniPrefs makes the icon */
        if ((m = write_to(path)) != NULL) { say(m); return 1; }
        return 0;
    case 2: xpk_defaults(xp, defname()); cur = 0; show_all(); return 0;   /* Reset To Defaults */
    case 3: if (load(ARCFILE, 0, 0) == 0) show_all(); return 0;       /* Last Saved: ENVARC */
    case 4:                                                            /* Restore: ENV again */
        if (load(ENVFILE, 0, 1) != 0) { xpk_defaults(xp, defname()); cur = 0; }
        show_all();
        return 0;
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
    if (!xp || !(b = xpk_build(xp, &len))) return 0;
    d = !snap || len != snaplen || memcmp(b, snap, len);
    free(b);
    return d;
}

/* Save: ENVARC then ENV; Use: ENV (0x1260) */
static const char *write_xp(Page *p, int archive)
{
    const char *m;
    if (!xp || (!p->shown && !pending(p))) return NULL;
    if (archive && (m = write_to(ARCFILE)) != NULL) return m;
    if ((m = write_to(ENVFILE)) != NULL) return m;
    remember();
    return NULL;
}

static void watch(Object *o, ULONG attr, int g)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
}

static Object *str(int maxc, int g, int integer)
{
    Object *s = StringObject, StringFrame, MUIA_String_MaxLen, maxc + 1, MUIA_CycleChain, 1,
        integer ? MUIA_String_Accept : TAG_IGNORE, (ULONG)"-0123456789",
        integer || g == G_LIB ? MUIA_String_Format : TAG_IGNORE, MUIV_String_Format_Center, End;
    watch(s, MUIA_String_Acknowledge, g);
    return s;
}

static Object *button(const char *t, int g)
{
    Object *b = SimpleButton(t);
    DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&gad_hook, g);
    return b;
}

static Object *check(const char *label, int g, Object **out)
{
    Object *c = MUI_MakeObject(MUIO_Checkmark, NULL);
    *out = c;
    watch(c, MUIA_Selected, g);
    return HGroup, Child, c, Child, LLabel1(label), Child, HSpace(0), End;
}

static Object *page(Page *p)
{
    static const char *packs[4];
    static const LONG pack_id[] = { 450, 451, 452, 0 };
    static char mkey[2];
    int i;
    p->wintitle = TR(420, "XpkMaster Preferences");
    packs[0] = "pack xpk or xex"; packs[1] = "do not pack"; packs[2] = "return error"; packs[3] = NULL;
    TRL(packs, pack_id);
    if (!xp && !(xp = malloc(sizeof *xp))) return NULL;
    /* start: ENV, else ENVARC, else the defaults (0xc08) */
    cur = 0;
    if (load(ENVFILE, 0, 1) != 0 && load(ARCFILE, 0, 1) != 0) xpk_defaults(xp, defname());
    remember();

    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    p->pending = pending;
    p->menu[0].label = cat_menu(CATALOG, 402, "Load Add...", mkey);
    if (!mkey[0]) mkey[0] = 'M';
    p->menu[0].key = mkey;
    p->menu[0].hook = &add_hook;

    s_name = str(49, G_NAME, 0);
    lst = ListObject, InputListFrame, End;
    lv = ListviewObject, MUIA_Listview_List, lst, MUIA_CycleChain, 1, End;
    watch(lst, MUIA_List_Active, G_LIST);
    s_npat = str(49, G_NPAT, 0);
    s_fpat = str(99, G_FPAT, 0);
    s_lib = str(4, G_LIB, 0);
    b_lib = PopButton(MUII_PopFile);
    set(b_lib, MUIA_CycleChain, 1);
    DoMethod(b_lib, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&lib_hook);
    s_mode = str(10, G_MODE, 1);
    s_chunk = str(10, G_CHUNK, 1);
    cy_pack = CycleObject, MUIA_Cycle_Entries, packs, MUIA_CycleChain, 1, End;
    watch(cy_pack, MUIA_Cycle_Active, G_PACK);
    s_to = str(5, G_TO, 1);

    return HGroup,
        Child, VGroup,
            Child, lv,
            Child, s_name,                  /* GTLV_ShowSelected: under the list */
            Child, HGroup, MUIA_Group_SameSize, TRUE,
                Child, button(TR(467, "New"), G_NEW), Child, button(TR(468, "Delete"), G_DEL),
                Child, button(TR(469, "Up"), G_UP), Child, button(TR(470, "Down"), G_DOWN),
                End,
            End,
        Child, VGroup,
            Child, ColGroup(2),
                Child, Label2(TR(471, "Name Pattern")), Child, s_npat,
                Child, Label2(TR(472, "File Pattern")), Child, s_fpat,
                Child, Label2(TR(473, "Library Name")), Child, HGroup, MUIA_Group_Spacing, 0, Child, s_lib, Child, b_lib, End,
                Child, Label2(TR(474, "Mode")), Child, s_mode,
                Child, Label2(TR(475, "ChunkSize")), Child, s_chunk,
                Child, Label1(TR(476, "PackMode")), Child, cy_pack,
                End,
            Child, VSpace(5),
            Child, HGroup,
                Child, VGroup,
                    Child, check(TR(463, "Use XFD"), G_XFD, &c_xfd),
                    Child, check(TR(464, "Use XEX"), G_XEX, &c_xex),
                    Child, check(TR(465, "Auto password"), G_PW, &c_pw),
                    End,
                Child, VGroup,
                    Child, s_to,
                    Child, CLabel(TR(466, "Timeout")),
                    Child, VSpace(0),
                    End,
                End,
            Child, VSpace(0),
            End,
        End;
}

static void after(Page *p)
{
    (void)p;
    if (xp) show_all();
}

static void ex(void)
{
    free(xp); xp = NULL;
    free(snap); snap = NULL;
}

#endif

static const Module mod = {
    .name = "XpkMaster", .title = "XPK compression", .version = "0.3", .kind = MK_ACTION,
    .editor = "SYS:Prefs/XpkMaster",
    .categories = AP_CATEGORY_SYSTEM,
    .page = PAGE(page), .wintitle = "XpkMaster Preferences", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_xp),
};

AP_INFO("Renaud Schweingruber",
        "XpkMaster 1.31 (SDI)",
        "Settings of xpkmaster.library (ENV:xpkmaster.prefs): the default packer and the packer entries chosen by file name pattern.")
AP_MODULE(mod, XpkMaster, "0.3 (25.11.2026)")
