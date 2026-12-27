/* ---------- fma : la somme exacte, puis un seul arrondi ---------- */
static long double fma_exact(long double x, long double y, long double z, int genre)
{
    if (x == 0 || y == 0 || z == 0 || !__builtin_isfinite(x) || !__builtin_isfinite(y) || !__builtin_isfinite(z)) return x * y + z;
    u64_ mx, my, mz; int ex, ey, ez;
    eclate(x, &mx, &ex); eclate(y, &my, &ey); eclate(z, &mz, &ez);
    int np = __builtin_signbitl(x) != __builtin_signbitl(y), nz = __builtin_signbitl(z) != 0;
    int ep = ex + ey, e = ep < ez ? ep : ez;
    static struct grand a, b, un;
    __verrou(&verrou_lecture);
    unsigned __int128 p = (unsigned __int128)mx * my;
    a.n = 4; for (int i = 0; i < 4; i++) a.v[i] = (unsigned)(p >> (32 * i));
    while (a.n && !a.v[a.n - 1]) a.n--;
    b.n = 2; b.v[0] = (unsigned)mz; b.v[1] = (unsigned)(mz >> 32);
    while (b.n && !b.v[b.n - 1]) b.n--;
    decale(&a, ep - e); decale(&b, ez - e);
    struct grand *gros = &a, *petit = &b; int neg = np;
    if (np == nz) {
        u64_ r = 0; int n = a.n > b.n ? a.n : b.n;
        for (int i = 0; i < n; i++) { r += (u64_)(i < a.n ? a.v[i] : 0) + (i < b.n ? b.v[i] : 0); a.v[i] = (unsigned)r; r >>= 32; }
        a.n = n; if (r) a.v[a.n++] = (unsigned)r;
    } else {
        if (compare(&a, &b) < 0) gros = &b, petit = &a, neg = nz;
        retire(gros, petit);
    }
    long double r;
    if (!gros->n) r = mode_arrondi() == 1 ? -0.0L : 0.0L;
    else {
        un.n = 1; un.v[0] = 1;
        r = arrondi_fraction(gros, &un, e, neg, &formats[genre]);
        if (neg) r = -r;
    }
    __deverrou(&verrou_lecture);
    return r;
}
