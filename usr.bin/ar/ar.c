/* ar : archives, au format attendu par c17 */
#include <libc.h>
#include <posix.h>
#include <fcntl.h>
#include <time.h>
#include <utime.h>
#include <sys/stat.h>
#include "../elf64.h"

static int statut;
static void usage(void)
{
    fputs("usage: ar -d|-p|-q|-r|-t|-x|-m [-abciuvsCT] [posname] archive [fichier ...]\n", stderr);
    exit(2);
}
static const char *fin_de_chemin(const char *p) { const char *s = strrchr(p, '/'); return s ? s + 1 : p; }
static int cherche(const Archive *a, const char *nom)
{
    nom = fin_de_chemin(nom);
    for (int i = 0; i < a->n; i++) if (!strcmp(a->m[i].nom, nom)) return i;
    return -1;
}
static int charge_fichier(Membre_ar *m, const char *chemin)
{
    struct stat st;
    size_t n;
    unsigned char *d;
    if (stat(chemin, &st) || S_ISDIR(st.st_mode) || !(d = lit_tout(chemin, &n))) {
        fprintf(stderr, "ar: %s : illisible\n", chemin);
        statut = 1;
        return -1;
    }
    m->nom = strdup(fin_de_chemin(chemin)); m->d = d; m->taille = n;
    m->date = st.st_mtime; m->uid = st.st_uid; m->gid = st.st_gid; m->mode = st.st_mode;
    return 0;
}
static void liste_longue(const Membre_ar *m)
{
    char droits[10], quand[64];
    for (int i = 0; i < 9; i++) droits[i] = m->mode & (0400 >> i) ? "rwxrwxrwx"[i] : '-';
    droits[9] = 0;
    time_t t = m->date;
    strftime(quand, sizeof quand, "%b %e %H:%M %Y", localtime(&t));
    printf("%s %u/%u %lu %s %s\n", droits, m->uid, m->gid, (unsigned long)m->taille, quand, m->nom);
}
int main(int ac, char **av)
{
    int op = 0, i = 1, avant = 0, apres = 0, c = 0, u = 0, v = 0, s = 0, garder = 0;
    for (; i < ac; i++) {
        const char *o = av[i];
        if (!strcmp(o, "--")) { i++; break; }
        if (*o != '-' && i > 1) break;
        if (*o == '-') o++;
        if (!*o) usage();
        for (; *o; o++) switch (*o) {
            case 'd': case 'p': case 'q': case 'r': case 't': case 'x': case 'm': if (op && op != *o) usage(); op = *o; break;
            case 'a': apres = 1; break;
            case 'b': case 'i': avant = 1; break;
            case 'c': c = 1; break;
            case 'u': u = 1; break;
            case 'v': v = 1; break;
            case 's': s = 1; break;
            case 'C': garder = 1; break;
            case 'T': break;                        /* les noms ne sont jamais tronques */
            default: usage();
        }
    }
    const char *repere = NULL;
    if (apres || avant) { if (i >= ac) usage(); repere = av[i++]; }
    if ((!op && !s) || i >= ac) usage();
    const char *nom = av[i++];
    char **f = av + i;
    int nf = ac - i;

    Archive a = { 0 };
    size_t n;
    unsigned char *d = lit_tout(nom, &n);
    if (d) {
        if (ar_decode(d, n, &a) <= 0) { fprintf(stderr, "ar: %s : ce n'est pas une archive\n", nom); return 1; }
    } else {
        if (op != 'r' && op != 'q') { fprintf(stderr, "ar: %s : introuvable\n", nom); return 1; }
        if (!c) fprintf(stderr, "ar: creation de %s\n", nom);
    }
    int change = 0;
    /* la place des ajouts et des deplacements */
    int ou = -1;
    if (repere) {
        ou = cherche(&a, repere);
        if (ou < 0) { fprintf(stderr, "ar: %s absent de l'archive\n", repere); return 1; }
        ou += apres;
    }
    if (op == 'q' || op == 'r') {
        for (int k = 0; k < nf; k++) {
            int j = op == 'r' ? cherche(&a, f[k]) : -1;
            struct stat st;
            if (j >= 0 && u && !stat(f[k], &st) && st.st_mtime <= a.m[j].date) continue;
            Membre_ar nouveau = { 0 };
            if (charge_fichier(&nouveau, f[k])) continue;
            if (j >= 0) a.m[j] = nouveau;
            else {
                int p = ou < 0 ? a.n : ou;
                *ar_insere(&a, p) = nouveau;
                if (ou >= 0) ou++;
            }
            if (v) printf("%c - %s\n", j >= 0 ? 'r' : 'a', f[k]);
            change = 1;
        }
        if (!d) change = 1;
    } else if (op == 'm') {
        Archive pris = { 0 };
        for (int k = 0; k < nf; k++) {
            int j = cherche(&a, f[k]);
            if (j < 0) { fprintf(stderr, "ar: %s absent de l'archive\n", f[k]); statut = 1; continue; }
            *ar_insere(&pris, pris.n) = a.m[j];
            memmove(a.m + j, a.m + j + 1, (--a.n - j) * sizeof *a.m);
            if (ou > j) ou--;
            if (v) printf("m - %s\n", f[k]);
        }
        for (int k = 0; k < pris.n; k++) *ar_insere(&a, ou < 0 ? a.n : ou + k) = pris.m[k];
        change = 1;
    } else if (op) {
        for (int k = 0; k < (nf ? nf : a.n); k++) {
            int j = nf ? cherche(&a, f[k]) : k;
            if (j < 0) { fprintf(stderr, "ar: %s absent de l'archive\n", f[k]); statut = 1; continue; }
            Membre_ar *m = &a.m[j];
            const char *montre = nf ? f[k] : m->nom;
            if (op == 't') { if (v) liste_longue(m); else puts(m->nom); }
            else if (op == 'p') {
                if (v) printf("\n<%s>\n\n", montre);
                fflush(stdout);
                if (write(1, m->d, m->taille) != (ssize_t)m->taille) statut = 1;
            } else if (op == 'x') {
                struct stat st;
                if (!m->nom[0] || strchr(m->nom, '/') || !strcmp(m->nom, ".") || !strcmp(m->nom, "..")) { fprintf(stderr, "ar: nom refuse : %s\n", m->nom); statut = 1; continue; }
                if (garder && !stat(m->nom, &st)) continue;
                if (v) printf("x - %s\n", montre);
                if (ecrit_tout(m->nom, m->d, m->taille, m->mode & 0777)) { perror(m->nom); statut = 1; }
            } else if (op == 'd') {
                if (!nf) break;                     /* sans nom, rien n'est supprime */
                if (v) printf("d - %s\n", montre);
                memmove(a.m + j, a.m + j + 1, (--a.n - j) * sizeof *a.m);
                change = 1;
            }
        }
    }
    if (change || s) {
        Sortie o = { 0 };
        ar_code(&a, &o);
        if (ecrit_tout(nom, o.p, o.n, 0666)) { perror(nom); return 1; }
    }
    return fflush(stdout) ? 1 : statut;
}
