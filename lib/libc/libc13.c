/* terminfo : analyse du format source, format compile propre a ce systeme, tparm */
#include <libc.h>
#include <term.h>
#include <stdarg.h>
#include <fcntl.h>

TERMINAL *cur_term;
#define ANSI_COMMUN "am,msgr,cols#80,lines#24,bel=^G,cr=\\r,cud1=\\n,ind=\\n,ht=^I,cub1=^H," \
    "clear=\\E[H\\E[2J,cup=\\E[%i%p1%d;%p2%dH,home=\\E[H,el=\\E[K,el1=\\E[1K,ed=\\E[J," \
    "cuu1=\\E[A,cuf1=\\E[C,cuu=\\E[%p1%dA,cud=\\E[%p1%dB,cuf=\\E[%p1%dC,cub=\\E[%p1%dD," \
    "csr=\\E[%i%p1%d;%p2%dr,ri=\\EM,il1=\\E[L,dl1=\\E[M,il=\\E[%p1%dL,dl=\\E[%p1%dM,dch1=\\E[P,ich1=\\E[@," \
    "bold=\\E[1m,smul=\\E[4m,rmul=\\E[24m,rev=\\E[7m,smso=\\E[7m,rmso=\\E[27m,sgr0=\\E[m," \
    "hts=\\EH,tbc=\\E[3g,it#8,smacs=\\E(0,rmacs=\\E(B,acsc=``aaffgghhiijjkkllmmnnooqqssttuuvvwwxx~~++\\,\\,--..00," \
    "kf1=\\EOP,kf2=\\EOQ,kf3=\\EOR,kf4=\\EOS,kf5=\\E[15~,kf6=\\E[17~,kf7=\\E[18~,kf8=\\E[19~,kf9=\\E[20~,kf10=\\E[21~,kf11=\\E[23~,kf12=\\E[24~,sc=\\E7,rc=\\E8,kbs=\\177,kcuu1=\\E[A,kcud1=\\E[B,kcuf1=\\E[C,kcub1=\\E[D," \
    "khome=\\E[H,kend=\\E[F,kdch1=\\E[3~,kich1=\\E[2~,kpp=\\E[5~,knp=\\E[6~,"
static const char integres[] =
    "noyau|console de POSIX-NOYAU,lines#25,colors#8,pairs#64,setaf=\\E[3%p1%dm,setab=\\E[4%p1%dm,op=\\E[39;49m," ANSI_COMMUN "\n"
    "vt100|vt100-am|DEC VT100," ANSI_COMMUN "\n"
    "ansi|terminal ANSI,colors#8,pairs#64,setaf=\\E[3%p1%dm,setab=\\E[4%p1%dm,op=\\E[39;49m," ANSI_COMMUN "\n"
    "xterm|xterm-256color|xterm,colors#8,pairs#64,setaf=\\E[3%p1%dm,setab=\\E[4%p1%dm,op=\\E[39;49m,civis=\\E[?25l,cnorm=\\E[?25h,smcup=\\E[?1049h,rmcup=\\E[?1049l," ANSI_COMMUN "\n"
    "dumb|terminal sans commandes,am,cols#80,bel=^G,cr=\\r,cud1=\\n,ind=\\n,\n";

