int execle(const char *p, const char *a0, ...)
{
    const char *v[32]; int n = 1; va_list a; va_start(a, a0); v[0] = a0;
    while (n < 31 && (v[n] = va_arg(a, const char *))) n++;
    v[31] = NULL;
    char *const *env = va_arg(a, char *const *);
    va_end(a);
    return execve(p, (char *const *)v, env);
}
