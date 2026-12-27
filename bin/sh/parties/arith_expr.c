static long arith_expr(const char **p, int niveau, int *err)
{
    static const struct { const char *op; int niv; } ops[] = {
        { "||", 1 }, { "&&", 2 }, { "==", 6 }, { "!=", 6 }, { "<=", 7 }, { ">=", 7 }, { "<<", 8 }, { ">>", 8 },
        { "|", 3 }, { "^", 4 }, { "&", 5 }, { "<", 7 }, { ">", 7 }, { "+", 9 }, { "-", 9 }, { "*", 10 }, { "/", 10 }, { "%", 10 } };
    long v = arith_primaire(p, err);
    for (;;) {
        blancs(p);
        if (**p == '?' && niveau == 0) {
            (*p)++;
            long a = arith_expr(p, 0, err); blancs(p);
            if (**p != ':') { *err = 1; return 0; }
            (*p)++;
            long b = arith_expr(p, 0, err);
            v = v ? a : b;
            continue;
        }
        int i = 0, n = sizeof ops / sizeof *ops;
        while (i < n && strncmp(*p, ops[i].op, strlen(ops[i].op))) i++;
        if (i == n || ops[i].niv <= niveau) return v;
        const char *o = ops[i].op;
        *p += strlen(o);
        long d = arith_expr(p, ops[i].niv, err);
        if (!strcmp(o, "||")) v = v || d;
        else if (!strcmp(o, "&&")) v = v && d;
        else if (!strcmp(o, "==")) v = v == d;
        else if (!strcmp(o, "!=")) v = v != d;
        else if (!strcmp(o, "<=")) v = v <= d;
        else if (!strcmp(o, ">=")) v = v >= d;
        else if (!strcmp(o, "<<")) v <<= d;
        else if (!strcmp(o, ">>")) v >>= d;
        else if (*o == '|') v |= d;
        else if (*o == '^') v ^= d;
        else if (*o == '&') v &= d;
        else if (*o == '<') v = v < d;
        else if (*o == '>') v = v > d;
        else if (*o == '+') v += d;
        else if (*o == '-') v -= d;
        else if (*o == '*') v *= d;
        else if (!d) { *err = 1; return 0; }
        else v = *o == '/' ? v / d : v % d;
    }
}
