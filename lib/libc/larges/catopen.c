#include <catalogue.h>
struct __catalogue { char *image; size_t taille; };
static struct __catalogue *__lit_catalogue(const char *chemin)
{
    int f = open(chemin, O_RDONLY | O_CLOEXEC);
    if (f < 0) return NULL;
    off_t t = lseek(f, 0, SEEK_END);
    struct __catalogue *c = t >= 8 ? malloc(sizeof *c) : NULL;
    if (c && (c->image = malloc((size_t)t + 1))) {
        unsigned *tete = (unsigned *)c->image;
        c->taille = t;
        if (lseek(f, 0, SEEK_SET) == 0 && read(f, c->image, t) == t && tete[0] == CAT_MARQUE
            && tete[1] <= (t - 8) / sizeof(struct cat_entree)) {
            c->image[t] = 0;
            close(f);
            return c;
        }
        free(c->image);
    }
    free(c);
    close(f);
    errno = EINVAL;
    return NULL;
}
nl_catd catopen(const char *nom, int drapeaux)
{
    struct __catalogue *c = NULL;
    if (strchr(nom, '/')) c = __lit_catalogue(nom);
    else {
        /* NLSPATH : chemins separes par ':' ; %N le nom, %L la locale, %l la langue */
        const char *modele = getenv("NLSPATH");
        const char *locale = drapeaux == NL_CAT_LOCALE ? setlocale(LC_MESSAGES, NULL) : getenv("LANG");
        if (!locale) locale = "C";
        errno = ENOENT;
        while (modele && !c) {
            char chemin[PATH_MAX];
            size_t k = 0;
            for (; *modele && *modele != ':'; modele++) {
                char seul[2] = { *modele, 0 };
                const char *ajout = seul;
                size_t l = 1;
                if (*modele == '%' && modele[1]) {
                    modele++;
                    seul[0] = *modele;
                    if (*modele == 'N') ajout = nom;
                    else if (*modele == 'L' || *modele == 'l') ajout = locale;
                    l = strlen(ajout);
                    if (*modele == 'l') l = strcspn(locale, "_.@");
                }
                if (k + l < sizeof chemin) { memcpy(chemin + k, ajout, l); k += l; }
            }
            chemin[k] = 0;
            if (k) c = __lit_catalogue(chemin);
            modele = *modele ? modele + 1 : NULL;
        }
    }
    return c ? (nl_catd)c : (nl_catd)-1;
}
