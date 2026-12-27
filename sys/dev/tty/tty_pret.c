/* pour select et poll */
int tty_pret(u32 rdev, int ecriture)
{
    int m;
    struct tty *t = tty_de(rdev, &m);
    if (!t) return 1;
    if (m) return ecriture ? t->ecrit - t->lu < TAILLE - 260 : t->slu != t->secr || (t->deja_ouvert && !t->ouverts);
    if (ecriture) return t == CONSOLE || !t->maitre || place_sortie(t) >= 2;
    return t->lu != t->ecrit || (t != CONSOLE && !t->maitre);
}
