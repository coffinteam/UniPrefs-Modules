/* time_os3x9.h - the shared code of Time_OS39 and Time_OS35: the date and time of the system clock, and of the
 * battery-backed clock on Save. No settings file (MK_ACTION). Page laid out like the editors' window: year,
 * month, a calendar, hours and minutes, the result.
 *
 * AmigaOS 3.9's Time 44.15 and AmigaOS 3.5's Time 44.12 are the same ReAction editor: the same hunk 0, the same
 * data hunk (gadget tag lists, menu, icon; only one relocated pointer differs) and the same code hunk 1 except
 * three places (docs/time-os35-spec-2026-11-24.md, section 7). Offsets below are those of code hunk 1, the same
 * in both up to 0x20fa. The one behaviour switch: TIME_OS35 (defined by Time_OS35.c) leaves Save enabled
 * without a battery-backed clock, as 44.12 does (44.15 ghosts it).
 *
 * The pure part (ranges) is outside AP_NO_GUI for the host tests (tests/test_core.c).
 *
 * The CLI (UniPrefs <Module> SAVE, without a window: time39_cli below). Template FROM,EDIT/S,SAVE/S,PUBSCREEN/K
 * (h1+0x1b67, 44.12 h1+0x1b66; ReadArgs at 0x17a2, both): the flags are packed at 0x17ae: word 0 EDIT, word 2 USE
 * (always 0 from the CLI: the template has no USE; set from the tool type ACTION=USE only), word 4 SAVE, long 6
 * FROM. 0x10e2: EDIT -> the window; else USE or SAVE -> no window: 0x2194 (44.12 0x218c: the gadgets updated,
 * none without a window; FROM is never read: the open hook 0x2190 is moveq #0), then SAVE -> 0x20fa; else -> the
 * window. So a FROM file alone and "USE" (taken by ReadArgs as the FROM file) open the window and set nothing.
 * 0x20fa: 0x211c = timer.device TR_SETSYSTIME to 0x568 with 0 micros (the start time to the second, InitEdData
 * 0x2206/44.12 0x21fe: CurrentTime), then WriteBattClock(0x568) when battclock.resource is there (44.15 0x20fe;
 * 44.12 0x20fe calls it without the check, a NULL base: bug); RC 0 (0x30000a0, cleared at 0x10aa). Here: the
 * time is DateStamp's to the second (intuition.library is not open on the CLI); without SAVE nothing is set and
 * the message says that the original opens its window (UniPrefs opens none: EDIT does); a timer.device that
 * does not open is reported, RC 20 (the original: silent, 0x2134, RC 0).
 */

#define T3X9_YEAR_MIN 1978               /* the year integer gadget: INTEGER_Minimum/Maximum (data hunk 0x4a4, 0x4ac) */
#define T3X9_YEAR_MAX 2099
#define T3X9_HOUR_MAX 23                 /* hour integer and slider 0..23 (data 0x77c, 0x87c) */
#define T3X9_MIN_MAX 59                  /* minute integer and slider 0..59 (data 0x9e8, 0xab0) */

static inline long t3x9_clamp_year(long y) { return y < T3X9_YEAR_MIN ? T3X9_YEAR_MIN : y > T3X9_YEAR_MAX ? T3X9_YEAR_MAX : y; }

/* The year gadget's tag list (data hunk 0x49c..0x4d8) has no INTEGER_MaxChars: the class default, 10 characters
 * (gadgets/integer.h). Time 44.15 (3.9): 10 digits typed, read with saturation (no wrap past LONG), then clamped.
 * Time 44.12 (3.5) has the same data hunk: the same for both. */
#define T3X9_YEAR_CHARS 10
static inline long t3x9_parse_year(const char *t)
{
    long v = 0;
    while (t && *t >= '0' && *t <= '9') {
        if (v < 100000) v = v * 10 + (*t - '0');
        t++;
    }
    return t3x9_clamp_year(v);
}

/* the CLI's arguments (0x10e2): SAVE sets the clocks (1); without it the editor opens its window (0) */
static inline int t3x9_cli_ok(const char *from, int save) { (void)from; return save; }

#ifndef AP_NO_GUI
#define CATALOG "Sys/prefs.catalog"            /* the original editor's, by its numbers */
#include <devices/timer.h>
#include <utility/date.h>
#include <libraries/locale.h>
#define __NOLIBBASE__                    /* our own bases, below */
#include <proto/locale.h>
#include <proto/battclock.h>
static struct LocaleBase *LocaleBase;
static APTR BattClockBase;

