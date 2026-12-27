char *keyname(int c)
{
    if (c >= KEY_F0 && c < KEY_F0 + 64) { static char f[16]; snprintf(f, sizeof f, "KEY_F(%d)", c - KEY_F0); return f; }
    for (unsigned i = 0; i < sizeof noms_touches / sizeof *noms_touches; i++) if (noms_touches[i].code == c) return (char *)noms_touches[i].nom;
    return c >= 0 && c < 256 ? unctrl(c) : NULL;
}
