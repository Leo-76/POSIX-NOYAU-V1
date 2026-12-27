int del_curterm(TERMINAL *t)
{
    if (!t) return ERR;
    for (int i = 0; i < t->n; i++) free(t->c[i].nom), free(t->c[i].valeur);
    free(t->c); free(t->noms);
    if (t == cur_term) cur_term = NULL;
    free(t);
    return OK;
}
