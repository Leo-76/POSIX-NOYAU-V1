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
/* le modele des variables _Thread_local ; l'editeur de liens de c17 le remplit. Le bloc d'un fil est
   juste sous son descripteur (%fs:0) */
struct __tls_modele { const char *image; unsigned long fichier, memoire, aligne; };
__attribute__((section(".data.tls_modele"), used)) struct __tls_modele __tls_modele;
static size_t place_tls(void)
{
    return (__tls_modele.memoire + 63) & ~63UL;
}
static void copie_tls(struct __fil *f)          /* la zone est deja nulle */
{
    if (__tls_modele.fichier) memcpy((char *)f - ((__tls_modele.memoire + __tls_modele.aligne - 1) & ~(__tls_modele.aligne - 1)), __tls_modele.image, __tls_modele.fichier);
}
static struct __fil *vivants[128];
static u32 liste;                  /* protege vivants[] */
static int nb_fils = 1;

int *__errno_location(void)
{
    struct __fil *f;
    __asm__("mov %%fs:0,%0" : "=r"(f));
    return &f->erreur;
}
