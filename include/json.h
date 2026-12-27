/* lecture et ecriture de JSON (lib/libjson) */
#ifndef JSON_H
#define JSON_H
#include <stddef.h>
#include <stdio.h>

#define JSON_PROFONDEUR 64     /* imbrication la plus grande */

enum json_genre { JSON_NUL, JSON_BOOLEEN, JSON_NOMBRE, JSON_CHAINE, JSON_TABLEAU, JSON_OBJET };

struct json {
    enum json_genre genre;
    int vrai;                   /* JSON_BOOLEEN */
    char *texte;                /* JSON_CHAINE : decodee en UTF-8 ; JSON_NOMBRE : tel qu'ecrit */
    char *cle;                  /* nom, pour un membre d'objet */
    struct json *fils;          /* premier element d'un tableau ou d'un objet */
    struct json *suivant;
};

/* analyse tout le texte ; rend NULL si incorrect et pose *erreur sur la position fautive */
struct json *json_analyse(const char *texte, size_t *erreur);
void json_libere(struct json *);
/* suit un chemin comme "a.b.0.c" ; NULL s'il n'existe pas */
const struct json *json_cherche(const struct json *, const char *chemin);
/* ecrit en JSON ; retrait 0 : sur une ligne */
void json_ecrit(const struct json *, FILE *, int retrait);
#endif
