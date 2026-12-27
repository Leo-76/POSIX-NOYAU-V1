extern u64 pd_noyau[], pml4_noyau[];
#define P 1UL
#define W 2UL
#define U 4UL
#define ADR(e) ((u64 *)((e) & 0x000ffffffffff000UL))

struct libre { struct libre *suiv; };
static struct libre *libres; static u64 n_libres, n_total;
/* une page peut etre projetee dans plusieurs espaces (memoire partagee) : on les compte */
static u16 refs[(1UL << 30) / PAGE];
#define PARTAGE (1UL << 9)      /* bit libre de l'entree : la page reste partagee apres fork */

void mm_ajoute(u64 debut, u64 fin)
{
    debut = (debut + PAGE - 1) & ~(PAGE - 1);
    for (u64 a = fin & ~(PAGE - 1); a >= debut + PAGE; a -= PAGE) { refs[(a - PAGE) / PAGE] = 1; page_free((void *)(a - PAGE)); }
    n_total = n_libres;          /* a chaque zone, avant toute allocation */
}
