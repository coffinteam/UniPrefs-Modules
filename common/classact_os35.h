/* classact_os35.h - Prefs/ClassAct 44.1 (17.8.99) of AmigaOS 3.5 (3028 bytes, MD5 0098b00a01399363712fc2ac6d97b16f;
 * not in AmigaOS 3.9). Offsets "0x..." are in 44.1's code hunk (hunk 0, 2364 bytes); the whole analysis:
 * docs/classact-os35-spec-2026-11-24.md.
 *
 * 44.1 is not an editor: no window, no gadget, no settings file. From Workbench it shows one requester (0x1ae:
 * EasyRequestArgs, title "ClassAct", text below, gadget "OK") and quits. From a Shell (0xb4) it runs
 * "Reaction [PUBSCREEN "..."]" from its own drawer, or, when a Reaction editor already runs (public port
 * "Reaction_Prefs", 0xe8), only sends it SIGBREAKF_CTRL_F. The page shows the requester's text; Save, Use and
 * Reset are ghosted (nothing to write), the original is in the Project menu. */

#ifndef CLASSACT_OS35_H
#define CLASSACT_OS35_H

#define CA35_TITLE "ClassAct"                                            /* es_Title (0x1be -> 0x1e6) */
#define CA35_TEXT  "Please use 'Reaction' to edit\nreaction preferences." /* es_TextFormat (0x1c4 -> 0x22a) */

#ifndef AP_NO_GUI
/* the requester's body (built-in English: 44.1 opens no catalog), as the page's only content */
static Object *ca35_page(Page *p)
{
    p->buttons = PB_NOWRITE;           /* no file: Save, Use and Reset ghosted */
    return VGroup,
        Child, VSpace(0),
        Child, TextObject, TextFrame, MUIA_Background, MUII_TextBack,
            MUIA_Text_PreParse, (ULONG)"\33c", MUIA_Text_Contents, (ULONG)CA35_TEXT, End,
        Child, VSpace(0),
        End;
}

/* never called with the buttons ghosted; nothing to write in any case */
static const char *ca35_write(Page *p, int archive)
{
    (void)p; (void)archive;
    return NULL;
}
#endif

#define CLASSACT35_COMMON \
    .kind = MK_ACTION, .editor = "SYS:Prefs/ClassAct", \
    .page = PAGE(ca35_page), .wintitle = CA35_TITLE, .write = WRITE(ca35_write)

#endif
