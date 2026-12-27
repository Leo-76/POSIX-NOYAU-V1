int putenv(char *s)
{
    char *eg = strchr(s, '=');
    if (!eg) return unsetenv(s);
    size_t l = eg - s + 1;
    for (char **e = environ; e && *e; e++) if (!strncmp(*e, s, l)) { *e = s; return 0; }
    /* la place est faite par setenv, puis la chaine de l'appelant prend celle de la copie */
    char *nom = strndup(s, l - 1);
    if (!nom) return -1;
    int r = setenv(nom, eg + 1, 1);
    for (char **e = environ; !r && e && *e; e++) if (!strncmp(*e, s, l)) { *e = s; break; }
    free(nom);
    return r;
}
