/* jeux de calcul, de mots, de cartes et d'exploration */
#include "jeux.h"

JEU(arithmetic)
{
    int n = ac > 1 ? atoi(av[1]) : 20, justes = 0, faits = 0;
    time_t debut = time(NULL);
    for (int i = 0; i < n; i++) {
        int a = alea(11), b = alea(11), op = alea(3), r = op == 0 ? a + b : op == 1 ? a : a * b;
        if (op == 1) a += b, r = a - b;
        char t[64], q[64];
        snprintf(q, sizeof q, "%d %c %d = ", a, "+-x"[op], b);
        if (!demande(q, t, sizeof t)) break;
        faits++;
        if (atoi(t) == r && *t) justes++, puts("juste");
        else printf("non : %d\n", r);
    }
    printf("%d juste(s) sur %d en %ld s\n", justes, faits, (long)(time(NULL) - debut));
    return 0;
}

JEU(moo)
{
    (void)ac; (void)av;
    char secret[5] = "", t[64];
    for (int i = 0; i < 4; i++) {
        do secret[i] = '0' + alea(10);
        while (memchr(secret, secret[i], i));
    }
    puts("Quatre chiffres tous differents. taureau : bien place ; vache : mal place.");
    for (int essai = 1; demande("? ", t, sizeof t); essai++) {
        int taureaux = 0, vaches = 0;
        if (strlen(t) != 4 || strspn(t, "0123456789") != 4) { puts("quatre chiffres"); essai--; continue; }
        for (int i = 0; i < 4; i++) {
            if (t[i] == secret[i]) taureaux++;
            else if (strchr(secret, t[i])) vaches++;
        }
        printf("%d taureau(x), %d vache(s)\n", taureaux, vaches);
        if (taureaux == 4) { printf("trouve en %d essai(s)\n", essai); return 0; }
    }
    printf("c'etait %s\n", secret);
    return 0;
}

static const char *const mots[] = {
    "noyau", "processus", "memoire", "fichier", "dossier", "clavier", "terminal", "signal", "tampon", "compilateur",
    "pilote", "reseau", "horloge", "registre", "pointeur", "tableau", "boucle", "fonction", "variable", "bibliotheque",
    "montagne", "riviere", "fromage", "jardin", "bouteille", "fenetre", "voiture", "papillon", "chocolat", "parapluie",
    "lanterne", "caverne", "boussole", "voilier", "moulin", "tonnerre", "ecureuil", "framboise", "bibliotheque", "galaxie",
};
#define NMOTS (int)(sizeof mots / sizeof *mots)

JEU(hangman)
{
    (void)ac; (void)av;
    const char *m = mots[alea(NMOTS)];
    char dites[32] = "", t[64];
    int erreurs = 0;
    while (erreurs < 8) {
        int reste = 0;
        for (const char *c = m; *c; c++) {
            int vu = strchr(dites, *c) != NULL;
            putchar(vu ? *c : '-');
            reste += !vu;
        }
        printf("   (%d erreur(s) permise(s))\n", 8 - erreurs);
        if (!reste) { puts("gagne"); return 0; }
        if (!demande("lettre : ", t, sizeof t)) break;
        if (!isalpha((unsigned char)t[0]) || t[1] || strchr(dites, t[0])) { puts("une nouvelle lettre"); continue; }
        size_t n = strlen(dites);
        dites[n] = t[0]; dites[n + 1] = 0;
        if (!strchr(m, t[0])) erreurs++;
    }
    printf("perdu, le mot etait %s\n", m);
    return 0;
}

JEU(anagram)
{
    (void)ac; (void)av;
    const char *m = mots[alea(NMOTS)];
    char melange[32], t[64];
    strcpy(melange, m);
    for (int i = strlen(melange) - 1; i > 0; i--) {
        int j = alea(i + 1);
        char c = melange[i]; melange[i] = melange[j]; melange[j] = c;
    }
    printf("Remettre dans l'ordre : %s\n", melange);
    for (int i = 0; i < 5 && demande("mot : ", t, sizeof t); i++) {
        if (!strcmp(t, m)) { puts("gagne"); return 0; }
        printf("non ; il commence par %.*s\n", i + 1, m);
    }
    printf("c'etait %s\n", m);
    return 0;
}

