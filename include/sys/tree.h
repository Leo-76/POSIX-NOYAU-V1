/* <sys/tree.h> : arbres binaires de recherche intrusifs, ecrits pour ce systeme.
   SPLAY : arbre evase (la cle cherchee remonte a la racine, sans pointeur vers le parent).
   RB : arbre rouge et noir. La comparaison rend un nombre negatif, nul ou positif ;
   deux elements de meme cle ne peuvent pas etre tous deux dans l'arbre. */
/* les noms en "_" final sont internes : une fonction de comparaison ou un champ peut
   s'appeler c, e ou x sans etre masque */
#ifndef SYS_TREE_H
#define SYS_TREE_H

#define __ARBRE_INUTILISE __attribute__((unused))

/* ---------- arbre evase ---------- */

#define SPLAY_HEAD(nom, type) struct nom { struct type *sph_root; }
#define SPLAY_ENTRY(type) struct { struct type *spe_left, *spe_right; }
#define SPLAY_INITIALIZER(tete_) { 0 }
#define SPLAY_INIT(tete_) ((tete_)->sph_root = 0)
#define SPLAY_ROOT(tete_) ((tete_)->sph_root)
#define SPLAY_EMPTY(tete_) (SPLAY_ROOT(tete_) == 0)
#define SPLAY_LEFT(e_, champ) ((e_)->champ.spe_left)
#define SPLAY_RIGHT(e_, champ) ((e_)->champ.spe_right)

#define SPLAY_PROTOTYPE(nom, type, champ, cmp)                                  \
    void nom##_SPLAY(struct nom *, struct type *, int);                         \
    struct type *nom##_SPLAY_INSERT(struct nom *, struct type *);               \
    struct type *nom##_SPLAY_REMOVE(struct nom *, struct type *);               \
    struct type *nom##_SPLAY_FIND(struct nom *, struct type *);                 \
    struct type *nom##_SPLAY_NEXT(struct nom *, struct type *);                 \
    struct type *nom##_SPLAY_MINMAX(struct nom *, int)

/* nom_SPLAY amene a la racine la cle de e (sens 0), le plus petit (sens < 0) ou le plus
   grand (sens > 0). Descente unique : ce qui est plus petit s'accroche a gauche, ce qui
   est plus grand a droite, et les deux morceaux sont repris sous la nouvelle racine. */
