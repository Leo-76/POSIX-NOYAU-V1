/* less [-EFiNS] [fichier...] : lit un texte page par page, en avant comme en arriere.
   q quitter, espace/f et b page, j/k ou fleches ligne, d/u demi-page, g/G debut et fin,
   /texte et ?texte chercher, n et N suite de la recherche, :n et :p fichier suivant, precedent.
   Sur autre chose qu'un terminal, recopie l'entree. */
#include "libc.h"

static int numeros, coupe, casse, a_la_fin, une_page;
static char *texte;                              /* le fichier courant, en memoire */
static size_t taille;
static struct rangee { size_t debut; int longueur; long ligne; int suite; } *r;
static long nr, place;
static int hauteur = 24, largeur = 80, tty = -1;
static struct termios avant;
static int brut;
static char recherche[128], message[96];
static int sens = 1;

static void rends(void) { if (brut) tcsetattr(tty, TCSAFLUSH, &avant), brut = 0; }
static void sortir(int s) { rends(); _exit(128 + s); }
static void memoire(void) { rends(); dprintf(2, "less: plus assez de memoire\n"); exit(1); }

static int charge(const char *nom)
{
    int fd = strcmp(nom, "-") ? open(nom, O_RDONLY) : 0;
    if (fd < 0) return -1;
    size_t n = 0, cap = 4096;
    char *t = malloc(cap);
    ssize_t k = 0;
    while (t && (k = read(fd, t + n, cap - n)) > 0) {
        n += k;
        if (n == cap) { if (cap >= 8u << 20) break; char *u = realloc(t, cap *= 2); if (!u) free(t); t = u; }
    }
    if (fd) close(fd);
    if (!t) memoire();
    if (k < 0) { free(t); return -1; }
    free(texte);
    texte = t; taille = n;
    return 0;
}

/* largeur a l'ecran d'un octet a la colonne c */
static int large(unsigned char x, int c)
{
    if (x == '\t') return 8 - c % 8;
    if (x < 32 || x == 127) return 2;
    return (x & 0xC0) == 0x80 ? 0 : 1;            /* suite d'un caractere UTF-8 */
}

/* decoupe en rangees d'ecran */
static void decoupe(void)
{
    long cap = 256, ligne = 1;
    free(r);
    r = malloc(cap * sizeof *r);
    nr = 0;
    int utile = largeur - (numeros ? 8 : 0);
    if (utile < 8) utile = 8;
    size_t i = 0;
    while (r && i < taille) {
        int suite = 0;
        for (;;) {
            size_t d = i;
            int c = 0;
            while (i < taille && texte[i] != '\n') {
                int l = large(texte[i], c);
                if (c + l > utile) break;
                c += l; i++;
            }
            if (nr == cap) r = realloc(r, (cap *= 2) * sizeof *r);
            if (!r) break;
            r[nr++] = (struct rangee){ d, (int)(i - d), ligne, suite };
            if (i >= taille || texte[i] == '\n') break;
            if (coupe) { while (i < taille && texte[i] != '\n') i++; break; }
            suite = 1;
        }
        i++; ligne++;
    }
    if (!r) memoire();
}

static void affiche_rangee(long k)
{
    if (numeros) { if (r[k].suite) printf("        "); else printf("%6ld  ", r[k].ligne); }
    int c = 0;
    for (size_t i = r[k].debut; i < r[k].debut + r[k].longueur; i++) {
        unsigned char x = texte[i];
        if (x == '\t') for (int n = large(x, c); n--; ) putchar(' ');
        else if (x < 32 || x == 127) printf("^%c", x ^ 64);
        else putchar(x);
        c += large(x, c);
    }
}

static long dernier(void) { long d = nr - (hauteur - 1); return d < 0 ? 0 : d; }

static void ecran(const char *nom, int i, int n)
{
    printf("\033[H\033[2J");
    for (int l = 0; l < hauteur - 1; l++) {
        if (place + l < nr) affiche_rangee(place + l); else putchar('~');
        printf("\r\n");
    }
    printf("\033[7m");
    if (*message) printf("%s", message);
    else {
        printf("%s", strcmp(nom, "-") ? nom : "(entree)");
        if (n > 1) printf(" (%d sur %d)", i + 1, n);
        if (place >= dernier()) printf(" (FIN)");
        else printf(" %ld %%", (place + hauteur - 1) * 100 / nr);
    }
    printf("\033[0m");
    fflush(stdout);
    *message = 0;
}

static int contient(long k)
{
    size_t n = strlen(recherche);
    for (size_t i = r[k].debut; i + n <= taille && i < r[k].debut + r[k].longueur; i++)
        if (!(casse ? strncasecmp(texte + i, recherche, n) : memcmp(texte + i, recherche, n))) return 1;
    return 0;
}

static void chercher(int vers)
{
    if (!*recherche) return;
    for (long k = place + vers; k >= 0 && k < nr; k += vers)
        if (contient(k)) { place = k; return; }
    snprintf(message, sizeof message, "introuvable : %.60s", recherche);
}

