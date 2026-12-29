void vwarn(const char *m, va_list a)
{
    int e = errno;                           /* avant que l'ecriture ne le change */
    const char *nom = __nom_prog ? __nom_prog : "";
    const char *barre = strrchr(nom, '/');
    fprintf(stderr, "%s: ", barre ? barre + 1 : nom);
    if (m) {
        vfprintf(stderr, m, a);
        fputs(": ", stderr);
    }
    fprintf(stderr, "%s\n", strerror(e));
}
