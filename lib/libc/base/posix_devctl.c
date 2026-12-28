/* au-dessus d'ioctl : renvoie un numero d'erreur et laisse errno intact ;
 * la commande fixe la taille, l'argument n'est donc pas utilise */
int posix_devctl(int f, int commande, void *restrict donnee, size_t taille, int *restrict info)
{
    int avant = errno;
    int r = S3(ioctl, f, commande, donnee);
    int erreur = r < 0 ? errno : 0;
    errno = avant;
    if (info && r >= 0) *info = r;
    return erreur;
}
