/* listes chainees dans les structures, sans allocation (usage BSD) :
   SLIST (simple), STAILQ (file), LIST (double), TAILQ (double avec la fin).
   Seules les macros ci-dessous existent. Les noms des champs sont a nous :
   un programme ne doit passer que par les macros. */
#ifndef SYS_QUEUE_H
#define SYS_QUEUE_H
#include <libc.h>

/* liste simple : insertion en tete ou apres un element */
#define SLIST_HEAD(nom, type) struct nom { struct type *premier; }
#define SLIST_HEAD_INITIALIZER(tete) { NULL }
#define SLIST_ENTRY(type) struct { struct type *suivant; }
#define SLIST_INIT(tete) ((tete)->premier = NULL)
#define SLIST_EMPTY(tete) ((tete)->premier == NULL)
#define SLIST_FIRST(tete) ((tete)->premier)
#define SLIST_NEXT(e, champ) ((e)->champ.suivant)
#define SLIST_FOREACH(v, tete, champ) \
    for ((v) = SLIST_FIRST(tete); (v); (v) = SLIST_NEXT(v, champ))
#define SLIST_FOREACH_SAFE(v, tete, champ, apres) \
    for ((v) = SLIST_FIRST(tete); (v) && ((apres) = SLIST_NEXT(v, champ), 1); (v) = (apres))
#define SLIST_INSERT_HEAD(tete, e, champ) do { \
    (e)->champ.suivant = (tete)->premier; (tete)->premier = (e); } while (0)
#define SLIST_INSERT_AFTER(ici, e, champ) do { \
    (e)->champ.suivant = (ici)->champ.suivant; (ici)->champ.suivant = (e); } while (0)
#define SLIST_REMOVE_HEAD(tete, champ) ((tete)->premier = (tete)->premier->champ.suivant)
#define SLIST_REMOVE(tete, e, type, champ) do { \
    struct type **lien_ = &(tete)->premier; \
    while (*lien_ != (e)) lien_ = &(*lien_)->champ.suivant; \
    *lien_ = (e)->champ.suivant; } while (0)

/* file : ajout a la fin, retrait en tete */
#define STAILQ_HEAD(nom, type) struct nom { struct type *premier, **fin; }
#define STAILQ_HEAD_INITIALIZER(tete) { NULL, &(tete).premier }
#define STAILQ_ENTRY(type) struct { struct type *suivant; }
#define STAILQ_INIT(tete) ((tete)->premier = NULL, (tete)->fin = &(tete)->premier)
#define STAILQ_EMPTY(tete) ((tete)->premier == NULL)
#define STAILQ_FIRST(tete) ((tete)->premier)
#define STAILQ_NEXT(e, champ) ((e)->champ.suivant)
#define STAILQ_FOREACH(v, tete, champ) \
    for ((v) = STAILQ_FIRST(tete); (v); (v) = STAILQ_NEXT(v, champ))
#define STAILQ_FOREACH_SAFE(v, tete, champ, apres) \
    for ((v) = STAILQ_FIRST(tete); (v) && ((apres) = STAILQ_NEXT(v, champ), 1); (v) = (apres))
#define STAILQ_INSERT_HEAD(tete, e, champ) do { \
    if (!((e)->champ.suivant = (tete)->premier)) (tete)->fin = &(e)->champ.suivant; \
    (tete)->premier = (e); } while (0)
#define STAILQ_INSERT_TAIL(tete, e, champ) do { \
    (e)->champ.suivant = NULL; *(tete)->fin = (e); (tete)->fin = &(e)->champ.suivant; } while (0)
#define STAILQ_REMOVE_HEAD(tete, champ) do { \
    if (!((tete)->premier = (tete)->premier->champ.suivant)) (tete)->fin = &(tete)->premier; } while (0)

/* liste double : lien designe le pointeur qui mene a l'element */
#define LIST_HEAD(nom, type) struct nom { struct type *premier; }
#define LIST_HEAD_INITIALIZER(tete) { NULL }
#define LIST_ENTRY(type) struct { struct type *suivant, **lien; }
#define LIST_INIT(tete) ((tete)->premier = NULL)
#define LIST_EMPTY(tete) ((tete)->premier == NULL)
#define LIST_FIRST(tete) ((tete)->premier)
#define LIST_NEXT(e, champ) ((e)->champ.suivant)
#define LIST_FOREACH(v, tete, champ) \
    for ((v) = LIST_FIRST(tete); (v); (v) = LIST_NEXT(v, champ))
#define LIST_FOREACH_SAFE(v, tete, champ, apres) \
    for ((v) = LIST_FIRST(tete); (v) && ((apres) = LIST_NEXT(v, champ), 1); (v) = (apres))
