/* ---------- bases : une entree par ligne, des mots separes par des blancs ---------- */
struct base { const char *chemin; FILE *f; int reste; char ligne[256], *mot[16]; int n; };
static struct base hotes = { .chemin = "/etc/hosts" }, reseaux = { .chemin = "/etc/networks" }, protocoles = { .chemin = "/etc/protocols" }, services = { .chemin = "/etc/services" };
static void ouvre(struct base *b, int reste) { if (b->f) rewind(b->f); else b->f = fopen(b->chemin, "r"); b->reste = reste; }
static void ferme(struct base *b) { if (b->f) fclose(b->f); b->f = NULL; b->reste = 0; }
static int suivant(struct base *b)
{
    if (!b->f && !(b->f = fopen(b->chemin, "r"))) return 0;
    while (fgets(b->ligne, sizeof b->ligne, b->f)) {
        b->ligne[strcspn(b->ligne, "#\n")] = 0;
        b->n = 0;
        for (char *p = b->ligne; b->n < 15; ) {
            p += strspn(p, " \t");
            if (!*p) break;
            b->mot[b->n++] = p;
            p += strcspn(p, " \t");
            if (*p) *p++ = 0;
        }
        b->mot[b->n] = NULL;
        if (b->n >= 2) return 1;
    }
    return 0;
}
static void fin_recherche(struct base *b) { if (!b->reste) ferme(b); else if (b->f) rewind(b->f); }
static int porte(struct base *b, int alias, const char *nom, int principal)
{
    if (!strcmp(b->mot[principal], nom)) return 1;
    for (int i = alias; i < b->n; i++) if (!strcmp(b->mot[i], nom)) return 1;
    return 0;
}

void sethostent(int r) { ouvre(&hotes, r); }
