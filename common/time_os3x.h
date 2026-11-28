/* time_os3x.h - the shared code of Time_OS31 and Time_OS30: AmigaOS 3.1 and 3.0 ship the same Prefs/Time
 * 39.1 load file ($VER: time 39.1 (13.8.92), 13028 bytes, same MD5). Facts and offsets (code hunk 0):
 * docs/time-os31-os30-spec-2026-11-24.md. No settings file (MK_ACTION): Use sets the system clock, Save also
 * the battery-backed clock.
 * Also used by Time_OS314: AmigaOS 3.1.4's Time 45.1 has the same logic and data (checked in its own code,
 * docs/time-os314-spec-2026-11-24.md; its offsets differ, the 39.1 offsets below stay those of 39.1), and by
 * Time_OS323: AmigaOS 3.2.3's Time 47.8 has the same Time logic on a new frame (docs/time-os323-spec-2026-11-24.md).
 *
 * Original bugs not copied (spec section 7): 1 Use/Save always set the clock, unchanged too, to the time the
 * window opened (here: unchanged = system clock left alone, Save copies the running clock to the battery
 * clock); 2 after a year change the set time is computed before the day is clamped (29.2. -> 1.3. while the
 * calendar shows 28.2.; here: computed from the shown date); 3 "Novemeber" in the built-in month names
 * (here: November); 4 SAVE from the CLI or ACTION=SAVE calls battclock.resource without checking it exists
 * (here: the CLI's SAVE skips the battery clock without the resource, as 3.9's Time 44.15 does, 0x20fe; the
 * window ghosts Save); 5 timer request without a reply port (a port is made).
 *
 * The CLI (UniPrefs <Module> SAVE, without a window: time_cli below). The editors' template is
 * EDIT/S,SAVE/S,PUBSCREEN/K (39.1 h0+0x70e, 45.1 h0+0x6ae, 47.8 h0+0x902): no FROM, no USE. ReadArgs refuses
 * those words (a FROM file or USE: too many arguments): PrintFault(IoErr(), NULL), RC 20 (39.1 h0+0x3c0..0x3d2,
 * d7 = 20 from h0+0x1a; 45.1 h0+0x38c; 47.8 h0+0x360). SAVE alone (mode 2, 39.1 h0+0x474, 45.1 h0+0x416, 47.8
 * h0+0x42a) runs command 2 without a window: SavePrefs("A") = WriteBattClock(ed+568), then SavePrefs("E") =
 * timer.device TR_SETSYSTIME to ed+568 with 0 micros (39.1 h0+0x96a, 0x11fc..0x1270); ed+568 = the start time
 * to the second (InitEdData 39.1 h0+0x10b4: CurrentTime); RC 0 (h0+0x47c). Here: the time is DateStamp's to the
 * second (intuition.library is not open on the CLI), the battery clock is skipped without battclock.resource
 * (bug 4) and a timer.device that does not open is reported, RC 20 (the original: silent, RC 0; bug 5).
 *
 * The pure part (dates, ranges, the calendar grid) is outside AP_NO_GUI for the host tests (tests/test_core.c).
 */

#define T3X_YEAR_MIN 1991                /* 0x1aae: the year gadget clamps to 1991..2099 */
#define T3X_YEAR_MAX 2099
#define T3X_HOUR_MAX 23                  /* slider 0..23 (0x19e2) */
#define T3X_MIN_MAX 59                   /* slider 0..59 (0x1a30) */
#define T3X_RESULT_MAX 36                /* 0x17c6: a FormatDate result longer than this, or empty: "%02ld:%02ld" */

static inline int t3x_leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

