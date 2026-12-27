long exec_noyau(const char *chemin, char *const argv[], char *const envp[])
{
    args.n = args.argc = args.envc = 0;
    for (; argv[args.argc]; args.argc++) if (ajoute(argv[args.argc])) return -E2BIG;
    for (; envp[args.envc]; args.envc++) if (ajoute(envp[args.envc])) return -E2BIG;
    return execute(chemin, NULL);
}
