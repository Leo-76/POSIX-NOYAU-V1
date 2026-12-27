void psignal(int s, const char *texte)
{
    int e = errno;
    if (texte && *texte) fprintf(stderr, "%s: %s\n", texte, strsignal(s)); else fprintf(stderr, "%s\n", strsignal(s));
    fflush(stderr); errno = e;
}
