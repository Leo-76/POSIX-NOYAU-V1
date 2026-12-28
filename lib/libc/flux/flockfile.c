/* ---------- flux ---------- */
struct FILE { int fd, mode, tampon, erreur, fin, retour, ouvert, ecriture; char *b; size_t taille, n, pos; char interne[BUFSIZ];
    struct memoire *m; };
/* flux en memoire (fd = -1) : fmemopen travaille dans un tampon fixe, open_memstream dans un tampon qui grandit */
struct memoire { char *d; size_t cap, len, pos; char **rend; size_t *rend_taille; int grandit, ajout, a_liberer, large; };
#define LIT 1
#define ECRIT 2
static struct FILE flux[FOPEN_MAX] = {
    { .fd = 0, .mode = LIT, .tampon = -1, .retour = EOF, .ouvert = 1 },
    { .fd = 1, .mode = ECRIT, .tampon = -1, .retour = EOF, .ouvert = 1 },
    { .fd = 2, .mode = ECRIT, .tampon = _IONBF, .retour = EOF, .ouvert = 1 },
};
FILE *stdin = &flux[0], *stdout = &flux[1], *stderr = &flux[2];

static u32 verrou_flux; static unsigned long proprio; static int profondeur;
static void prend_flux(void)
{
    unsigned long moi = pthread_self();
    if (proprio != moi) __verrou(&verrou_flux), proprio = moi;
    profondeur++;
}
static void lache_flux(void) { if (!--profondeur) proprio = 0, __deverrou(&verrou_flux); }
void flockfile(FILE *f) { prend_flux(); }
