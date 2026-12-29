/* dtrace : compte ou suit les appels systeme d'une commande ou d'un processus, programme par programme.
   A la maniere de dtrace pour les noms (syscall::appel:entry, -n, -c, -p, -l) ; ce n'est pas DTrace : pas
   de langage D, pas de sondes dans le noyau. Le releve vient de ktrace.
   Code ecrit pour V1, sous la licence du projet (MIT), pas sous CDDL. */
#include <libc.h>
#include <signal.h>
#include <sys/ktrace.h>
#include "../../../usr.bin/trace/noms.h"

#define NB_NOMS (sizeof noms / sizeof *noms)
#define NB_SONDES 16
#define NB_COMPTES 1024
#define RELEVE_PLEIN ((64L << 20) - 1024)      /* taille maximale d'un fichier en memoire */

enum { ENTREE = 1, RETOUR = 2 };
struct sonde { long appel; int moments; };     /* appel -1 : tous */
static struct sonde sondes[NB_SONDES];
static int nb_sondes;

struct compte { char prog[32]; long appel; int moment; long nombre, erreurs; };
static struct compte comptes[NB_COMPTES];
static int nb_comptes, perdus;

static int usage(void)
{
    dprintf(2, "usage: dtrace -l\n"
               "       dtrace [-F] [-n sonde]... [-x programme] -c commande\n"
               "       dtrace [-F] [-n sonde]... [-x programme] -p pid -t secondes\n"
               "sonde : syscall::[appel]:[entry|return]\n");
    return 2;
}
static const char *nom_appel(long n)
{
    static char t[24];
    for (size_t i = 0; i < NB_NOMS; i++) if (noms[i].num == n) return noms[i].nom;
    snprintf(t, sizeof t, "appel_%ld", n);
    return t;
}
static int ajoute_sonde(const char *s)
{
    if (nb_sondes == NB_SONDES || strncmp(s, "syscall::", 9)) return -1;
    s += 9;
    const char *p = strchr(s, ':');
    if (!p) return -1;
    size_t n = p - s;
    struct sonde x = { -1, 0 };
    if (n && !(n == 1 && *s == '*')) {
        for (size_t i = 0; i < NB_NOMS; i++)
            if (strlen(noms[i].nom) == n && !memcmp(noms[i].nom, s, n)) x.appel = noms[i].num;
        if (x.appel < 0) return -1;
    }
    p++;
    if (!*p || !strcmp(p, "*")) x.moments = ENTREE | RETOUR;
    else if (!strcmp(p, "entry")) x.moments = ENTREE;
    else if (!strcmp(p, "return")) x.moments = RETOUR;
    else return -1;
    sondes[nb_sondes++] = x;
    return 0;
}
static int voulu(long appel, int moment)
{
    for (int i = 0; i < nb_sondes; i++)
        if ((sondes[i].appel < 0 || sondes[i].appel == appel) && sondes[i].moments & moment) return 1;
    return 0;
}
static void compte(const char *prog, long appel, int moment, int erreur)
{
    struct compte *c = NULL;
    for (int i = 0; i < nb_comptes && !c; i++)
        if (comptes[i].appel == appel && comptes[i].moment == moment && !strcmp(comptes[i].prog, prog)) c = &comptes[i];
    if (!c) {
        if (nb_comptes == NB_COMPTES) { perdus++; return; }
        c = &comptes[nb_comptes++];
        strlcpy(c->prog, prog, sizeof c->prog);
        c->appel = appel;
        c->moment = moment;
    }
    c->nombre++;
    c->erreurs += erreur != 0;
}
static int ordre(const void *a, const void *b)
{
    const struct compte *x = a, *y = b;
    if (x->nombre != y->nombre) return x->nombre < y->nombre ? -1 : 1;
    int r = strcmp(x->prog, y->prog);
    return r ? r : x->appel < y->appel ? -1 : x->appel > y->appel ? 1 : x->moment - y->moment;
}
static int lit_releve(const char *fichier, const char *seul, int suivre)
{
    FILE *f = fopen(fichier, "r");
    if (!f) { perror(fichier); return 1; }
    struct ktr_header h;
    union { unsigned char o[256]; struct ktr_syscall s; struct ktr_sysret r; } d;
    while (fread(&h, 1, sizeof h, f) == sizeof h) {
        if (h.ktr_len < 0 || h.ktr_len > (int)sizeof d || fread(&d, 1, h.ktr_len, f) != (size_t)h.ktr_len) break;
        char prog[33];
        snprintf(prog, sizeof prog, "%.32s", h.ktr_comm);
        /* "dtrace" : le fils avant son execve, qui n'est pas la commande observee */
        if (!strcmp(prog, "dtrace") || (seul && strcmp(prog, seul))) continue;
        int moment = h.ktr_type == KTR_SYSCALL ? ENTREE : h.ktr_type == KTR_SYSRET ? RETOUR : 0;
        if (!moment) continue;
        long appel = moment == ENTREE ? d.s.ktr_code : d.r.ktr_code;
        if (!voulu(appel, moment)) continue;
        if (!suivre) { compte(prog, appel, moment, moment == RETOUR && d.r.ktr_error); continue; }
        printf("%5d %-12s %s:%s", h.ktr_pid, prog, nom_appel(appel), moment == ENTREE ? "entry" : "return");
        if (moment == ENTREE) printf(" (0x%lx, 0x%lx, 0x%lx)\n", d.s.ktr_args[0], d.s.ktr_args[1], d.s.ktr_args[2]);
        else if (d.r.ktr_error) printf(" erreur %ld (%s)\n", d.r.ktr_error, strerror((int)d.r.ktr_error));
        else printf(" = %ld\n", d.r.ktr_retval);
    }
    fclose(f);
    if (suivre) return 0;
    qsort(comptes, nb_comptes, sizeof *comptes, ordre);
    printf("%-16s %-20s %-7s %8s %8s\n", "PROGRAMME", "APPEL", "SONDE", "NOMBRE", "ERREURS");
    for (int i = 0; i < nb_comptes; i++) {
        struct compte *c = &comptes[i];
        printf("%-16s %-20s %-7s %8ld ", c->prog, nom_appel(c->appel), c->moment == ENTREE ? "entry" : "return", c->nombre);
        if (c->moment == RETOUR) printf("%8ld\n", c->erreurs); else printf("%8s\n", "-");
    }
    if (perdus) dprintf(2, "dtrace: table pleine, %d evenements non comptes\n", perdus);
    return 0;
}
int main(int ac, char **av)
{
    const char *commande = NULL, *seul = NULL;
    int pid = 0, duree = 0, liste = 0, suivre = 0, c;
    while ((c = getopt(ac, av, "lFn:x:c:p:t:")) != -1) {
        if (c == 'l') liste = 1;
        else if (c == 'F') suivre = 1;
        else if (c == 'n') { if (ajoute_sonde(optarg)) { dprintf(2, "dtrace: sonde inconnue : %s\n", optarg); return 1; } }
        else if (c == 'x') seul = optarg;
        else if (c == 'c') commande = optarg;
        else if (c == 'p') pid = atoi(optarg);
        else if (c == 't') duree = atoi(optarg);
        else return usage();
    }
    if (optind != ac) return usage();
    if (liste) {
        for (size_t i = 0; i < NB_NOMS; i++) printf("syscall::%s:entry\nsyscall::%s:return\n", noms[i].nom, noms[i].nom);
        return 0;
    }
    if (commande ? pid || duree : pid <= 0 || duree <= 0) return usage();
    if (!nb_sondes) ajoute_sonde("syscall:::entry");

    char releve[] = "/tmp/dtraceXXXXXX";
    int fd = mkstemp(releve);
    if (fd < 0) { perror(releve); return 1; }
    close(fd);
    int points = KTRFAC_SYSCALL | KTRFAC_SYSRET | KTRFAC_INHERIT, rendu = 0;
    if (commande) {
        pid_t fils = fork();
        if (!fils) {
            if (ktrace(releve, KTROP_SET, points, getpid())) { perror("dtrace: ktrace"); _exit(126); }
            execl("/bin/sh", "sh", "-c", commande, (char *)0);
            perror("dtrace: sh");
            _exit(127);
        }
        /* Ctrl-C arrete la commande ; dtrace rend quand meme ses comptes */
        signal(SIGINT, SIG_IGN);
        int statut = 0;
        if (fils < 0 || waitpid(fils, &statut, 0) < 0) { perror("dtrace"); rendu = 1; }
        else rendu = WIFEXITED(statut) ? WEXITSTATUS(statut) : 128 + WTERMSIG(statut);
    } else {
        if (ktrace(releve, KTROP_SET | KTRFLAG_DESCEND, points, pid)) { perror("dtrace: ktrace"); unlink(releve); return 1; }
        sleep(duree);
    }
    ktrace(releve, KTROP_CLEARFILE, 0, 0);       /* les processus restes en marche */
    struct stat s;
    if (!stat(releve, &s) && s.st_size >= RELEVE_PLEIN) dprintf(2, "dtrace: releve plein, la fin manque\n");
    if (lit_releve(releve, seul, suivre)) rendu = 1;
    unlink(releve);
    return rendu;
}
