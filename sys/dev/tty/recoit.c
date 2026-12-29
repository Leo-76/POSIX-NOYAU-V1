static void pousse(struct tty *t, u16 c) { if (t->ecrit - t->lu < TAILLE) t->pret[t->ecrit++ % TAILLE] = c; }
static u32 place_sortie(struct tty *t) { return SORTIE - (t->secr - t->slu); }
static void pousse_sortie(struct tty *t, u8 c) { if (place_sortie(t)) t->sortie[t->secr++ % SORTIE] = c; }
/* un octet emis vers le terminal : ecran et serie, ou tampon lu par le maitre. Sous OPOST : OCRNL
   change CR en NL, ONLCR fait preceder NL d'un CR ; avec ONLRET le NL vaut retour chariot, ce que la
   console doit faire elle-meme (un pseudo-terminal le laisse au programme qui tient le maitre) */
static void emet(struct tty *t, u8 c)
{
    u32 o = t->tio.c_oflag & OPOST ? t->tio.c_oflag : 0;
    int retour = 0;
    if (c == '\r' && (o & OCRNL)) { c = '\n'; retour = t == CONSOLE && (o & ONLRET); }
    else if (c == '\n') retour = (o & ONLCR) || (t == CONSOLE && (o & ONLRET));
    if (t == CONSOLE) { if (retour) console_brut('\r'); console_brut(c); return; }
    if (retour) pousse_sortie(t, '\r');
    pousse_sortie(t, c);
    reveiller(t->sortie);
}
static void echo(struct tty *t, u8 c)
{
    if (!(t->tio.c_lflag & ECHO) && !(c == '\n' && (t->tio.c_lflag & ECHONL) && (t->tio.c_lflag & ICANON))) return;
    if (c < 32 && c != '\n' && c != '\t') { emet(t, '^'); emet(t, c + 64); }
    else emet(t, c);
}
static void efface_un(struct tty *t)
{
    t->nl--;
    if ((t->tio.c_lflag & ECHO) && (t->tio.c_lflag & ECHOE)) { emet(t, '\b'); emet(t, ' '); emet(t, '\b'); }
}
static void recoit(struct tty *t, u8 c)
{
    if (t->tio.c_iflag & ISTRIP) c &= 0x7f;
    if (c == '\r') { if (t->tio.c_iflag & IGNCR) return; if (t->tio.c_iflag & ICRNL) c = '\n'; }
    else if (c == '\n' && (t->tio.c_iflag & INLCR)) c = '\r';
    if (t->tio.c_iflag & IXON) {
        if (c && c == t->tio.c_cc[VSTOP]) { t->suspendu = 1; return; }
        if (c && c == t->tio.c_cc[VSTART]) { t->suspendu = 0; reveiller(&t->suspendu); return; }
    }
    if (t->tio.c_lflag & ISIG) {
        int s = EST(t, c, VINTR) ? SIGINT : EST(t, c, VQUIT) ? SIGQUIT : EST(t, c, VSUSP) ? SIGTSTP : 0;
        if (s) { if (!(t->tio.c_lflag & NOFLSH)) t->nl = 0, t->lu = t->ecrit; echo(t, c); echo(t, '\n'); if (t->fg) signal_groupe(t->fg, s); return; }
    }
    if (!(t->tio.c_lflag & ICANON)) { pousse(t, c); echo(t, c); t->dernier_octet = tics; reveiller(t->pret); return; }
    if (EST(t, c, VERASE) || c == '\b') { if (t->nl) efface_un(t); return; }
    if (EST(t, c, VKILL)) { while (t->nl) efface_un(t); return; }
    if (EST(t, c, VEOF)) {
        for (u32 i = 0; i < t->nl; i++) pousse(t, (u8)t->ligne[i]);
        if (!t->nl) pousse(t, FIN);
        t->nl = 0; reveiller(t->pret); return;
    }
    echo(t, c);
    if (c == '\n' || EST(t, c, VEOL)) {
        for (u32 i = 0; i < t->nl; i++) pousse(t, (u8)t->ligne[i]);
        pousse(t, c); t->nl = 0; reveiller(t->pret);
    } else if (t->nl < sizeof t->ligne) t->ligne[t->nl++] = c;
}
