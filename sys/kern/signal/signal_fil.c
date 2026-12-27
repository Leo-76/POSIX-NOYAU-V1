/* signal adresse a un fil precis (pthread_kill) */
int signal_fil(struct fil *f, int s)
{
    if (!recevable(f->p, s)) return 0;
    f->pending |= BIT(s);
    if (veut(f, s)) interrompt(f);
    return 0;
}
