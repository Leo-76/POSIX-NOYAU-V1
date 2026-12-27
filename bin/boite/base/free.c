static int fait_free(int ac, char **av)
{
    struct meminfo m; syscall(SYS_meminfo, (long)&m, 0, 0);
    printf("pages libres %lu/%lu, processus %lu, inodes %lu, fichiers ouverts %lu\n", m.pages_libres, m.pages_totales, m.procs, m.inodes, m.fichiers);

    return erreur;
}
