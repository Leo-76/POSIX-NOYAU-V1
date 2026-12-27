static struct capacite *cherche(const char *nom)
{
    if (cur_term) for (int i = 0; i < cur_term->n; i++) if (!strcmp(cur_term->c[i].nom, nom)) return &cur_term->c[i];
    return NULL;
}
int tigetflag(const char *n) { struct capacite *c = cherche(n); return !c ? 0 : c->type == 'b' ? 1 : c->type == '@' ? 0 : -1; }
