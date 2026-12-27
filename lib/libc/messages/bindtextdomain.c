char *bindtextdomain(const char *dom, const char *dossier)
{
    static char defaut[] = DOSSIER;
    if (!dom || !*dom) return NULL;
    struct liaison *l = liaison_de(dom, dossier != NULL);
    if (dossier && l) l->dossier = strdup(dossier);       /* les anciens pointeurs restent valables */
    return l && l->dossier ? l->dossier : defaut;
}
