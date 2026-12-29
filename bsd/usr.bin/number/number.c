/* number [-l] [--] [nombre...] : ecrit des entiers en toutes lettres, en francais (orthographe
   traditionnelle, echelle longue). Sans argument, lit un nombre par ligne. -l : sur une seule ligne. */
#include "libc.h"

#define CHIFFRES 36

static const char *const petits[] = { "zero", "un", "deux", "trois", "quatre", "cinq", "six", "sept", "huit", "neuf", "dix",
    "onze", "douze", "treize", "quatorze", "quinze", "seize", "dix-sept", "dix-huit", "dix-neuf" };
static const char *const dizaines[] = { "", "", "vingt", "trente", "quarante", "cinquante", "soixante", "soixante", "quatre-vingt", "quatre-vingt" };
/* un groupe de trois chiffres par rang, en partant de la droite */
static const char *const grands[CHIFFRES / 3] = { "", "mille", "million", "milliard", "billion", "billiard", "trillion",
    "trilliard", "quadrillion", "quadrilliard", "quintillion", "quintilliard" };

static int uneligne, premier;

static void mot(const char *m)
{
    printf("%s%s", premier ? "" : " ", m);
    premier = 0;
}

/* 1 a 99 ; final : rien ne suit, « quatre-vingts » prend alors son s */
static void jusqua99(int n, int final)
{
    char t[40];
    if (n < 20) { mot(petits[n]); return; }
    int d = n / 10, u = n % 10;
    if (d == 7 || d == 9) u += 10;
    if (!u) snprintf(t, sizeof t, "%s%s", dizaines[d], d == 8 && final ? "s" : "");
    else if ((u == 1 || u == 11) && d < 8) snprintf(t, sizeof t, "%s et %s", dizaines[d], petits[u]);
    else snprintf(t, sizeof t, "%s-%s", dizaines[d], petits[u]);
    mot(t);
}

static void jusqua999(int n, int final)
{
    if (n >= 100) {
        if (n >= 200) mot(petits[n / 100]);
        n %= 100;
        mot("cent");
        if (!n) return;
    }
    jusqua99(n, final);
}

static int ecrit(const char *s)
{
    int moins = *s == '-';
    if (*s == '-' || *s == '+') s++;
    size_t l = strlen(s);
    for (size_t i = 0; i < l; i++) if (!isdigit((unsigned char)s[i])) return 1;
    if (!l) return 1;
    while (l > 1 && *s == '0') s++, l--;
    if (l > CHIFFRES) return 1;
    premier = 1;
    if (moins && *s != '0') mot("moins");
    if (*s == '0') mot("zero");
    int groupes = (l + 2) / 3, tete = l - 3 * (groupes - 1);
    for (int g = *s == '0' ? -1 : groupes - 1; g >= 0; g--) {
        int n = 0;
        for (int i = 0; i < (g == groupes - 1 ? tete : 3); i++) n = n * 10 + *s++ - '0';
        if (!n) continue;
        if (g == 1) {                                     /* mille : invariable, sans « un » */
            if (n > 1) jusqua999(n, 0);                  /* « deux cent mille » : sans s */
            mot("mille");
            continue;
        }
        /* cent et vingt s'accordent devant un nom (million, milliard...) */
        jusqua999(n, 1);
        if (n >= 200 && n % 100 == 0) printf("s");
        if (g) {
            mot(grands[g]);
            if (n > 1) printf("s");
        }
    }
    printf(uneligne ? "\n" : ".\n");
    return 0;
}

int main(int ac, char **av)
{
    int i = 1, statut = 0;
    if (i < ac && !strcmp(av[i], "-l")) uneligne = 1, i++;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i < ac) {
        for (; i < ac; i++)
            if (ecrit(av[i])) dprintf(2, "number: %s : pas un entier d'au plus %d chiffres\n", av[i], CHIFFRES), statut = 1;
        return statut;
    }
    char l[128];
    while (fgets(l, sizeof l, stdin)) {
        l[strcspn(l, "\n")] = 0;
        if (*l && ecrit(l)) dprintf(2, "number: %s : pas un entier d'au plus %d chiffres\n", l, CHIFFRES), statut = 1;
    }
    return statut;
}
