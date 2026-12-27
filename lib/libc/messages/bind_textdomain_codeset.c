char *bind_textdomain_codeset(const char *dom, const char *codes)
{
    if (!dom || !*dom) return NULL;
    struct liaison *l = liaison_de(dom, codes != NULL);
    if (codes && l) l->codes = strdup(codes);             /* aucune conversion : memorise seulement */
    return l ? l->codes : NULL;
}
