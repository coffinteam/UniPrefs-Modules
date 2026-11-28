/* clean.h - deletes a browser's cache, cookies, history and passwords.
 *
 * browsers.db gives, per browser, '|' separated entries for the keys Cache,
 * Cookies, History and Passwords (what may be deleted) and Keep (never deleted). The
 * paths are found where possible in the browser's own preferences (key
 * Prefs: the reader to use); see clean.c and the comments in browsers.db. */
#ifndef DEFBROWSER_CLEAN_H
#define DEFBROWSER_CLEAN_H

#include <exec/types.h>
#include "browserdb.h"

struct CleanCount {
    ULONG files;        /* files deleted (or that would be)            */
    ULONG bytes;
    ULONG failed;       /* files or drawers that could not be deleted  */
};

/* Does the db give entries for this kind (CLEAN_CACHE...)? */
BOOL clean_known(const struct BrowserDef *d, int kind);

/* Is the browser running? (its ARexx port, or a process whose program or
 * command name has the file part of exe) */
BOOL clean_running(const struct BrowserDef *d, const char *exe);

/* mask = 1 << CLEAN_CACHE | ...; dry = only count. Entries of kinds not in
 * mask and Keep entries are never deleted, even inside a cleaned drawer.
 * c receives the totals (added to what it holds). */
void clean_run(const struct BrowserDef *d, const char *exe, ULONG mask, BOOL dry,
               struct CleanCount *c);

#endif
