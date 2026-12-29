/* ---------- interfaces : lo, et eth0 quand la carte est allumee (ifconfig up) ---------- */
static int eth0_allumee(void)
{
    int avant = errno, s = socket(AF_INET, SOCK_DGRAM, 0), r = 0;
    struct reseau_ip c;
    if (s >= 0) { r = !syscall(SYS_ioctl, s, RESEAU_LIT_IP, (long)&c) && c.adresse; close(s); }
    errno = avant;
    return r;
}
unsigned if_nametoindex(const char *n)
{
    if (!strcmp(n, "lo")) return 1;
    if (!strcmp(n, "eth0") && eth0_allumee()) return 2;
    errno = ENODEV;
    return 0;
}
