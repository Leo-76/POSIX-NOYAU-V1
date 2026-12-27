/* coupe la chaine au premier des separateurs (la bibliotheque de V1 n'a pas cette fonction) */
static char *coupe(char **reste, const char *sep)
{
    char *debut = *reste;
    if (!debut) return NULL;
    char *fin = debut + strcspn(debut, sep);
    if (*fin) *fin++ = 0; else fin = NULL;
    *reste = fin;
    return debut;
}

static char racine[PATH_MAX], ici[1024] = "/";
static u16 gestionnaire[17];                 /* 0 : défaut ; impair : ignoré */
static volatile sig_atomic_t en_attente;     /* masque des signaux reçus de l'hôte */
static u8 est_dossier[64];
static int trace;

/* ---------- chemins : le programme ne voit que le dossier « racine » ---------- */
static void normalise(const char *p, char *d)
{
    char tmp[2048], *mot, *s;
    snprintf(tmp, sizeof tmp, "%s/%s", *p == '/' ? "" : ici, p);
    strcpy(d, "");
    for (s = tmp; (mot = coupe(&s, "/"));) {
        if (!*mot || !strcmp(mot, ".")) continue;
        if (!strcmp(mot, "..")) { char *f = strrchr(d, '/'); if (f) *f = 0; continue; }
        if (strlen(d) + strlen(mot) + 2 < 1024) { strcat(d, "/"); strcat(d, mot); }
    }
    if (!*d) strcpy(d, "/");
}
static const char *hote(u16 a)
{
    static char tampons[2][PATH_MAX + 1024];
    static int k;
    char v7[512], n[1024];
    int i = 0;
    while (i < 511 && mem_d[(u16)(a + i)]) { v7[i] = mem_d[(u16)(a + i)]; i++; }
    v7[i] = 0;
    char *d = tampons[k ^= 1];
    if (!*v7) { strcpy(d, ""); return d; }
    normalise(v7, n);
    if (!strcmp(n, "/dev/null") || !strcmp(n, "/dev/tty")) strcpy(d, n);
    else snprintf(d, sizeof tampons[0], "%s%s", racine, n);
    return d;
}

/* ---------- chargement d'un a.out ---------- */
static u16 mot_fichier(const u8 *p) { return p[0] | p[1] << 8; }

static int charge(const char *chemin, int argc, char **argv, int envc, char **env)
{
    FILE *f = fopen(chemin, "rb");
    if (!f) return ENOENT;
    u8 e[16];
    static u8 image[1 << 18];
    if (fread(e, 1, 16, f) != 16) { fclose(f); return ENOEXEC; }
    u16 magic = mot_fichier(e), text = mot_fichier(e + 2), data = mot_fichier(e + 4),
        bss = mot_fichier(e + 6), entree = mot_fichier(e + 10);
    if (magic != 0407 && magic != 0410 && magic != 0411) { fclose(f); return ENOEXEC; }
    size_t n = fread(image, 1, (size_t)text + data, f);
    fclose(f);
    if (n != (size_t)text + data) return ENOEXEC;

    u32 base = magic == 0410 ? (text + 8191u) & ~8191u : magic == 0407 ? text : 0;
    if (base + data + bss > 0xF000) return ENOMEM;
    memset(mem_i, 0, sizeof mem_i);
    memset(mem_d, 0, sizeof mem_d);
    separes = magic == 0411;
    memcpy(separes ? mem_i : mem_d, image, text);
    memcpy(mem_d + base, image + text, data);
    brk_haut = (base + data + bss + 63) & ~63u;

    /* pile, comme le noyau V7 : les chaînes à la suite tout en haut (la première à une
       adresse paire, car crt0 écrit un mot juste avant), puis argc, argv, 0, env, 0 */
    u16 pa[128], pe[128];
    u32 total = 0;
    for (int i = 0; i < argc; i++) total += strlen(argv[i]) + 1;
    for (int i = 0; i < envc; i++) total += strlen(env[i]) + 1;
    total = (total + 1) & ~1u;
    if (total > 20000) return E2BIG;
    u16 haut = 0x10000 - 2 - total, p = haut;
    for (int i = 0; i < argc; i++) { pa[i] = p; strcpy((char *)mem_d + p, argv[i]); p += strlen(argv[i]) + 1; }
    for (int i = 0; i < envc; i++) { pe[i] = p; strcpy((char *)mem_d + p, env[i]); p += strlen(env[i]) + 1; }
    u16 sp = haut - 2 * (argc + envc + 3);
    pile_bas = (sp & ~63u) - 1024;
    memset(r, 0, sizeof r);
    N = Z = V = C = 0;
    r[6] = sp;
    r[7] = entree;
    ecrit_d(sp, argc); sp += 2;
    for (int i = 0; i < argc; i++) { ecrit_d(sp, pa[i]); sp += 2; }
    ecrit_d(sp, 0); sp += 2;
    for (int i = 0; i < envc; i++) { ecrit_d(sp, pe[i]); sp += 2; }
    ecrit_d(sp, 0);
    return 0;
}
