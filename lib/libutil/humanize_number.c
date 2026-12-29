#include <libutil.h>

int humanize_number(char *tampon, size_t place, int64_t nombre, const char *suffixe, int echelle, int drapeaux)
{
    static const char *const binaires[] = { "", "K", "M", "G", "T", "P", "E" };
    static const char *const decimaux[] = { "", "k", "M", "G", "T", "P", "E" };
    static const char *const cei[] = { "", "Ki", "Mi", "Gi", "Ti", "Pi", "Ei" };
    int mille = drapeaux & HN_DIVISOR_1000;
    int automatique = echelle == HN_AUTOSCALE || echelle == HN_GETSCALE;
    if (!suffixe || (mille && (drapeaux & HN_IEC_PREFIXES)) || (!automatique && (echelle < 0 || echelle > 6))) {
        errno = EINVAL;
        return -1;
    }
    const char *const *prefixes = drapeaux & HN_IEC_PREFIXES ? cei : mille ? decimaux : binaires;
    uint64_t base = mille ? 1000 : 1024, module = nombre < 0 ? -(uint64_t)nombre : (uint64_t)nombre, diviseur = 1;
    for (int e = 0; e <= 6; e++, diviseur *= base) {
        if (!automatique && e != echelle) continue;
        uint64_t entier = module / diviseur, reste = module % diviseur;
        uint64_t arrondi = entier + (reste && reste >= diviseur - reste);
        uint64_t dixiemes = e && entier < 10 ? entier * 10 + (reste * 10 + diviseur / 2) / diviseur : 100;
        char texte[64];
        const char *prefixe = !e && (drapeaux & HN_B) ? "B" : prefixes[e];
        const char *blanc = !(drapeaux & HN_NOSPACE) && (*prefixe || *suffixe) ? " " : "";
        const char *signe = nombre < 0 && module ? "-" : "";
        int n;
        if ((drapeaux & HN_DECIMAL) && dixiemes < 100)
            n = snprintf(texte, sizeof texte, "%s%lu.%lu%s%s", signe, dixiemes / 10, dixiemes % 10, blanc, prefixe);
        else
            n = snprintf(texte, sizeof texte, "%s%lu%s%s", signe, arrondi, blanc, prefixe);
        int total = n + (int)strlen(suffixe);
        if (automatique) {
            /* 1023,7 K s'ecrirait "1024 K" : on prefere alors l'echelle suivante */
            if (e < 6 && (arrondi >= base || (size_t)total >= place)) continue;
            if (echelle == HN_GETSCALE) return (size_t)total < place ? e : -1;
        }
        if ((size_t)total >= place) break;
        if (echelle == HN_GETSCALE) return e;
        strcpy(tampon, texte);
        strcpy(tampon + n, suffixe);
        return total;
    }
    errno = ERANGE;
    return -1;
}
