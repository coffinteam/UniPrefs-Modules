/* tzone.h - keep the TZONE variable in step with the Locale page's time zone (user 09.12.2026).
 *
 * TZONE is not written by any Locale editor: tools such as SetDST and sntp read it. Its form (as in
 * timezone.library's autodoc) is  std offset [dst [offset]][,rules] ; offset = [+|-]hh[:mm[:ss]] hours WEST
 * of UTC, e.g. "CET-1CEST". lp_GMTOffset is minutes west too, so "CET-1" goes with GMTOffset -60.
 *
 * On Save or Use, when the global TZONE exists and its standard offset is not the page's zone, a requester
 * asks whether to change it. Only the offsets change: the std one becomes the page's zone, an explicit dst
 * one moves by the same amount; the names and any rules are kept as they are (the module cannot know them).
 * No TZONE: nothing is created. Save writes ENV: and ENVARC:, Use ENV: only. Include after kit.h, in the GUI
 * part (it uses app and win). */

#ifndef UP_TZONE_H
#define UP_TZONE_H

/* one offset at s: [+|-]hh[:mm[:ss]] -> seconds west; the end in *e. 0 = no offset there */
static int tz_off(const char *s, const char **e, LONG *sec)
{
    int neg = 0, part = 0;
    LONG v[3] = { 0, 0, 0 };
    if (*s == '+' || *s == '-') neg = *s++ == '-';
    if (*s < '0' || *s > '9') return 0;
    for (;;) {
        int n = 0;
        if (*s < '0' || *s > '9') return 0;
        while (*s >= '0' && *s <= '9' && n < 3) v[part] = v[part] * 10 + (*s++ - '0'), n++;
        if (*s != ':' || part == 2) break;
        s++;
        part++;
    }
    if (v[0] > 24 || v[1] > 59 || v[2] > 59) return 0;
    *sec = v[0] * 3600 + v[1] * 60 + v[2];
    if (neg) *sec = -*sec;
    *e = s;
    return 1;
}

/* a zone name at s: 3 or more letters, or <...>; its end, NULL when there is none */
static const char *tz_name(const char *s)
{
    const char *p = s;
    if (*p == '<') {
        while (*p && *p != '>') p++;
        return *p == '>' && p - s >= 4 ? p + 1 : NULL;
    }
    while ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) p++;
    return p - s >= 3 ? p : NULL;
}

/* seconds west -> "[-]h[:mm[:ss]]" */
static void tz_put(char *d, size_t n, LONG sec)
{
    LONG a = sec < 0 ? -sec : sec;
    const char *sg = sec < 0 ? "-" : "";
    if (a % 60) snprintf(d, n, "%s%ld:%02ld:%02ld", sg, (long)(a / 3600), (long)(a / 60 % 60), (long)(a % 60));
    else if (a % 3600) snprintf(d, n, "%s%ld:%02ld", sg, (long)(a / 3600), (long)(a / 60 % 60));
    else snprintf(d, n, "%s%ld", sg, (long)(a / 3600));
}

/* the new TZONE text for a zone of `west` minutes west; 0 = nothing to change (same offset, or a TZONE this
 * code does not understand: then it is left alone) */
static int tz_rewrite(const char *old, LONG west, char *out, size_t n)
{
    const char *p, *q, *dst, *rest;
    LONG std, dsto = 0, delta;
    int hasdst = 0;
    char a[16], b[16];
    if (!(p = tz_name(old)) || !tz_off(p, &q, &std)) return 0;
    delta = west * 60 - std;
    if (!delta) return 0;
    dst = q;
    rest = q;
    if ((p = tz_name(q)) != NULL) {
        rest = p;
        if (tz_off(p, &rest, &dsto)) hasdst = 1;
    }
    if (*rest && *rest != ',' && *rest != '\n') return 0;
    tz_put(a, sizeof a, west * 60);
    if (hasdst) {
        tz_put(b, sizeof b, dsto + delta);
        snprintf(out, n, "%.*s%s%.*s%s%s", (int)(tz_name(old) - old), old, a, (int)(p - dst), dst, b, rest);
    } else
        snprintf(out, n, "%.*s%s%s", (int)(tz_name(old) - old), old, a, dst);
    return 1;
}

/* Save (saving 1) or Use (0) with the page's zone `west`: ask, then write TZONE. Always 1: a No keeps
 * TZONE and the prefs are written all the same */
static int tz_follow(LONG west, int saving)
{
    char old[128], nw[160];
    LONG n = GetVar((STRPTR)"TZONE", (STRPTR)old, sizeof old, GVF_GLOBAL_ONLY);
    if (n <= 0 || n >= (LONG)sizeof old - 1) return 1;
    while (n > 0 && (old[n - 1] == '\n' || old[n - 1] == ' ')) old[--n] = 0;
    if (!tz_rewrite(old, west, nw, sizeof nw)) return 1;
    if (MUI_Request(app, win, 0, (STRPTR)"Locale", (STRPTR)"_Change|_Keep",
                    (STRPTR)"The TZONE variable (read by SetDST, sntp...)\n"
                    "is \"%s\", another time zone than this one.\n\nChange it to \"%s\"?",
                    (ULONG)old, (ULONG)nw) == 1)
        SetVar((STRPTR)"TZONE", (STRPTR)nw, -1, GVF_GLOBAL_ONLY | (saving ? GVF_SAVE_VAR : 0));
    return 1;
}

#endif
