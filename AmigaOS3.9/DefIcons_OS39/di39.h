/* di39.h - the list of DefIcons_OS39 (AmigaOS 3.9 DefIcons 45.13) and its file,
 * shared by the module and the host tests (tests/test_core.c) */
#ifndef DI39_H
#define DI39_H

#define DI39_NAME_MAX 128
#define DI39_DATA_MAX 512                  /* what a match or search string can decode to */
#define DI39_PAT_MAX  256

struct Di39Act {
    u8 type;
    signed char len;                       /* match, search: bytes, < 0 = any case (the file's byte) */
    u8 nodata;                             /* match, search, pattern without text: not written (0xd82) */
    unsigned short off;                    /* match */
    u8 data[DI39_DATA_MAX];
    u32 size, mask, bits;                  /* filesize; protection */
    char pat[DI39_PAT_MAX];
};

struct Di39Type {
    int level;
    u8 flags;
    char name[DI39_NAME_MAX];
    int nact;
    struct Di39Act *act;
};

struct Di39Type *di39_list(int *n);        /* the list as it is */
int di39_read(const u8 *f, long len);      /* the list replaced by the file's; 0: a fault, kept */
int di39_fault(char *buf, int len);        /* the fault's text (0) or its DOS error code */
u8 *di39_write(long *len);                 /* the file of the list (malloc) */
void di39_default(void);                   /* Reset To Defaults */
struct Di39Act *di39_newact(int t, int at, int type);   /* Add ... (0x46f8) */
void di39_escape(char *dst, int len, const u8 *s, int n);
int di39_unescape(u8 *dst, const char *s);
#endif