static int paquet[52], sommet;
static void melange_paquet(void)
{
    for (int i = 0; i < 52; i++) paquet[i] = i;
    for (int i = 51; i > 0; i--) { int j = alea(i + 1), c = paquet[i]; paquet[i] = paquet[j]; paquet[j] = c; }
    sommet = 0;
}
static const char *const rangs[] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "V", "D", "R" };
static void montre_carte(int c) { printf(" %s%c", rangs[c % 13], "tkcp"[c / 13]); }
static int total(const int *m, int n)
{
    int s = 0, as = 0;
    for (int i = 0; i < n; i++) {
        int r = m[i] % 13 + 1;
        s += r > 10 ? 10 : r;
        as |= r == 1;
    }
    return as && s <= 11 ? s + 10 : s;
}
static void montre_main(const char *qui, const int *m, int n)
{
    printf("%s :", qui);
    for (int i = 0; i < n; i++) montre_carte(m[i]);
    printf("  (%d)\n", total(m, n));
}
JEU(bj)
{
    (void)ac; (void)av;
    int jetons = 100;
    char t[64];
    while (jetons > 0) {
        printf("jetons : %d\n", jetons);
        if (!demande("mise : ", t, sizeof t)) break;
        int mise = atoi(t), j[12], b[12], nj = 0, nb = 0;
        if (mise < 1 || mise > jetons) { puts("mise impossible"); continue; }
        melange_paquet();
        j[nj++] = paquet[sommet++]; b[nb++] = paquet[sommet++]; j[nj++] = paquet[sommet++];
        montre_main("banque", b, nb);
        montre_main("vous", j, nj);
        while (total(j, nj) < 21 && demande("carte (o/n) : ", t, sizeof t) && *t == 'o') {
            j[nj++] = paquet[sommet++];
            montre_main("vous", j, nj);
        }
        int v = total(j, nj);
        if (v <= 21) {
            while (total(b, nb) < 17) b[nb++] = paquet[sommet++];
            montre_main("banque", b, nb);
        }
        int w = total(b, nb);
        if (v > 21 || (w <= 21 && w > v)) jetons -= mise, puts("la banque gagne");
        else if (w == v) puts("egalite");
        else jetons += mise, puts("vous gagnez");
    }
    printf("vous partez avec %d jetons\n", jetons);
    return 0;
}

static const struct { const char *q, *r; } questions[] = {
    { "Combien de bits dans un octet ?", "8" }, { "Quel appel systeme cree un processus ?", "fork" },
    { "Numero de processus du premier programme ?", "1" }, { "Capitale de l'Italie ?", "rome" },
    { "Combien font 2 puissance 10 ?", "1024" }, { "Quelle commande change de dossier ?", "cd" },
    { "Capitale du Japon ?", "tokyo" }, { "Combien de secondes dans une heure ?", "3600" },
    { "Signal qui ne peut pas etre attrape, avec SIGSTOP ?", "sigkill" }, { "Combien de cotes a un hexagone ?", "6" },
    { "Plus grande planete du systeme solaire ?", "jupiter" }, { "Base du systeme hexadecimal ?", "16" },
};
JEU(quiz)
{
    int n = sizeof questions / sizeof *questions, justes = 0, faits = 0, ordre[32];
    int voulu = ac > 1 ? atoi(av[1]) : 5;
    for (int i = 0; i < n; i++) ordre[i] = i;
    char t[128];
    for (int i = 0; i < n && i < voulu; i++) {
        int j = i + alea(n - i), k = ordre[j];
        ordre[j] = ordre[i];
        printf("%s\n", questions[k].q);
        if (!demande("reponse : ", t, sizeof t)) break;
        faits++;
        if (!strcmp(t, questions[k].r)) justes++, puts("juste");
        else printf("non : %s\n", questions[k].r);
    }
    printf("%d juste(s) sur %d\n", justes, faits);
    return 0;
}

JEU(fortune)
{
    (void)ac; (void)av;
    static const char *const f[] = {
        "Un test qui echoue vaut mieux qu'un doute qui dure.",
        "Lire le message d'erreur en entier fait gagner une heure.",
        "Le bogue se cache la ou personne n'a voulu regarder.",
        "Sauvegarder avant, regretter moins apres.",
        "Une petite modification merite aussi un essai.",
        "Le commentaire le plus utile dit pourquoi.",
        "Ce qui marche par hasard casse par hasard.",
        "Qui nomme bien ses variables relit sans peine.",
        "La pause cafe resout parfois ce que le debogueur ignore.",
        "Un fichier efface se souvient rarement de revenir.",
    };
    puts(f[alea(sizeof f / sizeof *f)]);
    return 0;
}

