/* oui non nul : le signal interrompt les appels ; nul : ils reprennent */
int siginterrupt(int signal_, int oui)
{
    struct sigaction a;
    if (sigaction(signal_, NULL, &a)) return -1;
    if (oui) a.sa_flags &= ~SA_RESTART; else a.sa_flags |= SA_RESTART;
    return sigaction(signal_, &a, NULL);
}
