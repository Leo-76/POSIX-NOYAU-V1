struct passwd *getpwent(void)
{
    static struct passwd p; static char l[256]; char *c[7];
    if (!fpw && !(fpw = fopen("/etc/passwd", "r"))) return NULL;
    while (fgets(l, sizeof l, fpw)) if (champs(l, c, 7) == 7) {
        p = (struct passwd){ c[0], c[1], atoi(c[2]), atoi(c[3]), c[4], c[5], c[6] };
        return &p;
    }
    return NULL;
}