static const char *month_lab[] = { "January", "February", "March", "April", "May", "June", "July",
                                         "August", "September", "October", "November", "December", NULL };
static const char *wday_lab[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static int week_start = 1;               /* the locale's calendar: 0 Sunday, 1 Monday ... */

/* month and day names from the locale, as the 3.9 and 3.5 Time editors take them (0x2298) */
static void names_from_locale(void)
{
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    int i;
    if (!loc) return;
    for (i = 0; i < 12; i++) month_lab[i] = (const char *)GetLocaleStr(loc, MON_1 + i);
    for (i = 0; i < 7; i++) wday_lab[i] = (const char *)GetLocaleStr(loc, ABDAY_1 + i);
    week_start = loc->loc_CalendarType <= 6 ? loc->loc_CalendarType : 1;
    CloseLocale(loc);                    /* the strings stay: locale.library keeps them */
}

#define NCELL 42
static Object *year_s, *month_c, *cell_g[NCELL], *cell_b[NCELL], *hour_s, *hour_t, *min_s, *min_t, *result;
static struct ClockData now, start;      /* shown, and as it was at the start (Restore) */
static int first_cell;                   /* cell of the 1st of the month */
static char cell_txt[NCELL][24];

static int leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
static int mdays(int y, int m)
{
    static const unsigned char d[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return d[m - 1] + (m == 2 && leap(y));
}

/* column of the 1st: its weekday counted from the locale's first day */
static int first_wday(int y, int m)
{
    struct ClockData cd;
    memset(&cd, 0, sizeof(cd));
    cd.mday = 1; cd.month = m; cd.year = y;
    /* 1.1.1978 was a Sunday; the column of the week's first day is 0 */
    return (int)((Date2Amiga(&cd) / 86400 + 7 - week_start) % 7);
}

static ULONG put_func(register struct Hook *h __asm("a0"), register APTR o __asm("a2"), register ULONG c __asm("a1"))
{
    char **p = (char **)h->h_Data;
    (void)o;
    *(*p)++ = (char)c;
    return 0;
}

/* the result line, in the locale's short date and time */
static void result_show(void)
{
    static char buf[80];
    struct DateStamp ds;
    ULONG secs = Date2Amiga(&now);
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    /* as Time 44.15 and 44.12 (0x1cca in both): FormatDate with the short date and time format, no seconds; without a
     * locale or an empty result "%02ld:%02ld" */
    ds.ds_Days = secs / 86400;
    ds.ds_Minute = now.hour * 60 + now.min;
    ds.ds_Tick = 0;
    buf[0] = 0;
    if (loc) {
        char *p = buf;
        struct Hook h = { { NULL, NULL }, (APTR)put_func, NULL, NULL };
        h.h_Data = &p;
        FormatDate(loc, loc->loc_ShortDateTimeFormat, &ds, &h);
        *p = 0;
        CloseLocale(loc);
    }
    if (!buf[0]) snprintf(buf, sizeof(buf), "%02ld:%02ld", (long)now.hour, (long)now.min);
    set(result, MUIA_Text_Contents, (ULONG)buf);
}

/* the calendar of the shown month, the day marked */
static void calendar_show(void)
{
    int i, n = mdays(now.year, now.month);
    first_cell = first_wday(now.year, now.month);
    if (now.mday > n) now.mday = n;
    for (i = 0; i < NCELL; i++) {
        int d = i - first_cell + 1, on = d >= 1 && d <= n;
        set(cell_g[i], MUIA_Group_ActivePage, on ? 0 : 1);
        if (!on) continue;
        snprintf(cell_txt[i], sizeof(cell_txt[i]), d == now.mday ? "\33c\33" "6%d" : "\33c%d", d);
        set(cell_b[i], MUIA_Text_Contents, (ULONG)cell_txt[i]);
        set(cell_b[i], MUIA_Background, d == now.mday ? MUII_FILL : MUII_ButtonBack);
    }
}

static void all_show(void)
{
    char t[8];
    {
        char y[8];
        snprintf(y, sizeof(y), "%d", now.year);
        nnset(year_s, MUIA_String_Contents, (ULONG)y);
    }
    nnset(month_c, MUIA_Cycle_Active, now.month - 1);
    nnset(hour_s, MUIA_Numeric_Value, now.hour);
    nnset(min_s, MUIA_Numeric_Value, now.min);
    snprintf(t, sizeof(t), "%d", now.hour);
    nnset(hour_t, MUIA_String_Contents, (ULONG)t);
    snprintf(t, sizeof(t), "%d", now.min);
    nnset(min_t, MUIA_String_Contents, (ULONG)t);
    calendar_show();
    result_show();
}

HOOK(year_func)
{
    LONG y = 0;
    (void)h; (void)o; (void)args;
    char *t = NULL, b[8];
    (void)y;
    get(year_s, MUIA_String_Contents, &t);
    y = t3x9_parse_year(t);                  /* the integer gadget: 1978..2099, clamped */
    snprintf(b, sizeof(b), "%ld", (long)y);
    nnset(year_s, MUIA_String_Contents, (ULONG)b);
    now.year = (UWORD)y;
    calendar_show();
    result_show();
    return 0;
}
HOOKDEF(year_hook, year_func);

/* the integer gadget's arrows: one year up or down, taken at once (measured on the V4 23.11: the calendar
 * follows the click) */
HOOK(ystep_func)
{
    char *t = NULL, b[8];
    (void)h; (void)o;
    get(year_s, MUIA_String_Contents, &t);
    snprintf(b, sizeof(b), "%ld", (long)((t ? atol(t) : 0) + (LONG)args[0]));
    nnset(year_s, MUIA_String_Contents, (ULONG)b);
    year_func(&year_hook, NULL, NULL);
    return 0;
}
HOOKDEF(ystep_hook, ystep_func);

static Object *yarrow(ULONG img, LONG d)
{
    Object *a = ImageObject, ImageButtonFrame, MUIA_Image_Spec, img, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Background, MUII_ButtonBack, MUIA_Image_FreeVert, TRUE, End;
    if (a) DoMethod(a, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&ystep_hook, d);
    return a;
}

HOOK(month_func)
{
    (void)h; (void)o;
    now.month = (UWORD)args[0] + 1;
    calendar_show();
    result_show();
    return 0;
}
HOOKDEF(month_hook, month_func);

HOOK(day_func)
{
    int d = (int)args[0] - first_cell + 1;
    (void)h; (void)o;
    if (d < 1 || d > mdays(now.year, now.month)) return 0;
    now.mday = (UWORD)d;
    calendar_show();
    result_show();
    return 0;
}
HOOKDEF(day_hook, day_func);

HOOK(hm_func)                            /* 0: hours, 1: minutes */
{
    char t[8];
    (void)h; (void)o;
    if (args[0] == 0) now.hour = (UWORD)args[1];
    else now.min = (UWORD)args[1];
    now.sec = 0;
    snprintf(t, sizeof(t), "%ld", (long)args[1]);
    nnset(args[0] == 0 ? hour_t : min_t, MUIA_String_Contents, (ULONG)t);
    result_show();
    return 0;
}
HOOKDEF(hm_hook, hm_func);

/* the hour and minute fields, typed (ids 7, 10): clamped, the slider follows */
HOOK(hmtext_func)
{
    char *t = NULL, b[8];
    LONG v, max = args[0] == 0 ? T3X9_HOUR_MAX : T3X9_MIN_MAX;
    (void)h; (void)o;
    get(args[0] == 0 ? hour_t : min_t, MUIA_String_Contents, &t);
    v = t ? atol(t) : 0;
    if (v < 0) v = 0;
    if (v > max) v = max;
    snprintf(b, sizeof(b), "%ld", (long)v);
    nnset(args[0] == 0 ? hour_t : min_t, MUIA_String_Contents, (ULONG)b);
    set(args[0] == 0 ? hour_s : min_s, MUIA_Numeric_Value, v);   /* hm_func takes it */
    return 0;
}
HOOKDEF(hmtext_hook, hmtext_func);

/* Edit/Restore (44.15 0x21a4, 44.12 0x219c): the clock read again, the seconds cleared */
static void after(Page *p);
static LONG restore_func(register struct Hook *h __asm("a0"), register Page *p __asm("a2"), register char *path __asm("a1"))
{
    (void)h; (void)path;
    after(p);
    return 0;
}
static struct Hook restore_hook = { { NULL, NULL }, (APTR)restore_func, NULL, NULL };

/* the date or time changed and not set yet */
static int pending(Page *p) { (void)p; return memcmp(&now, &start, sizeof(now)) != 0; }

static Object *page(Page *p)
{
    Object *cal = ColGroup(7), MUIA_Group_Spacing, 2, End;
    int i;
    p->wintitle = TR(13000, "Time Preferences");
    /* no battery-backed clock: Save ghosted (44.15 0x22e8); here, before the host builds the button row */
    p->nosave = OpenResource((STRPTR)"battclock.resource") == NULL;
    p->fileop[4] = &restore_hook;
    p->pending = pending;
    if (!LocaleBase) LocaleBase = (struct LocaleBase *)OpenLibrary((STRPTR)"locale.library", 38);
    /* 44.15 year integer (h2+0x49c..0x4d8): STRINGA_Justification right, MinVisible 6, GA_TabCycle 1, MaxChars the
     * class default 10; the month chooser (h2+0x5a4..0x5c0) has no GA_TabCycle */
    year_s = StringObject, StringFrame, MUIA_String_Accept, "0123456789", MUIA_String_MaxLen, T3X9_YEAR_CHARS + 1,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_FixWidthTxt, "000000", MUIA_CycleChain, 1, End;
    names_from_locale();
    month_c = CycleObject, MUIA_Cycle_Entries, month_lab, End;
    for (i = 0; i < 7; i++)
        DoMethod(cal, OM_ADDMEMBER, (ULONG)(TextObject, TextFrame, MUIA_Background, MUII_GroupBack,
                                              MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, wday_lab[(i + week_start) % 7], End));
    for (i = 0; i < NCELL; i++) {
        cell_b[i] = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode,
            MUIV_InputMode_RelVerify, MUIA_Text_Contents, "", End;
        cell_g[i] = VGroup, MUIA_Group_PageMode, TRUE, Child, cell_b[i], Child, RectangleObject, End, End;
        DoMethod(cell_b[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&day_hook, i);
        DoMethod(cal, OM_ADDMEMBER, (ULONG)cell_g[i]);
    }
    hour_s = slider(0, T3X9_HOUR_MAX, 1);
    min_s = slider(0, T3X9_MIN_MAX, 1);
    /* integer gadgets: 2 characters, no arrows, linked both ways to the sliders */
    hour_t = StringObject, StringFrame, MUIA_String_Accept, "0123456789", MUIA_String_MaxLen, 3,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_FixWidthTxt, "000", MUIA_CycleChain, 1, End;
    min_t = StringObject, StringFrame, MUIA_String_Accept, "0123456789", MUIA_String_MaxLen, 3,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_FixWidthTxt, "000", MUIA_CycleChain, 1, End;
    DoMethod(hour_t, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&hmtext_hook, 0);
    DoMethod(min_t, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&hmtext_hook, 1);
    result = TextObject, TextFrame, MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, "", End;
    /* the year is taken when entered (its GADGETUP), as Time 44.15 and 44.12 (0x1f96) */
    DoMethod(year_s, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&year_hook);
    DoMethod(month_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&month_hook, MUIV_TriggerValue);
    DoMethod(hour_s, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
             (ULONG)&hm_hook, 0, MUIV_TriggerValue);
    DoMethod(min_s, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
             (ULONG)&hm_hook, 1, MUIV_TriggerValue);
    return VGroup,
        Child, HGroup,
            Child, HSpace(0),
            Child, HGroup, MUIA_HorizWeight, 30, MUIA_Group_Spacing, 0, Child, year_s,
                Child, yarrow(MUII_ArrowLeft, -1), Child, yarrow(MUII_ArrowRight, 1), End,
            Child, HSpace(0),
            Child, HGroup, MUIA_HorizWeight, 60, Child, month_c, End,
            End,
        Child, cal,
        Child, ColGroup(3),
            Child, Label1(TR(13001, "Hours:")), Child, hour_t, Child, hour_s,
            Child, Label1(TR(13002, "Minutes:")), Child, min_t, Child, min_s,
            End,
        Child, result,
        Child, VSpace(0),
        End;
}

/* the clock as it is now, to the minute, as the 3.9 and 3.5 editors read it (InitEdData 44.15 0x2206, 44.12 0x21fe:
 * CurrentTime, Amiga2Date, sec cleared) */
static void after(Page *p)
{
    struct DateStamp ds;
    DateStamp(&ds);
    Amiga2Date((ULONG)ds.ds_Days * 86400 + (ULONG)ds.ds_Minute * 60, &now);
    start = now;
    all_show();
}

/* Use: the system clock, if the user changed the date or time; Save: the
 * battery-backed clock too */
static const char *write_time(Page *p, int archive)
{
    struct MsgPort *mp;
    struct timerequest *tr;
    ULONG secs;
    (void)p;
    if (!memcmp(&now, &start, sizeof(now))) {
        /* Time 44.15 and 44.12 set the clocks on every Save; unchanged, the time they would set is the one of
         * their start (a bug): the battery clock gets the system time of now instead */
        struct DateStamp ds;
        if (archive && (BattClockBase = OpenResource((STRPTR)"battclock.resource")) != NULL) {
            DateStamp(&ds);
            WriteBattClock((ULONG)ds.ds_Days * 86400 + (ULONG)ds.ds_Minute * 60 + ds.ds_Tick / TICKS_PER_SECOND);
        }
        return NULL;
    }
    secs = Date2Amiga(&now);
    if (!(mp = CreateMsgPort())) return "out of memory";
    if (!(tr = (struct timerequest *)CreateIORequest(mp, sizeof(*tr)))) { DeleteMsgPort(mp); return "out of memory"; }
    if (OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)tr, 0)) {
        DeleteIORequest((struct IORequest *)tr);
        DeleteMsgPort(mp);
        return "cannot open timer.device";
    }
    tr->tr_node.io_Command = TR_SETSYSTIME;
    tr->tr_time.tv_secs = secs;
    tr->tr_time.tv_micro = 0;
    DoIO((struct IORequest *)tr);
    CloseDevice((struct IORequest *)tr);
    DeleteIORequest((struct IORequest *)tr);
    DeleteMsgPort(mp);
    if (archive && (BattClockBase = OpenResource((STRPTR)"battclock.resource")) != NULL)
        WriteBattClock(secs);
    start = now;
    return NULL;
}

static void ex(void)
{
    if (LocaleBase) CloseLibrary((struct Library *)LocaleBase);
    LocaleBase = NULL;
}

/* CLI SAVE (0x20fa): the system clock (0x211c), then the battery clock (0x20fe), both to the time of the start */
static int t3x9_cli_set(char *msg, int msglen)
{
    struct DateStamp ds;
    struct MsgPort *mp;
    struct timerequest *tr;
    ULONG secs;
    DateStamp(&ds);
    secs = (ULONG)ds.ds_Days * 86400 + (ULONG)ds.ds_Minute * 60 + ds.ds_Tick / TICKS_PER_SECOND;
    if (!(mp = CreateMsgPort())) { snprintf(msg, msglen, "out of memory"); return 20; }
    if (!(tr = (struct timerequest *)CreateIORequest(mp, sizeof(*tr)))) {
        DeleteMsgPort(mp);
        snprintf(msg, msglen, "out of memory");
        return 20;
    }
    if (OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)tr, 0)) {
        DeleteIORequest((struct IORequest *)tr);
        DeleteMsgPort(mp);
        snprintf(msg, msglen, "cannot open timer.device");
        return 20;
    }
    tr->tr_node.io_Command = TR_SETSYSTIME;
    tr->tr_time.tv_secs = secs;
    tr->tr_time.tv_micro = 0;
    DoIO((struct IORequest *)tr);
    CloseDevice((struct IORequest *)tr);
    DeleteIORequest((struct IORequest *)tr);
    DeleteMsgPort(mp);
    if ((BattClockBase = OpenResource((STRPTR)"battclock.resource")) != NULL) WriteBattClock(secs);
    return 0;
}

#endif

/* the descriptor's cli (MF_EXT): UniPrefs <Module> [FROM=file] USE|SAVE without a window, as the editor's CLI.
 * The host tests (AP_NO_GUI) check the arguments; the clocks are set on the Amiga only */
static inline int time39_cli(const char *from, int save, char *msg, int msglen)
{
    if (save == 2 || !t3x9_cli_ok(from, save)) return -1;    /* FROM alone or USE: 0x17ba, the window */
#ifndef AP_NO_GUI
    return t3x9_cli_set(msg, msglen);
#else
    (void)msg; (void)msglen;
    return 0;
#endif
}
