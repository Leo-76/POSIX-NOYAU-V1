static int pid_pris(int pid)
{
    for (int i = 0; i < NPROC; i++)
        if (procs[i].etat != LIBRE && (procs[i].pid == pid || procs[i].pgid == pid || procs[i].sid == pid)) return 1;
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].tid == pid) return 1;
    return 0;
}
/* numeros communs aux processus et aux fils */
int pid_nouveau(void)
{
    while (pid_pris(prochain_pid)) prochain_pid++;
    int n = prochain_pid++;
    if (prochain_pid > 30000) prochain_pid = 2;
    return n;
}
