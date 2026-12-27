long sys_execve(const char *chemin, u64 argv, u64 envp)
{
    args.n = args.argc = args.envc = 0;
    int r = ajoute_user(argv, &args.argc);
    if (!r) r = ajoute_user(envp, &args.envc);
    return r ? r : execute(chemin, NULL);
}
