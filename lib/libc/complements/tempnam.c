/* un nom libre, alloue ; $TMPDIR passe avant le repertoire demande */
char *tempnam(const char *repertoire, const char *prefixe)
{
    static int n;
    const char *d = getenv("TMPDIR");
    if (!d || !*d || access(d, W_OK)) d = repertoire;
    if (!d || !*d || access(d, W_OK)) d = "/tmp";
    char t[PATH_MAX];
    do {
        if (snprintf(t, sizeof t, "%s/%.5s%d.%d", d, prefixe ? prefixe : "t", (int)getpid(), n++) >= (int)sizeof t) {
            errno = ENAMETOOLONG;
            return NULL;
        }
    } while (!access(t, F_OK));
    return strdup(t);
}
