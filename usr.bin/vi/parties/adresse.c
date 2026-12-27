/* ---------- touches ---------- */
static int file_t[4096], nfile_t, tete_t;           /* touches a rejouer */
static int enregistre[4096], nenr, rejoue_prof;
static int fin_entree;
static int touche(void)
{
    int c;
    if (tete_t < nfile_t) c = file_t[tete_t++];
    else {
        tete_t = nfile_t = 0; rejoue_prof = 0;
        do c = getch(); while (c == ERR && errno == EINTR && !interrompu);
        if (c == ERR) {
            if (interrompu) c = 3;
            else if (++fin_entree > 3) { endwin(); exit(modifie ? 1 : 0); }     /* entree fermee */
            else c = 27;
        }
    }
    if (nenr < 4096) enregistre[nenr++] = c;
    return c;
}
static void pousse(const int *t, int n)
{
    if (++rejoue_prof > 100 || n + nfile_t - tete_t > 4096) { nfile_t = tete_t = 0; refus("repetition trop longue"); return; }
    memmove(file_t + n, file_t + tete_t, (nfile_t - tete_t) * sizeof *file_t);
    memcpy(file_t, t, n * sizeof *t);
    nfile_t += n - tete_t; tete_t = 0;
}

/* ---------- ex ---------- */
static char dernier_motif[256], dernier_remplacement[256], dernier_filtre[256];
static void execute_ex(char *);
static int lit_ligne_ex(char *, int, int);
static int compile(regex_t *r, const char *m)
{
    if (*m) snprintf(dernier_motif, sizeof dernier_motif, "%s", m);
    if (!dernier_motif[0]) { refus("pas de motif precedent"); return -1; }
    if (regcomp(r, dernier_motif, o_ic ? REG_ICASE : 0)) { refus("motif incorrect"); return -1; }
    return 0;
}
/* la ligne suivante ou precedente qui contient le motif */
static int cherche_ligne(const char *m, int depuis, int sens)
{
    regex_t r;
    if (compile(&r, m)) return -1;
    int l = depuis, trouve = -1;
    for (int k = 0; k < nb; k++) {
        l += sens;
        if (l >= nb) { if (!o_ws) break; l = 0; }
        if (l < 0) { if (!o_ws) break; l = nb - 1; }
        if (!regexec(&r, T[l].s, 0, NULL, 0)) { trouve = l; break; }
    }
    regfree(&r);
    if (trouve < 0) refus("motif introuvable");
    return trouve;
}
static const char *lit_motif(const char *p, int delim, char *m, int cap_m)
{
    int n = 0;
    while (*p && *p != delim && n < cap_m - 2) {
        if (*p == '\\' && p[1]) { if (p[1] != delim) m[n++] = '\\'; p++; }
        m[n++] = *p++;
    }
    m[n] = 0;
    if (*p == delim) p++;
    return p;
}
/* une adresse : rend 1 et la ligne (a partir de 1) si "p" en commence une */
static int adresse(const char **p, int courante, int *v)
{
    const char *s = *p;
    int a = courante, vu = 1;
    while (*s == ' ') s++;
    if (*s == '.') s++;
    else if (*s == '$') a = nb, s++;
    else if (isdigit(*s)) a = strtol(s, (char **)&s, 10);
    else if (*s == '\'' && islower(s[1])) {
        a = -1;
        for (int i = 0; i < nb; i++) if (T[i].marques & (1u << (s[1] - 'a'))) a = i + 1;
        if (a < 0) { refus("marque absente"); a = courante; }
        s += 2;
    } else if (*s == '/' || *s == '?') {
        char m[256]; int d = *s;
        s = lit_motif(s + 1, d, m, sizeof m);
        int l = cherche_ligne(m, courante - 1, d == '/' ? 1 : -1);
        a = l < 0 ? courante : l + 1;
    } else vu = 0;
    for (;;) {
        while (*s == ' ') s++;
        if (*s != '+' && *s != '-') break;
        int sg = *s++ == '+' ? 1 : -1;
        a += sg * (isdigit(*s) ? (int)strtol(s, (char **)&s, 10) : 1);
        vu = 1;
    }
    *p = s; *v = a;
    return vu;
}
