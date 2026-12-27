/* qsort_r : tri par tas, en place */
static void echange(char *a, char *b, size_t t) { while (t--) { char c = *a; *a++ = *b; *b++ = c; } }
static void descend(char *v, size_t i, size_t n, size_t t, int (*cmp)(const void *, const void *, void *), void *arg)
{
    for (size_t f; (f = 2 * i + 1) < n; i = f) {
        if (f + 1 < n && cmp(v + f * t, v + (f + 1) * t, arg) < 0) f++;
        if (cmp(v + i * t, v + f * t, arg) >= 0) return;
        echange(v + i * t, v + f * t, t);
    }
}
void qsort_r(void *base, size_t n, size_t t, int (*cmp)(const void *, const void *, void *), void *arg)
{
    char *v = base;
    if (n < 2) return;
    for (size_t i = n / 2; i--; ) descend(v, i, n, t, cmp, arg);
    for (size_t k = n - 1; k; k--) { echange(v, v + k * t, t); descend(v, 0, k, t, cmp, arg); }
}
