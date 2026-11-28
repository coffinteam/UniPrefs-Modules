/* prefsparse.c - see prefsparse.h */
#include <string.h>
#include "prefsparse.h"
#include "textfix.h"

static int copyout(const char *v, int vl, char *out, int outsz)
{
    if (vl >= outsz) return 0;
    memcpy(out, v, vl);
    out[vl] = 0;
    return 1;
}

int pp_text_value(const char *text, int len, const char *key, char sep,
                  char *out, int outsz)
{
    const char *p = text, *end = text + len;
    int kl = (int)strlen(key);

    while (p < end) {
        const char *ls = p, *le, *vs, *ve;
        while (p < end && *p != '\n') p++;
        le = p;
        if (p < end) p++;
        if (le > ls && le[-1] == '\r') le--;
        while (ls < le && (*ls == ' ' || *ls == '\t')) ls++;
        if (le - ls <= kl || tf_strnicmp(ls, key, kl) != 0) continue;
        vs = ls + kl;
        if (sep == ' ') {
            if (*vs != ' ' && *vs != '\t') continue;
        } else {
            while (vs < le && (*vs == ' ' || *vs == '\t')) vs++;
            if (vs >= le || *vs != sep) continue;
            vs++;
        }
        while (vs < le && (*vs == ' ' || *vs == '\t')) vs++;
        ve = le;
        while (ve > vs && (ve[-1] == ' ' || ve[-1] == '\t')) ve--;
        return copyout(vs, (int)(ve - vs), out, outsz);
    }
    return 0;
}

static unsigned long be32(const unsigned char *p)
{
    return (unsigned long)p[0] << 24 | (unsigned long)p[1] << 16 |
           (unsigned long)p[2] << 8 | p[3];
}

int pp_ibrowse_string(const unsigned char *data, int len, unsigned long id,
                      char *out, int outsz)
{
    int p = 12;
    if (len < 12 || memcmp(data, "FORM", 4) || memcmp(data + 8, "PREF", 4)) return 0;
    while (p + 8 <= len) {
        unsigned long cl = be32(data + p + 4);
        const unsigned char *body = data + p + 8;
        if (cl > (unsigned long)(len - p - 8)) return 0;
        if (memcmp(data + p, "MISC", 4) == 0) {
            unsigned long q = 0;
            while (q + 8 <= cl) {
                unsigned long iid = be32(body + q), il = be32(body + q + 4);
                if (il > cl - q - 8) return 0;
                if (iid == id) {
                    int n = 0;
                    while (n < (int)il && body[q + 8 + n]) n++;
                    return n > 0 && copyout((const char *)body + q + 8, n, out, outsz);
                }
                q += 8 + il;
            }
            return 0;
        }
        p += 8 + (int)cl + (int)(cl & 1);
    }
    return 0;
}
