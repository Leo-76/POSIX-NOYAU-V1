/* paquet : format "PQT1 nom\n" puis, par element, "d|f mode taille chemin\n" suivi des octets */
#include <libc.h>
#include <dirent.h>

#define BASE "var/db/paquets"
int echec(const char *, const char *);
int nom_sur(const char *);
int chemin_sur(const char *);
int parents_surs(const char *racine, const char *chemin);
int joint(char *, size_t, const char *, const char *);
int cree(const char *nom, const char *dossier, const char *archive);
int installe(const char *racine, const char *archive);
int liste(const char *racine, const char *nom);
int retire(const char *racine, const char *nom);
