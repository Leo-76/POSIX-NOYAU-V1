void __init_fil(void)
{
    __brut(SYS_fil_tls, (long)&principal, 0, 0);
    principal.tid = (int)__brut(SYS_gettid, 0, 0, 0);
    vivants[0] = &principal;
}
int __plusieurs_fils(void) { return nb_fils > 1; }
