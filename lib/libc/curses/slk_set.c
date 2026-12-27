int slk_set(int n, const char *t, int cadrage)
{
    if (n < 1 || n > 8 || cadrage < 0 || cadrage > 2) return ERR;
    if (!t) t = "";
    while (*t == ' ') t++;
    snprintf(slk_texte[n - 1], sizeof slk_texte[0], "%s", t);
    slk_cadrage[n - 1] = cadrage;
    slk_peint();
    return OK;
}
