static const struct { int n; const char *nom; } signaux[] = {
#define S(x) { SIG##x, #x },
    S(HUP) S(INT) S(QUIT) S(ILL) S(TRAP) S(ABRT) S(BUS) S(FPE) S(KILL) S(USR1) S(SEGV) S(USR2) S(PIPE) S(ALRM) S(TERM) S(CHLD) S(CONT)
    S(STOP) S(TSTP) S(TTIN) S(TTOU) S(URG) S(XCPU) S(XFSZ) S(VTALRM) S(PROF) S(WINCH) S(POLL) S(SYS)
#undef S
};
int sig2str(int n, char *s)
{
    for (size_t i = 0; i < sizeof signaux / sizeof *signaux; i++) if (signaux[i].n == n) { strcpy(s, signaux[i].nom); return 0; }
    if (n < SIGRTMIN || n > SIGRTMAX) return -1;
    if (n == SIGRTMIN) strcpy(s, "RTMIN");
    else if (n == SIGRTMAX) strcpy(s, "RTMAX");
    else snprintf(s, SIG2STR_MAX, "RTMIN+%d", n - SIGRTMIN);
    return 0;
}
