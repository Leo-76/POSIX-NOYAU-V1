/* un objet partage est un fichier de /dev/shm */
int __nom_objet(const char *rep, const char *nom, char *chemin)
{
    if (strlen(nom) + strlen(rep) + 1 >= PATH_MAX) return ENAMETOOLONG;
    while (*nom == '/') nom++;
    if (!*nom || strchr(nom, '/') || !strcmp(nom, ".") || !strcmp(nom, "..")) return EINVAL;
    if (strlen(nom) > NAME_MAX) return ENAMETOOLONG;
    snprintf(chemin, PATH_MAX, "%s/%s", rep, nom);
    return 0;
}