/* days of month m (1..12) of year y; the original gets it from Date2Amiga differences (0x22d4) */
static inline int t3x_mdays(int y, int m)
{
    static const unsigned char d[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return d[m - 1] + (m == 2 && t3x_leap(y));
}

/* days since 1.1.1978 (the Amiga epoch, a Sunday), y >= 1978 */
static inline long t3x_days(int y, int m, int d)
{
    long n = 0;
    int i;
    for (i = 1978; i < y; i++) n += 365 + t3x_leap(i);
    for (i = 1; i < m; i++) n += t3x_mdays(y, i);
    return n + d - 1;
}

/* weekday, 0 Sunday .. 6 Saturday (ClockData.wday) */
static inline int t3x_wday(int y, int m, int d) { return (int)(t3x_days(y, m, d) % 7); }

/* the year typed (0x1a9c): clamped; the original beeps when it had to clamp (0x1bae) */
static inline long t3x_clamp_year(long y) { return y < T3X_YEAR_MIN ? T3X_YEAR_MIN : y > T3X_YEAR_MAX ? T3X_YEAR_MAX : y; }

/* the first column of the calendar: loc_CalendarType when 0..6, else Sunday; Sunday without a locale (0x1422) */
static inline int t3x_week_start(int calendar_type) { return calendar_type >= 0 && calendar_type <= 6 ? calendar_type : 0; }

/* the column of the 1st of the month (0x2a50): its weekday counted from the week's first day */
static inline int t3x_first_col(int y, int m, int week_start) { return (t3x_wday(y, m, 1) - week_start + 7) % 7; }

/* the day of a calendar cell (0x27b8: row * 7 + col - first + 1), 0 for an empty cell; 42 cells, 7 x 6 */
static inline int t3x_cell_day(int cell, int y, int m, int week_start)
{
    int d = cell - t3x_first_col(y, m, week_start) + 1;
    return d >= 1 && d <= t3x_mdays(y, m) ? d : 0;
}

/* the shown day after a month or year change (0x192a): the day last chosen (on the calendar, or the clock's
 * at the start), but at most the month's last day */
static inline int t3x_fix_day(int chosen, int y, int m)
{
    int n = t3x_mdays(y, m);
    return chosen > n ? n : chosen;
}

/* the result line without a locale, or when FormatDate gave nothing or more than 36 characters (0x17d4) */
static inline void t3x_result_fallback(char *buf, int len, int hour, int min)
{
    snprintf(buf, len, "%02ld:%02ld", (long)hour, (long)min);
}
static inline int t3x_result_bad(const char *s) { return !s[0] || (int)strlen(s) > T3X_RESULT_MAX; }

/* the CLI's arguments: SAVE alone sets the clocks (1); a FROM file or USE are words the editor's template does
 * not have: ReadArgs fails, RC 20 (0). UniPrefs passes SAVE as save = 1, USE or no keyword as 0 */
static inline int t3x_cli_ok(const char *from, int save) { return !from && save; }
#define T3X_CLI_FAULT "wrong number of arguments"   /* ERROR_TOO_MANY_ARGS (118), PrintFault's text */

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

/* built-in names (0x1318, 0x1350), replaced by the locale's ABDAY_1.. and MON_1.. (0x13b2) */
static const char *month_lab[] = { "January", "February", "March", "April", "May", "June", "July",
                                   "August", "September", "October", "November", "December", NULL };
static const char *wday_lab[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static int week_start;                   /* 0 Sunday ... 6 Saturday */

static void names_from_locale(void)
{
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    int i;
    week_start = 0;
    if (!loc) return;
    for (i = 0; i < 7; i++) wday_lab[i] = (const char *)GetLocaleStr(loc, ABDAY_1 + i);
    for (i = 0; i < 12; i++) month_lab[i] = (const char *)GetLocaleStr(loc, MON_1 + i);
    week_start = t3x_week_start(loc->loc_CalendarType);
    CloseLocale(loc);                    /* the strings stay: locale.library keeps them */
}

#define NCELL 42
static Object *year_s, *month_c, *cell_g[NCELL], *cell_b[NCELL], *hour_s, *min_s, *result;
static struct ClockData now, start;      /* shown, and as it was at the start */
static int chosen_day;                   /* ed+1232: the day last chosen, kept across month/year changes */
static char cell_txt[NCELL][24];

static ULONG put_func(register struct Hook *h __asm("a0"), register APTR o __asm("a2"), register ULONG c __asm("a1"))
{
    char **p = (char **)h->h_Data;
    (void)o;
    if (*p - (char *)h->h_SubEntry < 79) *(*p)++ = (char)c;
    return 0;
}

/* the result line (0x1752): FormatDate with the locale's short date and time format, no seconds */
static void result_show(void)
{
    static char buf[80];
    struct DateStamp ds;
    struct Locale *loc = LocaleBase ? OpenLocale(NULL) : NULL;
    ds.ds_Days = Date2Amiga(&now) / 86400;   /* from the shown date (bug 2: the original's set time) */
    ds.ds_Minute = now.hour * 60 + now.min;
    ds.ds_Tick = 0;
    buf[0] = 0;
    if (loc) {
        char *p = buf;
        struct Hook h = { { NULL, NULL }, (APTR)put_func, NULL, NULL };
        h.h_Data = &p;
        h.h_SubEntry = (APTR)buf;
        FormatDate(loc, loc->loc_ShortDateTimeFormat, &ds, &h);
        *p = 0;
        CloseLocale(loc);
    }
    if (t3x_result_bad(buf)) t3x_result_fallback(buf, sizeof(buf), now.hour, now.min);
    set(result, MUIA_Text_Contents, (ULONG)buf);
}

/* the calendar of the shown month, the day selected (recessed, FILLPEN in the original) */
static void calendar_show(void)
{
    int i;
    now.mday = (UWORD)t3x_fix_day(chosen_day, now.year, now.month);
    for (i = 0; i < NCELL; i++) {
        int d = t3x_cell_day(i, now.year, now.month, week_start);
        set(cell_g[i], MUIA_Group_ActivePage, d ? 0 : 1);
        if (!d) continue;
        snprintf(cell_txt[i], sizeof(cell_txt[i]), d == now.mday ? "\33c\33" "6%d" : "\33c%d", d);
        set(cell_b[i], MUIA_Text_Contents, (ULONG)cell_txt[i]);
        set(cell_b[i], MUIA_Background, d == now.mday ? MUII_FILL : MUII_ButtonBack);
    }
}

static void all_show(void)
{
    char y[8];
    snprintf(y, sizeof(y), "%d", now.year);
    nnset(year_s, MUIA_String_Contents, (ULONG)y);
    nnset(month_c, MUIA_Cycle_Active, now.month - 1);
    nnset(hour_s, MUIA_Numeric_Value, now.hour);
    nnset(min_s, MUIA_Numeric_Value, now.min);
    calendar_show();
    result_show();
}

/* the year (id 14, its GADGETUP): clamped to 1991..2099, a beep when clamped (0x1b96) */
HOOK(year_func)
{
    char *t = NULL, b[8];
    long y, c;
    (void)h; (void)o; (void)args;
    get(year_s, MUIA_String_Contents, &t);
    y = t ? atol(t) : 0;
    c = t3x_clamp_year(y);
    if (c != y) DisplayBeep(NULL);
    snprintf(b, sizeof(b), "%ld", c);
    nnset(year_s, MUIA_String_Contents, (ULONG)b);
    now.year = (UWORD)c;
    now.sec = 0;
    calendar_show();
    result_show();
    return 0;
}
HOOKDEF(year_hook, year_func);

/* the month (id 15, 0x1b44) */
HOOK(month_func)
{
    (void)h; (void)o;
    now.month = (UWORD)args[0] + 1;
    now.sec = 0;
    calendar_show();
    result_show();
    return 0;
}
HOOKDEF(month_hook, month_func);

/* a day (id 11, 0x1b24): shown and remembered */
HOOK(day_func)
{
    int d = t3x_cell_day((int)args[0], now.year, now.month, week_start);
    (void)h; (void)o;
    if (!d) return 0;
    chosen_day = d;
    now.sec = 0;
    calendar_show();
    result_show();
    return 0;
}
HOOKDEF(day_hook, day_func);

/* the sliders (id 13 hours, id 12 minutes): followed while dragged (MOUSEMOVE, 0x1bc4/0x1bdc) */
HOOK(hm_func)                            /* 0: hours, 1: minutes */
{
    (void)h; (void)o;
    if (args[0] == 0) now.hour = (UWORD)args[1];
    else now.min = (UWORD)args[1];
    now.sec = 0;
    result_show();
    return 0;
}
HOOKDEF(hm_hook, hm_func);

/* the date or time changed and not set yet */
static int pending(Page *p) { (void)p; return memcmp(&now, &start, sizeof(now)) != 0; }

static Object *page(Page *p)
{
    Object *cal = ColGroup(7), MUIA_Group_Spacing, 2, End;
    int i;
    p->wintitle = TR(13000, "Time Preferences");
    /* no battery-backed clock: the Save gadget is disabled (0x144e) */
    p->nosave = OpenResource((STRPTR)"battclock.resource") == NULL;
    p->pending = pending;
    if (!LocaleBase) LocaleBase = (struct LocaleBase *)OpenLibrary((STRPTR)"locale.library", 38);
    names_from_locale();
    /* INTEGER_KIND, 4 digits, no label (h1+0x248) */
    year_s = StringObject, StringFrame, MUIA_String_Accept, "0123456789", MUIA_String_MaxLen, 5,
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_FixWidthTxt, "00000", MUIA_CycleChain, 1, End;
    month_c = CycleObject, MUIA_Cycle_Entries, month_lab, MUIA_CycleChain, 1, End;
    for (i = 0; i < 7; i++)
        DoMethod(cal, OM_ADDMEMBER, (ULONG)(TextObject, MUIA_Background, MUII_GroupBack,
                                              MUIA_Text_PreParse, "\33c", MUIA_Text_Contents, wday_lab[(i + week_start) % 7], End));
    for (i = 0; i < NCELL; i++) {
        cell_b[i] = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack, MUIA_InputMode,
            MUIV_InputMode_RelVerify, MUIA_Text_Contents, "", End;
        cell_g[i] = VGroup, MUIA_Group_PageMode, TRUE, Child, cell_b[i], Child, RectangleObject, End, End;
        DoMethod(cell_b[i], MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&day_hook, i);
        DoMethod(cal, OM_ADDMEMBER, (ULONG)cell_g[i]);
    }
    hour_s = slider(0, T3X_HOUR_MAX, 1);   /* GadTools sliders without a level display */
    min_s = slider(0, T3X_MIN_MAX, 1);
    result = TextObject, TextFrame, MUIA_Background, MUII_TextBack, MUIA_Text_PreParse, "\33c",
        MUIA_Text_Contents, "", End;
    DoMethod(year_s, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, MUIV_Notify_Self, 2, MUIM_CallHook, (ULONG)&year_hook);
    DoMethod(month_c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, MUIV_Notify_Self, 3, MUIM_CallHook,
             (ULONG)&month_hook, MUIV_TriggerValue);
    DoMethod(hour_s, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
             (ULONG)&hm_hook, 0, MUIV_TriggerValue);
    DoMethod(min_s, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook,
             (ULONG)&hm_hook, 1, MUIV_TriggerValue);
    /* the original window, 324 x 187 inside: year (x 50, w 53) and month (x 138, w 178) at the top, the
     * calendar 311 x 100, Hours and Minutes sliders (x 122, w 194, labels on the left), the result in a
     * recessed box 308 x 14, then Save / Use / Cancel */
    return VGroup,
        Child, HGroup,
            Child, HSpace(0),
            Child, HGroup, MUIA_HorizWeight, 30, Child, year_s, End,
            Child, HSpace(0),
            Child, HGroup, MUIA_HorizWeight, 60, Child, month_c, End,
            End,
        Child, cal,
        Child, ColGroup(2),
            Child, Label1(TR(13001, "Hours")), Child, hour_s,
            Child, Label1(TR(13002, "Minutes")), Child, min_s,
            End,
        Child, result,
        Child, VSpace(0),
        End;
}

/* the clock when the page opens, to the minute (InitEdData 0x10b4: CurrentTime, Amiga2Date, seconds 0) */
static void after(Page *p)
{
    struct DateStamp ds;
    (void)p;
    DateStamp(&ds);
    Amiga2Date((ULONG)ds.ds_Days * 86400 + (ULONG)ds.ds_Minute * 60, &now);
    start = now;
    chosen_day = now.mday;
    all_show();
}

/* Use (0x998): the system clock (timer.device TR_SETSYSTIME, 0x120e); Save (0x96a): the battery-backed
 * clock (WriteBattClock, 0x1268) and the system clock. Unchanged: see bug 1 */
static const char *write_time(Page *p, int archive)
{
    struct MsgPort *mp;
    struct timerequest *tr;
    ULONG secs;
    (void)p;
    if (!memcmp(&now, &start, sizeof(now))) {
        struct DateStamp ds;
        if (archive && (BattClockBase = OpenResource((STRPTR)"battclock.resource")) != NULL) {
            DateStamp(&ds);
            WriteBattClock((ULONG)ds.ds_Days * 86400 + (ULONG)ds.ds_Minute * 60 + ds.ds_Tick / TICKS_PER_SECOND);
        }
        return NULL;
    }
    secs = Date2Amiga(&now);
    if (archive && (BattClockBase = OpenResource((STRPTR)"battclock.resource")) != NULL)
        WriteBattClock(secs);            /* the original writes the battery clock first */
    if (!(mp = CreateMsgPort())) return "out of memory";
    if (!(tr = (struct timerequest *)CreateIORequest(mp, sizeof(*tr)))) { DeleteMsgPort(mp); return "out of memory"; }
    if (OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)tr, 0)) {
        DeleteIORequest((struct IORequest *)tr);
        DeleteMsgPort(mp);
        return "cannot open timer.device";   /* the original fails silently here */
    }
    tr->tr_node.io_Command = TR_SETSYSTIME;
    tr->tr_time.tv_secs = secs;
    tr->tr_time.tv_micro = 0;
    DoIO((struct IORequest *)tr);
    CloseDevice((struct IORequest *)tr);
    DeleteIORequest((struct IORequest *)tr);
    DeleteMsgPort(mp);
    start = now;
    return NULL;
}

