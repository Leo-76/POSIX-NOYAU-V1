/* a la fin d'un processus : ses operations SEM_UNDO sont annulees */
void ipc_fin(int pid)
{
    for (int i = 0; i < NUNDO; i++) if (annules[i].pid == pid) {
        struct ensemble *s = trouve(ensembles, sizeof *ensembles, annules[i].id);
        annules[i].pid = 0;
        if (!s) continue;
        int num = annules[i].num, v = s->val[num] + annules[i].adj;
        s->val[num] = v < 0 ? 0 : v > SEMVMX ? SEMVMX : v;
        s->pid[num] = pid;
        s->d.sem_otime = maintenant();
        reveiller(s);
    }
}
