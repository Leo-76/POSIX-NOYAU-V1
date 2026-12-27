#define DOSSIER "/usr/share/locale"
static char domaine[NAME_MAX + 1] = "messages";
static struct liaison { struct liaison *suiv; char *dom, *dossier, *codes; } *liaisons;
static struct catalogue {
    struct catalogue *suiv; char *chemin, *d; size_t taille; unsigned n, orig, trad; char *pluriel; unsigned long npl;
} *catalogues;

static struct liaison *liaison_de(const char *dom, int cree)
{
    for (struct liaison *l = liaisons; l; l = l->suiv) if (!strcmp(l->dom, dom)) return l;
    if (!cree) return NULL;
    struct liaison *l = calloc(1, sizeof *l);
    if (!l || !(l->dom = strdup(dom))) return NULL;
    l->suiv = liaisons; liaisons = l;
    return l;
}
char *textdomain(const char *d)
{
    if (d) snprintf(domaine, sizeof domaine, "%s", *d ? d : "messages");
    return domaine;
}
