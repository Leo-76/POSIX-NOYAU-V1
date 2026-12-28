/* mailx : envoyer et lire le courrier des utilisateurs de la machine, dans les boites de mail.
   Un message commence par "De auteur, le date", puis "Objet: ..." eventuel, une ligne vide, le texte. */
#include "libc.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <pwd.h>

struct message { char *texte; size_t taille; int efface; };
static struct message m[256];
static int n, courant;

static const char *moi(void) { struct passwd *p = getpwuid(getuid()); return p ? p->pw_name : "?"; }
static char *tout(FILE *f, size_t *taille)
{
    char *d = NULL, bloc[1024];
    size_t l, t = 0;
    do {
        l = fread(bloc, 1, sizeof bloc, f);
        if (!(d = realloc(d, t + l + 1))) exit(2);
        memcpy(d + t, bloc, l);
        d[t += l] = 0;
    } while (l);
    *taille = t;
    return d;
}
static int envoie(int argc, char **argv, const char *objet)
{
    size_t taille;
    char *corps = tout(stdin, &taille), date[64], boite[128];
    time_t t = time(NULL);
    strftime(date, sizeof date, "%Y-%m-%d %H:%M", localtime(&t));
    int rendu = 0;
    for (int i = 0; i < argc; i++) {
        struct passwd *p = getpwnam(argv[i]);
        if (!p) { fprintf(stderr, "mailx : %s : inconnu\n", argv[i]); rendu = 1; continue; }
        uid_t uid = p->pw_uid;
        snprintf(boite, sizeof boite, "/var/mail/%s", argv[i]);
        int f = open(boite, O_WRONLY | O_APPEND | O_CREAT, 0600);
        if (f < 0) { perror(boite); rendu = 1; continue; }
        if (!geteuid()) chown(boite, uid, (gid_t)-1);
        dprintf(f, "De %s, le %s\n", moi(), date);
        if (objet) dprintf(f, "Objet: %.*s\n", (int)strcspn(objet, "\n"), objet);
        dprintf(f, "\n");
        for (const char *s = corps; *s; ) {
            const char *fin = strchr(s, '\n');
            size_t k = fin ? (size_t)(fin - s + 1) : strlen(s);
            if (!strncmp(s, "De ", 3)) write(f, ">", 1);    /* ne pas passer pour un en-tete */
            write(f, s, k);
            if (!fin) write(f, "\n", 1);
            s += k;
        }
        dprintf(f, "\n");
        close(f);
    }
    return rendu;
}
static void decoupe(char *t, size_t taille)
{
    for (size_t k = 0; k < taille; ) {
        char *p = t + k, *fin = memchr(p, '\n', taille - k);
        size_t l = fin ? (size_t)(fin - p + 1) : taille - k;
        if (!strncmp(p, "De ", 3) && n < 256) m[n++] = (struct message){ p, 0, 0 };
        if (n) m[n - 1].taille += l;
        k += l;
    }
}
static void entete(int i)
{
    const char *p = m[i].texte, *fin = p + m[i].taille, *objet = "";
    int lo = 0, l = (int)strcspn(p, "\n");
    for (const char *s = p + l + 1; s < fin && *s != '\n'; s += strcspn(s, "\n") + 1)
        if (!strncmp(s, "Objet: ", 7)) { objet = s + 7; lo = (int)strcspn(objet, "\n"); }
    printf("%c%3d %.*s  %.*s\n", i == courant ? '>' : ' ', i + 1, l, p, lo, objet);
}
static void entetes(void)
{
    for (int i = 0; i < n; i++)
        if (!m[i].efface) entete(i);
}
static int ecrit_messages(const char *nom, int premier, int dernier, const char *mode)
{
    FILE *f = fopen(nom, mode);
    if (!f) { perror(nom); return 1; }
    for (int i = premier; i <= dernier; i++)
        if (!m[i].efface) fwrite(m[i].texte, 1, m[i].taille, f);
    return fclose(f) ? 1 : 0;
}
/* commandes : h, p [n], n, d [n], u n, s [n] fichier, q, x ; un numero seul affiche le message */
static int dialogue(const char *boite)
{
    char l[512];
    int interactif = isatty(0);
    for (;;) {
        if (interactif) { fputs("? ", stdout); fflush(stdout); }
        if (!fgets(l, sizeof l, stdin)) break;
        l[strcspn(l, "\n")] = 0;
        char *p = l, cmd = 0, *reste;
        while (*p == ' ') p++;
        if (*p >= 'a' && *p <= 'z') {
            cmd = *p;
            while (*p >= 'a' && *p <= 'z') p++;
        }
        while (*p == ' ') p++;
        long no = strtol(p, &reste, 10);
        int i = reste != p ? (int)no - 1 : courant;
        while (*reste == ' ') reste++;
        if (cmd == 'x' || cmd == 'e') return 0;                    /* sortir sans rien changer */
        if (cmd == 'q') break;
        if (cmd == 'h' || cmd == 'z') { entetes(); continue; }
        if (cmd == 'n' || (!cmd && reste == p && !*p)) {
            for (i = courant; i < n && (m[i].efface || (i == courant && cmd == 'n')); i++) ;
            if (i >= n) { puts("fin des messages"); continue; }
            courant = i;
        }
        if (cmd == 'u') { if (i >= 0 && i < n) m[i].efface = 0, courant = i; continue; }
        if (i < 0 || i >= n || m[i].efface) { puts("pas de tel message"); continue; }
        courant = i;
        if (cmd == 'd') m[i].efface = 1;
        else if (cmd == 's') { if (*reste) ecrit_messages(reste, i, i, "a"); else puts("usage : s [numero] fichier"); }
        else if (!cmd || cmd == 'p' || cmd == 't' || cmd == 'n') {
            fwrite(m[i].texte, 1, m[i].taille, stdout);
            if (!cmd && reste == p && !*p) courant++;
        } else puts("commandes : h p n d u s q x");
    }
    int efface = 0;
    for (int i = 0; i < n; i++) efface |= m[i].efface;
    return efface ? ecrit_messages(boite, 0, n - 1, "w") : 0;
}
int main(int argc, char **argv)
{
    const char *objet = NULL, *utilisateur = NULL;
    int o, existe = 0, liste = 0, sans = 0, fichier = 0;
    while ((o = getopt(argc, argv, "s:eHNfu:")) != -1)
        switch (o) {
        case 's': objet = optarg; break;
        case 'e': existe = 1; break;
        case 'H': liste = 1; break;
        case 'N': sans = 1; break;
        case 'f': fichier = 1; break;
        case 'u': utilisateur = optarg; break;
        default: fputs("usage : mailx [-s objet] nom... | mailx [-eHN] [-u nom] | mailx -f [fichier]\n", stderr); return 2;
        }
    if (optind < argc && !fichier) return envoie(argc - optind, argv + optind, objet);
    char boite[PATH_MAX];
    if (fichier) snprintf(boite, sizeof boite, "%s", optind < argc ? argv[optind] : "mbox");
    else snprintf(boite, sizeof boite, "/var/mail/%s", utilisateur ? utilisateur : moi());
    FILE *f = fopen(boite, "r");
    if (f) {
        size_t taille;
        char *t = tout(f, &taille);
        fclose(f);
        decoupe(t, taille);
    } else if (errno != ENOENT) { perror(boite); return 1; }
    if (existe) return n ? 0 : 1;
    if (!n) { printf("pas de courrier pour %s\n", utilisateur ? utilisateur : moi()); return 0; }
    if (liste || !sans) entetes();
    return liste ? 0 : dialogue(boite);
}
