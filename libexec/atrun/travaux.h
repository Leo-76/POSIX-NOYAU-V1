/* execution des travaux de at, partagee par cron (usr.sbin/planif) et atrun.
   L'appelant definit TRAVAUX, le repertoire de la file. */

/* lance sh pour l'utilisateur ; entree : descripteur pret a servir d'entree standard */
static void lance(const struct passwd *p, const char *commande, int entree)
{
    char boite[PATH_MAX];
    snprintf(boite, sizeof boite, "/var/mail/%s", p->pw_name);
    pid_t f = fork();
    if (f) return;
    setsid();
    dup2(entree, 0); if (entree) close(entree);
    int s = open(boite, O_WRONLY | O_APPEND | O_CREAT, 0600);
    if (s < 0) s = open("/dev/null", O_WRONLY); else chown(boite, p->pw_uid, p->pw_gid);
    dup2(s, 1); dup2(s, 2); if (s > 2) close(s);
    gid_t g[NGROUPS_MAX]; int n = 0;
    struct group *gr; setgrent();
    while (n < NGROUPS_MAX && (gr = getgrent()))
        for (char **m = gr->gr_mem; *m; m++) if (!strcmp(*m, p->pw_name)) { g[n++] = gr->gr_gid; break; }
    endgrent();
    if (setlogin(p->pw_name) || setgroups(n, g) || setgid(p->pw_gid) || setuid(p->pw_uid)) _exit(126);
    setenv("HOME", p->pw_dir, 1); setenv("LOGNAME", p->pw_name, 1); setenv("SHELL", "/bin/sh", 1); setenv("PATH", "/bin", 1);
    if (chdir(p->pw_dir)) chdir("/");
    if (commande) execl("/bin/sh", "sh", "-c", commande, (char *)0);
    else execl("/bin/sh", "sh", (char *)0);
    _exit(127);
}
/* lance les travaux echus et rend l'echeance du prochain */
static time_t passe_travaux(time_t maintenant)
{
    time_t prochain = LONG_MAX;
    DIR *d = opendir(TRAVAUX);
    if (!d) return prochain;
    for (struct dirent *e; (e = readdir(d));) {
        char chemin[PATH_MAX]; struct stat s;
        if (!isdigit(e->d_name[0])) continue;
        time_t quand = strtol(e->d_name, 0, 10);
        if (quand > maintenant) { if (quand < prochain) prochain = quand; continue; }
        snprintf(chemin, sizeof chemin, TRAVAUX "/%s", e->d_name);
        if (stat(chemin, &s)) continue;
        struct passwd *p = getpwuid(s.st_uid);
        int f = p ? open(chemin, O_RDONLY) : -1;
        /* cron et atrun peuvent passer en meme temps : seul celui qui retire le fichier l'execute */
        if (unlink(chemin)) { if (f >= 0) close(f); continue; }
        if (f < 0) continue;
        lance(p, NULL, f);
        close(f);
    }
    closedir(d);
    return prochain;
}
