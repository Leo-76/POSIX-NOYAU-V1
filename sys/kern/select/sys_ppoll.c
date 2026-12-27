/* poll avec un delai en nanosecondes et un masque de signaux pose pendant l'attente */
long sys_ppoll(u64 u, u64 nb, u64 udelai, u64 umasque)
{
    u64 fin = 0, masque;
    if (udelai) {
        struct timespec t;
        if (copyin(&t, udelai, sizeof t)) return -EFAULT;
        if (t.tv_sec < 0 || t.tv_nsec < 0 || t.tv_nsec >= 1000000000) return -EINVAL;
        fin = tics + t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
    }
    if (umasque) {
        if (copyin(&masque, umasque, 8)) return -EFAULT;
        moi->masque_sauve = moi->bloques; moi->a_masque_sauve = 1;
        moi->bloques = masque & ~(BIT(SIGKILL) | BIT(SIGSTOP));
    }
    long r = attend_poll(u, nb, udelai != 0, fin);
    /* interrompu : le masque est rendu apres le gestionnaire */
    if (umasque && r != -EINTR) moi->bloques = moi->masque_sauve, moi->a_masque_sauve = 0;
    return r;
}
