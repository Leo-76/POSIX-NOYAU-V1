/* sysctlbyname (<sys/sysctl.h>), sur l'appel sysctl qui rend du texte */
#include <sys/sysctl.h>
int sysctlbyname(const char *nom, void *ancien, size_t *taille, const void *neuf, size_t n)
{
    struct sysctl_val v;
    char t[sizeof v.val];
    if (strlen(nom) >= sizeof v.nom) { errno = ENOENT; return -1; }
    memset(&v, 0, sizeof v);
    strcpy(v.nom, nom);
    if (neuf) {
        if (n >= sizeof t) { errno = ENAMETOOLONG; return -1; }
        memcpy(t, neuf, n);
        t[n] = 0;
    }
    /* l'ancienne valeur d'abord : une ecriture refusee ne rend rien */
    if (S3(sysctl, &v, -1L, 0) < 0) return -1;
    struct sysctl_val avant = v;
    if (neuf && S3(sysctl, &v, -1L, t) < 0) return -1;
    if (!taille) return 0;
    long nombre = 0;
    int petit;
    const void *donnee = avant.val;
    size_t la = strlen(avant.val) + 1;
    if (avant.nombre) {
        nombre = strtol(avant.val, NULL, 10);
        petit = (int)nombre;
        if (ancien && *taille >= sizeof nombre) donnee = &nombre, la = sizeof nombre;
        else donnee = &petit, la = sizeof petit;
    }
    if (ancien) {
        if (*taille < la) { errno = ENOMEM; return -1; }
        memcpy(ancien, donnee, la);
    } else if (avant.nombre) la = sizeof nombre;    /* la place a prevoir */
    *taille = la;
    return 0;
}
