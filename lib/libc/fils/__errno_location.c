/* ---------- fils ---------- */
#define SIGANNULE 33
#define NCLES 128
struct __fil {
    struct __fil *soi;             /* %fs:0 */
    int erreur;                    /* errno */
    int tid;                       /* 0 une fois le fil disparu (mis par le noyau) */
    void *(*depart)(void *); void *arg, *retour;
    volatile u32 detache, fini, joint;
    volatile int annule, etat_annul, type_annul, dans_point;
    struct __nettoyage *nettoyage;
    void *valeurs[NCLES];
    void *projection; size_t taille;            /* pile a rendre */
    int explicite, politique, prio;
    unsigned long robustes;                     /* mutex robustes tenus, lus par le noyau */
    sigset_t masque;
};
static struct __fil principal = { .soi = &principal };
static struct __fil *vivants[128];
static u32 liste;                  /* protege vivants[] */
static int nb_fils = 1;

int *__errno_location(void)
{
    struct __fil *f;
    __asm__("mov %%fs:0,%0" : "=r"(f));
    return &f->erreur;
}
