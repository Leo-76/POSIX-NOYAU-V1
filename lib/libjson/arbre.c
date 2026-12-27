/* parcours et liberation de l'arbre */
#include <json.h>
#include <stdlib.h>
#include <string.h>

void json_libere(struct json *j)
{
    while (j) {
        struct json *s = j->suivant;
        json_libere(j->fils);
        free(j->texte);
        free(j->cle);
        free(j);
        j = s;
    }
}

const struct json *json_cherche(const struct json *j, const char *chemin)
{
    while (j && *chemin) {
        size_t n = strcspn(chemin, ".");
        const struct json *f = j->fils;
        if (j->genre == JSON_OBJET)
            while (f && !(strlen(f->cle) == n && !memcmp(f->cle, chemin, n))) f = f->suivant;
        else if (j->genre == JSON_TABLEAU) {
            long rang = 0;
            for (size_t i = 0; i < n; i++) {
                if (chemin[i] < '0' || chemin[i] > '9' || rang > 100000000) return NULL;
                rang = rang * 10 + chemin[i] - '0';
            }
            if (!n) return NULL;
            while (f && rang--) f = f->suivant;
        } else return NULL;
        j = f;
        chemin += n + (chemin[n] == '.');
    }
    return j;
}