#define LIST_INSERT_HEAD(tete, e, champ) do { \
    if (((e)->champ.suivant = (tete)->premier)) (tete)->premier->champ.lien = &(e)->champ.suivant; \
    (tete)->premier = (e); (e)->champ.lien = &(tete)->premier; } while (0)
#define LIST_INSERT_AFTER(ici, e, champ) do { \
    if (((e)->champ.suivant = (ici)->champ.suivant)) (ici)->champ.suivant->champ.lien = &(e)->champ.suivant; \
    (ici)->champ.suivant = (e); (e)->champ.lien = &(ici)->champ.suivant; } while (0)
#define LIST_INSERT_BEFORE(ici, e, champ) do { \
    (e)->champ.lien = (ici)->champ.lien; (e)->champ.suivant = (ici); \
    *(ici)->champ.lien = (e); (ici)->champ.lien = &(e)->champ.suivant; } while (0)
#define LIST_REMOVE(e, champ) do { \
    if ((e)->champ.suivant) (e)->champ.suivant->champ.lien = (e)->champ.lien; \
    *(e)->champ.lien = (e)->champ.suivant; } while (0)

/* liste double avec la fin : parcours dans les deux sens ; lien comme pour LIST */
#define TAILQ_HEAD(nom, type) struct nom { struct type *premier, *dernier; }
#define TAILQ_HEAD_INITIALIZER(tete) { NULL, NULL }
#define TAILQ_ENTRY(type) struct { struct type *suivant, *precedent, **lien; }
#define TAILQ_INIT(tete) ((tete)->premier = NULL, (tete)->dernier = NULL)
#define TAILQ_EMPTY(tete) ((tete)->premier == NULL)
#define TAILQ_FIRST(tete) ((tete)->premier)
#define TAILQ_LAST(tete, nom) ((tete)->dernier)
#define TAILQ_NEXT(e, champ) ((e)->champ.suivant)
#define TAILQ_PREV(e, nom, champ) ((e)->champ.precedent)
#define TAILQ_FOREACH(v, tete, champ) \
    for ((v) = TAILQ_FIRST(tete); (v); (v) = TAILQ_NEXT(v, champ))
#define TAILQ_FOREACH_SAFE(v, tete, champ, apres) \
    for ((v) = TAILQ_FIRST(tete); (v) && ((apres) = TAILQ_NEXT(v, champ), 1); (v) = (apres))
#define TAILQ_FOREACH_REVERSE(v, tete, nom, champ) \
    for ((v) = (tete)->dernier; (v); (v) = (v)->champ.precedent)
#define TAILQ_INSERT_HEAD(tete, e, champ) do { \
    (e)->champ.precedent = NULL; (e)->champ.lien = &(tete)->premier; \
    if (((e)->champ.suivant = (tete)->premier)) { \
        (tete)->premier->champ.precedent = (e); (tete)->premier->champ.lien = &(e)->champ.suivant; } \
    else (tete)->dernier = (e); \
    (tete)->premier = (e); } while (0)
#define TAILQ_INSERT_TAIL(tete, e, champ) do { \
    (e)->champ.suivant = NULL; \
    if (((e)->champ.precedent = (tete)->dernier)) (e)->champ.lien = &(tete)->dernier->champ.suivant; \
    else (e)->champ.lien = &(tete)->premier; \
    *(e)->champ.lien = (e); (tete)->dernier = (e); } while (0)
#define TAILQ_INSERT_AFTER(tete, ici, e, champ) do { \
    (e)->champ.precedent = (ici); (e)->champ.lien = &(ici)->champ.suivant; \
    if (((e)->champ.suivant = (ici)->champ.suivant)) { \
        (e)->champ.suivant->champ.precedent = (e); (e)->champ.suivant->champ.lien = &(e)->champ.suivant; } \
    else (tete)->dernier = (e); \
    (ici)->champ.suivant = (e); } while (0)
#define TAILQ_INSERT_BEFORE(ici, e, champ) do { \
    (e)->champ.precedent = (ici)->champ.precedent; (e)->champ.lien = (ici)->champ.lien; \
    (e)->champ.suivant = (ici); *(ici)->champ.lien = (e); \
    (ici)->champ.precedent = (e); (ici)->champ.lien = &(e)->champ.suivant; } while (0)
#define TAILQ_REMOVE(tete, e, champ) do { \
    if ((e)->champ.suivant) { \
        (e)->champ.suivant->champ.precedent = (e)->champ.precedent; \
        (e)->champ.suivant->champ.lien = (e)->champ.lien; } \
    else (tete)->dernier = (e)->champ.precedent; \
    *(e)->champ.lien = (e)->champ.suivant; } while (0)
#endif