#define SPLAY_GENERATE(nom, type, champ, cmp)                                   \
    void nom##_SPLAY(struct nom *tete_, struct type *e_, int sens_)             \
    {                                                                           \
        struct type *t_ = tete_->sph_root, *petits_ = 0, *grands_ = 0, *y_;     \
        struct type **bout_petits_ = &petits_, **bout_grands_ = &grands_;       \
        if (!t_) return;                                                        \
        for (;;) {                                                              \
            int c_ = sens_ ? sens_ : (cmp)(e_, t_);                             \
            if (c_ < 0) {                                                       \
                if (!(y_ = SPLAY_LEFT(t_, champ))) break;                       \
                if ((sens_ ? sens_ : (cmp)(e_, y_)) < 0) {                      \
                    SPLAY_LEFT(t_, champ) = SPLAY_RIGHT(y_, champ);             \
                    SPLAY_RIGHT(y_, champ) = t_;                                \
                    t_ = y_;                                                    \
                    if (!SPLAY_LEFT(t_, champ)) break;                          \
                }                                                               \
                *bout_grands_ = t_;                                             \
                bout_grands_ = &SPLAY_LEFT(t_, champ);                          \
                t_ = SPLAY_LEFT(t_, champ);                                     \
            } else if (c_ > 0) {                                                \
                if (!(y_ = SPLAY_RIGHT(t_, champ))) break;                      \
                if ((sens_ ? sens_ : (cmp)(e_, y_)) > 0) {                      \
                    SPLAY_RIGHT(t_, champ) = SPLAY_LEFT(y_, champ);             \
                    SPLAY_LEFT(y_, champ) = t_;                                 \
                    t_ = y_;                                                    \
                    if (!SPLAY_RIGHT(t_, champ)) break;                         \
                }                                                               \
                *bout_petits_ = t_;                                             \
                bout_petits_ = &SPLAY_RIGHT(t_, champ);                         \
                t_ = SPLAY_RIGHT(t_, champ);                                    \
            } else break;                                                       \
        }                                                                       \
        *bout_petits_ = SPLAY_LEFT(t_, champ);                                  \
        *bout_grands_ = SPLAY_RIGHT(t_, champ);                                 \
        SPLAY_LEFT(t_, champ) = petits_;                                        \
        SPLAY_RIGHT(t_, champ) = grands_;                                       \
        tete_->sph_root = t_;                                                   \
    }                                                                           \
    /* NULL si e est insere, sinon l'element de meme cle deja present */        \
    struct type *nom##_SPLAY_INSERT(struct nom *tete_, struct type *e_)         \
    {                                                                           \
        struct type *r_;                                                        \
        SPLAY_LEFT(e_, champ) = SPLAY_RIGHT(e_, champ) = 0;                     \
        nom##_SPLAY(tete_, e_, 0);                                              \
        if ((r_ = tete_->sph_root)) {                                           \
            int c_ = (cmp)(e_, r_);                                             \
            if (!c_) return r_;                                                 \
            if (c_ < 0) {                                                       \
                SPLAY_LEFT(e_, champ) = SPLAY_LEFT(r_, champ);                  \
                SPLAY_RIGHT(e_, champ) = r_;                                    \
                SPLAY_LEFT(r_, champ) = 0;                                      \
            } else {                                                            \
                SPLAY_RIGHT(e_, champ) = SPLAY_RIGHT(r_, champ);                \
                SPLAY_LEFT(e_, champ) = r_;                                     \
                SPLAY_RIGHT(r_, champ) = 0;                                     \
            }                                                                   \
        }                                                                       \
        tete_->sph_root = e_;                                                   \
        return 0;                                                               \
    }                                                                           \
    /* rend e, ou NULL s'il n'est pas dans l'arbre */                           \
    struct type *nom##_SPLAY_REMOVE(struct nom *tete_, struct type *e_)         \
    {                                                                           \
        nom##_SPLAY(tete_, e_, 0);                                              \
        if (!tete_->sph_root || tete_->sph_root != e_) return 0;                \
        if (!SPLAY_LEFT(e_, champ)) tete_->sph_root = SPLAY_RIGHT(e_, champ);   \
        else {                                                                  \
            tete_->sph_root = SPLAY_LEFT(e_, champ);                            \
            nom##_SPLAY(tete_, e_, 1);                                          \
            SPLAY_RIGHT(tete_->sph_root, champ) = SPLAY_RIGHT(e_, champ);       \
        }                                                                       \
        return e_;                                                              \
    }                                                                           \
    struct type *nom##_SPLAY_FIND(struct nom *tete_, struct type *cle_)         \
    {                                                                           \
        nom##_SPLAY(tete_, cle_, 0);                                            \
        return tete_->sph_root && !(cmp)(cle_, tete_->sph_root) ? tete_->sph_root : 0;\
    }                                                                           \
    struct type *nom##_SPLAY_MINMAX(struct nom *tete_, int sens_)               \
    {                                                                           \
        nom##_SPLAY(tete_, 0, sens_);                                           \
        return tete_->sph_root;                                                 \
    }                                                                           \
    /* e doit etre dans l'arbre */                                              \
    struct type *nom##_SPLAY_NEXT(struct nom *tete_, struct type *e_)           \
    {                                                                           \
        struct type *s_;                                                        \
        nom##_SPLAY(tete_, e_, 0);                                              \
        if (!(s_ = SPLAY_RIGHT(e_, champ))) return 0;                           \
        while (SPLAY_LEFT(s_, champ)) s_ = SPLAY_LEFT(s_, champ);               \
        nom##_SPLAY(tete_, s_, 0);                                              \
        return s_;                                                              \
    }

