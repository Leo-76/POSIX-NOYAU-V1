void __crochets_fork(int phase)         /* 0 avant, 1 dans le pere, 2 dans le fils */
{
    if (!phase) { for (int i = ncrochets - 1; i >= 0; i--) if (crochets[i].avant) crochets[i].avant(); }
    else for (int i = 0; i < ncrochets; i++) { void (*f)(void) = phase == 1 ? crochets[i].pere : crochets[i].fils; if (f) f(); }
}
