/* sysrc [-f fichier] nom[=valeur]... : lit ou pose une variable de /etc/rc.conf.
   sysrc -a : les variables posees ; sysrc -x nom... : les retire. Sans valeur propre, la lecture prend
   celle de /etc/defaults/rc.conf. Le fichier est remplace par renommage. */
#include <libc.h>

#define DEFAUTS "/etc/defaults/rc.conf"
static const char *fichier = "/etc/rc.conf";

static int bon_nom(const char *s, size_t n)
{
    if (!n || isdigit((unsigned char)*s)) return 0;
    for (size_t i = 0; i < n; i++) if (!isalnum((unsigned char)s[i]) && s[i] != '_') return 0;
    return 1;
}

/* la derniere affectation l'emporte, comme pour le shell ; les guillemets sont retires */
static int lit(const char *f, const char *nom, char *v, size_t taille)
{
    FILE *e = fopen(f, "r");
    if (!e) return 0;
    char l[512];
    size_t n = strlen(nom);
    int trouve = 0;
    while (fgets(l, sizeof l, e)) {
        if (strncmp(l, nom, n) || l[n] != '=') continue;
        char *d = l + n + 1;
        d[strcspn(d, "\n")] = 0;
        size_t lg = strlen(d);
        if (lg > 1 && (*d == '"' || *d == '\'') && d[lg - 1] == *d) { d[lg - 1] = 0; d++; }
        strlcpy(v, d, taille);
        trouve = 1;
    }
    fclose(e);
    return trouve;
}

/* recrit le fichier sans les lignes « nom= », puis ajoute la nouvelle */
static int ecrit(const char *nom, const char *valeur)
{
    char tmp[PATH_MAX], l[512];
    snprintf(tmp, sizeof tmp, "%s.neuf", fichier);
    FILE *s = fopen(tmp, "w");
    if (!s) { perror(tmp); return 1; }
    FILE *e = fopen(fichier, "r");
    size_t n = strlen(nom);
    while (e && fgets(l, sizeof l, e)) if (strncmp(l, nom, n) || l[n] != '=') fputs(l, s);
    if (e) fclose(e);
    if (valeur) fprintf(s, "%s=\"%s\"\n", nom, valeur);
    if (fclose(s) || chmod(tmp, 0644) || rename(tmp, fichier)) { perror(fichier); unlink(tmp); return 1; }
    return 0;
}

int main(int ac, char **av)
{
    int c, tout = 0, retire = 0, rendu = 0;
    while ((c = getopt(ac, av, "af:x")) != -1) {
        if (c == 'a') tout = 1;
        else if (c == 'x') retire = 1;
        else if (c == 'f') fichier = optarg;
        else goto usage;
    }
    if (tout) {
        FILE *e = fopen(fichier, "r");
        char l[512];
        while (e && fgets(l, sizeof l, e)) {
            char *egal = strchr(l, '=');
            if (egal && bon_nom(l, egal - l)) fputs(l, stdout);
        }
        return 0;
    }
    if (optind == ac) goto usage;
    for (int i = optind; i < ac; i++) {
        char *egal = strchr(av[i], '='), v[512];
        if (egal) *egal++ = 0;
        /* rc.conf est lu par le shell : pas de caractere qui sortirait des guillemets */
        if (!bon_nom(av[i], strlen(av[i])) || (egal && strpbrk(egal, "\"$`\\\n"))) {
            dprintf(2, "sysrc: nom ou valeur refuses : %s\n", av[i]);
            rendu = 1;
        } else if (egal) rendu |= ecrit(av[i], egal);
        else if (retire) rendu |= ecrit(av[i], NULL);
        else if (lit(fichier, av[i], v, sizeof v) || lit(DEFAUTS, av[i], v, sizeof v)) printf("%s: %s\n", av[i], v);
        else { dprintf(2, "sysrc: variable inconnue : %s\n", av[i]); rendu = 1; }
    }
    return rendu;
usage:
    dprintf(2, "usage: sysrc [-f fichier] [-a | -x nom... | nom[=valeur]...]\n");
    return 2;
}
