/* spell [+mots] [fichier ...] : les mots absents de /usr/share/dict/mots. Les accents sont ignores. */
#include "texte.h"

#define CASES 8192
struct mot { struct mot *suivant; char t[]; };
static struct mot *dico[CASES], *inconnus[CASES];
static long ninconnus;

static unsigned code(const char *s)
{
    unsigned h = 5381;
    while (*s) h = h * 33 + (unsigned char)*s++;
    return h % CASES;
}
static int present(struct mot **t, const char *s)
{
    for (struct mot *m = t[code(s)]; m; m = m->suivant) if (!strcmp(m->t, s)) return 1;
    return 0;
}
static void range(struct mot **t, const char *s)
{
    struct mot *m = plus(NULL, sizeof *m + strlen(s) + 1);
    strcpy(m->t, s);
    m->suivant = t[code(s)];
    t[code(s)] = m;
}
/* le caractere suivant, sans accent et en minuscule ; 0 si ce n'est pas une lettre */
static int lettre(const unsigned char **p)
{
    const unsigned char *s = *p;
    if (*s == 0xC3 && s[1]) {
        int c = s[1] | 0x20;
        *p = s + 2;
        if (c >= 0xA0 && c <= 0xA5) return 'a';
        if (c == 0xA7) return 'c';
        if (c >= 0xA8 && c <= 0xAB) return 'e';
        if (c >= 0xAC && c <= 0xAF) return 'i';
        if (c >= 0xB2 && c <= 0xB6) return 'o';
        if (c >= 0xB9 && c <= 0xBC) return 'u';
        return 0;
    }
    *p = s + 1;
    return isalpha(*s) ? tolower(*s) : 0;
}
static void charge(const char *nom, int obligatoire)
{
    FILE *f = fopen(nom, "r");
    if (!f) { perror(nom); if (obligatoire) exit(1); return; }
    char *l = NULL;
    size_t n = 0;
    while (getline(&l, &n, f) >= 0) {
        char t[64];
        int k = 0;
        for (const unsigned char *p = (unsigned char *)l; ; ) {
            int c = *p ? lettre(&p) : 0;
            if (c && k < 63) { t[k++] = c; continue; }
            if (k) { t[k] = 0; if (!present(dico, t)) range(dico, t); k = 0; }
            if (!*p) break;
        }
    }
    free(l);
    fclose(f);
}
/* formes derivees : (fin du mot, fin de la forme du dictionnaire) */
static const char *const regles[][2] = {
    { "s", "" }, { "x", "" }, { "e", "" }, { "es", "" }, { "aux", "al" }, { "le", "l" }, { "les", "l" }, { "ne", "n" }, { "nes", "n" },
    { "te", "t" }, { "tes", "t" }, { "ive", "if" }, { "ives", "if" }, { "euse", "eux" }, { "euses", "eux" }, { "ere", "er" }, { "eres", "er" },
    /* verbes en -er */
    { "e", "er" }, { "es", "er" }, { "ent", "er" }, { "ons", "er" }, { "ez", "er" }, { "ee", "er" }, { "ees", "er" }, { "ait", "er" },
    { "ais", "er" }, { "aient", "er" }, { "ions", "er" }, { "iez", "er" }, { "a", "er" }, { "ant", "er" }, { "era", "er" }, { "erai", "er" },
    { "eras", "er" }, { "erons", "er" }, { "erez", "er" }, { "eront", "er" }, { "erait", "er" }, { "eraient", "er" },
    /* verbes en -ir et -re */
    { "is", "ir" }, { "it", "ir" }, { "issent", "ir" }, { "issons", "ir" }, { "issez", "ir" }, { "i", "ir" }, { "ie", "ir" }, { "ira", "ir" },
    { "iront", "ir" }, { "s", "re" }, { "", "re" }, { "ons", "re" }, { "ez", "re" }, { "ent", "re" } };
static int connu(const char *m)
{
    if (present(dico, m)) return 1;
    size_t n = strlen(m);
    for (size_t r = 0; r < sizeof regles / sizeof *regles; r++) {
        size_t a = strlen(regles[r][0]);
        if (n < a + 2 || strcmp(m + n - a, regles[r][0])) continue;
        char t[80];
        snprintf(t, sizeof t, "%.*s%s", (int)(n - a), m, regles[r][1]);
        if (present(dico, t)) return 1;
    }
    return 0;
}
static void verifie(char *l)
{
    if (*l == '.') return;                                 /* requete de mise en page */
    char t[64], vu[64];
    int k = 0, v = 0, chiffre = 0;
    for (const unsigned char *p = (unsigned char *)l; ; ) {
        if (*p == '\\' && p[1] == 'f' && p[2]) { p += 3; continue; }
        const unsigned char *avant = p;
        int c = *p ? lettre(&p) : 0;
        if (c || isdigit(*avant)) {
            chiffre |= !c;
            if (c && k < 63) t[k++] = c;
            while (avant < p && v < 63) vu[v++] = *avant++;
            continue;
        }
        if (k > 1 && !chiffre) {
            t[k] = 0; vu[v] = 0;
            if (!connu(t) && !present(inconnus, vu)) range(inconnus, vu), ninconnus++;
        }
        k = v = chiffre = 0;
        if (!*p && p == avant) break;
    }
}
static int ordre(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }
int cmd_spell(int ac, char **av)
{
    int i = 1;
    charge("/usr/share/dict/mots", 1);
    for (; i < ac && av[i][0] == '+'; i++) charge(av[i] + 1, 1);
    int r = sur_entrees(ac, av, i, verifie);
    const char **t = plus(NULL, ninconnus * sizeof *t);
    long n = 0;
    for (int c = 0; c < CASES; c++) for (struct mot *m = inconnus[c]; m; m = m->suivant) t[n++] = m->t;
    qsort(t, n, sizeof *t, ordre);
    for (long k = 0; k < n; k++) puts(t[k]);
    return r;
}
