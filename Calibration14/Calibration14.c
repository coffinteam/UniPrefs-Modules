/* Calibration14 - ENV:CyberSound/SoundDrivers/14Bit_Calibration; page like "14Bit Calibration 1.1 (28.10.18)"
 * (Christian Buchner, stereo by Henryk Richter). docs/14bit-spec-2026-11-23.md has its behaviour with code offsets.
 *
 * The test tone is the editor's own: audio.device only allocates the four channels, Paula is then driven
 * directly (coarse channels 0/1 at volume 64 toggling between two 8-bit steps, fine channels 3/2 at volume 1
 * from the table). The original starts it when its window opens; in UniPrefs' one window it starts with the
 * Tone button (after the editor's two requesters) and stops with it (after the editor's volume warning), when
 * the page is left, and when UniPrefs quits.
 *
 * Original bugs not copied (spec section 7): 1 Open... key '0'; 2 Create Icons does nothing (UniPrefs' icons);
 * 3 the hardware left changed at exit (DMA on, AUD interrupts off, filter bit set: all put back here);
 * 4 a failed load overwrites the table (read into a copy); 5 write errors ignored (reported); 6/7 requester
 * screen, unbounded PUBSCREEN copy (n/a); 8 the tables decoded back after a save (kept as edited).
 * The two presets are copied from the editor's data (preset_tab); its two texts are told in UniPrefs' own words.
 */
#include "kit.h"

#ifndef AP_NO_GUI
#include <devices/audio.h>
#include <hardware/custom.h>
#include <hardware/cia.h>
#include <hardware/dmabits.h>
#include <hardware/intbits.h>

#define DRV "CyberSound/SoundDrivers/14Bit_Calibration"
#define ENVFILE "ENV:" DRV
#define ARCFILE "ENVARC:" DRV

static volatile struct Custom *const cust = (struct Custom *)0xdff000;
static volatile UBYTE *const ciaa_pra = (UBYTE *)0xbfe001;

static BYTE L[256], R[256], snapL[256], snapR[256];
static int pos = 128, built, playing;
static ULONG rate = 1000;
static Object *gr, *t_high, *t_lowl, *t_lowr, *b_tone;
static struct Page *pg;

/* ---- the file (0x216c, 0x21fe) ------------------------------------------------------------------ */

static void flat(BYTE *l, BYTE *r)       /* 0x2400: 64, 85 at 128, 127 at 255 */
{
    int i;
    for (i = 0; i < 256; i++) l[i] = 64;
    l[128] = 85; l[255] = 127;
    memcpy(r, l, 256);
}

static void decode(const u8 *m, const u8 *s, BYTE *l, BYTE *r)       /* 0x2346 */
{
    int i;
    for (i = 0; i < 256; i++) {
        int d = (BYTE)s[i] >> 1, t = ((BYTE)m[i] << 1) | (s[i] & 1);
        l[i] = (BYTE)((t + d) >> 1);
        r[i] = (BYTE)((t - d) >> 1);
    }
}

/* bug 4: read into a copy, the tables changed only on success; 256 bytes = mono */
static int load(const char *path)
{
    u8 *b = NULL;
    u32 len = 0;
    if (!io_load(path, &b, &len) || len < 256) { free(b); return 0; }
    if (len >= 512) decode(b, b + 256, L, R);
    else { memcpy(L, b, 256); memcpy(R, b, 256); }
    free(b);
    return 1;
}

/* the drawers made, M = (L+R)>>1, S = (clamp(L-R,-64,63)<<1)|((L+R)&1) only when L != R; bug 8: tables kept */
static int save(const char *path)
{
    u8 b[512];
    char dir[80], *c;
    int i, stereo = 0;
    BPTR f;
    LONG w;
    snprintf(dir, sizeof dir, "%s", path);
    for (c = strchr(dir, ':'); c && (c = strchr(c + 1, '/')) != NULL; ) {
        BPTR l;
        *c = 0;
        if ((l = Lock((STRPTR)dir, ACCESS_READ)) != 0) UnLock(l);
        else if ((l = CreateDir((STRPTR)dir)) != 0) UnLock(l);
        *c = '/';
    }
    for (i = 0; i < 256; i++) {
        int d = L[i] - R[i], s = L[i] + R[i];
        if (d < -64) d = -64;
        if (d > 63) d = 63;
        b[i] = (u8)(s >> 1);
        b[256 + i] = (u8)((d << 1) | (s & 1));
        if (b[256 + i]) stereo = 1;
    }
    if (!(f = Open((STRPTR)path, MODE_NEWFILE))) return 0;
    w = Write(f, b, stereo ? 512 : 256);
    Close(f);
    return w == (stereo ? 512 : 256);
}

