/* decoupe *suite au premier separateur ; les champs vides sont rendus */
char *strsep(char **suite, const char *separateurs)
{
    char *debut = *suite;
    if (!debut) return NULL;
    char *p = debut;
    while (*p && !strchr(separateurs, *p)) p++;
    if (*p) *p++ = 0;
    else p = NULL;
    *suite = p;
    return debut;
}
