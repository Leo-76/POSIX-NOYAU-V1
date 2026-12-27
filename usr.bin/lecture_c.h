/* lecture d'un source C, pour cflow, ctags et cxref. Le preprocesseur n'est pas execute :
   les deux branches d'un #if sont lues et les macros ne sont pas developpees. */
typedef struct { char genre; int ligne; char *s; } Jeton;       /* genre : i(dent), n(ombre ou chaine), p(onctuation), d(efine), D (define a arguments) */
static Jeton *jetons;
static int nj, capj;
static char **lignes_src;
static int nls;
static void *mem(void *p, size_t n) { if (!(p = realloc(p, n ? n : 1))) { fputs("memoire insuffisante\n", stderr); exit(1); } return p; }
static char *copie(const char *s, size_t n) { char *d = mem(NULL, n + 1); memcpy(d, s, n); d[n] = 0; return d; }
static void jeton(int genre, int ligne, const char *s, size_t n)
{
    if (nj == capj) jetons = mem(jetons, (capj = capj * 2 + 512) * sizeof *jetons);
    jetons[nj++] = (Jeton){ genre, ligne, copie(s, n) };
}
static int mot_cle(const char *s)
{
    static const char *m[] = { "auto", "break", "case", "char", "const", "continue", "default", "do", "double", "else", "enum", "extern", "float",
        "for", "goto", "if", "inline", "int", "long", "register", "restrict", "return", "short", "signed", "sizeof", "static", "struct", "switch",
        "typedef", "union", "unsigned", "void", "volatile", "while", "_Alignof", "_Alignas", "_Bool", "_Complex", "_Static_assert", "_Noreturn",
        "_Generic", "__attribute__", "__asm__", "asm", "defined", 0 };
    for (int i = 0; m[i]; i++) if (!strcmp(m[i], s)) return 1;
    return 0;
}
static int lit_source(const char *nom)
{
    FILE *f = strcmp(nom, "-") ? fopen(nom, "r") : stdin;
    if (!f) return -1;
    size_t n = 0, cap = 4096, k;
    char *t = mem(NULL, cap);
    while ((k = fread(t + n, 1, cap - n - 1, f)) > 0) if ((n += k) + 1 >= cap) t = mem(t, cap *= 2);
    t[n] = 0;
    if (f != stdin) fclose(f);
    nj = 0; nls = 0;
    for (char *s = t; *s; ) {
        char *e = strchr(s, '\n');
        size_t l = e ? (size_t)(e - s) : strlen(s);
        lignes_src = mem(lignes_src, (nls + 1) * sizeof *lignes_src);
        lignes_src[nls++] = copie(s, l);
        s += l + (e != NULL);
    }
    int ligne = 1, debut = 1, directive = 0;
    for (char *p = t; *p; ) {
        if (*p == '\n') { ligne++; p++; debut = 1; directive = 0; continue; }
        if (*p == '\\' && p[1] == '\n') { ligne++; p += 2; continue; }
        if (isspace((unsigned char)*p)) { p++; continue; }
        if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; continue; }
        if (p[0] == '/' && p[1] == '*') { for (p += 2; *p && !(p[0] == '*' && p[1] == '/'); p++) if (*p == '\n') ligne++; if (*p) p += 2; continue; }
        if (*p == '#' && debut) {
            p++;
            while (*p == ' ' || *p == '\t') p++;
            if (!strncmp(p, "define", 6)) {
                p += 6;
                while (*p == ' ' || *p == '\t') p++;
                char *d = p;
                while (isalnum((unsigned char)*p) || *p == '_') p++;
                if (p > d) jeton(*p == '(' ? 'D' : 'd', ligne, d, p - d);
                if (*p == '(') while (*p && *p != ')' && *p != '\n') p++;
                if (*p == ')') p++;
            }
            directive = 1;
            /* le reste de la directive est ignore */
            while (*p && *p != '\n') { if (*p == '\\' && p[1] == '\n') { ligne++; p++; } else if (p[0] == '/' && p[1] == '*') break; p++; }
            continue;
        }
        debut = 0;
        (void)directive;
        char *d = p;
        if (*p == '"' || *p == '\'') {
            char g = *p++;
            while (*p && *p != g && *p != '\n') p += *p == '\\' && p[1] ? 2 : 1;
            if (*p == g) p++;
            jeton('n', ligne, d, p - d);
        } else if (isalpha((unsigned char)*p) || *p == '_') {
            while (isalnum((unsigned char)*p) || *p == '_') p++;
            jeton('i', ligne, d, p - d);
        } else if (isdigit((unsigned char)*p)) {
            while (isalnum((unsigned char)*p) || *p == '.') p++;
            jeton('n', ligne, d, p - d);
        } else {
            p += (p[0] == '-' && p[1] == '>') || (p[0] == '=' && p[1] == '=') || (p[0] == '!' && p[1] == '=') || (p[0] == '<' && p[1] == '=')
                || (p[0] == '>' && p[1] == '=') || (p[0] == '+' && p[1] == '+') || (p[0] == '-' && p[1] == '-') ? 2 : 1;
            jeton('p', ligne, d, p - d);
        }
    }
    free(t);
    jeton('p', ligne, "", 0);
    return 0;
}
static int est_(int i, const char *s) { return i >= 0 && i < nj && jetons[i].genre == 'p' && !strcmp(jetons[i].s, s); }
/* la fermante qui repond a l'ouvrante en i */
static int saute(int i)
{
    const char *o = jetons[i].s, *f = *o == '(' ? ")" : *o == '{' ? "}" : "]";
    int n = 0;
    for (; i < nj - 1; i++) { if (est_(i, o)) n++; else if (est_(i, f) && !--n) return i; }
    return nj - 1;
}