#define SPLAY_INSERT(nom, tete_, e_) nom##_SPLAY_INSERT(tete_, e_)
#define SPLAY_REMOVE(nom, tete_, e_) nom##_SPLAY_REMOVE(tete_, e_)
#define SPLAY_FIND(nom, tete_, e_) nom##_SPLAY_FIND(tete_, e_)
#define SPLAY_NEXT(nom, tete_, e_) nom##_SPLAY_NEXT(tete_, e_)
#define SPLAY_MIN(nom, tete_) nom##_SPLAY_MINMAX(tete_, -1)
#define SPLAY_MAX(nom, tete_) nom##_SPLAY_MINMAX(tete_, 1)
/* le corps de la boucle ne doit pas retirer l'element courant */
#define SPLAY_FOREACH(v_, nom, tete_)                                           \
    for ((v_) = SPLAY_MIN(nom, tete_); (v_); (v_) = SPLAY_NEXT(nom, tete_, v_))

/* ---------- arbre rouge et noir ---------- */

#define RB_BLACK 0
#define RB_RED 1
#define RB_HEAD(nom, type) struct nom { struct type *rbh_root; }
#define RB_ENTRY(type) struct { struct type *rbe_left, *rbe_right, *rbe_parent; int rbe_color; }
#define RB_INITIALIZER(tete_) { 0 }
#define RB_INIT(tete_) ((tete_)->rbh_root = 0)
#define RB_ROOT(tete_) ((tete_)->rbh_root)
#define RB_EMPTY(tete_) (RB_ROOT(tete_) == 0)
#define RB_LEFT(e_, champ) ((e_)->champ.rbe_left)
#define RB_RIGHT(e_, champ) ((e_)->champ.rbe_right)
#define RB_PARENT(e_, champ) ((e_)->champ.rbe_parent)
#define RB_COLOR(e_, champ) ((e_)->champ.rbe_color)
/* les feuilles absentes sont noires */
#define __RB_ROUGE(e_, champ) ((e_) && RB_COLOR(e_, champ) == RB_RED)

#define __RB_DECLARE(nom, type, attr)                                           \
    attr struct type *nom##_RB_INSERT(struct nom *, struct type *);             \
    attr struct type *nom##_RB_REMOVE(struct nom *, struct type *);             \
    attr struct type *nom##_RB_FIND(struct nom *, struct type *);               \
    attr struct type *nom##_RB_NFIND(struct nom *, struct type *);              \
    attr struct type *nom##_RB_NEXT(struct type *);                             \
    attr struct type *nom##_RB_PREV(struct type *);                             \
    attr struct type *nom##_RB_MINMAX(struct nom *, int)

#define RB_PROTOTYPE(nom, type, champ, cmp) __RB_DECLARE(nom, type, )
#define RB_PROTOTYPE_STATIC(nom, type, champ, cmp) __RB_DECLARE(nom, type, __ARBRE_INUTILISE static)
#define RB_GENERATE(nom, type, champ, cmp) __RB_DEFINIS(nom, type, champ, cmp, )
#define RB_GENERATE_STATIC(nom, type, champ, cmp)                               \
    __RB_DEFINIS(nom, type, champ, cmp, __ARBRE_INUTILISE static)

/* "cote" vaut rbe_left ou rbe_right et "autre" l'autre : chaque cas symetrique
   n'est ecrit qu'une fois */
