/* ScreenMode_OS314 - ScreenMode.prefs as AmigaOS 3.1.4 Prefs/ScreenMode 45.7 (13.5.2018) edits it: the Workbench
 * display mode, size, depth and autoscroll, with a Test screen. 45.7 is the 3.1 editor (40.1) grown: the same
 * file handling, defaults, mode list, size and Default gadgets (modules/common/screenmode_os3x.h with
 * SM3X_OS 314 for those and for 45.7's differences there); this file has its page, the Test (code 0x25da, the
 * card in sm314_card.h) and the "not tested" warning of Save and Use (0x246a, 0x249c).
 * Spec: docs/screenmode-os314-spec-2026-11-24.md; offsets are in 45.7's code hunk. */
#include "kit.h"
#define SM3X_OS 314
#define SM3X_PAGEFN sm314_page
#define SM3X_AFTERFN sm314_after
#define SM3X_BEFOREFN sm314_before
#include "screenmode_os3x.h"

#ifndef AP_NO_GUI
#include <graphics/gfxmacros.h>
#include "sm314_card.h"

static Object *sm314_auto;                     /* the AutoScroll checkmark */
static int sm314_cleared;                      /* a read changed the settings: not tested (bug 7) */

/* a catalog text of another meaning: AmigaOS 3.9's prefs.catalog gives 10020-10031 to ScreenMode 45.4's texts
 * ("%lU x %lU", "Save|Cancel", a text of several lines...); 3.1.4's are one-line texts without '%' or '|' */
static int sm314_alien(LONG id)
{
    const char *s = cat_str(CATALOG, id, NULL);
    return s && (strchr(s, '%') || strchr(s, '|') || strchr(s, '\n'));
}

/* such a text falls back to the built-in English */
static const char *sm314_tr(LONG id, const char *def)
{
    return sm314_alien(id) ? def : TR(id, def);
}

/* "%lU x %lU x %lU" (code 0x457a) with the locale's FormatString, as RawDoFmt with locale.library */
static void sm314_fmt3(char *buf, int len, ULONG a, ULONG b, ULONG c)
{
    ULONG args[3];
    struct Library *LocaleBase = OpenLibrary((STRPTR)"locale.library", 38);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    args[0] = a; args[1] = b; args[2] = c;
    if (loc) {
        char tmp[64], *p = tmp;
        struct Hook h = { { NULL, NULL }, (APTR)sm3x_put, NULL, NULL };
        h.h_Data = &p;
        FormatString(loc, (STRPTR)"%lU x %lU x %lU", (APTR)args, &h);
        *p = 0;
        snprintf(buf, len, "%s", tmp);
        CloseLocale(loc);
    } else
        snprintf(buf, len, "%lu x %lu x %lu", (unsigned long)a, (unsigned long)b, (unsigned long)c);
    if (LocaleBase) CloseLibrary(LocaleBase);
}

/* the countdown on the test screen (0x2924-0x2be0): two lines 10023/10024 in a black-on-white box, the seconds
 * left at the end of the second line; INTUITICKS count 150 down (SPACE stops and restarts), any other key, a
 * mouse button or the end of the count ends the test (0x2c26) */
