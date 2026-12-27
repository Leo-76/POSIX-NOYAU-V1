long tty_ioctl(u32 rdev, int req, u64 arg)
{
    i32 g;
    int m;
    struct tty *t = tty_de(rdev, &m);
    if (!t) return -ENOTTY;
    switch (req) {
    case TIOCGPTN: g = (int)(t - ttys) - 1; return m ? copyout(arg, &g, 4) : -ENOTTY;
    case TIOCSPTLCK:
        if (!m) return -ENOTTY;
        if (copyin(&g, arg, 4)) return -EFAULT;
        t->verrou = g != 0;
        return 0;
    case TCGETS: return copyout(arg, &t->tio, sizeof t->tio);
    case TCSETS: case TCSETSW: case TCSETSF: {
        int r = arriere_plan(t, SIGTTOU);
        if (r) return r;
        struct termios n;
        if (copyin(&n, arg, sizeof n)) return -EFAULT;
        t->tio = n;                               /* la sortie est deja emise : rien a attendre */
        if (!(t->tio.c_lflag & ICANON) && t->nl) {      /* la frappe d'avance devient lisible */
            for (u32 i = 0; i < t->nl; i++) pousse(t, (u8)t->ligne[i]);
            t->nl = 0;
        }
        if (req == TCSETSF) t->lu = t->ecrit, t->nl = 0, reveiller(&t->lu);
        if (!(t->tio.c_iflag & IXON)) t->suspendu = 0, reveiller(&t->suspendu);
        reveiller(t->pret);
        return 0;
    }
    case TCFLSH: {
        int r = arriere_plan(t, SIGTTOU);
        if (r) return r;
        if (arg > TCIOFLUSH) return -EINVAL;
        if (arg != TCOFLUSH) t->lu = t->ecrit, t->nl = 0, reveiller(&t->lu);
        return 0;
    }
    case TCSBRK: return arriere_plan(t, SIGTTOU);    /* drain ; pas de "break" sur ces terminaux */
    case TCXONC: {
        int r = arriere_plan(t, SIGTTOU);
        if (r) return r;
        if (arg == TCOOFF) t->suspendu = 1;
        else if (arg == TCOON) t->suspendu = 0, reveiller(&t->suspendu);
        else if (arg == TCIOFF || arg == TCION) {
            u8 c = t->tio.c_cc[arg == TCIOFF ? VSTOP : VSTART];
            if (t == CONSOLE) serie_putc(c); else emet(t, c);
        } else return -EINVAL;
        return 0;
    }
    case TIOCGWINSZ: return copyout(arg, &t->taille, sizeof t->taille);
    case TIOCSWINSZ: {
        struct winsize w;
        if (copyin(&w, arg, sizeof w)) return -EFAULT;
        int change = w.ws_row != t->taille.ws_row || w.ws_col != t->taille.ws_col;
        t->taille = w;
        if (change && t->fg) signal_groupe(t->fg, SIGWINCH);
        return 0;
    }
    case TIOCGPGRP:
        if (t != CONSOLE && !m && t->session != cur->sid) return -ENOTTY;
        g = t->fg; return copyout(arg, &g, 4);
    case TIOCSPGRP: {
        if (copyin(&g, arg, 4)) return -EFAULT;
        int r = t->session == cur->sid ? arriere_plan(t, SIGTTOU) : 0;
        if (r) return r;
        if (t == CONSOLE && !t->session) t->session = cur->sid;
        if (cur->sid != t->session) return -ENOTTY;
        int ok = 0;
        for (int i = 0; i < NPROC; i++) ok |= procs[i].etat != LIBRE && procs[i].pgid == g && procs[i].sid == t->session;
        if (!ok) return -EPERM;
        t->fg = g; return 0;
    }
    }
    return -EINVAL;
}
