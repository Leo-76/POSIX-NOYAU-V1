/* seules les locales C et POSIX existent : toute categorie porte le nom "C" */
const char *getlocalename_l(int categorie, locale_t l)
{
    (void)l;
    return categorie >= LC_ALL && categorie <= LC_MESSAGES ? "C" : NULL;
}
