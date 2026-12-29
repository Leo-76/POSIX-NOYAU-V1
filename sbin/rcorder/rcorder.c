/* rcorder fichier... : les scripts de demarrage dans l'ordre de leurs dependances, lues dans les
   commentaires « # PROVIDE: », « # REQUIRE: » et « # BEFORE: ». Un cycle est signale (code 1). */
#include <libc.h>

#define MAX 64
static struct script { const char *nom; char pro[128], req[128], avant[128]; int etat; } s[MAX];
static int n, faute;

/* le mot est-il dans la liste (mots separes par des blancs) ? */
static int contient(const char *liste, const char *mot, size_t lg)
{
    for (const char *p = liste; *p; ) {
        size_t k = strcspn(p, " ");
        if (k == lg && !strncmp(p, mot, lg)) return 1;
        p += k + strspn(p + k, " ");
    }
    return 0;
}

static int partage(const char *a, const char *b)
{
    for (const char *p = a; *p; ) {
        size_t k = strcspn(p, " ");
        if (k && contient(b, p, k)) return 1;
        p += k + strspn(p + k, " ");
    }
    return 0;
}

static void place(int i)
{
    if (s[i].etat == 2) return;
    if (s[i].etat == 1) { dprintf(2, "rcorder: cycle passant par %s\n", s[i].nom); faute = 1; return; }
    s[i].etat = 1;
    for (int j = 0; j < n; j++)
        if (j != i && (partage(s[i].req, s[j].pro) || partage(s[j].avant, s[i].pro))) place(j);
    s[i].etat = 2;
    puts(s[i].nom);
}

int main(int ac, char **av)
{
    if (ac < 2) { dprintf(2, "usage: rcorder script...\n"); return 2; }
    for (int i = 1; i < ac && n < MAX; i++) {
        FILE *f = fopen(av[i], "r");
        if (!f) { perror(av[i]); faute = 1; continue; }
        s[n].nom = av[i];
        char l[256];
        while (fgets(l, sizeof l, f)) {
            static const char *const cle[] = { "# PROVIDE:", "# REQUIRE:", "# BEFORE:" };
            char *champs[] = { s[n].pro, s[n].req, s[n].avant };
            l[strcspn(l, "\n")] = 0;
            for (int k = 0; k < 3; k++)
                if (!strncmp(l, cle[k], strlen(cle[k]))) {
                    strlcat(champs[k], l + strlen(cle[k]), 128);
                    strlcat(champs[k], " ", 128);
                }
        }
        fclose(f);
        n++;
    }
    for (int i = 0; i < n; i++) place(i);
    return fflush(stdout) ? 1 : faute;
}
