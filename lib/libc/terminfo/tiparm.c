char *tiparm(const char *s, ...)
{
    long p[9];
    va_list ap;
    va_start(ap, s);
    for (int i = 0; i < 9; i++) p[i] = va_arg(ap, long);
    va_end(ap);
    return instancie(s, p);
}
