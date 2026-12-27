int getsubopt(char **option, char *const *cles, char **valeur)
{
    char *s = *option, *fin = s + strcspn(s, ",");
    if (*fin) *fin++ = 0;
    *option = fin;
    char *egal = strchr(s, '=');
    size_t l = egal ? (size_t)(egal - s) : strlen(s);
    for (int i = 0; cles[i]; i++)
        if (strlen(cles[i]) == l && !memcmp(cles[i], s, l)) { *valeur = egal ? egal + 1 : NULL; return i; }
    *valeur = s;
    return -1;
}
