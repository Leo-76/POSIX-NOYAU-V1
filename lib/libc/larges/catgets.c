char *catgets(nl_catd d, int ens, int num, const char *defaut)
{
    if (d == (nl_catd)-1) { errno = EBADF; return (char *)defaut; }
    struct __catalogue *c = (struct __catalogue *)d;
    const struct cat_entree *e = (const struct cat_entree *)(c->image + 8);
    for (unsigned i = 0; i < ((unsigned *)c->image)[1]; i++)
        if (e[i].jeu == (unsigned)ens && e[i].numero == (unsigned)num && e[i].decalage < c->taille)
            return c->image + e[i].decalage;
    errno = ENOMSG;
    return (char *)defaut;
}
