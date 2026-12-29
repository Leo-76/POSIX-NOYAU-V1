/* detache le programme : un fils dans une nouvelle session, le pere s'arrete */
int daemon(int garde_dossier, int garde_flux)
{
    struct sigaction ignore = { 0 }, avant;
    ignore.sa_handler = SIG_IGN;
    sigemptyset(&ignore.sa_mask);
    if (sigaction(SIGHUP, &ignore, &avant)) return -1;
    pid_t fils = fork();
    if (fils > 0) _exit(0);
    int rate = fils < 0 || setsid() < 0;
    int e = errno;
    sigaction(SIGHUP, &avant, NULL);
    errno = e;
    if (rate) return -1;
    if (!garde_dossier && chdir("/")) return -1;
    if (!garde_flux) {
        int nul = open("/dev/null", O_RDWR);
        if (nul < 0) return -1;
        for (int fd = 0; fd <= 2; fd++)
            if (nul != fd && dup2(nul, fd) < 0) return -1;
        if (nul > 2) close(nul);
    }
    return 0;
}
