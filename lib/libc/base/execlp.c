int execlp(const char *f, const char *a0, ...)
{
    const char *v[16]; int n = 1; va_list a; va_start(a, a0); v[0] = a0;
    while (n < 15 && (v[n] = va_arg(a, const char *))) n++;
    v[15] = NULL; va_end(a);
    return execvp(f, (char *const *)v);
}
