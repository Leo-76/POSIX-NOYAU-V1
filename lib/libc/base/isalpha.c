const struct locale_chargee *__loc_cat[7];
char __radix = '.';
const struct loc_car *__loc_car(int categorie, unsigned code)
{
    const struct locale_chargee *l = __loc_cat[categorie];
    if (!l) return NULL;
    for (unsigned a = 0, b = l->e.ncar; a < b;) {
        unsigned m = (a + b) / 2;
        if (l->car[m].code == code) return &l->car[m];
        if (l->car[m].code < code) a = m + 1; else b = m;
    }
    return NULL;
}
int __loc_utf8(void) { return __loc_cat[LC_CTYPE] && __loc_cat[LC_CTYPE]->e.mbmax > 1; }
int __loc_est(unsigned code, unsigned classe)
{
    const struct loc_car *c = __loc_car(LC_CTYPE, code);
    return c && (c->classes & classe);
}
/* un octet isole n'est un caractere que jusqu'a 127 en UTF-8 */
#define LOC_OCTET(c, classe) ((unsigned)(c) < (__loc_utf8() ? 128U : 256U) && __loc_est((c), (classe)))
int isalpha(int c) { if (__loc_cat[LC_CTYPE]) return LOC_OCTET(c, LOC_ALPHA); return (c | 32) >= 'a' && (c | 32) <= 'z'; }
