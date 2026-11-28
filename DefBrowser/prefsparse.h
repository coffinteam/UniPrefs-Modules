/* prefsparse.h - reads values out of browser preference files (pure C,
 * also tested on the host: tests/test_prefsparse.c). */
#ifndef DEFBROWSER_PREFSPARSE_H
#define DEFBROWSER_PREFSPARSE_H

/* Text prefs, one setting per line: "key<sep>value" (sep '=' or ':') or,
 * with sep ' ', "KEY value". Leading/trailing blanks around the value are
 * dropped. Returns 1 and the value in out, 0 if the key is not there. */
int pp_text_value(const char *text, int len, const char *key, char sep,
                  char *out, int outsz);

/* IBrowse.prefs (IFF FORM PREF): string item id of chunk MISC.
 * The items are ULONG id, ULONG length, data, with no padding.
 * Returns 1 and the string in out, 0 if absent. */
int pp_ibrowse_string(const unsigned char *data, int len, unsigned long id,
                      char *out, int outsz);

#define PP_IBROWSE_CACHEDIR 0x29UL

#endif
