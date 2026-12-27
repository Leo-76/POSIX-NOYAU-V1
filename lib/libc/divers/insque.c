struct maillon { struct maillon *suivant, *precedent; };
void insque(void *element, void *apres)
{
    struct maillon *e = element, *a = apres;
    if (!a) { e->suivant = e->precedent = NULL; return; }
    e->suivant = a->suivant; e->precedent = a;
    if (a->suivant) a->suivant->precedent = e;
    a->suivant = e;
}