/* ce que l'analyse rencontre : genre 'f' fonction, 'p' prototype, 'v' variable, 't' typedef, 'm' macro, 's' etiquette de structure,
   'c' appel, 'r' autre emploi ; "def" vaut 1 a la definition */
typedef void Voit(int genre, const char *nom, int ligne, int def, const char *fonction, const char *type);
static char **types_connus;
static int ntc;
static int est_type_nom(const char *s) { for (int i = 0; i < ntc; i++) if (!strcmp(types_connus[i], s)) return 1; return 0; }
static void corps(int i, int fin, const char *fonction, Voit *voit)
{
    for (; i < fin; i++) {
        if (jetons[i].genre != 'i' || mot_cle(jetons[i].s)) continue;
        int membre = est_(i - 1, ".") || est_(i - 1, "->");
        int etiquette = i && jetons[i - 1].genre == 'i' && (!strcmp(jetons[i - 1].s, "struct") || !strcmp(jetons[i - 1].s, "union") || !strcmp(jetons[i - 1].s, "enum"));
        if (membre) continue;
        if (etiquette) { voit('s', jetons[i].s, jetons[i].ligne, est_(i + 1, "{"), fonction, ""); continue; }
        if (est_(i + 1, "(") && !est_type_nom(jetons[i].s)) voit('c', jetons[i].s, jetons[i].ligne, 0, fonction, "");
        else {
            /* une declaration locale : precedee d'un type */
            int j = i - 1;
            while (j >= 0 && est_(j, "*")) j--;
            int decl = j >= 0 && jetons[j].genre == 'i' && (est_type_nom(jetons[j].s) || !strcmp(jetons[j].s, "int") || !strcmp(jetons[j].s, "char")
                || !strcmp(jetons[j].s, "long") || !strcmp(jetons[j].s, "short") || !strcmp(jetons[j].s, "unsigned") || !strcmp(jetons[j].s, "double")
                || !strcmp(jetons[j].s, "float") || !strcmp(jetons[j].s, "void"));
            voit('r', jetons[i].s, jetons[i].ligne, decl, fonction, "");
        }
    }
}
static char *texte_type(int de, int a)
{
    size_t n = 1;
    for (int i = de; i < a; i++) n += strlen(jetons[i].s) + 1;
    char *t = mem(NULL, n);
    *t = 0;
    for (int i = de; i < a; i++) { if (*t && jetons[i].genre == 'i') strcat(t, " "); else if (*t && est_(i, "*") && jetons[i - 1].genre == 'i') strcat(t, " "); strcat(t, jetons[i].s); }
    return t;
}
static void analyse(Voit *voit)
{
    int i = 0;
    while (i < nj - 1) {
        if (jetons[i].genre == 'd' || jetons[i].genre == 'D') { voit('m', jetons[i].s, jetons[i].ligne, jetons[i].genre == 'D' ? 2 : 1, "", ""); i++; continue; }
        /* une declaration externe, jusqu'a ";" ou au corps d'une fonction */
        int debut = i, td = 0, ext = 0, egal = 0, j = i, nom = -1, fonction = 0, specif = -1;
        for (; j < nj - 1; j++) {
            Jeton *x = &jetons[j];
            if (x->genre == 'd' || x->genre == 'D') { voit('m', x->s, x->ligne, x->genre == 'D' ? 2 : 1, "", ""); continue; }
            if (x->genre == 'i') {
                if (!strcmp(x->s, "typedef")) td = 1;
                else if (!strcmp(x->s, "extern")) ext = 1;
                else if (!strcmp(x->s, "__attribute__") && est_(j + 1, "(")) j = saute(j + 1);
                else if (!strcmp(x->s, "struct") || !strcmp(x->s, "union") || !strcmp(x->s, "enum")) {
                    int k = j + 1;
                    if (jetons[k].genre == 'i') { voit('s', jetons[k].s, jetons[k].ligne, est_(k + 1, "{"), "", ""); k++; }
                    if (est_(k, "{")) k = saute(k); else k--;
                    j = k;
                } else if (!egal && !mot_cle(x->s) && !fonction) {
                    nom = j;
                    if (est_(j + 1, "(") && !est_(j + 2, "*")) { fonction = 1; j = saute(j + 1); }
                } else if (egal && !mot_cle(x->s)) voit(est_(j + 1, "(") ? 'c' : 'r', x->s, x->ligne, 0, "", "");
                continue;
            }
            if (est_(j, "(") && est_(j + 1, "*") && !egal) {           /* pointeur de fonction */
                int f = saute(j);
                for (int k = j + 2; k < f; k++) if (jetons[k].genre == 'i' && !mot_cle(jetons[k].s)) { nom = k; fonction = 0; break; }
                j = f;
                if (est_(j + 1, "(")) j = saute(j + 1);
                continue;
            }
            if (est_(j, "=")) egal = 1;
            else if (est_(j, "[")) j = saute(j);
            else if (est_(j, "(")) { if (!egal) j = saute(j); }
            else if (est_(j, "{")) {
                if (fonction && !egal) break;
                for (int k = j; k < saute(j); k++) if (jetons[k].genre == 'i' && !mot_cle(jetons[k].s) && !est_(k - 1, ".")) voit('r', jetons[k].s, jetons[k].ligne, 0, "", "");
                j = saute(j);
            } else if (est_(j, ",") || est_(j, ";")) {
                if (nom >= 0) {
                    /* les specificateurs sont communs aux noms d'une meme declaration */
                    int k = nom;
                    while (k > debut && (est_(k - 1, "*") || est_(k - 1, "("))) k--;
                    if (specif < 0) specif = k;
                    char *t = texte_type(debut, specif);
                    if (est_(nom - 1, "*")) { t = mem(t, strlen(t) + 3); strcat(t, " *"); }
                    if (td) {
                        types_connus = mem(types_connus, (ntc + 1) * sizeof *types_connus);
                        types_connus[ntc++] = jetons[nom].s;
                        voit('t', jetons[nom].s, jetons[nom].ligne, 1, "", t);
                    } else if (fonction) voit('p', jetons[nom].s, jetons[nom].ligne, 0, "", t);
                    else voit('v', jetons[nom].s, jetons[nom].ligne, !ext, "", t);
                    free(t);
                }
                nom = -1; egal = 0; fonction = 0;
                if (est_(j, ";")) break;
            }
        }
        if (j < nj - 1 && est_(j, "{") && fonction && nom >= 0) {
            int f = saute(j);
            char *t = texte_type(debut, nom);
            voit('f', jetons[nom].s, jetons[nom].ligne, 1, "", t);
            free(t);
            corps(nom + 1, f, jetons[nom].s, voit);
            i = f + 1;
        } else i = j + 1;
    }
}
