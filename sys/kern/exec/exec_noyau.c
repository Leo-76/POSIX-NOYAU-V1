long exec_noyau(const char *chemin, char *const argv[], char *const envp[])
{
    exec_args.n = exec_args.argc = exec_args.envc = 0;
    for (; argv[exec_args.argc]; exec_args.argc++) if (ajoute(argv[exec_args.argc])) return -E2BIG;
    for (; envp[exec_args.envc]; exec_args.envc++) if (ajoute(envp[exec_args.envc])) return -E2BIG;
    return exec_execute(chemin, NULL);
}