static void sm314_countdown(struct Screen *scr, struct Window *w)
{
    struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, FPF_ROMFONT };       /* the window's font (state+476) */
    struct IntuiText t1, t2;
    struct DimensionInfo dim;
    DisplayInfoHandle hnd;
    struct RastPort *rp = w->RPort;
    ULONG id;
    LONG l1, l2, cw, n2;
    UWORD count = 150;
    int running = 1, done = 0;
    char num[16];
    t1.FrontPen = (UBYTE)ObtainBestPen(scr->ViewPort.ColorMap, 0, 0, 0, OBP_Precision, PRECISION_EXACT, TAG_DONE);
    t1.BackPen = (UBYTE)ObtainBestPen(scr->ViewPort.ColorMap, ~0UL, ~0UL, ~0UL, OBP_Precision, PRECISION_EXACT,
                                      TAG_DONE);
    t1.DrawMode = JAM2;
    t1.TopEdge = 0;
    t1.ITextFont = &ta;
    t1.NextText = NULL;
    t1.IText = (UBYTE *)sm314_tr(10023, "Press SPACE to stop timer, any other ");
    if ((id = GetVPModeID(&scr->ViewPort)) != 0 && (hnd = FindDisplayInfo(id)) != NULL &&
        GetDisplayInfoData(hnd, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, 0))
        t1.TopEdge = (scr->Height - dim.Nominal.MaxY) / 2 + 22;
    t2 = t1;
    t2.IText = (UBYTE *)sm314_tr(10024, " key or mousebutton to exit... ");
    l1 = IntuiTextLength(&t1);
    l2 = IntuiTextLength(&t2);
    n2 = (LONG)strlen((char *)t2.IText);
    cw = n2 ? l2 / n2 : 0;
    t1.LeftEdge = (w->Width - l1) / 2;
    RectFill(rp, t1.LeftEdge - 5, t1.TopEdge - 3, t1.LeftEdge + l1 + 5, t1.TopEdge + 2 * ta.ta_YSize + 5);
    SetAPen(rp, t1.FrontPen);
    RectFill(rp, t1.LeftEdge - 4, t1.TopEdge - 2, t1.LeftEdge + l1 + 4, t1.TopEdge + 2 * ta.ta_YSize + 4);
    SetAPen(rp, t1.BackPen);
    RectFill(rp, t1.LeftEdge - 3, t1.TopEdge - 1, t1.LeftEdge + l1 + 3, t1.TopEdge + 2 * ta.ta_YSize + 3);
    PrintIText(rp, &t1, 0, 0);
    t2.LeftEdge = t1.LeftEdge;
    t2.TopEdge = t1.TopEdge + ta.ta_YSize + 2;
    PrintIText(rp, &t2, 0, 0);
    t2.LeftEdge = (w->Width - l1) / 2 + l1 - 4 * cw;
    while (!done) {
        struct IntuiMessage *m;
        ULONG sig = 1UL << w->UserPort->mp_SigBit;
        if (!(Wait(sig) & sig)) continue;
        if (count % 10 == 0) {
            snprintf(num, sizeof(num), " %ld ", (long)(count / 10));
            t2.IText = (UBYTE *)num;
            if (count / 10 == 9) t2.LeftEdge += cw;
            PrintIText(rp, &t2, 0, 0);
        }
        while ((m = (struct IntuiMessage *)GetMsg(w->UserPort)) != NULL) {
            if (m->Class == IDCMP_MOUSEBUTTONS) done = 1;
            else if (m->Class == IDCMP_VANILLAKEY) {
                if (m->Code == ' ') running = !running;
                else done = 1;
            } else if (m->Class == IDCMP_INTUITICKS && running && --count == 0) done = 1;
            ReplyMsg((struct Message *)m);
        }
    }
}

/* Test (gadget 20, 0x25da): a screen of the settings (behind, quiet, no title, like the Workbench, exclusive),
 * a borderless backdrop window over it; "Preparing display..." over the editor's window while the card is
 * drawn; then the screen to the front and the countdown. Tested once it ran; 10029 when anything failed */
