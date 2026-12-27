char *longname(void)
{
    static char b[128];
    const char *p = cur_term ? strrchr(cur_term->noms, '|') : NULL;
    snprintf(b, sizeof b, "%s", p ? p + 1 : cur_term ? cur_term->noms : "");
    return b;
}