/* ---- the tone (0x1e74, 0x1f7c, 0x2040, 0x2022) ------------------------------------------------ */

static struct MsgPort *amp;
static struct IOAudio *aio;
static UWORD *chip;
static UWORD old_int, old_adk, old_dma;
static UBYTE old_cia;

static void tone_samples(void)           /* 0x2040 */
{
    int v = pos - 128;
    if (!playing) return;
    if (v < 127) chip[0] = chip[2] = (UWORD)((v << 8) | ((v + 1) & 0xff));
    chip[1] = (UWORD)(v < 0 ? (-L[pos]) & 0xff : (L[pos] & 0xff) << 8);      /* fine left, AUD3 */
    chip[3] = (UWORD)(v < 0 ? (-R[pos]) & 0xff : (R[pos] & 0xff) << 8);      /* fine right, AUD2 */
}

static void tone_period(void)
{
    UWORD per = (UWORD)(((struct ExecBase *)SysBase)->ex_EClockFrequency * 5 / rate);
    cust->aud[0].ac_per = cust->aud[1].ac_per = cust->aud[2].ac_per = cust->aud[3].ac_per = per;
}

static int tone_start(void)
{
    static UBYTE all = 0x0f;
    for (;;) {                           /* all four channels, priority 127, no waiting */
        if (!amp && !(amp = CreateMsgPort())) return 0;
        if (!aio && !(aio = (struct IOAudio *)CreateIORequest(amp, sizeof *aio))) return 0;
        aio->ioa_Request.io_Message.mn_Node.ln_Pri = 127;
        aio->ioa_Data = &all;
        aio->ioa_Length = 1;
        aio->ioa_Request.io_Flags = ADIOF_NOWAIT;
        if (!OpenDevice((STRPTR)AUDIONAME, 0, (struct IORequest *)aio, 0)) break;
        if (MUI_Request(app, win, 0, (STRPTR)"14Bit Calibration", (STRPTR)"Retry|Cancel", (STRPTR)"%s",
                (ULONG)"ERROR: Cannot allocate the audio channels!\nQuit all programs using the audio hardware and try again.") != 1)
            return 0;
    }
    if (!chip && !(chip = AllocMem(8, MEMF_CHIP | MEMF_CLEAR))) { CloseDevice((struct IORequest *)aio); return 0; }
    old_int = cust->intenar & (INTF_AUD0 | INTF_AUD1 | INTF_AUD2 | INTF_AUD3);       /* bug 3: kept to put back */
    old_adk = cust->adkconr & 0x00ff;
    old_dma = cust->dmaconr & DMAF_AUDIO;
    old_cia = *ciaa_pra & CIAF_LED;
    *ciaa_pra |= CIAF_LED;               /* filter off */
    cust->dmacon = DMAF_AUDIO;
    cust->adkcon = 0x00ff;
    cust->intena = INTF_AUD0 | INTF_AUD1 | INTF_AUD2 | INTF_AUD3;
    Delay(1);
    playing = 1;
    tone_samples();
    cust->aud[0].ac_ptr = chip; cust->aud[1].ac_ptr = chip + 2;
    cust->aud[2].ac_ptr = chip + 3; cust->aud[3].ac_ptr = chip + 1;
    cust->aud[0].ac_len = cust->aud[1].ac_len = cust->aud[2].ac_len = cust->aud[3].ac_len = 1;
    cust->aud[0].ac_vol = cust->aud[1].ac_vol = 64;
    cust->aud[2].ac_vol = cust->aud[3].ac_vol = 1;
    tone_period();
    cust->dmacon = DMAF_SETCLR | DMAF_AUDIO;
    return 1;
}

static void tone_stop(void)              /* bug 3: DMA, interrupts, modulation, filter as they were */
{
    if (!playing) return;
    playing = 0;
    cust->aud[0].ac_vol = cust->aud[1].ac_vol = cust->aud[2].ac_vol = cust->aud[3].ac_vol = 0;
    cust->dmacon = DMAF_AUDIO;
    if (old_dma) cust->dmacon = DMAF_SETCLR | old_dma;
    cust->adkcon = 0x00ff;
    if (old_adk) cust->adkcon = 0x8000 | old_adk;
    if (old_int) cust->intena = INTF_SETCLR | old_int;
    if (!old_cia) *ciaa_pra &= (UBYTE)~CIAF_LED;
    CloseDevice((struct IORequest *)aio);
}

static void tone_free(void)
{
    tone_stop();
    if (chip) { FreeMem(chip, 8); chip = NULL; }
    if (aio) { DeleteIORequest((struct IORequest *)aio); aio = NULL; }
    if (amp) { DeleteMsgPort(amp); amp = NULL; }
}

