/* un processus en arriere-plan qui utilise son terminal est arrete */
static int arriere_plan(struct tty *t, int sig)
{
    if (cur->sid != t->session || cur->pgid == t->fg) return 0;
    if ((moi->bloques & BIT(sig)) || cur->act[sig].sa_handler == SIG_IGN) return sig == SIGTTIN ? -EIO : 0;
    if (groupe_orphelin(cur->pgid, NULL)) return -EIO;
    signal_groupe(cur->pgid, sig);
    return -ERESTART;
}
static u32 copie(struct tty *t, u64 buf, u64 i, u64 n)
{
    while (i < n && t->lu != t->ecrit) {
        u16 c = t->pret[t->lu % TAILLE];
        if (c == FIN) { if (!i) t->lu++; break; }
        t->lu++;
        ((char *)buf)[i++] = (char)c;
        if ((t->tio.c_lflag & ICANON) && (c == '\n' || EST(t, c, VEOL))) break;
    }
    reveiller(&t->lu);                  /* de la place pour le maitre */
    return (u32)i;
}
/* reveil periodique des lectures temporisees */
void tty_minuteur(void) { ecran_rafraichit(); for (int i = 0; i <= NPTY; i++) reveiller(ttys[i].pret); }
