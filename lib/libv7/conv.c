/* ecvt, fcvt, gcvt, les entiers de trois octets */
#include <v7.h>

static char tampon[400];

/* retire le point et les zeros de tete d'une ecriture decimale */
static char *chiffres(const char *s, int exposant, int *point)
{
    int n = 0;
    for (; *s && *s != 'e'; s++) if (isdigit((unsigned char)*s)) tampon[n++] = *s;
    tampon[n] = 0;
    *point = exposant;
    return tampon;
}
char *ecvt(double v, int n, int *point, int *negatif)
{
    char s[64];
    if (n < 1) n = 1;
    if (n > 17) n = 17;
    *negatif = v < 0;
    if (v < 0) v = -v;
    snprintf(s, sizeof s, "%.*e", n - 1, v);
    const char *e = strchr(s, 'e');
    return chiffres(s, v == 0 ? 0 : (e ? atoi(e + 1) + 1 : 0), point);
}
char *fcvt(double v, int n, int *point, int *negatif)
{
    char s[360];
    if (n < 0) n = 0;
    if (n > 17) n = 17;
    *negatif = v < 0;
    if (v < 0) v = -v;
    snprintf(s, sizeof s, "%.*f", n, v);
    const char *p = strchr(s, '.');
    int entier = p ? p - s : (int)strlen(s);
    char *r = chiffres(s, 0, point);
    while (*r == '0' && r[1]) r++, entier--;
    *point = entier;
    return r;
}
char *gcvt(double v, int n, char *s)
{
    sprintf(s, "%.*g", n > 17 ? 17 : n, v);
    return s;
}
void l3tol(long *l, const char *c, int n)
{
    const unsigned char *u = (const unsigned char *)c;
    for (int i = 0; i < n; i++, u += 3) l[i] = u[0] | u[1] << 8 | (long)u[2] << 16;
}
void ltol3(char *c, const long *l, int n)
{
    for (int i = 0; i < n; i++, c += 3) c[0] = l[i], c[1] = l[i] >> 8, c[2] = l[i] >> 16;
}
