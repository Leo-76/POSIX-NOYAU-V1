static struct { void (*avant)(void), (*pere)(void), (*fils)(void); } crochets[32];
static int ncrochets;
int pthread_atfork(void (*a)(void), void (*p)(void), void (*f)(void))
{
    if (ncrochets == 32) return ENOMEM;
    crochets[ncrochets].avant = a; crochets[ncrochets].pere = p; crochets[ncrochets++].fils = f;
    return 0;
}