#define __RB_DEFINIS(nom, type, champ, cmp, attr)                               \
    /* met v a la place de u sous le parent de u */                             \
    static void nom##_rb_remplace(struct nom *tete_, struct type *u_, struct type *v_)\
    {                                                                           \
        struct type *p_ = RB_PARENT(u_, champ);                                 \
        if (!p_) tete_->rbh_root = v_;                                          \
        else if (RB_LEFT(p_, champ) == u_) RB_LEFT(p_, champ) = v_;             \
        else RB_RIGHT(p_, champ) = v_;                                          \
        if (v_) RB_PARENT(v_, champ) = p_;                                      \
    }                                                                           \
    /* x descend a gauche (vers_gauche) ou a droite ; son autre fils monte */   \
    static void nom##_rb_tourne(struct nom *tete_, struct type *x_, int vers_gauche_)\
    {                                                                           \
        struct type *y_ = vers_gauche_ ? RB_RIGHT(x_, champ) : RB_LEFT(x_, champ);\
        struct type *milieu_ = vers_gauche_ ? RB_LEFT(y_, champ) : RB_RIGHT(y_, champ);\
        if (vers_gauche_) RB_RIGHT(x_, champ) = milieu_;                        \
        else RB_LEFT(x_, champ) = milieu_;                                      \
        if (milieu_) RB_PARENT(milieu_, champ) = x_;                            \
        nom##_rb_remplace(tete_, x_, y_);                                       \
        if (vers_gauche_) RB_LEFT(y_, champ) = x_;                              \
        else RB_RIGHT(y_, champ) = x_;                                          \
        RB_PARENT(x_, champ) = y_;                                              \
    }                                                                           \
    attr struct type *nom##_RB_INSERT(struct nom *tete_, struct type *e_)       \
    {                                                                           \
        struct type *p_ = 0, *x_ = tete_->rbh_root;                             \
        int c_ = 0;                                                             \
        while (x_) {                                                            \
            p_ = x_;                                                            \
            if (!(c_ = (cmp)(e_, x_))) return x_;                               \
            x_ = c_ < 0 ? RB_LEFT(x_, champ) : RB_RIGHT(x_, champ);             \
        }                                                                       \
        RB_LEFT(e_, champ) = RB_RIGHT(e_, champ) = 0;                           \
        RB_PARENT(e_, champ) = p_;                                              \
        RB_COLOR(e_, champ) = RB_RED;                                           \
        if (!p_) tete_->rbh_root = e_;                                          \
        else if (c_ < 0) RB_LEFT(p_, champ) = e_;                               \
        else RB_RIGHT(p_, champ) = e_;                                          \
        /* deux rouges de suite : recolorer en montant, ou une a deux rotations */\
        x_ = e_;                                                                \
        while ((p_ = RB_PARENT(x_, champ)) && __RB_ROUGE(p_, champ)) {          \
            struct type *g_ = RB_PARENT(p_, champ);                             \
            int gauche_ = RB_LEFT(g_, champ) == p_;                             \
            struct type *oncle_ = gauche_ ? RB_RIGHT(g_, champ) : RB_LEFT(g_, champ);\
            if (__RB_ROUGE(oncle_, champ)) {                                    \
                RB_COLOR(p_, champ) = RB_COLOR(oncle_, champ) = RB_BLACK;       \
                RB_COLOR(g_, champ) = RB_RED;                                   \
                x_ = g_;                                                        \
                continue;                                                       \
            }                                                                   \
            if (x_ == (gauche_ ? RB_RIGHT(p_, champ) : RB_LEFT(p_, champ))) {   \
                nom##_rb_tourne(tete_, p_, gauche_);                            \
                p_ = x_;                                                        \
            }                                                                   \
            RB_COLOR(p_, champ) = RB_BLACK;                                     \
            RB_COLOR(g_, champ) = RB_RED;                                       \
            nom##_rb_tourne(tete_, g_, !gauche_);                               \
            break;                                                              \
        }                                                                       \
        RB_COLOR(tete_->rbh_root, champ) = RB_BLACK;                            \
        return 0;                                                               \
    }                                                                           \
    /* il manque un noir sous p du cote de x (x peut etre absent) */            \
    static void nom##_rb_repare(struct nom *tete_, struct type *p_, struct type *x_)\
    {                                                                           \
        while (p_ && !__RB_ROUGE(x_, champ)) {                                  \
            int gauche_ = RB_LEFT(p_, champ) == x_;                             \
            struct type *f_ = gauche_ ? RB_RIGHT(p_, champ) : RB_LEFT(p_, champ);\
            if (__RB_ROUGE(f_, champ)) {                                        \
                RB_COLOR(f_, champ) = RB_BLACK;                                 \
                RB_COLOR(p_, champ) = RB_RED;                                   \
                nom##_rb_tourne(tete_, p_, gauche_);                            \
                f_ = gauche_ ? RB_RIGHT(p_, champ) : RB_LEFT(p_, champ);        \
            }                                                                   \
            struct type *proche_ = gauche_ ? RB_LEFT(f_, champ) : RB_RIGHT(f_, champ);\
            struct type *loin_ = gauche_ ? RB_RIGHT(f_, champ) : RB_LEFT(f_, champ);\
            if (!__RB_ROUGE(proche_, champ) && !__RB_ROUGE(loin_, champ)) {     \
                RB_COLOR(f_, champ) = RB_RED;                                   \
                x_ = p_;                                                        \
                p_ = RB_PARENT(x_, champ);                                      \
                continue;                                                       \
            }                                                                   \
            if (!__RB_ROUGE(loin_, champ)) {                                    \
                RB_COLOR(proche_, champ) = RB_BLACK;                            \
                RB_COLOR(f_, champ) = RB_RED;                                   \
                nom##_rb_tourne(tete_, f_, !gauche_);                           \
                loin_ = f_;                                                     \
                f_ = proche_;                                                   \
            }                                                                   \
            RB_COLOR(f_, champ) = RB_COLOR(p_, champ);                          \
            RB_COLOR(p_, champ) = RB_COLOR(loin_, champ) = RB_BLACK;            \
            nom##_rb_tourne(tete_, p_, gauche_);                                \
            return;                                                             \
        }                                                                       \
        if (x_) RB_COLOR(x_, champ) = RB_BLACK;                                 \
    }                                                                           \
    /* e doit etre dans l'arbre ; il est rendu */                               \
    attr struct type *nom##_RB_REMOVE(struct nom *tete_, struct type *e_)       \
    {                                                                           \
        struct type *x_, *p_;                                                   \
        int couleur_ = RB_COLOR(e_, champ);                                     \
        if (!RB_LEFT(e_, champ) || !RB_RIGHT(e_, champ)) {                      \
            x_ = RB_LEFT(e_, champ) ? RB_LEFT(e_, champ) : RB_RIGHT(e_, champ); \
            p_ = RB_PARENT(e_, champ);                                          \
            nom##_rb_remplace(tete_, e_, x_);                                   \
        } else {                                                                \
            struct type *s_ = RB_RIGHT(e_, champ);       /* le suivant de e */  \
            while (RB_LEFT(s_, champ)) s_ = RB_LEFT(s_, champ);                 \
            couleur_ = RB_COLOR(s_, champ);                                     \
            x_ = RB_RIGHT(s_, champ);                                           \
            if (RB_PARENT(s_, champ) == e_) p_ = s_;                            \
            else {                                                              \
                p_ = RB_PARENT(s_, champ);                                      \
                nom##_rb_remplace(tete_, s_, x_);                               \
                RB_RIGHT(s_, champ) = RB_RIGHT(e_, champ);                      \
                RB_PARENT(RB_RIGHT(s_, champ), champ) = s_;                     \
            }                                                                   \
            nom##_rb_remplace(tete_, e_, s_);                                   \
            RB_LEFT(s_, champ) = RB_LEFT(e_, champ);                            \
            RB_PARENT(RB_LEFT(s_, champ), champ) = s_;                          \
            RB_COLOR(s_, champ) = RB_COLOR(e_, champ);                          \
        }                                                                       \
        if (couleur_ == RB_BLACK) nom##_rb_repare(tete_, p_, x_);               \
        return e_;                                                              \
    }                                                                           \
    attr struct type *nom##_RB_FIND(struct nom *tete_, struct type *cle_)       \
    {                                                                           \
        struct type *x_ = tete_->rbh_root;                                      \
        int c_;                                                                 \
        while (x_ && (c_ = (cmp)(cle_, x_))) x_ = c_ < 0 ? RB_LEFT(x_, champ) : RB_RIGHT(x_, champ);\
        return x_;                                                              \
    }                                                                           \
    /* le premier element qui n'est pas plus petit que la cle */                \
    attr struct type *nom##_RB_NFIND(struct nom *tete_, struct type *cle_)      \
    {                                                                           \
        struct type *x_ = tete_->rbh_root, *r_ = 0;                             \
        while (x_) {                                                            \
            int c_ = (cmp)(cle_, x_);                                           \
            if (!c_) return x_;                                                 \
            if (c_ < 0) r_ = x_, x_ = RB_LEFT(x_, champ);                       \
            else x_ = RB_RIGHT(x_, champ);                                      \
        }                                                                       \
        return r_;                                                              \
    }                                                                           \
    attr struct type *nom##_RB_NEXT(struct type *e_)                            \
    {                                                                           \
        struct type *x_ = RB_RIGHT(e_, champ);                                  \
        if (x_) {                                                               \
            while (RB_LEFT(x_, champ)) x_ = RB_LEFT(x_, champ);                 \
            return x_;                                                          \
        }                                                                       \
        while ((x_ = RB_PARENT(e_, champ)) && RB_RIGHT(x_, champ) == e_) e_ = x_;\
        return x_;                                                              \
    }                                                                           \
    attr struct type *nom##_RB_PREV(struct type *e_)                            \
    {                                                                           \
        struct type *x_ = RB_LEFT(e_, champ);                                   \
        if (x_) {                                                               \
            while (RB_RIGHT(x_, champ)) x_ = RB_RIGHT(x_, champ);               \
            return x_;                                                          \
        }                                                                       \
        while ((x_ = RB_PARENT(e_, champ)) && RB_LEFT(x_, champ) == e_) e_ = x_;\
        return x_;                                                              \
    }                                                                           \
    attr struct type *nom##_RB_MINMAX(struct nom *tete_, int sens_)             \
    {                                                                           \
        struct type *x_ = tete_->rbh_root, *r_ = 0;                             \
        for (; x_; x_ = sens_ < 0 ? RB_LEFT(x_, champ) : RB_RIGHT(x_, champ)) r_ = x_;\
        return r_;                                                              \
    }

