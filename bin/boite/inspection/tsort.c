/* ---------- tsort ---------- */
static int fait_tsort(int ac, char **av)
{
    int i = 1, compte = 0, boucles = 0;            /* -w : le statut est le nombre de boucles */
    if (i < ac && !strcmp(av[i], "-w")) compte = 1, i++;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (ac - i > 1) return usage("tsort [-w] [fichier]");
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    char **mot = NULL; int n = 0, cap = 0, *arc = NULL, na = 0, capa = 0, paire = -1, r = 0;
    char w[1024]; int c, k = 0;
    do {
        c = fgetc(f);
        if (c != EOF && !isspace(c)) { if (k < (int)sizeof w - 1) w[k++] = c; continue; }
        if (!k) continue;
        w[k] = 0; k = 0;
        int x = 0; while (x < n && strcmp(mot[x], w)) x++;
        if (x == n) {
            if (n == cap) mot = realloc(mot, (cap = cap * 2 + 32) * sizeof *mot);
            mot[n++] = strdup(w);
        }
        if (paire < 0) { paire = x; continue; }
        if (paire != x) {
            if (na == capa) arc = realloc(arc, (capa = capa * 2 + 32) * 2 * sizeof *arc);
            arc[na * 2] = paire; arc[na * 2 + 1] = x; na++;
        }
        paire = -1;
    } while (c != EOF);
    ferme(f);
    if (paire >= 0) { dprintf(2, "tsort: nombre impair de mots\n"); return 1; }
    int *entrants = calloc(n + 1, sizeof *entrants); char *fait = calloc(n + 1, 1);
    for (int a = 0; a < na; a++) entrants[arc[a * 2 + 1]]++;
    for (int sortis = 0; sortis < n; sortis++) {
        int x = 0; while (x < n && (fait[x] || entrants[x])) x++;
        if (x == n) {                       /* boucle : on la coupe et on le signale */
            x = 0; while (fait[x]) x++;
            dprintf(2, "tsort: boucle passant par %s\n", mot[x]); r = 1; boucles++;
        }
        fait[x] = 1; puts(mot[x]);
        for (int a = 0; a < na; a++) if (arc[a * 2] == x) entrants[arc[a * 2 + 1]]--;
    }
    if (compte && boucles) return boucles > 124 ? 124 : boucles;
    return r ? r : erreur;
}
