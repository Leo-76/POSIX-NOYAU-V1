const char *inet_ntop(int f, const void *a, char *d, socklen_t n)
{
    const unsigned char *o = a;
    char t[64];
    if (f == AF_INET) snprintf(t, sizeof t, "%d.%d.%d.%d", o[0], o[1], o[2], o[3]);
    else if (f == AF_INET6) {
        unsigned g[8];
        for (int i = 0; i < 8; i++) g[i] = o[2 * i] << 8 | o[2 * i + 1];
        int debut = -1, lg = 1;                          /* la plus longue suite de zeros devient "::" */
        for (int i = 0; i < 8; ) {
            int j = i;
            while (j < 8 && !g[j]) j++;
            if (j - i > lg) debut = i, lg = j - i;
            i = j > i ? j : i + 1;
        }
        int mappe = debut == 0 && lg == 5 && g[5] == 0xffff, p = 0;
        for (int i = 0; i < (mappe ? 6 : 8); ) {
            if (i == debut) { p += snprintf(t + p, sizeof t - p, "::"); i += lg; continue; }
            p += snprintf(t + p, sizeof t - p, "%s%x", p && t[p - 1] != ':' ? ":" : "", g[i]);
            i++;
        }
        if (mappe) snprintf(t + p, sizeof t - p, ":%d.%d.%d.%d", o[12], o[13], o[14], o[15]);
    } else { errno = EAFNOSUPPORT; return NULL; }
    if (strlen(t) >= n) { errno = ENOSPC; return NULL; }
    strcpy(d, t);
    return d;
}
