/* di323.h - the tree of DefaultIcons_OS323 (AmigaOS 3.2.3 DefaultIcons 47.21),
 * shared by the module and the host tests (tests/test_core.c) */
#ifndef DI323_H
#define DI323_H

typedef struct DiAct {
    unsigned short type;
    unsigned short off;                    /* 1: the offset */
    signed char len;                       /* 1, 2, 3: bytes, < 0 = any case */
    unsigned char *data;
    unsigned long size, mask, bits;        /* 4; 6 */
    char *pat;                             /* 5 */
} DiAct;

typedef struct DiNode {
    struct DiNode *next, *child, *parent;
    char *name;
    int nact;
    DiAct *act;
} DiNode;

typedef struct DiPos { DiNode *ref; int after; } DiPos;   /* after 0: first child of ref, 1: after ref */

DiNode *di323_node(const char *name);
void di323_free(DiNode *n);
DiNode *di323_dup(const DiNode *n, DiNode *parent);
DiNode *di323_default(void);
int di323_load(const unsigned char *f, unsigned long len, DiNode **out);
unsigned char *di323_build(const DiNode *root, unsigned long *len);
void di323_escape(char *dst, const unsigned char *s, int n, int max);
int di323_unescape(const char *s, unsigned char *dst);
void di323_patshow(const char *pat, char *dst, int max);
void di323_ruletext(const DiAct *a, char *buf, int max);
int di323_flat(DiNode *root, DiNode **arr, int *depth, int max);
void di323_unlink(DiNode *n, DiPos *pos);
void di323_link(DiNode *n, const DiPos *pos);
int di323_up(DiPos *pos);
int di323_down(DiPos *pos);
int di323_addrule(DiNode *t, int at, int type);
void di323_delrule(DiNode *t, int at);
extern const unsigned short di323_kinds[7];
#endif
