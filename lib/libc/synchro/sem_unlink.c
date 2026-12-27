int sem_unlink(const char *nom)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/sem", nom, c);
    if (e) EN_ERREUR(e == EINVAL ? ENOENT : e);
    return __retire_objet(c);
}
