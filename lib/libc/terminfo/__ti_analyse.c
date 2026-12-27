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