static void say(const char *t, const char *b)
{
    MUI_Request(app, win, 0, (STRPTR)"14Bit Calibration", (STRPTR)b, (STRPTR)"%s", (ULONG)t);
}

static void warn_volume(void)
{
    say("*** WARNING! ***\nTURN DOWN THE VOLUME OF YOUR AMPLIFIER BACK TO NORMAL VOLUME!\n>>> NOW! <<<\n"
        "This will prevent serious damage of your HIFI equipment.", "Yes, the volume is down");
}

/* ---- the graph (0x1d0c) and its keys (0x5ce, 0x616) ---------------------------------------------------- */

static void show_values(void)
{
    char t[16];
    int v = pos - 128;
    snprintf(t, sizeof t, "%04lx", (unsigned long)(((v & 0xff) << 8) | ((v + 1) & 0xff)));
    set(t_high, MUIA_Text_Contents, (ULONG)t);
    snprintf(t, sizeof t, "%05lx", (unsigned long)(((long)L[pos] << 8) & 0xffff));
    set(t_lowl, MUIA_Text_Contents, (ULONG)t);
    snprintf(t, sizeof t, "%05lx", (unsigned long)(((long)R[pos] << 8) & 0xffff));
    set(t_lowr, MUIA_Text_Contents, (ULONG)t);
    tone_samples();
    MUI_Redraw(gr, MADF_DRAWOBJECT);
}

static BYTE clampb(int x) { return (BYTE)(x < -128 ? -128 : x > 127 ? 127 : x); }

enum { A_LUP, A_BUP, A_RUP, A_LDN, A_BDN, A_RDN, A_LEFT, A_RIGHT, A_FASTER, A_SLOWER };

static void act(int a)
{
    switch (a) {
    case A_LUP: L[pos] = clampb(L[pos] + 1); break;
    case A_BUP: L[pos] = clampb(L[pos] + 1); R[pos] = clampb(R[pos] + 1); break;
    case A_RUP: R[pos] = clampb(R[pos] + 1); break;
    case A_LDN: L[pos] = clampb(L[pos] - 1); break;
    case A_BDN: L[pos] = clampb(L[pos] - 1); R[pos] = clampb(R[pos] - 1); break;
    case A_RDN: R[pos] = clampb(R[pos] - 1); break;
    case A_LEFT: if (pos > 0) pos--; break;
    case A_RIGHT: if (pos < 254) pos++; break;
    case A_FASTER: if (rate < 20000) { rate += 100; if (playing) tone_period(); } break;
    case A_SLOWER: if (rate > 100) { rate -= 100; if (playing) tone_period(); } break;
    }
    show_values();
}

HOOK(warn_func) { (void)h; (void)o; (void)args; warn_volume(); return 0; }
HOOKDEF(warn_hook, warn_func);

struct GrData { struct MUI_EventHandlerNode eh; };

