static void interruption(int s) { interrompu = 1; }
static void initialise(void)
{
    const char *e = getenv("EXINIT");
    char l[512];
    if (e) { snprintf(l, sizeof l, "%s", e); execute_ex(l); return; }
    const char *h = getenv("HOME");
    char ch[PATH_MAX]; struct stat s;
    snprintf(ch, sizeof ch, "%s/.exrc", h ? h : "");
    if (!h || stat(ch, &s) || s.st_uid != geteuid() || (s.st_mode & 022)) return;      /* un fichier d'autrui n'est pas lu */
    FILE *f = fopen(ch, "r");
    if (!f) return;
    while (fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; if (*l) execute_ex(l); }
    fclose(f);
}
int main(int ac, char **av)
{
    const char *nom = strrchr(av[0], '/'); nom = nom ? nom + 1 : av[0];
    ex_mode = !strcmp(nom, "ex");
    lecture_seule = !strcmp(nom, "view");
    char *apres = NULL, *etiquette = NULL;
    int i = 1;
    for (; i < ac; i++) {
        if (!strcmp(av[i], "-s") || !strcmp(av[i], "-")) silencieux = 1;
        else if (!strcmp(av[i], "-R")) lecture_seule = 1;
        else if (!strcmp(av[i], "-v")) ex_mode = 0;
        else if (!strcmp(av[i], "-c") && i + 1 < ac) apres = av[++i];
        else if (!strcmp(av[i], "-t") && i + 1 < ac) etiquette = av[++i];
        else if (!strcmp(av[i], "-w") && i + 1 < ac) i++;          /* la fenetre suit la taille du terminal */
        else if (av[i][0] == '+') apres = av[i][1] ? av[i] + 1 : "$";
        else if (!strcmp(av[i], "--")) { i++; break; }
        else if (av[i][0] == '-') { dprintf(2, "usage: %s [-R] [-s] [-v] [-t etiquette] [-w lignes] [-c commande] [fichier...]\n", nom); return 2; }
        else break;
    }
    liste = av + i; nliste = ac - i;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa); sa.sa_handler = interruption; sigaction(SIGINT, &sa, NULL);
    signal(SIGQUIT, SIG_IGN);
    if (!silencieux) initialise();
    ouvre(nliste ? liste[0] : "");
    if (!ex_mode && lig >= nb) lig = 0;
    if (ex_mode && nb) lig = nb - 1;
    if (etiquette) va_etiquette(etiquette);
    if (apres) { char l[512]; snprintf(l, sizeof l, "%s", apres); execute_ex(l); }
    while (!termine) {
        if (ex_mode) {
            char l[1024];
            interrompu = 0; erreur_cmd = 0; photo_prise = 0;
            if (lit_ligne_ex(l, sizeof l, ':') < 0) {
                if (interrompu) continue;
                if (modifie) { if (!silencieux) dit("modifications non enregistrees"); code_sortie = 1; }
                break;
            }
            execute_ex(l);
            if (erreur_cmd && silencieux) code_sortie = 1;
            continue;
        }
        if (!visuel) {
            if (!initscr()) return 1;
            visuel = 1;
            cbreak(); noecho(); nonl(); keypad(stdscr, TRUE);
        }
        affiche();
        commande();
        interrompu = 0;
    }
    if (visuel) endwin();
    return code_sortie;
}