#define RB_INSERT(nom, tete_, e_) nom##_RB_INSERT(tete_, e_)
#define RB_REMOVE(nom, tete_, e_) nom##_RB_REMOVE(tete_, e_)
#define RB_FIND(nom, tete_, e_) nom##_RB_FIND(tete_, e_)
#define RB_NFIND(nom, tete_, e_) nom##_RB_NFIND(tete_, e_)
#define RB_NEXT(nom, tete_, e_) nom##_RB_NEXT(e_)
#define RB_PREV(nom, tete_, e_) nom##_RB_PREV(e_)
#define RB_MIN(nom, tete_) nom##_RB_MINMAX(tete_, -1)
#define RB_MAX(nom, tete_) nom##_RB_MINMAX(tete_, 1)
#define RB_FOREACH(v_, nom, tete_)                                              \
    for ((v_) = RB_MIN(nom, tete_); (v_); (v_) = nom##_RB_NEXT(v_))
#define RB_FOREACH_REVERSE(v_, nom, tete_)                                      \
    for ((v_) = RB_MAX(nom, tete_); (v_); (v_) = nom##_RB_PREV(v_))
/* permet de retirer l'element courant */
#define RB_FOREACH_SAFE(v_, nom, tete_, suivant_)                               \
    for ((v_) = RB_MIN(nom, tete_); (v_) && ((suivant_) = nom##_RB_NEXT(v_), 1); (v_) = (suivant_))
#endif
