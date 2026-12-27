static void rend(void *p)
{
    ((struct bloc *)p - 1)->libre = 1;
    for (struct bloc *b = tete; b; b = b->suiv)
        while (b->libre && b->suiv && b->suiv->libre && (char *)(b + 1) + b->taille == (char *)b->suiv) {
            if (queue == b->suiv) queue = b;
            b->taille += sizeof *b + b->suiv->taille; b->suiv = b->suiv->suiv;
        }
}
void free(void *p) { if (!p) return; __verrou(&verrou_tas); rend(p); __deverrou(&verrou_tas); }