JEU(maze)
{
    int l = ac > 1 ? atoi(av[1]) : 24, h = ac > 2 ? atoi(av[2]) : 10;
    if (l < 2 || l > 100 || h < 2 || h > 100) { puts("usage: maze [largeur hauteur]"); return 2; }
    static char g[202][202];
    static int pile[10000][2];
    int n = 0;
    memset(g, '#', sizeof g);
    pile[n][0] = 1; pile[n][1] = 1; n++;
    g[1][1] = ' ';
    while (n) {
        int x = pile[n - 1][0], y = pile[n - 1][1], v[4][2], k = 0;
        static const int d[4][2] = { { 2, 0 }, { -2, 0 }, { 0, 2 }, { 0, -2 } };
        for (int i = 0; i < 4; i++) {
            int a = x + d[i][0], b = y + d[i][1];
            if (a > 0 && a < 2 * l && b > 0 && b < 2 * h && g[b][a] == '#') v[k][0] = a, v[k][1] = b, k++;
        }
        if (!k) { n--; continue; }
        int i = alea(k);
        g[(y + v[i][1]) / 2][(x + v[i][0]) / 2] = ' ';
        g[v[i][1]][v[i][0]] = ' ';
        pile[n][0] = v[i][0]; pile[n][1] = v[i][1]; n++;
    }
    g[0][1] = ' ';
    g[2 * h][2 * l - 1] = ' ';
    for (int y = 0; y <= 2 * h; y++) printf("%.*s\n", 2 * l + 1, g[y]);
    return 0;
}

