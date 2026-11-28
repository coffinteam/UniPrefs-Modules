/* printerps_os3x9.h - the Scaling page's preview of the PostScript printer editor of AmigaOS 3.5 (Prefs/PrinterPS
 * 44.11) and AmigaOS 3.9, shared by PrinterPS_OS35 and PrinterPS_OS39 (moved here unchanged from PrinterPS_OS39.c).
 * The offsets in the comments below are those of the PrinterPS_OS39 analysis; in 44.11 the same code is 0x44
 * higher in code hunk 1 (box helper 0x255c, render 0x2b62, data 0x2a0 and 0x310 the same):
 * docs/printerps-os35-spec-2026-11-24.md section 4. Include after CATALOG, inside #ifndef AP_NO_GUI. The includer
 * creates sc_obj (NewObject of sc_mcc's class) and the cycles asp_c, scl_c, cen_c, and calls sc_hook on their
 * changes. */
#ifndef PRINTERPS_OS3X9_H
#define PRINTERPS_OS3X9_H

/* ---- the Scaling page's preview (render hook 0x2af4, helper 0x2518) --------------------------------
 * A picture (24x24) and an arrow, then four sample pages of a bevel "Sample Scalings" (resource object 4,
 * 243x50): beside or under each a patterned box, then the picture as the scaling type sizes it (table
 * .data 0x2a0, 16 bytes a type: four width/height pairs), centred as Centering says, with the page glyph
 * turned for Sideways. Redrawn on every Aspect, Scaling Type and Centering change (0x4008-0x4068). */
static const UWORD scale_tab[7][8] = {            /* .data 0x2a0, by ps_ScalingType */
    { 24, 24, 24, 24, 24, 24, 24, 24 }, { 14, 14, 42, 42, 20, 20, 42, 42 }, { 14, 14, 20, 20, 42, 42, 42, 42 },
    { 14, 14, 20, 20, 20, 20, 42, 42 }, { 14, 14, 42, 20, 20, 20, 42, 42 }, { 14, 14, 20, 20, 20, 42, 42, 42 },
    { 14, 14, 42, 20, 20, 42, 42, 42 },
};
static UWORD sc_pat[2] = { 0xAAAA, 0x5555 };     /* .data 0x310 */
static struct MUI_CustomClass *sc_mcc;
static Object *sc_obj, *asp_c, *scl_c, *cen_c;

static LONG cval(Object *c) { LONG v = 0; if (c) get(c, MUIA_Cycle_Active, &v); return v; }

/* one box (0x2518): the patterned page when clear, then beside it (or under it when step) the picture of
 * pw x ph in a w x h area, clipped to it; the area patterned when the picture does not cover it exactly */
static void sc_box(Object *obj, struct RastPort *rp, UWORD *pen, int deep1, LONG x, LONG y, LONG w, LONG h,
                   LONG pw, LONG ph, LONG dx, LONG dy, int ch, int cv, int side, int clear, int step)
{
    LONG px, py;
    APTR clip;
    if (clear) {
        SetAPen(rp, pen[FILLPEN]); SetBPen(rp, pen[BACKGROUNDPEN]); SetDrMd(rp, JAM2);
        SetAfPt(rp, sc_pat, 1);
        RectFill(rp, x, y, x + w - 1, y + h - 1);
        SetAfPt(rp, NULL, 0);
    }
    if (step) y += h + 2; else x += w + 4;
    clip = MUI_AddClipping(muiRenderInfo(obj), x, y, w, h);
    px = x; py = y;
    if (ch) px += (w - pw) / 2;
    if (cv) py += (h - ph) / 2;
    if (!(px == x && py == y && px + pw == x + w && py + ph == y + h)) {
        SetAPen(rp, pen[FILLPEN]); SetBPen(rp, pen[BACKGROUNDPEN]); SetDrMd(rp, JAM2);
        SetAfPt(rp, sc_pat, 1);
        RectFill(rp, x, y, x + w - 1, y + h - 1);
        SetAfPt(rp, NULL, 0);
    }
    SetAPen(rp, deep1 ? pen[BACKGROUNDPEN] : pen[SHADOWPEN]);
    SetDrMd(rp, JAM1);
    RectFill(rp, px, py, px + pw - 1, py + ph - 1);
    px += dx; py += dy; pw -= 2 * dx; ph -= 2 * dy;
    SetAPen(rp, pen[SHINEPEN]);
    RectFill(rp, px, py, px + pw - 1, py + ph - 1);
    px += dx; py += dy; pw -= 2 * dx; ph -= 2 * dy;
    SetAPen(rp, deep1 ? pen[BACKGROUNDPEN] : pen[SHADOWPEN]);
    if (side) {
        Move(rp, px, py + ph - 1); Draw(rp, px + pw - 1, py); Draw(rp, px + pw - 1, py + ph - 1); Draw(rp, px, py);
        AreaMove(rp, px, py); AreaDraw(rp, px + pw / 2 - 1, py + ph / 2 - 1); AreaDraw(rp, px, py + ph - 1);
    } else {
        Move(rp, px, py); Draw(rp, px + pw - 1, py + ph - 1); Draw(rp, px, py + ph - 1); Draw(rp, px + pw - 1, py);
        AreaMove(rp, px, py); AreaDraw(rp, px + pw / 2 - 1, py + ph / 2 - 1); AreaDraw(rp, px + pw - 1, py);
    }
    AreaEnd(rp);
    MUI_RemoveClipping(muiRenderInfo(obj), clip);
}

