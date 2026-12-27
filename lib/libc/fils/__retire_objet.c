/* seul le proprietaire (ou root) retire un objet nomme */
int __retire_objet(const char *chemin)
{
    struct stat s;
    if (!stat(chemin, &s) && geteuid() && s.st_uid != geteuid()) { errno = EACCES; return -1; }
    return unlink(chemin);
}