HOOK(sm314_test_func)
{
    static UWORD pens[34];
    struct Screen *scr;
    struct Window *tw = NULL, *pw = NULL, *ew = NULL;
    LONG a = MUIV_List_Active_Off, k;
    ULONG id, as = 0, wd, ht, depth;
    UBYTE *blank = NULL;
    const char *name = NULL;
    int ok = 0;
    (void)h; (void)o; (void)args;
    if (!sm3x_mode_b) return 0;
    sm3x_take_both(1);                         /* 0x8b2: the gadgets' numbers first */
    get(sm3x_mode_b->o, MUIA_List_Active, &a);
    if (a < 0 || a >= sm3x_mode_b->nids) return 0;
    id = sm3x_mode_b->ids[a];
    DoMethod(sm3x_mode_b->o, MUIM_List_GetEntry, a, (ULONG)&name);
    wd = (UWORD)atol(value_get(sm3x_w_b));     /* 0x25f6: the settings' words, -1 = 0xFFFF */
    ht = (UWORD)atol(value_get(sm3x_h_b));
    depth = (UWORD)atol(value_get(sm3x_d_b));
    if (sm314_auto) get(sm314_auto, MUIA_Selected, &as);
    for (k = 0; k < 33; k++) pens[k] = (UWORD)k;        /* 0xfee: 0..32, ~0 */
    pens[33] = (UWORD)~0;
    set(app, MUIA_Application_Sleep, TRUE);
    scr = OpenScreenTags(NULL, SA_LikeWorkbench, TRUE, SA_Behind, TRUE, SA_DisplayID, id, SA_Width, wd,
                         SA_Height, ht, SA_Depth, depth, SA_Quiet, TRUE, SA_ShowTitle, FALSE,
                         SA_Title, (ULONG)"Screenmode Test", SA_Pens, (ULONG)pens, SA_SharePens, TRUE,
                         SA_Exclusive, TRUE, SA_AutoScroll, as ? 1 : 0, TAG_DONE);
    if (scr)
        tw = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 0, WA_Width, scr->Width, WA_Height, scr->Height,
                            WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_VANILLAKEY | IDCMP_INTUITICKS, WA_RMBTrap, TRUE,
                            WA_Backdrop, TRUE, WA_Borderless, TRUE, WA_SmartRefresh, TRUE, WA_Activate, TRUE,
                            WA_PubScreen, (ULONG)scr, TAG_DONE);
    get(win, MUIA_Window_Window, &ew);
    if (tw && ew) {
        /* "Preparing display..." (0x272e-0x2856): a window without title bar gadgets, centred over the editor's */
        struct Screen *es = ew->WScreen;
        struct DrawInfo *dri = GetScreenDrawInfo(es);
        struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, FPF_ROMFONT };
        struct IntuiText it;
        LONG fh = es->Font ? es->Font->ta_YSize : 8, len, iw;
        it.FrontPen = dri ? dri->dri_Pens[TEXTPEN] : 1;
        it.BackPen = dri ? dri->dri_Pens[BACKGROUNDPEN] : 0;
        it.DrawMode = JAM1;
        it.LeftEdge = 0;
        it.TopEdge = es->WBorTop + fh;
        it.ITextFont = &ta;
        it.IText = (UBYTE *)sm314_tr(10022, "Preparing display...");
        it.NextText = NULL;
        len = IntuiTextLength(&it);
        iw = es->WBorLeft + es->WBorRight + len;
        pw = OpenWindowTags(NULL, WA_Top, ew->TopEdge + (ew->Height - 3 * fh) / 2,
                            WA_Left, ew->LeftEdge + (ew->Width - iw - 20) / 2, WA_InnerWidth, iw + 20,   /* bug 12 */
                            WA_InnerHeight, 3 * fh, WA_Flags, WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_SIMPLE_REFRESH |
                            WFLG_ACTIVATE, WA_DragBar, FALSE, WA_DepthGadget, FALSE, WA_PubScreen, (ULONG)es,
                            WA_Gadgets, 0, TAG_DONE);
        if (pw) {
            it.LeftEdge = (pw->Width - len) / 2;
            PrintIText(pw->RPort, &it, 0, 0);
            sm314_card(tw->RPort, &scr->ViewPort, tw->Width, tw->Height, (UWORD)depth, id, name, sm314_pal,
                       sm314_fmt3);
            if ((blank = AllocVec(12, MEMF_CHIP | MEMF_CLEAR)) != NULL) SetPointer(tw, (UWORD *)blank, 1, 1, 0, 0);
            CloseWindow(pw);
            ScreenToFront(scr);
            if (blank) {
                ok = 1;
                sm314_countdown(scr, tw);
            }
        }
        if (dri) FreeScreenDrawInfo(es, dri);
    }
    if (tw) CloseWindow(tw);
    if (blank) FreeVec(blank);
    if (scr) CloseScreen(scr);
    set(app, MUIA_Application_Sleep, FALSE);
    if (ok) {
        sm314_tested = 1;                      /* 0x2c16 */
        sm314_cleared = 0;
    } else
        MUI_Request(app, win, 0, (STRPTR)TR(1, "Program Error"), (STRPTR)TR(22, "OK"), (STRPTR)"%s",
                    (ULONG)TR(10029, "Could not open test screen!"));
    return 0;
}
HOOKDEF(sm314_test_hook, sm314_test_func);

/* Save and Use (gadgets 12 and 11, 0x249c, 0x246a): an untested mode asks first ("Save|Cancel" for Save: bug 8) */
static int sm314_before(Page *p)
{
    static const char *const def[4] = { "You did not test the selected screenmode.",
        "If your monitor cannot display this mode,", "you won't be able to see anything.",
        "We advise you to test a screenmode before using it." };
    const char *l[4];
    char gad[64];
    int i, alien = 0;
    if (!sm3x_before(p)) return 0;
    if (sm314_cleared) sm314_tested = 0;
    if (sm314_tested) return 1;
    for (i = 0; i < 4; i++) alien |= sm314_alien(10025 + i);
    for (i = 0; i < 4; i++) l[i] = alien ? def[i] : TR(10025 + i, def[i]);    /* 0x132c: "%s\n%s\n%s\n\n%s" */
    snprintf(gad, sizeof(gad), "%s|%s", p->saving ? TR(19, "Save") : TR(20, "Use"), TR(21, "Cancel"));
    return MUI_Request(app, win, 0, (STRPTR)TR(10000, "ScreenMode Preferences"), (STRPTR)gad,
                       (STRPTR)"%s\n%s\n%s\n\n%s", (ULONG)l[0], (ULONG)l[1], (ULONG)l[2], (ULONG)l[3]) == 1;
}

