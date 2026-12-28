/* Commandes de l'epoque d'UNIX V7, reunies en un programme : le nom d'appel choisit. */
#include <libc.h>
#include <v7.h>
#include <mp.h>

#define COMMANDE(n) int cmd_##n(int ac, char **av)
COMMANDE(banner); COMMANDE(rev); COMMANDE(col); COMMANDE(cb); COMMANDE(look); COMMANDE(lorder); COMMANDE(ptx);
COMMANDE(deroff); COMMANDE(roff);
COMMANDE(factor); COMMANDE(primes); COMMANDE(sum); COMMANDE(size); COMMANDE(units); COMMANDE(dc);
COMMANDE(wall); COMMANDE(write); COMMANDE(who); COMMANDE(mail); COMMANDE(quot); COMMANDE(calendar);
COMMANDE(cc); COMMANDE(egrep); COMMANDE(fgrep); COMMANDE(tar); COMMANDE(crypt);
COMMANDE(diff3); COMMANDE(graph); COMMANDE(plot); COMMANDE(spline); COMMANDE(typo); COMMANDE(bas);

/* appelle pour chaque fichier nomme (ou l'entree) ; rend 1 si l'un manque */
int sur_fichiers(int ac, char **av, int premier, void (*f)(FILE *));
/* lit une ligne sans sa fin ; NULL a la fin. Le tampon est celui de l'appelant (getline) */
char *ligne(FILE *f, char **tampon, size_t *taille);
void *plus(void *p, size_t n);                          /* realloc qui ne rend jamais NULL */
