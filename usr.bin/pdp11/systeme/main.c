int main(int argc, char **argv)
{
    int i = 1;
    if (i < argc && !strcmp(argv[i], "-t")) { trace = 1; i++; }
    if (argc - i < 2) { fprintf(stderr, "usage: pdp11 [-t] racine programme [arguments]\n"); return 2; }
    if (!realpath(argv[i], racine)) { perror(argv[i]); return 1; }
    i++;
    /* environnement minimal : rien de l'hôte n'est transmis */
    char *env[] = { "PATH=:/bin:/usr/bin", "HOME=/", "TERM=vt100" };
    char chemin[PATH_MAX + 1024], n[1024];
    normalise(argv[i], n);
    snprintf(chemin, sizeof chemin, "%s%s", racine, n);
    int e = charge(chemin, argc - i, argv + i, 3, env);
    if (e) { fprintf(stderr, "pdp11: %s: %s\n", n, strerror(e)); return 126; }
    for (;;) {
        u16 avant[8];
        memcpy(avant, r, sizeof r);
        int s = setjmp(faute);
        if (s) {                     /* faute : on défait l'instruction pour pouvoir la rejouer */
            memcpy(r, avant, sizeof r);
            if (gestionnaire[s] & 1) _exit(128 + s);
            empile_signal(s);
            continue;
        }
        cpu_pas();
        if (en_attente) {
            for (int h = 1; h < 32; h++) if (en_attente & (1 << h)) {
                en_attente &= ~(1 << h);
                int v = h == SIGINT ? V7_SIGINT : h == SIGQUIT ? V7_SIGQUIT : h == SIGHUP ? 1 : h == SIGPIPE ? 13 : h == SIGALRM ? 14 : h == SIGTERM ? 15 : 0;
                if (v) empile_signal(v);
            }
        }
    }
}
