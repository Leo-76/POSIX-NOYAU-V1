struct proc procs[NPROC], *cur;
struct fil fils[NFIL], *moi;
static u64 ctx_ordo;
static u8 piles[NFIL][KPILE] __attribute__((aligned(16)));
static int prochain_pid = 1;
extern void retour_trap(void);
void tss_pile(u64);

void proc_init(void) { for (int i = 0; i < NFIL; i++) fils[i].kpile = piles[i]; }