static void ex(void)
{
    if (LocaleBase) CloseLibrary((struct Library *)LocaleBase);
    LocaleBase = NULL;
}

/* CLI SAVE (command 2 without a window, 39.1 h0+0x96a): the battery clock first (SavePrefs "A", h0+0x1268), then
 * the system clock (SavePrefs "E", h0+0x120e), both to the time of the start, to the second */
static int t3x_cli_set(char *msg, int msglen)
{
    struct DateStamp ds;
    struct MsgPort *mp;
    struct timerequest *tr;
    ULONG secs;
    DateStamp(&ds);
    secs = (ULONG)ds.ds_Days * 86400 + (ULONG)ds.ds_Minute * 60 + ds.ds_Tick / TICKS_PER_SECOND;
    if ((BattClockBase = OpenResource((STRPTR)"battclock.resource")) != NULL) WriteBattClock(secs);   /* bug 4 */
    if (!(mp = CreateMsgPort())) { snprintf(msg, msglen, "out of memory"); return 20; }
    if (!(tr = (struct timerequest *)CreateIORequest(mp, sizeof(*tr)))) {
        DeleteMsgPort(mp);
        snprintf(msg, msglen, "out of memory");
        return 20;
    }
    if (OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)tr, 0)) {
        DeleteIORequest((struct IORequest *)tr);
        DeleteMsgPort(mp);
        snprintf(msg, msglen, "cannot open timer.device");   /* bug 5: the original is silent */
        return 20;
    }
    tr->tr_node.io_Command = TR_SETSYSTIME;
    tr->tr_time.tv_secs = secs;
    tr->tr_time.tv_micro = 0;
    DoIO((struct IORequest *)tr);
    CloseDevice((struct IORequest *)tr);
    DeleteIORequest((struct IORequest *)tr);
    DeleteMsgPort(mp);
    return 0;
}

#endif

/* the descriptor's cli (MF_EXT): UniPrefs <Module> [FROM=file] USE|SAVE without a window, as the editor's CLI.
 * The host tests (AP_NO_GUI) check the arguments; the clocks are set on the Amiga only */
static inline int time_cli(const char *from, int save, char *msg, int msglen)
{
    if (!t3x_cli_ok(from, save)) {
#ifndef AP_NO_GUI
        if (!Fault(ERROR_TOO_MANY_ARGS, NULL, (STRPTR)msg, msglen))
#endif
            snprintf(msg, msglen, "%s", T3X_CLI_FAULT);
        return 20;
    }
#ifndef AP_NO_GUI
    return t3x_cli_set(msg, msglen);
#else
    (void)msg; (void)msglen;
    return 0;
#endif
}