/* after every read: 3.1's (monitor fix-up, a mode not in the list = the first, 0x1c30); a read that changed the
 * settings (Open, Last Saved, Restore, Reset To Defaults) makes the mode untested (bug 7) */
static void sm314_after(Page *p)
{
    if (p->st.changed) sm314_cleared = 1;
    sm3x_after(p);
}

/* the window (0x163c: inner 632 x 182; gadget table data 0x282-0x3a1, frames 0x199e): left "Display Mode" with
 * the list, Width / Height with Default, Colors (10020) with its level and slider, AutoScroll; right "Mode
 * Properties" with the lines in a recessed box and Test under it; Save / Use / Cancel are UniPrefs' */
static Object *sm314_page(Page *p)
{
    Object *modes = str_list(), *wrow, *hrow, *test;
    p->wintitle = TR(10000, "ScreenMode Preferences");
    sm3x_cur = INVALID_ID;
    sm314_tested = 1;                          /* 0x14e6 */
    sm314_cleared = 0;
    sm3x_mode_b = bind(p, "DisplayID", modes, AD_MODEID, NULL);
    if (sm3x_mode_b) sm3x_fill(sm3x_mode_b);
    sm3x_w_b = bind(p, "Width", NULL, AD_VALUE, NULL);
    sm3x_h_b = bind(p, "Height", NULL, AD_VALUE, NULL);
    sm3x_d_b = bind(p, "Depth", NULL, AD_VALUE, NULL);
    sm314_auto = MUI_MakeObject(MUIO_Checkmark, NULL);
    bind(p, "AutoScroll", sm314_auto, AD_CHECK, NULL);
    wrow = sm3x_dim_row(&sm3x_wstr, &sm3x_wdef, 0);
    hrow = sm3x_dim_row(&sm3x_hstr, &sm3x_hdef, 1);
    sm3x_slider = slider(1, 8, 1);
    /* GTSL_LevelFormat "%8.lu ", GTSL_MaxLevelLen 10, GTSL_Justification GTJ_RIGHT (0x2184) */
    sm3x_level = TextObject, MUIA_Text_Contents, "", MUIA_Text_SetMin, FALSE, MUIA_FixWidthTxt, "16777216",
        MUIA_Text_PreParse, "\33r", End;
    sm3x_props = TextObject, MUIA_Font, MUIV_Font_Fixed, MUIA_Text_Contents, "", End;
    test = SimpleButton(sm314_tr(10021, "Test"));
    if (modes) DoMethod(modes, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook,
                        (ULONG)&sm3x_list_hook);
    if (sm3x_slider) DoMethod(sm3x_slider, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 2,
                              MUIM_CallHook, (ULONG)&sm3x_slider_hook);
    if (test) DoMethod(test, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 2, MUIM_CallHook,
                       (ULONG)&sm314_test_hook);
    return HGroup,
        Child, VGroup, GroupFrameT(TR(10003, "Display Mode")), MUIA_Weight, 300,
            Child, listview(modes),
            Child, ColGroup(2),
                Child, Label2(TR(10005, "Width:")), Child, wrow,
                Child, Label2(TR(10006, "Height:")), Child, hrow,
                Child, Label1(sm314_tr(10020, "Colors:")), Child, HGroup, Child, sm3x_level, Child, sm3x_slider, End,
                Child, Label1(TR(10009, "AutoScroll:")), Child, HGroup, Child, sm314_auto, Child, HSpace(0), End,
                End,
            End,
        Child, VGroup, GroupFrameT(TR(10004, "Mode Properties")), MUIA_Weight, 300,
            Child, VGroup, ReadListFrame, MUIA_Background, MUII_GroupBack,
                Child, sm3x_props,
                Child, VSpace(0),
                End,
            Child, HGroup, Child, HSpace(0), Child, test, Child, HSpace(0), End,
            End,
        End;
}
#endif /* AP_NO_GUI */

static const Module mod = {
    .name = "ScreenMode_OS314", .title = "Screenmode", .version = "0.3",
    SCREENMODE3_COMMON,
    .after_load = sm3x_after_load,             /* MF_AFTERLOAD: the reader's monitor fix-up (0x1578) */
    .categories = AP_CATEGORY_OS314,           /* an editor of AmigaOS 3.1.4: that category only */
};

AP_INFO_OS("Renaud Schweingruber",
           "AmigaOS 3.1.4 ScreenMode 45.7",
           "The Workbench screen's display mode, size, depth and autoscroll of AmigaOS 3.1.4 (ScreenMode.prefs), with its Test screen and test card.",
           "AmigaOS 3.1.4")
AP_MODULE(mod, ScreenMode_OS314, "0.3 (28.11.2026)")
