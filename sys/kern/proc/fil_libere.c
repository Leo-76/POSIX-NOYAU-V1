void fil_libere(struct fil *f)
{
    if (f->tenu) { struct file *t = f->tenu; f->tenu = NULL; file_ferme(t); }
    f->etat = F_LIBRE; f->canal = NULL;
}