static void sc_draw(Object *obj)
{
    struct RastPort rp = *_rp(obj);           /* a copy with its own area buffers, as the hook does */
    struct AreaInfo ai;
    struct TmpRas tr;
    WORD vec[5 * 5 / 2 + 1];
    PLANEPTR ras = AllocRaster(42, 42);
    UWORD *pen = _dri(obj)->dri_Pens;
    int deep1 = _screen(obj)->BitMap.Depth == 1;
    LONG st = cval(scl_c), cen = cval(cen_c), x, y;
    const UWORD *t = scale_tab[st >= 0 && st < 7 ? st : 0];      /* (the original indexes past the table) */
    int ch = cen == 1 || cen == 3, cv = cen == 2 || cen == 3, side = cval(asp_c) == 1;
    const char *lab;
    if (!ras) return;
    memset(vec, 0, sizeof(vec));
    InitArea(&ai, vec, 5);
    InitTmpRas(&tr, ras, RASSIZE(42, 42));
    rp.AreaInfo = &ai;
    rp.TmpRas = &tr;
    x = _mleft(obj) + 10;
    y = _mtop(obj) + 15;                      /* the labels' tops at the object's top */
    /* the bevel "Sample Scalings" (243 x 50 at +87) */
    SetDrMd(&rp, JAM1);
    {   /* a recessed bevel, one pixel: SHADOWPEN top and left, SHINEPEN bottom and right (measured on the V4
         * 23.11: the bevel's look is in the resource, not in PrinterPS's code) */
        LONG L = x + 87, T = y, R = x + 329, B = y + 49;
        SetAPen(&rp, pen[SHADOWPEN]);
        Move(&rp, L, B); Draw(&rp, L, T); Draw(&rp, R, T);
        SetAPen(&rp, pen[SHINEPEN]);
        Move(&rp, L + 1, B); Draw(&rp, R, B); Draw(&rp, R, T + 1);
    }
    {   /* the labels 16025 / 16026 above, as measured: their glyphs from 14 pixels above the bevel, centred on
         * x + 41.5 (the picture is drawn at x + 18) and on the bevel's left + 129 */
        LONG n, tw, ty = y - 15 + rp.TxBaseline;
        SetAPen(&rp, pen[TEXTPEN]);
        lab = TR(16026, "Sample Scalings");
        n = strlen(lab);
        tw = TextLength(&rp, (STRPTR)lab, n);
        Move(&rp, x + 87 + 129 - tw / 2, ty);
        Text(&rp, (STRPTR)lab, n);
        lab = TR(16025, "Picture");
        n = strlen(lab);
        tw = TextLength(&rp, (STRPTR)lab, n);
        Move(&rp, x + (83 - tw) / 2, ty);
        Text(&rp, (STRPTR)lab, n);
    }
    /* the arrow (TEXTPEN) */
    SetAPen(&rp, pen[TEXTPEN]);
    RectFill(&rp, x + 55, y + 23, x + 67, y + 26);
    RectFill(&rp, x + 68, y + 20, x + 68, y + 29);
    RectFill(&rp, x + 69, y + 21, x + 69, y + 28);
    RectFill(&rp, x + 70, y + 22, x + 70, y + 27);
    RectFill(&rp, x + 71, y + 23, x + 71, y + 26);
    RectFill(&rp, x + 72, y + 24, x + 72, y + 25);
    /* the patterned separators */
    SetBPen(&rp, pen[BACKGROUNDPEN]);
    SetDrMd(&rp, JAM2);
    SetAfPt(&rp, sc_pat, 1);
    RectFill(&rp, x + 127, y + 1, x + 127, y + 48);
    RectFill(&rp, x + 178, y + 1, x + 178, y + 48);
    RectFill(&rp, x + 231, y + 1, x + 231, y + 48);
    SetAfPt(&rp, NULL, 0);
    /* the picture, then the four samples */
    sc_box(obj, &rp, pen, deep1, x - 10, y + 13, 24, 24, 24, 24, 1, 1, 1, 1, 0, 0, 0);
    sc_box(obj, &rp, pen, deep1, x + 91, y + 17, 14, 14, t[0], t[1], 1, 1, ch, cv, side, 1, 0);
    sc_box(obj, &rp, pen, deep1, x + 132, y + 4, 42, 20, t[2], t[3], 1, 1, ch, cv, side, 1, 1);
    sc_box(obj, &rp, pen, deep1, x + 183, y + 4, 20, 42, t[4], t[5], 1, 1, ch, cv, side, 1, 0);
    sc_box(obj, &rp, pen, deep1, x + 236, y + 4, 42, 42, t[6], t[7], 1, 1, ch, cv, side, 1, 0);
    WaitBlit();
    FreeRaster(ras, 42, 42);
}

static ULONG sc_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                         register Msg msg __asm("a1"))
{
    switch (msg->MethodID) {
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        LONG h;
        DoSuperMethodA(cl, obj, msg);
        h = 65;                               /* labels 15 above the 50-pixel bevel */
        m->MinMaxInfo->MinWidth += 341; m->MinMaxInfo->DefWidth += 341; m->MinMaxInfo->MaxWidth += 341;
        m->MinMaxInfo->MinHeight += h; m->MinMaxInfo->DefHeight += h; m->MinMaxInfo->MaxHeight += h;
        return 0;
    }
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) sc_draw(obj);
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

HOOK(sc_func)
{
    (void)h; (void)o; (void)args;
    if (sc_obj) MUI_Redraw(sc_obj, MADF_DRAWOBJECT);
    return 0;
}
HOOKDEF(sc_hook, sc_func);

static void sc_exit(void)
{
    sc_obj = asp_c = scl_c = cen_c = NULL;
    if (sc_mcc) { MUI_DeleteCustomClass(sc_mcc); sc_mcc = NULL; }
}

#endif
