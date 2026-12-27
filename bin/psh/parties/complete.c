/* analyse et execute un texte complet ; renvoie le dernier statut */
static int parse_et_lance(const char *src, int silencieux)
{
    (void)silencieux;
    struct tok *s_toks = toks; int s_n = ntok, s_p = ptok;
    toks = NULL; ntok = 0; ptok = 0;
    incomplet = 0; erreur_syntaxe = 0;
    int st = 0;
    if (lex(src) < 0) { fprintf(stderr, "psh: erreur de syntaxe : guillemet ou document non ferme\n"); st = 2; }
    else {
        struct node *nd = liste(NULL);
        if (erreur_syntaxe || tk()->type != T_FIN) { fprintf(stderr, "psh: erreur de syntaxe\n"); st = 2; }
        else {
            /* chaque element de premier niveau est execute et son statut garde */
            st = run_node(nd);
        }
    }
    free(toks); toks = s_toks; ntok = s_n; ptok = s_p;
    statut = st; return st;
}
/* variante pour la boucle interactive : dit si le texte est incomplet */
static int complet(const char *src)
{
    struct tok *s_toks = toks; int s_n = ntok, s_p = ptok;
    toks = NULL; ntok = 0; ptok = 0; incomplet = 0; erreur_syntaxe = 0;
    int ok = 1;
    if (lex(src) < 0) ok = 0;
    else { liste(NULL); if (erreur_syntaxe && incomplet) ok = 0; }
    free(toks); toks = s_toks; ntok = s_n; ptok = s_p; return ok;
}


/* ---------------- historique et edition de ligne (mode interactif) ---------------- */
static char *hist_fichier(void) { static char p[4200]; char *h = get_var("HOME"); if (!h) return NULL; snprintf(p, sizeof p, "%s/.psh_history", h); return p; }
static void hist_ajoute(const char *l)
{
    size_t n = strlen(l); while (n && (l[n-1] == '\n' || l[n-1] == '\r')) n--;
    if (!n) return;
    char *c = strndup(l, n);
    if (hist_n && !strcmp(hist[hist_n-1], c)) { free(c); return; }
    if (hist_n == HIST_MAX) { free(hist[0]); memmove(hist, hist + 1, sizeof(char *) * (HIST_MAX - 1)); hist_n--; }
    hist[hist_n++] = c;
    char *f = hist_fichier(); if (f) { FILE *o = fopen(f, "a"); if (o) { fprintf(o, "%s\n", c); fclose(o); } }
}
static void hist_charge(void)
{
    char *f = hist_fichier(); if (!f) return; FILE *i = fopen(f, "r"); if (!i) return;
    char *l = NULL; size_t cap = 0; ssize_t r;
    while ((r = getline(&l, &cap, i)) > 0) { size_t n = (size_t)r; while (n && (l[n-1] == '\n' || l[n-1] == '\r')) n--; if (!n) continue;
        if (hist_n == HIST_MAX) { free(hist[0]); memmove(hist, hist + 1, sizeof(char *) * (HIST_MAX - 1)); hist_n--; }
        hist[hist_n++] = strndup(l, n); }
    free(l); fclose(i);
}
static int suite_utf8(char c) { return ((unsigned char)c & 0xC0) == 0x80; }   /* octet de suite : pas de colonne */
static size_t colonnes(const char *s, size_t n) { size_t k = 0; for (size_t i = 0; i < n; i++) if (!suite_utf8(s[i])) k++; return k; }
static size_t avant(const char *b, size_t pos) { if (pos) { pos--; while (pos && suite_utf8(b[pos])) pos--; } return pos; }
static size_t apres(const char *b, size_t len, size_t pos) { if (pos < len) { pos++; while (pos < len && suite_utf8(b[pos])) pos++; } return pos; }
static void efface(char *b, size_t *len, size_t de, size_t a) { memmove(b + de, b + a, *len - a + 1); *len -= a - de; }

/* invite : \u utilisateur, \h machine, \w dossier, \$ donne # pour root et $ sinon */
static const char *invite(const char *ps)
{
    static char o[4600]; size_t l = 0;
    for (; *ps && l < sizeof o - 1; ps++) {
        char tmp[4200]; const char *t = NULL;
        if (*ps == '\\' && ps[1]) {
            ps++;
            if (*ps == '$') t = geteuid() == 0 ? "#" : "$";
            else if (*ps == 'u') { t = get_var("USER"); if (!t) t = "?"; }
            else if (*ps == 'h') { if (gethostname(tmp, sizeof tmp)) tmp[0] = 0; tmp[255] = 0; tmp[strcspn(tmp, ".")] = 0; t = tmp; }
            else if (*ps == 'w') {
                if (!getcwd(tmp, sizeof tmp)) strcpy(tmp, "?");
                const char *h = get_var("HOME"); size_t hl = h ? strlen(h) : 0;
                if (hl > 1 && !strncmp(tmp, h, hl) && (!tmp[hl] || tmp[hl] == '/')) { tmp[hl - 1] = '~'; t = tmp + hl - 1; } else t = tmp;
            }
            else { tmp[0] = '\\'; tmp[1] = *ps; tmp[2] = 0; t = tmp; }
        }
        if (t) { while (*t && l < sizeof o - 1) o[l++] = *t++; } else o[l++] = *ps;
    }
    o[l] = 0; return o;
}