static int ajoute(TERMINAL *t, int type, const char *nom, const char *valeur)
{
    for (int i = 0; i < t->n; i++) if (!strcmp(t->c[i].nom, nom)) return 0;       /* la premiere valeur l'emporte */
    struct capacite *c = realloc(t->c, (t->n + 1) * sizeof *c);
    if (!c) return -1;
    t->c = c; c[t->n].type = type; c[t->n].nom = strdup(nom); c[t->n].valeur = strdup(valeur); t->n++;
    return 0;
}
/* sequences du format source : \E \n \r \t \b \f \s \^ \\ \, \: \0nn ^x ; \200 represente le caractere nul */
static const char *traduit(const char *p, char *d, int cap)
{
    int n = 0;
    while (*p && *p != ',' && *p != '\n' && n < cap - 1) {
        if (*p == '\\' && p[1]) {
            p++;
            int c = *p++;
            if (c == 'E' || c == 'e') c = 27; else if (c == 'n' || c == 'l') c = '\n'; else if (c == 'r') c = '\r';
            else if (c == 't') c = '\t'; else if (c == 'b') c = '\b'; else if (c == 'f') c = '\f'; else if (c == 's') c = ' ';
            else if (c >= '0' && c <= '7') { c -= '0'; for (int i = 0; i < 2 && *p >= '0' && *p <= '7'; i++) c = c * 8 + *p++ - '0'; if (!c) c = 128; }
            d[n++] = c;
        } else if (*p == '^' && p[1]) { d[n++] = p[1] == '?' ? 127 : p[1] & 31; p += 2; }
        else d[n++] = *p++;
    }
    d[n] = 0;
    return p;
}
/* une entree : la ligne des noms puis les capacites separees par des virgules, sur des lignes commencant par un blanc */
TERMINAL *__ti_analyse(const char *p, const char **suite, int *faute)
{
    static char v[512], nom[64];
    int ligne = 1;
    *faute = 0;
    while (*p == '#' || *p == '\n') { while (*p && *p != '\n') p++; if (*p) p++, ligne++; }
    if (!*p) { *suite = p; return NULL; }
    const char *f = strchr(p, ',');
    TERMINAL *t = calloc(1, sizeof *t);
    if (!t || !f || *p == ' ' || *p == '\t') { *faute = ligne; *suite = p + strlen(p); free(t); return NULL; }
    t->noms = strndup(p, f - p); t->fd = 1;
    p = f + 1;
    for (;;) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\n') {
            p++; ligne++;
            while (*p == '#') { while (*p && *p != '\n') p++; if (*p) p++, ligne++; }
            if (*p != ' ' && *p != '\t') break;                  /* entree suivante */
            continue;
        }
        if (!*p) break;
        int n = 0;
        while (*p && !strchr(",#=@ \t\n", *p) && n < 63) nom[n++] = *p++;
        nom[n] = 0;
        if (!n) { *faute = ligne; break; }
        if (*p == '#') { p++; n = 0; while (*p && *p != ',' && *p != '\n' && n < 20) v[n++] = *p++; v[n] = 0; if (nom[0] != '.') ajoute(t, 'n', nom, v); }
        else if (*p == '=') { p = traduit(p + 1, v, sizeof v); if (nom[0] != '.') ajoute(t, 's', nom, v); }
        else if (*p == '@') { p++; ajoute(t, '@', nom, ""); }
        else if (!strcmp(nom, "use")) *faute = ligne;
        else if (nom[0] != '.') ajoute(t, 'b', nom, "");
        if (!strcmp(nom, "use") && t->n && !strcmp(t->c[t->n - 1].nom, "use")) {     /* reprise d'une autre entree */
            char *autre = t->c[t->n - 1].valeur;
            TERMINAL *u = __ti_charge(autre);
            t->n--;
            if (!u) *faute = ligne;
            else { for (int i = 0; i < u->n; i++) ajoute(t, u->c[i].type, u->c[i].nom, u->c[i].valeur); del_curterm(u); }
        }
        if (*p == ',') p++;
        else if (*p && *p != '\n') { *faute = ligne; break; }
    }
    *suite = p;
    if (*faute) { del_curterm(t); return NULL; }
    return t;
}
static int porte_le_nom(const char *noms, const char *n)
{
    size_t l = strlen(n);
    for (const char *p = noms; ; p++) {
        if (!strncmp(p, n, l) && (p[l] == '|' || !p[l])) return 1;
        if (!(p = strchr(p, '|'))) return 0;
    }
}
/* format compile : "NTI1", les noms, puis pour chaque capacite son type, son nom et sa valeur, termines par des nuls */
TERMINAL *__ti_lit_compile(const char *ch)
{
    int f = open(ch, O_RDONLY);
    if (f < 0) return NULL;
    static char b[8192];
    ssize_t n = read(f, b, sizeof b - 1);
    close(f);
    if (n < 6 || memcmp(b, "NTI1", 4) || b[n - 1]) return NULL;
    TERMINAL *t = calloc(1, sizeof *t);
    if (!t) return NULL;
    char *p = b + 4, *fin = b + n;
    t->noms = strdup(p); t->fd = 1; p += strlen(p) + 1;
    while (p < fin) {
        char type = *p++, *c = p;
        if (p >= fin) break;
        p += strlen(p) + 1;
        if (p >= fin) break;
        ajoute(t, type, c, p); p += strlen(p) + 1;
    }
    return t;
}
static TERMINAL *lit_compile(const char *dossier, const char *nom)
{
    char ch[256];
    snprintf(ch, sizeof ch, "%s/%c/%s", dossier, nom[0], nom);
    return __ti_lit_compile(ch);
}
const char *__ti_source;
int __ti_environnement = 1;                 /* use_env() */
/* l'entree "nom" du fichier source en cours */
static TERMINAL *dans_la_source(const char *nom)
{
    static int profondeur;
    for (const char *p = __ti_source; p && *p; ) {
        if (*p != ' ' && *p != '\t' && *p != '#' && *p != '\n') {
            const char *v = strchr(p, ',');
            char noms[256];
            if (!v) break;
            snprintf(noms, sizeof noms, "%.*s", (int)(v - p), p);
            if (porte_le_nom(noms, nom)) {
                int faute; const char *s;
                if (profondeur > 16) return NULL;
                profondeur++;
                TERMINAL *t = __ti_analyse(p, &s, &faute);
                profondeur--;
                return t;
            }
        }
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    return NULL;
}
TERMINAL *__ti_charge(const char *nom)
{
    TERMINAL *t = NULL;
    const char *d = getenv("TERMINFO");
    if (!*nom || strchr(nom, '/')) return NULL;
    if (__ti_source && (t = dans_la_source(nom))) return t;
    if (d) t = lit_compile(d, nom);
    if (!t) t = lit_compile("/usr/share/terminfo", nom);
    for (const char *p = integres; !t && *p; ) {
        const char *fin = strchr(p, '\n'), *virgule = strchr(p, ',');
        char noms[128], *une;
        snprintf(noms, sizeof noms, "%.*s", (int)(virgule - p), p);
        if (porte_le_nom(noms, nom)) { int faute; const char *s; une = strndup(p, fin - p + 1); t = __ti_analyse(une, &s, &faute); free(une); break; }
        p = fin + 1;
    }
    return t;
}
int __ti_compile(TERMINAL *t, const char *dossier)
{
    for (const char *p = t->noms; p; ) {
        const char *b = strchr(p, '|');
        char nom[64], ch[256];
        snprintf(nom, sizeof nom, "%.*s", b ? (int)(b - p) : (int)strlen(p), p);
        int dernier_avec_blanc = !b && strchr(nom, ' ');          /* le dernier nom est un libelle */
        if (*nom && !strchr(nom, '/') && !dernier_avec_blanc) {
            mkdir(dossier, 0755);
            snprintf(ch, sizeof ch, "%s/%c", dossier, nom[0]);
            mkdir(ch, 0755);
            snprintf(ch, sizeof ch, "%s/%c/%s", dossier, nom[0], nom);
            int f = open(ch, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (f < 0) return -1;
            int bon = write(f, "NTI1", 4) == 4 && write(f, t->noms, strlen(t->noms) + 1) > 0;
            for (int i = 0; i < t->n && bon; i++) {
                if (t->c[i].type == '@') continue;
                bon = write(f, &t->c[i].type, 1) == 1 && write(f, t->c[i].nom, strlen(t->c[i].nom) + 1) > 0
                    && write(f, t->c[i].valeur, strlen(t->c[i].valeur) + 1) > 0;
            }
            if (close(f) || !bon) return -1;
        }
        p = b ? b + 1 : NULL;
    }
    return 0;
}

TERMINAL *set_curterm(TERMINAL *t) { TERMINAL *a = cur_term; cur_term = t; return a; }
int del_curterm(TERMINAL *t)
{
    if (!t) return ERR;
    for (int i = 0; i < t->n; i++) free(t->c[i].nom), free(t->c[i].valeur);
    free(t->c); free(t->noms);
    if (t == cur_term) cur_term = NULL;
    free(t);
    return OK;
}
static struct capacite *cherche(const char *nom)
{
    if (cur_term) for (int i = 0; i < cur_term->n; i++) if (!strcmp(cur_term->c[i].nom, nom)) return &cur_term->c[i];
    return NULL;
}
int tigetflag(const char *n) { struct capacite *c = cherche(n); return !c ? 0 : c->type == 'b' ? 1 : c->type == '@' ? 0 : -1; }
int tigetnum(const char *n) { struct capacite *c = cherche(n); return !c || c->type == '@' ? -1 : c->type == 'n' ? (int)strtol(c->valeur, NULL, 0) : -2; }
char *tigetstr(const char *n) { struct capacite *c = cherche(n); return !c || c->type == '@' ? NULL : c->type == 's' ? c->valeur : (char *)-1; }

static void regle_nombre(const char *nom, int v)
{
    char b[16];
    snprintf(b, sizeof b, "%d", v);
    struct capacite *c = cherche(nom);
    if (c) { free(c->valeur); c->valeur = strdup(b); c->type = 'n'; } else ajoute(cur_term, 'n', nom, b);
}
int setupterm(char *demande, int fd, int *erreur)
{
    const char *nom = demande;
    if (!nom) nom = getenv("TERM");
    if (!nom || !*nom) nom = "noyau";
    TERMINAL *t = __ti_charge(nom);
    if (!t) {
        if (erreur) { *erreur = 0; return ERR; }
        dprintf(2, "terminal inconnu : %s\n", nom); exit(1);
    }
    t->fd = fd;
    cur_term = t;
    /* la taille annoncee par le terminal, puis LINES et COLUMNS, l'emportent sur la description */
    struct winsize w;
    if (__ti_environnement && !tcgetwinsize(fd, &w) && w.ws_row && w.ws_col) regle_nombre("lines", w.ws_row), regle_nombre("cols", w.ws_col);
    const char *l = __ti_environnement ? getenv("LINES") : NULL, *c = __ti_environnement ? getenv("COLUMNS") : NULL;
    if (l && atoi(l) > 0) regle_nombre("lines", atoi(l));
    if (c && atoi(c) > 0) regle_nombre("cols", atoi(c));
    if (erreur) *erreur = 1;
    return OK;
}

/* les parametres sont des entiers ou des pointeurs vers des chaines (%s, %l) */
static char *instancie(const char *s, const long *donnes)
{
    static char r[1024];
    static long fixes[26];
    long p[9], pile[32], dyn[26] = { 0 };
    int n = 0, sp = 0;
    memcpy(p, donnes, sizeof p);
#define EMPILE(x) do { long x_ = (x); if (sp < 32) pile[sp++] = x_; } while (0)
#define DEPILE() (sp ? pile[--sp] : 0)
    if (!s) return NULL;
    while (*s && n < (int)sizeof r - 1) {
        if (*s != '%') { r[n++] = *s++; continue; }
        s++;
        char f[16] = "%"; int nf = 1;
        if (*s == ':') s++;                                              /* drapeaux - + */
        else if (*s == '+' || *s == '-') goto operateur;
        while (*s && strchr("-+# 0123456789.", *s) && nf < 10) f[nf++] = *s++;
        if (*s && strchr("doxXs", *s)) {
            if (*s != 's') f[nf++] = 'l';
            f[nf++] = *s; f[nf] = 0;
            long v = DEPILE();
            int k = *s == 's' ? snprintf(r + n, sizeof r - n, f, v ? (char *)v : "") : snprintf(r + n, sizeof r - n, f, v);
            n += k < (int)sizeof r - n ? k : (int)sizeof r - n - 1;
            s++;
            continue;
        }
    operateur:;
        int c = *s ? *s++ : 0;
        long a, b;
        switch (c) {
        case '%': r[n++] = '%'; break;
        case 'c': r[n++] = (char)DEPILE(); break;
        case 'p': if (*s >= '1' && *s <= '9') EMPILE(p[*s++ - '1']); break;
        case 'P': if (islower(*s)) dyn[*s - 'a'] = DEPILE(); else if (isupper(*s)) fixes[*s - 'A'] = DEPILE(); if (*s) s++; break;
        case 'g': if (islower(*s)) EMPILE(dyn[*s - 'a']); else if (isupper(*s)) EMPILE(fixes[*s - 'A']); if (*s) s++; break;
        case '\'': if (*s) EMPILE((unsigned char)*s++); if (*s == '\'') s++; break;
        case '{': a = 0; while (isdigit(*s)) a = a * 10 + *s++ - '0'; if (*s == '}') s++; EMPILE(a); break;
        case 'l': a = DEPILE(); EMPILE(a ? (long)strlen((char *)a) : 0); break;
        case 'i': p[0]++; p[1]++; break;
        case '!': EMPILE(!DEPILE()); break;
        case '~': EMPILE(~DEPILE()); break;
        case '+': case '-': case '*': case '/': case 'm': case '&': case '|': case '^': case '=': case '<': case '>': case 'A': case 'O':
            b = DEPILE(); a = DEPILE();
            EMPILE(c == '+' ? a + b : c == '-' ? a - b : c == '*' ? a * b : c == '/' ? (b ? a / b : 0) : c == 'm' ? (b ? a % b : 0)
                : c == '&' ? a & b : c == '|' ? a | b : c == '^' ? a ^ b : c == '=' ? a == b : c == '<' ? a < b : c == '>' ? a > b
                : c == 'A' ? a && b : a || b);
            break;
        case 't': case 'e':
            if (c == 't' && DEPILE()) break;
            /* sauter jusqu'au %e ou %; du meme niveau (apres un %e, seulement jusqu'au %;) */
            for (int prof = 0; *s; s++) {
                if (*s != '%' || !s[1]) continue;
                s++;
                if (*s == '?') prof++;
                else if (*s == ';') { if (!prof) { s++; break; } prof--; }
                else if (*s == 'e' && !prof && c == 't') { s++; break; }
            }
            break;
        }
    }
    r[n] = 0;
    return r;
}
char *tparm(const char *s, long a, long b, long c, long d, long e, long f, long g, long h, long i)
{
    long p[9] = { a, b, c, d, e, f, g, h, i };
    return instancie(s, p);
}
char *tiparm(const char *s, ...)
{
    long p[9];
    va_list ap;
    va_start(ap, s);
    for (int i = 0; i < 9; i++) p[i] = va_arg(ap, long);
    va_end(ap);
    return instancie(s, p);
}
int restartterm(char *nom, int fd, int *erreur)
{
    struct termios t;
    int a = !tcgetattr(fd, &t), r = setupterm(nom, fd, erreur);       /* le mode du terminal est conserve */
    if (a) tcsetattr(fd, TCSADRAIN, &t);
    return r;
}
/* les demandes de delai $<..> sont omises : les terminaux pris en charge n'en ont pas besoin */
int tputs(const char *s, int lignes, int (*ecrit)(int))
{
    if (!s || s == (char *)-1) return ERR;
    while (*s) {
        if (s[0] == '$' && s[1] == '<') { const char *f = strchr(s, '>'); if (f) { s = f + 1; continue; } }
        unsigned char c = *s++;
        ecrit(c == 128 ? 0 : c);
    }
    return OK;
}
static int un_car(int c) { char x = c; return write(cur_term ? cur_term->fd : 1, &x, 1) == 1 ? c : -1; }
int putp(const char *s) { fflush(stdout); return tputs(s, 1, un_car); }
