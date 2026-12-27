int signal_groupe(int pgid, int s)
{
    int n = 0;
    for (int i = 0; i < NPROC; i++)
        if (procs[i].etat != LIBRE && procs[i].pgid == pgid) { n++; if (s) signal_envoie(&procs[i], s); }
    return n;
}
