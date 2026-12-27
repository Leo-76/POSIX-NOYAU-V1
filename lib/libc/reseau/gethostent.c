struct hostent *gethostent(void)
{
    static struct hostent h;
    static unsigned char a[16];
    static char *adr[2] = { (char *)a };
    while (suivant(&hotes)) {
        int f = strchr(hotes.mot[0], ':') ? AF_INET6 : AF_INET;
        if (inet_pton(f, hotes.mot[0], a) != 1) continue;
        h.h_name = hotes.mot[1]; h.h_aliases = hotes.mot + 2; h.h_addrtype = f; h.h_length = f == AF_INET ? 4 : 16; h.h_addr_list = adr;
        return &h;
    }
    return NULL;
}