static ULONG gr_dispatch(register struct IClass *cl __asm("a0"), register Object *obj __asm("a2"),
                         register Msg msg __asm("a1"))
{
    struct GrData *d = INST_DATA(cl, obj);
    switch (msg->MethodID) {
    case MUIM_AskMinMax: {
        struct MUIP_AskMinMax *m = (struct MUIP_AskMinMax *)msg;
        DoSuperMethodA(cl, obj, msg);
        m->MinMaxInfo->MinWidth += 255; m->MinMaxInfo->DefWidth += 510; m->MinMaxInfo->MaxWidth += MUI_MAXMAX;
        m->MinMaxInfo->MinHeight += 64; m->MinMaxInfo->DefHeight += 140; m->MinMaxInfo->MaxHeight += MUI_MAXMAX;
        return 0;
    }
    case MUIM_Draw: {
        struct RastPort *rp;
        LONG x0, y0, w, h, mid, c;
        DoSuperMethodA(cl, obj, msg);
        if (!(((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) && !(((struct MUIP_Draw *)msg)->flags & MADF_DRAWUPDATE)) return 0;
        rp = _rp(obj);
        x0 = _mleft(obj); y0 = _mtop(obj); w = _mwidth(obj); h = _mheight(obj);
        SetAPen(rp, 0);
        RectFill(rp, x0, y0, x0 + w - 1, y0 + h - 1);
        mid = y0 + (h - 1) / 2;
        for (c = 0; c < 510; c++) {      /* column 2i = L, 2i+1 = R; pen 3, the cursor L pen 2, R pen 1 */
            int i = (int)(c >> 1), v = (c & 1) ? R[i] : L[i];
            LONG xa = x0 + w * c / 510, xb = x0 + w * (c + 1) / 510 - 1, dy = (LONG)v * h / 256;
            if (xb < xa) xb = xa;
            SetAPen(rp, i == pos ? ((c & 1) ? 1 : 2) : 3);
            if (dy >= 0) RectFill(rp, xa, mid - dy, xb, mid);
            else RectFill(rp, xa, mid, xb, mid - dy);
        }
        return 0;
    }
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg)) return FALSE;
        d->eh.ehn_Object = obj; d->eh.ehn_Class = cl;
        d->eh.ehn_Events = IDCMP_RAWKEY | IDCMP_VANILLAKEY | IDCMP_MOUSEBUTTONS;
        d->eh.ehn_Priority = 1;
        DoMethod(_win(obj), MUIM_Window_AddEventHandler, (ULONG)&d->eh);
        return TRUE;
    case MUIM_Cleanup:
        DoMethod(_win(obj), MUIM_Window_RemEventHandler, (ULONG)&d->eh);
        break;
    case MUIM_Hide:                      /* the page left: the tone stops, then the editor's warning */
        if (playing) {
            tone_stop();
            set(b_tone, MUIA_Selected, FALSE);
            DoMethod(app, MUIM_Application_PushMethod, (ULONG)app, 2, MUIM_CallHook, (ULONG)&warn_hook);
        }
        break;
    case MUIM_HandleEvent: {
        struct IntuiMessage *im = ((struct MUIP_HandleEvent *)msg)->imsg;
        Object *act_o = NULL;
        if (!im) return 0;
        if (im->Class == IDCMP_MOUSEBUTTONS) {           /* a click on the graph makes it take the keys */
            if (im->Code == SELECTDOWN && im->MouseX >= _mleft(obj) && im->MouseX <= _mright(obj) &&
                im->MouseY >= _mtop(obj) && im->MouseY <= _mbottom(obj))
                set(_win(obj), MUIA_Window_ActiveObject, (ULONG)obj);
            return 0;
        }
        get(_win(obj), MUIA_Window_ActiveObject, &act_o);
        if (act_o != obj) return 0;
        if (im->Class == IDCMP_RAWKEY) {
            switch (im->Code) {
            case 0x4e: case 0x2f: act(A_RIGHT); break;
            case 0x4f: case 0x2d: act(A_LEFT); break;
            case 0x4c: case 0x3e: act(A_BUP); break;
            case 0x4d: case 0x1e: act(A_BDN); break;
            default: return 0;
            }
            return MUI_EventHandlerRC_Eat;
        }
        if (im->Class == IDCMP_VANILLAKEY) {
            static const char k[] = "+-719382 46";
            const char *f = strchr(k, (char)im->Code);
            static const int a[] = { A_FASTER, A_SLOWER, A_LUP, A_LDN, A_RUP, A_RDN, A_BUP, A_BDN, -1, A_LEFT, A_RIGHT };
            if (!f || !im->Code || a[f - k] < 0) return 0;
            act(a[f - k]);
            return MUI_EventHandlerRC_Eat;
        }
        return 0;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}
static struct MUI_CustomClass *gr_mcc;

/* ---- buttons, menus, files -------------------------------------------------------------------------- */

HOOK(btn_func) { (void)h; (void)o; act((int)args[0]); return 0; }
HOOKDEF(btn_hook, btn_func);

/* the editor's two requesters (0x9fa, 0xbc4): UniPrefs' own words with the same information */
#define TXT_INTRO "CyberSound 14 bit driver calibration\n" \
    "Copyright \xa9 1995-2018 Christian Buchner,\n" \
    "stereo calibration by Henryk Richter\n" \
    "\n" \
    "Important:\n" \
    "----------\n" \
    "You use this program at your own risk: its authors accept no\n" \
    "responsibility for damage to your HIFI equipment. Your HIFI set\n" \
    "is safe as long as you follow the instructions.\n" \
    "\n" \
    "The four audio channels are now held at the highest priority,\n" \
    "so no system-friendly program can disturb the calibration."
#define TXT_HOWTO "How to calibrate the 14 bit driver\n" \
    "----------------------------------\n" \
    "Raise the volume of your amplifier until a beep can be heard.\n" \
    "Cursor left and right move the white line (the cursor) over\n" \
    "the quantization steps; cursor up and down change the calibration.\n" \
    "\n" \
    "The goal is a beep as quiet as possible at every position\n" \
    "of the quantization range.\n" \
    "+ and - change the pitch of the calibration tone.\n" \
    "7 / 1 and 9 / 3 fine-tune the two stereo channels.\n" \
    "\n" \
    "Save the settings when you are done.\n" \
    "\n" \
    "THEN LOWER THE VOLUME OF YOUR AMPLIFIER AGAIN!\n" \
    "A warning reminds you of it when the tone is stopped."

/* Tone: the editor's two requesters, then the tone; again: the warning, then stop */
HOOK(tone_func)
{
    LONG sel = 0;
    (void)h; (void)args;
    get(o, MUIA_Selected, &sel);
    if (sel && !playing) {
        if (!tone_start()) { nnset(o, MUIA_Selected, FALSE); return 0; }     /* as the editor: tone, then texts */
        say(TXT_INTRO, "I see");
        say(TXT_HOWTO, "I see");
        set(win, MUIA_Window_ActiveObject, (ULONG)gr);
    } else if (!sel && playing) {
        warn_volume();
        tone_stop();
    }
    return 0;
}
HOOKDEF(tone_hook, tone_func);

/* presets 8364R7 and 8364R7PD, copied from 14Bit Calibration 1.1 (SYS:Prefs/14BitCalibration, DATA hunk 1,
 * offsets 0x3ac and 0x5ac, 512 bytes each: 256 coarse bytes, then 256 fine bytes, as in the file) */
static const u8 preset_tab[2][512] = {
    {
        0x37,0x2f,0x39,0x44,0x39,0x30,0x3a,0x64,0x39,0x31,0x37,0x45,0x38,0x30,0x39,0x68,
        0x38,0x30,0x38,0x44,0x39,0x30,0x39,0x65,0x3a,0x30,0x39,0x46,0x38,0x31,0x39,0x76,
        0x39,0x30,0x3a,0x47,0x39,0x32,0x3b,0x67,0x3a,0x30,0x39,0x47,0x3b,0x34,0x3a,0x6e,
        0x3c,0x33,0x3c,0x47,0x3c,0x32,0x3b,0x6a,0x3c,0x32,0x3b,0x48,0x3c,0x32,0x3b,0x71,
        0x3c,0x33,0x3d,0x49,0x3b,0x33,0x3c,0x6b,0x3e,0x33,0x3d,0x49,0x3d,0x34,0x3d,0x75,
        0x3c,0x34,0x3d,0x49,0x3e,0x33,0x3d,0x71,0x3d,0x34,0x3e,0x4c,0x3e,0x34,0x3d,0x7e,
        0x3e,0x35,0x3d,0x4c,0x3e,0x35,0x3e,0x72,0x3f,0x35,0x3f,0x4d,0x3e,0x35,0x3f,0x7c,
        0x3f,0x35,0x3f,0x4d,0x40,0x36,0x40,0x77,0x40,0x36,0x3f,0x4e,0x40,0x36,0x40,0x41,
        0x37,0x42,0x37,0x63,0x37,0x43,0x37,0x7f,0x37,0x42,0x37,0x61,0x37,0x42,0x37,0x7e,
        0x37,0x41,0x37,0x61,0x37,0x41,0x37,0x7f,0x36,0x41,0x36,0x60,0x36,0x40,0x36,0x7e,
        0x35,0x40,0x35,0x5f,0x35,0x3f,0x35,0x7d,0x35,0x3f,0x35,0x5e,0x35,0x3f,0x35,0x79,
        0x34,0x3e,0x35,0x5c,0x34,0x3e,0x34,0x7f,0x33,0x3d,0x35,0x5d,0x33,0x3c,0x34,0x70,
        0x34,0x3c,0x34,0x5b,0x34,0x3b,0x34,0x7b,0x34,0x3b,0x33,0x5b,0x33,0x3b,0x33,0x73,
        0x33,0x3b,0x33,0x5b,0x33,0x3d,0x33,0x7b,0x32,0x3b,0x33,0x58,0x33,0x3b,0x33,0x72,
        0x33,0x3b,0x33,0x58,0x32,0x3a,0x32,0x77,0x33,0x3a,0x32,0x57,0x31,0x39,0x31,0x6a,
        0x32,0x39,0x31,0x57,0x31,0x39,0x31,0x77,0x30,0x38,0x30,0x56,0x30,0x37,0x31,0x7f,
        0xfb,0x03,0xfc,0xff,0xfc,0x04,0xfc,0xec,0xfc,0x04,0xfb,0xfb,0xfb,0x03,0xfc,0xec,
        0xfc,0x03,0xff,0xff,0xfc,0x03,0xfc,0xef,0xfc,0x00,0xff,0xff,0xfb,0x04,0xfc,0xe7,
        0xff,0x03,0xfc,0xfc,0xfc,0x03,0xfc,0xeb,0xfb,0x03,0xfb,0xfc,0xfb,0x04,0xf7,0xeb,
        0xfc,0x07,0xfc,0xfc,0xfb,0x04,0xfc,0xe8,0xfc,0x04,0xfc,0xff,0xfb,0x08,0xfc,0xcf,
        0xfb,0x07,0xfc,0xff,0xfc,0x04,0xfc,0xeb,0xfc,0x04,0xfb,0xff,0xfb,0x07,0xff,0xec,
        0xfc,0x04,0xfb,0xfb,0xfc,0x04,0xfc,0xe8,0xfb,0x07,0xfc,0xfc,0xfc,0x07,0xfc,0x03,
        0xfb,0x08,0xfb,0xfc,0xfb,0x08,0xf8,0xe3,0xfc,0x08,0xfc,0xfc,0xfb,0x07,0xfc,0xf4,
        0xfc,0x07,0xfc,0xfb,0xfc,0x08,0xfc,0xeb,0xfc,0x08,0xfb,0xfc,0xfc,0x08,0xfc,0x00,
        0xff,0x03,0xff,0xff,0xff,0x00,0xff,0x00,0xff,0xff,0xff,0xfb,0xff,0x00,0xff,0x00,
        0xfc,0xff,0xfc,0xfb,0xfc,0xfc,0xfc,0x00,0xfc,0xfc,0xfc,0xfc,0xfc,0xff,0xfc,0xff,
        0xfb,0xfc,0xfb,0xf8,0xfb,0xfc,0xfb,0x00,0xf8,0xfb,0xf8,0xf4,0xfb,0xfc,0xfb,0xf7,
        0xf7,0xfb,0xf8,0xf3,0xfb,0xfb,0xf8,0x00,0xf7,0xf8,0xf8,0xf4,0xf7,0xfb,0xf7,0xc7,
        0xf8,0xf8,0xf7,0xf0,0xf8,0xf7,0xf7,0xf3,0xf8,0xf8,0xf7,0xf0,0xf7,0xf7,0xf7,0xf3,
        0xf4,0xf7,0xf4,0xf0,0xf4,0xf4,0xf4,0xf3,0xf7,0xf8,0xf4,0xef,0xf4,0xf4,0xf4,0xcc,
        0xf4,0xf4,0xf4,0xef,0xf3,0xf4,0xf4,0xe0,0xf3,0xf4,0xf3,0xec,0xf7,0xf3,0xf7,0xef,
        0xf4,0xf3,0xf7,0xeb,0xf4,0xf4,0xf3,0xe3,0xf4,0xf3,0xf4,0xeb,0xf3,0xf3,0xf3,0x00,
    },
    {
        0x45,0x3b,0x46,0x35,0x47,0x3c,0x47,0x2f,0x48,0x3d,0x47,0x35,0x47,0x3d,0x47,0x19,
        0x48,0x40,0x47,0x35,0x47,0x3e,0x48,0x2f,0x47,0x3f,0x48,0x35,0x48,0x3e,0x48,0x04,
        0x48,0x3e,0x49,0x35,0x48,0x3e,0x48,0x2e,0x49,0x3e,0x49,0x36,0x4a,0x41,0x49,0x1c,
        0x49,0x3e,0x49,0x36,0x49,0x3e,0x49,0x2f,0x49,0x3f,0x4a,0x36,0x49,0x40,0x49,0x08,
        0x4a,0x40,0x4b,0x37,0x4a,0x40,0x4b,0x30,0x4a,0x40,0x49,0x37,0x4a,0x3f,0x4a,0x1d,
        0x4b,0x40,0x4b,0x37,0x4a,0x3f,0x4c,0x31,0x4b,0x41,0x4b,0x38,0x4b,0x41,0x4c,0x0a,
        0x4b,0x41,0x4c,0x38,0x4b,0x42,0x4c,0x32,0x4c,0x41,0x4c,0x38,0x4c,0x42,0x4c,0x21,
        0x4c,0x41,0x4d,0x38,0x4d,0x41,0x4c,0x33,0x4c,0x42,0x4d,0x38,0x4d,0x42,0x4d,0x4d,
        0x45,0x48,0x45,0x4d,0x45,0x48,0x45,0x54,0x45,0x48,0x45,0x4d,0x45,0x47,0x45,0x16,
        0x45,0x47,0x44,0x4c,0x44,0x47,0x44,0x51,0x44,0x46,0x44,0x4b,0x44,0x46,0x44,0x0c,
        0x44,0x46,0x42,0x4b,0x44,0x46,0x44,0x4f,0x44,0x46,0x44,0x4b,0x44,0x45,0x43,0x13,
        0x44,0x46,0x43,0x4a,0x43,0x45,0x44,0x4d,0x43,0x45,0x44,0x48,0x44,0x44,0x43,0x0a,
        0x42,0x44,0x42,0x48,0x43,0x43,0x43,0x4b,0x43,0x44,0x43,0x49,0x43,0x43,0x43,0x11,
        0x43,0x42,0x41,0x47,0x42,0x41,0x3e,0x4a,0x40,0x41,0x40,0x47,0x40,0x41,0x40,0x00,
        0x3f,0x41,0x3f,0x49,0x3f,0x40,0x3f,0x49,0x3f,0x40,0x40,0x47,0x40,0x40,0x40,0x0d,
        0x3f,0x3f,0x3f,0x44,0x3f,0x3d,0x3f,0x43,0x3f,0x3f,0x3f,0x43,0x41,0x40,0x3c,0x7f,
        0xfb,0xf7,0xfb,0xfc,0xfc,0xfb,0xfb,0x00,0xfb,0xfb,0xfb,0xfc,0xfc,0xf4,0xfc,0x03,
        0xfb,0xf7,0xfb,0xff,0xfb,0xf4,0xfb,0x00,0xfb,0xf7,0xfb,0xfb,0xfb,0xf4,0xfb,0xfb,
        0xfc,0xf8,0xfc,0xfc,0xff,0xf8,0xff,0x00,0xfc,0xf7,0xfc,0x00,0xfc,0xf7,0xfc,0x04,
        0xfb,0xf7,0xfc,0xfc,0xfc,0xf7,0xfc,0x03,0xfb,0xf4,0xfc,0xff,0xfb,0xf4,0xff,0x28,
        0xfc,0xf7,0xfc,0xff,0xfb,0xf4,0xfc,0x00,0xfb,0xf4,0xfb,0xfc,0xfb,0xf7,0xfc,0x04,
        0xff,0xf7,0xfc,0xfc,0xfb,0xf7,0xfc,0x00,0xfc,0xfb,0xfb,0xfc,0xfc,0xfb,0xfc,0xf8,
        0xfc,0xfb,0xff,0xfc,0xfb,0xf8,0xfc,0x00,0xfc,0xfb,0xfc,0xff,0xfc,0xf8,0xff,0x07,
        0xfb,0xfb,0xfc,0xff,0xfc,0xf7,0xff,0x00,0xff,0xfb,0xfc,0xff,0xff,0xf8,0x00,0x00,
        0xff,0xff,0xff,0xfb,0xff,0xff,0xfc,0xf0,0xff,0xff,0xff,0xf8,0xfc,0xff,0xfc,0x03,
        0xfc,0xff,0xfb,0xf8,0xfb,0xfc,0xfb,0xec,0xfb,0xfb,0xfb,0xf7,0xfb,0xfb,0xfb,0x10,
        0xf8,0xfc,0xf4,0xf7,0xfb,0xfb,0xf8,0xef,0xf8,0xf8,0xf8,0xf4,0xf8,0xfb,0xf7,0x00,
        0xf8,0xf8,0xf8,0xf4,0xfb,0xf8,0xf8,0xec,0xfb,0xfb,0xf8,0xf3,0xf8,0xf8,0xf8,0x18,
        0xf7,0xf7,0xf7,0xf3,0xf7,0xf7,0xf7,0xeb,0xf7,0xf8,0xf7,0xf4,0xf7,0xf7,0xf7,0x00,
        0xf4,0xf4,0xf3,0xf3,0xf7,0xf4,0xfc,0xeb,0xef,0xf0,0xef,0xf0,0xf0,0xf4,0xf0,0x13,
        0xf0,0xf0,0xef,0xec,0xf0,0xf3,0xf0,0xe7,0xf3,0xf0,0xef,0xef,0xf0,0xf0,0xf0,0x00,
        0xef,0xef,0xef,0xec,0xf0,0xf8,0xf0,0xe7,0xef,0xf0,0xef,0xec,0xeb,0xec,0xf4,0x00,
    },
};

static void preset(int k)                /* 0x2400 d0: 0 flat, 1 8364R7, 2 8364R7PD */
{
    if (!k) { flat(L, R); show_values(); return; }
    decode(preset_tab[k - 1], preset_tab[k - 1] + 256, L, R);
    show_values();
}
static LONG preset_func(register struct Hook *h __asm("a0"), register Object *o __asm("a2"),
                        register ULONG *args __asm("a1"))
{
    (void)o; (void)args;
    preset((int)(LONG)h->h_Data);
    return 0;
}
static struct Hook preset_hook[3];

static LONG fileop_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"),
                        register char *path __asm("a1"))
{
    (void)p;
    switch ((int)(LONG)h->h_Data) {
    case 0: if (!load(path)) say("Error loading calibration from the file.", "Okay"); show_values(); return 0;
    case 1: if (!save(path)) { say("Error saving calibration to the file.", "Okay"); return 1; } return 0;
    case 2: flat(L, R); show_values(); return 0;
    case 3: if (!load(ARCFILE)) { DisplayBeep(NULL); flat(L, R); } show_values(); return 0;     /* 0x1242 */
    case 4: if (!load(ENVFILE)) { DisplayBeep(NULL); flat(L, R); } show_values(); return 0;     /* 0x126a */
    }
    return 1;
}
static struct Hook fileop_hook[5];

static int pending(Page *p) { (void)p; return built && (memcmp(L, snapL, 256) || memcmp(R, snapR, 256)); }

/* Use: ENV; Save: ENV then ENVARC (0x7ae) */
static const char *write_14(Page *p, int archive)
{
    if (!built || (!p->shown && !pending(p))) return NULL;
    if (!save(ENVFILE)) return "Cannot write " ENVFILE ".";
    if (archive && !save(ARCFILE)) return "Cannot write " ARCFILE ".";
    memcpy(snapL, L, 256); memcpy(snapR, R, 256);
    return NULL;
}

static Object *btn(const char *t, int a)
{
    Object *b = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Text_Contents, (ULONG)t, MUIA_Text_PreParse, (ULONG)"\33c", MUIA_FixWidthTxt, (ULONG)"MM", End;
    DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&btn_hook, a);
    return b;
}

