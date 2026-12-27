/* authentification locale (lib/libauth) */
#ifndef AUTH_H
#define AUTH_H
#include <stddef.h>

#define AUTH_EMPREINTE 160      /* taille d'une empreinte "$p$tours$sel$cle" */
int lit_secret(const char *invite, char *, size_t);      /* sans echo ; 0 si lu */
int derive_mdp(const char *mdp, const unsigned char *sel, size_t, unsigned tours, char [AUTH_EMPREINTE]);
int nouvelle_empreinte(const char *mdp, char [AUTH_EMPREINTE]);  /* -1 sans source d'alea */
int verifie_mdp(const char *mdp, const char *empreinte);  /* 0 si juste ; "*" ne l'est jamais */
int shadow_lit(const char *nom, char [AUTH_EMPREINTE]);
int shadow_ecrit(const char *nom, const char *empreinte);
int devient(const char *nom, const char *commande);       /* change d'identite puis lance /bin/sh */
#endif
