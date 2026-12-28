/* comme pthread_kill sur le fil appelant : le signal reste propre a ce fil, et un fil cree ensuite
   ne le voit pas en attente. Un signal temps reel d'un processus a un seul fil passe par le
   processus, seul a tenir une file d'attente */
int __plusieurs_fils(void);
int raise(int s)
{
    if (s >= SIGRTMIN && !__plusieurs_fils()) return kill(getpid(), s);
    long r = __brut(SYS_tkill, __brut(SYS_gettid, 0, 0, 0), s, 0);
    if (r < 0) { errno = (int)-r; return -1; }
    return 0;
}
