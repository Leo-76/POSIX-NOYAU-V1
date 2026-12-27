static int lisible(struct file *f) { return (f->flags & O_ACCMODE) != O_WRONLY; }
static int ecrivable(struct file *f) { return (f->flags & O_ACCMODE) != O_RDONLY; }

void file_ferme(struct file *f)
{
    /* POSIX : fermer un descripteur rend tous les verrous du processus sur ce fichier */
    if (f->ip && cur) verrous_libere(f->ip, cur->pid);
    file_lache(f);
}
