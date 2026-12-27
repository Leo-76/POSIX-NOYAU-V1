/* renvoie -ERESTART si un signal interrompt l'attente */
int dormir(void *canal)
{
    if (signal_en_attente(moi)) return -ERESTART;
    moi->canal = canal; moi->interrompu = 0; moi->etat = F_DORT;
    sched();
    moi->canal = NULL;
    return moi->interrompu ? -ERESTART : 0;
}