static Object *vtext(void) { return TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_PreParse, (ULONG)"\33c", End; }

static Object *page(Page *p)
{
    int i;
    pg = p;
    p->wintitle = "14 bit driver calibration";
    if (!gr_mcc && !(gr_mcc = MUI_CreateCustomClass(NULL, (STRPTR)MUIC_Area, NULL, sizeof(struct GrData), (APTR)gr_dispatch)))
        return NULL;
    if (!load(ENVFILE)) flat(L, R);      /* start: ENV, else flat (no ENVARC) */
    memcpy(snapL, L, 256); memcpy(snapR, R, 256);
    for (i = 0; i < 5; i++) {
        fileop_hook[i].h_Entry = (APTR)fileop_func;
        fileop_hook[i].h_Data = (APTR)(LONG)i;
        p->fileop[i] = &fileop_hook[i];
    }
    {
        static const char *const pn[3] = { "Defaults Flat (UAE)", "Preset 8364R7", "Preset 8364R7PD" };
        p->edit_after = 1;
        for (i = 0; i < 3; i++) {
            preset_hook[i].h_Entry = (APTR)preset_func;
            preset_hook[i].h_Data = (APTR)(LONG)i;
            p->edit[i].label = pn[i];
            p->edit[i].key = NULL;       /* its D is UniPrefs' Reset To Defaults (the same flat table) */
            p->edit[i].hook = &preset_hook[i];
        }
    }
    p->pending = pending;
    gr = NewObject(gr_mcc->mcc_Class, NULL, MUIA_Frame, MUIV_Frame_Text, MUIA_CycleChain, 1, TAG_DONE);
    t_high = vtext(); t_lowl = vtext(); t_lowr = vtext();
    b_tone = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_Toggle,
        MUIA_Text_Contents, (ULONG)"Tone", MUIA_Text_PreParse, (ULONG)"\33c", MUIA_CycleChain, 1, End;
    DoMethod(b_tone, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&tone_hook);
    built = gr != NULL;
    if (!built) return NULL;
    return VGroup,
        Child, gr,
        Child, HGroup,
            Child, VGroup, Child, t_high, Child, b_tone, End,
            Child, HSpace(0),
            Child, ColGroup(5),
                Child, HSpace(0), Child, btn("L", A_LUP), Child, btn("U", A_BUP), Child, btn("R", A_RUP), Child, HSpace(0),
                Child, btn("<", A_LEFT), Child, btn("l", A_LDN), Child, btn("D", A_BDN), Child, btn("r", A_RDN), Child, btn(">", A_RIGHT),
                End,
            Child, HSpace(0),
            Child, VGroup, Child, t_lowl, Child, t_lowr, End,
            End,
        End;
}

static void after(Page *p) { (void)p; if (built) show_values(); }

static void ex(void)
{
    tone_free();                         /* bug 3: the hardware put back even when UniPrefs quits */
    built = 0;
    if (gr_mcc) { MUI_DeleteCustomClass(gr_mcc); gr_mcc = NULL; }
}

#endif

static const Module mod = {
    .name = "Calibration14", .title = "14-bit audio calibration", .version = "0.4", .kind = MK_ACTION,
    .editor = "SYS:Prefs/14BitCalibration",
    .categories = AP_CATEGORY_SOUND,
    .page = PAGE(page), .wintitle = "14 bit driver calibration", .after = AFTER(after), .exit = EXIT(ex),
    .write = WRITE(write_14),
};

AP_INFO("Renaud Schweingruber",
        "14Bit Calibration 1.1 (Christian Buchner, stereo by Henryk Richter)",
        "Calibration table of the 14-bit Paula output for AHI and CyberSound, set by ear with the test tone.")
AP_MODULE(mod, Calibration14, "0.4 (28.11.2026)")
