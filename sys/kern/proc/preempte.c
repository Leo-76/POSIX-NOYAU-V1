/* au tic : un fil SCHED_FIFO ne cede qu'a plus prioritaire que lui */
void preempte(void)
{
    if (moi->politique == SCHED_FIFO) {
        int i = 0;
        while (i < NFIL && !(executable(&fils[i]) && fils[i].prio > moi->prio)) i++;
        if (i == NFIL) return;
    }
    if (moi->p->nice < 0 && ++moi->tranche <= -moi->p->nice / 4) return;
    moi->tranche = 0;
    yield();
}
