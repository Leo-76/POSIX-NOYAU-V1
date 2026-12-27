void remque(void *element)
{
    struct maillon *e = element;
    if (e->suivant) e->suivant->precedent = e->precedent;
    if (e->precedent) e->precedent->suivant = e->suivant;
}
