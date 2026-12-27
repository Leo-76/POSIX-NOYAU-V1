static u32 verrou_tas;
/* allocateur : liste de blocs, premier qui convient, fusion a la liberation */
struct bloc { size_t taille; int libre; struct bloc *suiv; long rembourrage; };
static struct bloc *tete, *queue;
static void *alloue(size_t n)
{
    if (n > 0x4000000) { errno = ENOMEM; return NULL; }
    n = (n + 15) & ~15UL;
    for (struct bloc *b = tete; b; b = b->suiv) if (b->libre && b->taille >= n) {
        if (b->taille >= n + sizeof *b + 16) {
            struct bloc *r = (struct bloc *)((char *)(b + 1) + n);
            r->taille = b->taille - n - sizeof *b; r->libre = 1; r->suiv = b->suiv;
            b->taille = n; b->suiv = r;
            if (queue == b) queue = r;
        }
        b->libre = 0;
        return b + 1;
    }
    struct bloc *b = sbrk(n + sizeof *b);
    if (b == (void *)-1) return NULL;
    b->taille = n; b->libre = 0; b->suiv = NULL;
    if (queue) queue->suiv = b; else tete = b;
    queue = b;
    return b + 1;
}
void *malloc(size_t n) { __verrou(&verrou_tas); void *p = alloue(n); __deverrou(&verrou_tas); return p; }
