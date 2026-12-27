int mq_unlink(const char *nom)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/mqueue", nom, c);
    if (e) EN_ERREUR(e == EINVAL ? ENOENT : e);
    return unlink(c);
}
