/* reveille au plus n fils endormis sur canal, les plus prioritaires d'abord */
int reveiller_n(void *canal, int n)
{
    int k = 0;
    for (; k < n; k++) {
        struct fil *choisi = NULL;
        for (int i = 0; i < NFIL; i++) if (fils[i].etat == F_DORT && fils[i].canal == canal && (!choisi || fils[i].prio > choisi->prio)) choisi = &fils[i];
        if (!choisi) break;
        choisi->etat = F_PRET; choisi->canal = NULL;
    }
    return k;
}
