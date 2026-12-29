/* caesar [decalage] : decale les lettres de l'entree. Sans decalage, choisit celui qui donne la
   repartition de lettres la plus proche de celle du francais. */
#include "libc.h"
#include <math.h>

/* frequences approchees des lettres en francais, en dix-milliemes */
static const int freq[26] = { 764, 90, 326, 367, 1472, 107, 87, 74, 753, 61, 5, 546, 297, 710, 580, 252, 136, 669, 795, 724,
    631, 184, 7, 43, 31, 33 };

static int tourne(int c, int d)
{
    if (c >= 'a' && c <= 'z') return 'a' + (c - 'a' + d) % 26;
    if (c >= 'A' && c <= 'Z') return 'A' + (c - 'A' + d) % 26;
    return c;
}

int main(int ac, char **av)
{
    static char t[1 << 20];
    int d = -1;
    if (ac > 2) goto usage;
    if (ac == 2) {
        char *f;
        long v = strtol(av[1], &f, 10);
        if (*f || f == av[1]) goto usage;
        d = (int)((v % 26 + 26) % 26);
    }
    ssize_t n = 0, k;
    while ((k = read(0, t + n, sizeof t - n)) > 0) {
        n += k;
        if (d >= 0) {                               /* decalage connu : au fil de l'eau */
            for (ssize_t i = 0; i < n; i++) t[i] = tourne((unsigned char)t[i], d);
            if (write(1, t, n) != n) { perror("caesar"); return 1; }
            n = 0;
        } else if (n == sizeof t) { dprintf(2, "caesar: texte trop long pour deviner le decalage\n"); return 1; }
    }
    if (k < 0) { perror("caesar"); return 1; }
    if (d >= 0) return 0;
    double mieux = 0;
    for (int essai = 0; essai < 26; essai++) {
        double note = 0;
        for (ssize_t i = 0; i < n; i++) {
            int c = tourne((unsigned char)t[i], essai) | 32;
            if (c >= 'a' && c <= 'z') note += log(freq[c - 'a']);
        }
        if (d < 0 || note > mieux) mieux = note, d = essai;
    }
    for (ssize_t i = 0; i < n; i++) t[i] = tourne((unsigned char)t[i], d);
    return write(1, t, n) == n ? 0 : 1;
usage:
    dprintf(2, "usage: caesar [decalage]\n");
    return 1;
}
