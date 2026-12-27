void tty_fin_session(int sid)
{
    for (int i = 0; i <= NPTY; i++) {
        struct tty *t = &ttys[i];
        if (sid != t->session) continue;
        if (t->fg) signal_groupe(t->fg, SIGHUP);
        t->session = t->fg = 0;
    }
}
