FILE *tmpfile(void)
{
    char n[L_tmpnam];
    FILE *f = fopen(tmpnam(n), "w+");
    if (f) unlink(n);
    return f;
}