static void redessine(const char *prompt, const char *b, size_t len, size_t pos)
{
    size_t pl = colonnes(prompt, strlen(prompt));
    printf("\r%s%.*s\033[K\r", prompt, (int)len, b);
    if (pl + colonnes(b, pos)) printf("\033[%zuC", pl + colonnes(b, pos));
    fflush(stdout);
}
static void insere(char **b, size_t *cap, size_t *len, size_t *pos, const char *t, size_t n)
{
    if (*len + n + 2 > *cap) { *cap = *len + n + 256; *b = realloc(*b, *cap); }
    memmove(*b + *pos + n, *b + *pos, *len - *pos + 1); memcpy(*b + *pos, t, n); *pos += n; *len += n;
}
static void candidat(char ***l, int *n, const char *s)
{
    for (int i = 0; i < *n; i++) if (!strcmp((*l)[i], s)) return;
    *l = realloc(*l, sizeof **l * (size_t)(*n + 1)); (*l)[(*n)++] = strdup(s);
}
/* Tab : complete une commande (premier mot) ou un nom de fichier ; liste les choix s'il y en a plusieurs. */
static void complete(const char *prompt, char **b, size_t *cap, size_t *len, size_t *pos)
{
    size_t d = *pos;
    while (d && !(strchr(" \t|;&<>()", (*b)[d-1]) && !(d > 1 && (*b)[d-2] == '\\'))) d--;
    size_t k = d; while (k && ((*b)[k-1] == ' ' || (*b)[k-1] == '\t')) k--;
    int commande_ = !k || strchr("|;&(", (*b)[k-1]);
    char mot[4096]; size_t m = 0;
    for (size_t i = d; i < *pos && m < sizeof mot - 1; i++) { if ((*b)[i] == '\\' && i + 1 < *pos) i++; mot[m++] = (*b)[i]; }
    mot[m] = 0;
    char **l = NULL; int n = 0;
    if (commande_ && !strchr(mot, '/')) {
        static const char *bi[] = { "cd", "pwd", "exit", "export", "unset", "set", "shift", "read", "echo", "test", "true", "false", "source", "eval", "wait", "type", "history", NULL };
        for (int i = 0; bi[i]; i++) if (!strncmp(bi[i], mot, m)) candidat(&l, &n, bi[i]);
        for (struct fonc *f = fonctions; f; f = f->suiv) if (!strncmp(f->nom, mot, m)) candidat(&l, &n, f->nom);
        const char *path = get_var("PATH"); char *cp = strdup(path ? path : ""), *sv = NULL;
        for (char *dir = strtok_r(cp, ":", &sv); dir; dir = strtok_r(NULL, ":", &sv)) {
            DIR *r = opendir(dir); if (!r) continue;
            struct dirent *e; while ((e = readdir(r))) {
                if (strncmp(e->d_name, mot, m) || e->d_name[0] == '.') continue;
                char ch[4400]; snprintf(ch, sizeof ch, "%s/%s", dir, e->d_name); if (!access(ch, X_OK)) candidat(&l, &n, e->d_name);
            }
            closedir(r);
        }
        free(cp);
    } else {
        /* parcours du dossier : pas de glob, pour que les caracteres * ? [ du nom restent litteraux */
        char *sl = strrchr(mot, '/'); const char *fin = sl ? sl + 1 : mot; char dir[4200];
        const char *h = get_var("HOME");
        if (!sl) strcpy(dir, ".");
        else if (mot[0] == '~' && mot[1] == '/' && h) snprintf(dir, sizeof dir, "%s%.*s", h, (int)(sl - mot), mot + 1);
        else if (sl == mot) strcpy(dir, "/");
        else snprintf(dir, sizeof dir, "%.*s", (int)(sl - mot), mot);
        DIR *r = opendir(dir);
        if (r) {
            struct dirent *e; while ((e = readdir(r))) {
                if (strncmp(e->d_name, fin, strlen(fin)) || !strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || (e->d_name[0] == '.' && fin[0] != '.')) continue;
                char ch[8600]; struct stat st; snprintf(ch, sizeof ch, "%s/%s", dir, e->d_name);
                int rep_ = !stat(ch, &st) && S_ISDIR(st.st_mode);
                snprintf(ch, sizeof ch, "%.*s%s%s", (int)(fin - mot), mot, e->d_name, rep_ ? "/" : ""); candidat(&l, &n, ch);
            }
            closedir(r);
        }
    }
    if (!n) { putchar('\a'); fflush(stdout); return; }
    size_t c = strlen(l[0]);
    for (int i = 1; i < n; i++) { size_t j = 0; while (j < c && l[0][j] == l[i][j]) j++; c = j; }
    while (c && suite_utf8(l[0][c])) c--;
    if (c > m) {
        for (size_t i = m; i < c; i++) { if (strchr(" \t\n|&;()<>$`\\\"'*?[#", l[0][i])) insere(b, cap, len, pos, "\\", 1); insere(b, cap, len, pos, l[0] + i, 1); }
    }
    if (n == 1) { if (c && l[0][c-1] != '/') insere(b, cap, len, pos, " ", 1); }
    else if (c <= m) { putchar('\n'); for (int i = 0; i < n && i < 200; i++) printf("%s  ", l[i]); if (n > 200) printf("... (%d)", n); putchar('\n'); }
    for (int i = 0; i < n; i++) free(l[i]);
    free(l); redessine(prompt, *b, *len, *pos);
}