static int touche(void)
{
    unsigned char c;
    return read(tty, &c, 1) == 1 ? c : -1;
}

/* lit un motif sur la derniere ligne ; 0 s'il est abandonne */
static int saisie(int invite)
{
    char t[sizeof recherche];
    size_t n = 0;
    printf("\r\033[K%c", invite);
    fflush(stdout);
    for (;;) {
        int c = touche();
        if (c < 0 || c == 27) return 0;
        if (c == '\r' || c == '\n') break;
        if (c == 127 || c == 8) { if (!n) return 0; n--; printf("\b \b"); }
        else if (c >= 32 && n + 1 < sizeof t) t[n++] = c, putchar(c);
        fflush(stdout);
    }
    t[n] = 0;
    if (n) strcpy(recherche, t);
    return 1;
}

int main(int ac, char **av)
{
    int c, statut = 0;
    while ((c = getopt(ac, av, "EFiNS")) != -1) {
        if (c == 'E') a_la_fin = 1;
        else if (c == 'F') une_page = 1;
        else if (c == 'i') casse = 1;
        else if (c == 'N') numeros = 1;
        else if (c == 'S') coupe = 1;
        else { dprintf(2, "usage: less [-EFiNS] [fichier...]\n"); return 1; }
    }
    char *defaut[] = { "-", NULL };
    char **noms = av + optind;
    int n = ac - optind;
    if (!n) {
        if (isatty(0)) { dprintf(2, "less: quel fichier ?\n"); return 1; }
        noms = defaut; n = 1;
    }
    if (!isatty(1)) {
        for (int i = 0; i < n; i++) {
            if (charge(noms[i])) { perror(noms[i]); statut = 1; continue; }
            if (write(1, texte, taille) != (ssize_t)taille) { perror("less"); return 1; }
        }
        return statut;
    }
    tty = open("/dev/tty", O_RDWR);
    if (tty < 0 || tcgetattr(tty, &avant)) { dprintf(2, "less: pas de terminal\n"); return 1; }
    struct winsize w = { 0, 0, 0, 0 };
    tcgetwinsize(1, &w);
    if (w.ws_row) hauteur = w.ws_row;
    if (w.ws_col) largeur = w.ws_col;
    const char *e;
    if ((e = getenv("LINES")) && atoi(e) > 1) hauteur = atoi(e);
    if ((e = getenv("COLUMNS")) && atoi(e) > 8) largeur = atoi(e);
    if (hauteur < 2) hauteur = 2;

    int i = 0;
    while (i < n && charge(noms[i])) perror(noms[i++]), statut = 1;
    if (i == n) return 1;
    decoupe();
    if (une_page && n == 1 && nr < hauteur) {
        for (long k = 0; k < nr; k++) affiche_rangee(k), putchar('\n');
        return 0;
    }
    struct termios b = avant;
    b.c_lflag &= ~(ICANON | ECHO);
    b.c_cc[VMIN] = 1; b.c_cc[VTIME] = 0;
    brut = 1;
    signal(SIGINT, sortir); signal(SIGTERM, sortir); signal(SIGHUP, sortir);
    tcsetattr(tty, TCSANOW, &b);
    for (;;) {
        if (place > dernier()) place = dernier();
        if (place < 0) place = 0;
        ecran(noms[i], i, n);
        if (a_la_fin && place >= dernier() && i == n - 1) break;
        c = touche();
        if (c == 27) {                                   /* fleches et pages : ESC [ ... */
            if (touche() != '[') continue;
            c = touche();
            if (c == 'A') c = 'k'; else if (c == 'B') c = 'j';
            else if (c == '5') { touche(); c = 'b'; } else if (c == '6') { touche(); c = 'f'; }
            else continue;
        }
        if (c < 0 || c == 'q' || c == 'Q') break;
        int page = hauteur - 1;
        if (c == ' ' || c == 'f') place += page;
        else if (c == 'b') place -= page;
        else if (c == 'j' || c == '\r' || c == '\n') place++;
        else if (c == 'k') place--;
        else if (c == 'd') place += (page + 1) / 2;
        else if (c == 'u') place -= (page + 1) / 2;
        else if (c == 'g') place = 0;
        else if (c == 'G') place = dernier();
        else if (c == '/' || c == '?') {
            if (saisie(c)) { sens = c == '/' ? 1 : -1; chercher(sens); }
        } else if (c == 'n') chercher(sens);
        else if (c == 'N') chercher(-sens);
        else if (c == ':') {
            c = touche();
            int j = c == 'n' ? i + 1 : c == 'p' ? i - 1 : i;
            if (j == i) continue;
            if (j < 0 || j >= n) strcpy(message, "pas d'autre fichier");
            else if (charge(noms[j])) snprintf(message, sizeof message, "illisible : %.60s", noms[j]);
            else i = j, place = 0, decoupe();
        } else if (c == 'h') strcpy(message, "q quitter, espace b j k g G, /texte ?texte n N, :n :p");
    }
    rends();
    printf("\r\033[K");
    return statut;
}
