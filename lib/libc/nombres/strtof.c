static u32 verrou_lecture;      /* les grands entiers de travail sont partages */
static long double lis_seul(const char *s, char **fin, int genre)
{
    __verrou(&verrou_lecture);
    long double r = lis(s, fin, genre);
    __deverrou(&verrou_lecture);
    return r;
}
float strtof(const char *restrict s, char **restrict fin) { return (float)lis_seul(s, fin, 0); }
