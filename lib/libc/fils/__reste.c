static void reveille(u32 *mot, int n) { __futex(mot, FUTEX_WAKE, n, NULL); }
/* temps restant jusqu'a l'echeance absolue ; 0 si elle est passee */
int __reste(int horloge, const struct timespec *echeance, struct timespec *r)
{
    struct timespec ici;
    clock_gettime(horloge, &ici);
    r->tv_sec = echeance->tv_sec - ici.tv_sec; r->tv_nsec = echeance->tv_nsec - ici.tv_nsec;
    if (r->tv_nsec < 0) r->tv_sec--, r->tv_nsec += 1000000000;
    return r->tv_sec > 0 || (r->tv_sec == 0 && r->tv_nsec > 0);
}
