static const char *const internes[] = { ":", "true", "false", "cd", "pwd", "exit", "export", "readonly", "unset", "set", "shift", "return",
    "break", "continue", "eval", ".", "exec", "echo", "printf", "test", "[", "read", "local", "trap", "jobs", "fg", "bg", "wait",
    "umask", "command", "type", "history", "alias", "unalias", "getopts", "times", "ulimit", "hash", "fc", 0 };
static int est_interne(const char *s) { for (int i = 0; internes[i]; i++) if (!strcmp(s, internes[i])) return 1; return 0; }
static int execute_fichier(const char *chemin);
static char *hist[NH]; static int nhist;
#include "../sh_systeme.h"
static void lance_externe(char **av)
{
    const char *ou = retenu(av[0]);
    if (ou) execv(ou, av);             /* echec : on recherche de nouveau */
    execvp(av[0], av);
    if (errno == ENOENT) { dprintf(2, "%s: commande introuvable\n", av[0]); _exit(127); }
    perror(av[0]); _exit(126);
}
static struct local { char *nom, *val; int existait, niveau; struct local *suiv; } *locales;

/* getopts chaine nom [arguments] : une option par appel, position dans OPTIND */
static int lit_options(int ac, char **av)
{
    static int rang = 1, dernier_ind = 1;
    if (ac < 3) { dprintf(2, "getopts: usage : getopts options nom [arg...]\n"); return 2; }
    const char *opts = av[1], *nom = av[2], *v = lit_var("OPTIND");
    int ind = v ? atoi(v) : 1, silence = opts[0] == ':';
    if (ind < 1) ind = 1;
    if (ind != dernier_ind) rang = 1;
    char **args = ac > 3 ? av + 3 : params; int n = ac > 3 ? ac - 3 : nparams;
    char c[2] = "?", num[16]; int fin = 0;
    const char *a = ind <= n ? args[ind - 1] : NULL;
    if (rang == 1 && (!a || a[0] != '-' || !a[1])) fin = 1;
    else if (rang == 1 && !strcmp(a, "--")) fin = 1, ind++;
    else {
        if (rang >= (int)strlen(a)) rang = 1;
        char o = a[rang++];
        const char *p = o != ':' ? strchr(opts, o) : NULL;
        int reste = a[rang] != 0;
        c[0] = o; retire_var("OPTARG");
        if (!p) {
            c[0] = '?';
            if (silence) { char t[2] = { o, 0 }; pose_var("OPTARG", t, 0); }
            else dprintf(2, "%s: option inconnue -%c\n", nom0, o);
            if (!reste) ind++, rang = 1;
        } else if (p[1] == ':') {
            if (reste) pose_var("OPTARG", a + rang, 0), ind++;
            else if (ind < n) pose_var("OPTARG", args[ind], 0), ind += 2;
            else {
                ind++;
                if (silence) { char t[2] = { o, 0 }; pose_var("OPTARG", t, 0); c[0] = ':'; }
                else c[0] = '?', dprintf(2, "%s: -%c attend un argument\n", nom0, o);
            }
            rang = 1;
        } else if (!reste) ind++, rang = 1;
    }
    if (fin) rang = 1;
    dernier_ind = ind;
    snprintf(num, sizeof num, "%d", ind);
    pose_var("OPTIND", num, 0);
    pose_var(nom, c, 0);
    return fin;
}
