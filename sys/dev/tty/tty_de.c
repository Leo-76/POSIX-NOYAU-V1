/* le terminal de controle de la session ; faute d'en avoir un, la console */
static struct tty *controle(void)
{
    for (int i = 1; i <= NPTY; i++) if (ttys[i].maitre && ttys[i].session == cur->sid) return &ttys[i];
    return CONSOLE;
}
/* le terminal designe par un numero de peripherique ; *cote_maitre : le maitre d'un pseudo-terminal */
struct tty *tty_de(u32 rdev, int *cote_maitre)
{
    int m = rdev >= RDEV_MAITRE && rdev < RDEV_MAITRE + NPTY;
    if (cote_maitre) *cote_maitre = m;
    if (rdev == RDEV_CONSOLE) return CONSOLE;
    if (rdev == RDEV_TTY) return controle();
    if (m) return &ttys[1 + rdev - RDEV_MAITRE];
    if (rdev >= RDEV_ESCLAVE && rdev < RDEV_ESCLAVE + NPTY) return &ttys[1 + rdev - RDEV_ESCLAVE];
    return NULL;
}
/* pour ps : -1 sans terminal, 0 la console, n + 1 le pseudo-terminal n */
int tty_de_session(int sid)
{
    for (int i = 1; i <= NPTY; i++) if (ttys[i].maitre && ttys[i].session == sid) return i;
    return CONSOLE->session == sid ? 0 : -1;
}