/* le texte des arguments, ou une ligne lue */
static void texte(int ac, char **av, char *t, size_t max)
{
    size_t n = 0;
    t[0] = 0;
    for (int i = 1; i < ac && n < max - 1; i++) n += snprintf(t + n, max - n, "%s%s", i > 1 ? " " : "", av[i]);
    if (ac < 2 && fgets(t, max, stdin)) t[strcspn(t, "\n")] = 0;
}
/* une carte perforee : lignes 12, 11, puis 0 a 9 */
JEU(bcd)
{
    char t[65];
    texte(ac, av, t, sizeof t);
    int n = strlen(t);
    static const int lignes[12] = { 12, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    for (int i = 0; i < n; i++) t[i] = toupper((unsigned char)t[i]);
    printf(" %s\n", t);
    for (int l = 0; l < 12; l++) {
        int v = lignes[l];
        printf("|");
        for (int i = 0; i < n; i++) {
            char c = t[i];
            int zone = -1, chiffre = -1;
            if (c >= '0' && c <= '9') chiffre = c - '0';
            else if (c >= 'A' && c <= 'I') zone = 12, chiffre = c - 'A' + 1;
            else if (c >= 'J' && c <= 'R') zone = 11, chiffre = c - 'J' + 1;
            else if (c >= 'S' && c <= 'Z') zone = 0, chiffre = c - 'S' + 2;
            putchar(v == zone || v == chiffre ? '#' : v > 9 ? ' ' : '0' + v);
        }
        printf("|\n");
    }
    return 0;
}
/* un ruban de papier a huit trous, avec la piste d'entrainement entre le 3e et le 4e */
JEU(ppt)
{
    char t[256];
    texte(ac, av, t, sizeof t);
    puts("___________");
    for (unsigned char *s = (unsigned char *)t; *s; s++) {
        putchar('|');
        for (int b = 7; b >= 0; b--) {
            putchar(*s >> b & 1 ? 'o' : ' ');
            if (b == 3) putchar('.');
        }
        puts("|");
    }
    puts("___________");
    return 0;
}

/* la peche aux familles : quatre cartes de meme rang font une famille */
static int prend(int *m, int r) { int n = m[r]; m[r] = 0; return n; }
static void familles(int *m, int *points, const char *qui)
{
    for (int r = 0; r < 13; r++) if (m[r] == 4) { m[r] = 0; (*points)++; printf("%s : famille de %s\n", qui, rangs[r]); }
}
static int cartes(const int *m) { int n = 0; for (int r = 0; r < 13; r++) n += m[r]; return n; }
JEU(fish)
{
    (void)ac; (void)av;
    int main_[2][13] = { { 0 } }, points[2] = { 0, 0 }, vu[13] = { 0 }, tour = 0;
    melange_paquet();
    for (int i = 0; i < 14; i++) main_[i % 2][paquet[sommet++] % 13]++;
    puts("Demandez un rang (A 2..10 V D R) que vous avez.");
    while (points[0] + points[1] < 13) {
        int *moi = main_[tour], *lui = main_[!tour], r = -1;
        const char *qui = tour ? "ordinateur" : "vous";
        familles(moi, &points[tour], qui);
        if (!cartes(moi)) {
            if (sommet < 52) moi[paquet[sommet++] % 13]++;
            else { tour = !tour; continue; }
        }
        if (!tour) {
            char t[64];
            printf("votre main :");
            for (int i = 0; i < 13; i++) for (int k = 0; k < main_[0][i]; k++) printf(" %s", rangs[i]);
            printf("   (familles %d contre %d)\n", points[0], points[1]);
            if (!demande("rang : ", t, sizeof t)) break;
            for (int i = 0; i < 13; i++) if (!strcasecmp(t, rangs[i])) r = i;
            if (r < 0 || !moi[r]) { puts("demandez un rang de votre main"); continue; }
            vu[r] = 1;
        } else {
            for (int i = 0; i < 13; i++) if (moi[i] && vu[i]) r = i;          /* ce que vous avez demande */
            if (r < 0) do r = alea(13); while (!moi[r]);
            else vu[r] = 0;
            printf("l'ordinateur demande : %s\n", rangs[r]);
        }
        int n = prend(lui, r);
        if (n) { moi[r] += n; printf("%s prend %d carte(s)\n", qui, n); familles(moi, &points[tour], qui); continue; }
        puts("pioche !");
        if (sommet < 52) {
            int c = paquet[sommet++] % 13;
            moi[c]++;
            if (!tour) printf("vous piochez : %s\n", rangs[c]);
            familles(moi, &points[tour], qui);
            if (c == r) continue;
        }
        tour = !tour;
    }
    printf("familles : vous %d, ordinateur %d\n", points[0], points[1]);
    return 0;
}

/* La grotte. Seize salles reliees comme les sommets d'un hypercube : quatre galeries chacune.
   Il faut trouver la lampe de cristal et la rapporter a l'entree (salle 0). Un gouffre se sent
   au courant d'air, la taupe geante s'entend gratter. Trois cailloux permettent de l'attirer. */
JEU(grotte)
{
    (void)ac; (void)av;
    int gouffre[2], lampe, taupe, ou = 0, porte = 0, cailloux = 3;
    gouffre[0] = 3 + 4 * alea(3);                                             /* 3, 7 ou 11 */
    gouffre[1] = 12 + 2 * alea(2);                                            /* 12 ou 14 */
    do lampe = 1 + alea(15); while (lampe == gouffre[0] || lampe == gouffre[1]);
    do taupe = 5 + alea(11); while (taupe == gouffre[0] || taupe == gouffre[1]);
    puts("LA GROTTE. Rapportez la lampe de cristal a l'entree, salle 0.");
    puts("Commandes : un numero de salle voisine, c <salle> pour lancer un caillou, fin.");
    for (;;) {
        int air = 0, gratte = 0;
        printf("salle %d ; galeries vers", ou);
        for (int b = 1; b < 16; b <<= 1) {
            int v = ou ^ b;
            printf(" %d", v);
            air |= v == gouffre[0] || v == gouffre[1];
            gratte |= v == taupe;
        }
        putchar('\n');
        if (air) puts("un courant d'air froid");
        if (gratte) puts("on entend gratter");
        char t[64];
        if (!demande("> ", t, sizeof t)) return 0;
        int lance = t[0] == 'c', v = atoi(t + (lance ? 1 : 0)), d = v ^ ou;
        if ((!lance && !isdigit((unsigned char)t[0])) || v < 0 || v > 15 || !d || (d & (d - 1))) { puts("pas de galerie par la"); continue; }
        if (lance) {
            if (!cailloux) { puts("plus de caillou"); continue; }
            printf("clac ! encore %d caillou(x)\n", --cailloux);
            /* la taupe vient vers le bruit si elle n'en est pas trop loin */
            int e = taupe ^ v;
            int f = e & (e - 1);                          /* e sans son premier bit */
            if (e && !(f & (f - 1))) taupe ^= e & -e;
        } else {
            ou = v;
            if (ou == gouffre[0] || ou == gouffre[1]) { puts("vous tombez dans un gouffre. perdu"); return 0; }
        }
        if (ou == taupe) { puts("la taupe geante vous bouscule et vous ensevelit. perdu"); return 0; }
        if (ou == lampe && !porte) { porte = 1; lampe = -1; puts("la lampe de cristal ! retournez a l'entree."); }
        if (porte && !ou) { puts("vous sortez avec la lampe. gagne"); return 0; }
    }
}
