struct entete {
    char nom[100], mode[8], uid[8], gid[8], taille[12], date[12], somme[8], genre, lien[100],
         magie[6], version[2], prop[32], groupe[32], majeur[8], mineur[8], prefixe[155], fin[12];
};
enum { PAX_USTAR, PAX_CPIO, PAX_PAX };
/* un membre, quel que soit le format */
struct membre {
    char nom[PATH_MAX], lien[PATH_MAX], prop[32], groupe[32];
    char genre;                                 /* 'f' fichier, 'd' repertoire, 'l' lien, 's' lien symbolique, 'p' tube */
    mode_t mode; uid_t uid; gid_t gid;
    long long taille; time_t date, acces;
    unsigned long dev, ino, nliens;
};
struct pax {
    int verbeux, sans_ecraser, seul, suivre, operande, fd;        /* -v, -k, -d, archive */
    int format, forme_dite, contraire, interactif, liens_durs, premier, atime, plus_neuf, un_disque, lien_dedans, temps_pax;
    int garde_perms, garde_proprio, garde_date, garde_acces;      /* -p */
    size_t bloc;                                                  /* -b */
    const char *listopt, *efface[8], *impose[16]; int neff, nimp; /* -o */
    struct { regex_t e; const char *par; int g, p; } subs[16]; int nsubs;
    ino_t archive; unsigned long disque;
    char **motifs; int nm, *trouves;
    struct { unsigned long dev, ino; char *nom; } *vus; int nvus, capvus;    /* fichiers a plusieurs liens */
    struct { char *nom; time_t date; } *dans; int ndans, capdans;             /* -u -w -a : deja archives */
    struct { char *nom; mode_t mode; time_t date, acces; } *reps; int nreps, capreps;
    char *tampon; size_t rempli, lu;                              /* tampon de bloc */
    long long position;                                           /* octets de l'archive passes */
};
static void pax_retient_lien(struct pax *x, unsigned long dev, unsigned long ino, const char *nom)
{
    if (x->nvus == x->capvus) x->vus = realloc(x->vus, (x->capvus = x->capvus * 2 + 16) * sizeof *x->vus);
    x->vus[x->nvus].dev = dev; x->vus[x->nvus].ino = ino; x->vus[x->nvus++].nom = strdup(nom);
}
static const char *pax_lien_connu(struct pax *x, unsigned long dev, unsigned long ino)
{
    for (int i = 0; i < x->nvus; i++) if (x->vus[i].ino == ino && x->vus[i].dev == dev) return x->vus[i].nom;
    return NULL;
}
/* -s /ancien/nouveau/[gp] : rend 0 si le nom devient vide (membre ignore) */
static int pax_substitue(struct pax *x, char *nom)
{
    for (int k = 0; k < x->nsubs; k++) {
        regmatch_t m[10]; char r[PATH_MAX]; size_t n = 0; const char *p = nom; int fait = 0;
        while (!regexec(&x->subs[k].e, p, 10, m, fait ? REG_NOTBOL : 0)) {
#define METS(c) do { if (n < sizeof r - 1) r[n++] = (c); } while (0)
            for (long i = 0; i < m[0].rm_so; i++) METS(p[i]);
            for (const char *s = x->subs[k].par; *s; s++) {
                int g = *s == '&' ? 0 : *s == '\\' && s[1] >= '1' && s[1] <= '9' ? *++s - '0' : -1;
                if (g < 0) { if (*s == '\\' && s[1]) s++; METS(*s); }
                else if (m[g].rm_so >= 0) for (long i = m[g].rm_so; i < m[g].rm_eo; i++) METS(p[i]);
            }
            fait = 1;
            if (m[0].rm_eo == m[0].rm_so) { if (!p[m[0].rm_eo]) { p += m[0].rm_eo; break; } METS(p[m[0].rm_eo]); p += m[0].rm_eo + 1; }
            else p += m[0].rm_eo;
            if (!x->subs[k].g || !*p) break;
        }
        if (!fait) continue;
        while (*p) { METS(*p); p++; }
#undef METS
        r[n] = 0;
        if (x->subs[k].p) dprintf(2, "%s >> %s\n", nom, r);
        strcpy(nom, r);
        break;                                  /* la premiere substitution qui reussit s'applique seule */
    }
    return *nom != 0;
}
/* -i : renommer a la main ; ligne vide : ignorer ; "." : garder */
static int pax_demande(struct pax *x, char *nom)
{
    if (!x->interactif) return 1;
    static FILE *t;
    if (!t && !(t = fopen("/dev/tty", "r+"))) { echec("/dev/tty"); exit(1); }
    char r[PATH_MAX];
    dprintf(2, "%s ? ", nom);
    if (!fgets(r, sizeof r, t)) { dprintf(2, "pax: fin de saisie\n"); exit(1); }
    r[strcspn(r, "\n")] = 0;
    if (!*r) return 0;
    if (strcmp(r, ".")) strcpy(nom, r);
    return 1;
}
