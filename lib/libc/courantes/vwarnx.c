void vwarnx(const char *m, va_list a)
{
    const char *nom = __nom_prog ? __nom_prog : "";
    const char *barre = strrchr(nom, '/');
    fprintf(stderr, "%s: ", barre ? barre + 1 : nom);
    if (m) vfprintf(stderr, m, a);
    fputc('\n', stderr);
}
