/* l'heure a ete changee de d tics : les echeances absolues en temps reel suivent */
void temps_horloge_change(long d)
{
    for (int i = 0; i < NPROC; i++) for (int k = 0; k < TIMER_MAX; k++) {
        struct minuteur *m = &procs[i].minuteurs[k];
        if (procs[i].etat == LIBRE || !m->pris || !m->absolu || !m->fin) continue;
        long reste = (long)(m->fin - tics) - d;
        m->fin = tics + (reste > 0 ? reste : 1);
    }
}
