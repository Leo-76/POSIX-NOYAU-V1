/* exit et execve : tous les fils sauf le courant disparaissent */
void autres_fils_tues(void)
{
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].p == cur && &fils[i] != moi) robuste_libere(&fils[i]), fil_libere(&fils[i]);
}
