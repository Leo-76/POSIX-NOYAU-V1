static int lit6(const char *s, unsigned char *r)
{
    unsigned short g[8];
    int n = 0, trou = -1;
    if (*s == ':') { if (s[1] != ':') return 0; s += 2; trou = 0; }
    while (*s) {
        unsigned v = 0; int k = 0;
        const char *debut = s;
        while (isxdigit(*s) && k < 5) v = v * 16 + (isdigit(*s) ? *s - '0' : (*s | 32) - 'a' + 10), s++, k++;
        if (*s == '.' && n <= 6) {                       /* fin ecrite comme une adresse IPv4 */
            unsigned char q[4];
            if (!lit4(debut, q, 0)) return 0;
            g[n++] = q[0] << 8 | q[1]; g[n++] = q[2] << 8 | q[3];
            break;
        }
        if (!k || k > 4 || n >= 8) return 0;
        g[n++] = v;
        if (!*s) break;
        if (*s++ != ':') return 0;
        if (*s == ':') { if (trou >= 0) return 0; trou = n; s++; }
        else if (!*s) return 0;
    }
    if (trou < 0 ? n != 8 : n >= 8) return 0;
    memset(r, 0, 16);
    for (int i = 0; i < n; i++) {
        int k = trou >= 0 && i >= trou ? 8 - n + i : i;
        r[2 * k] = g[i] >> 8; r[2 * k + 1] = g[i] & 255;
    }
    return 1;
}
