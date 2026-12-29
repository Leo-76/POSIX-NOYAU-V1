/* ---------- strfmon : selon LC_MONETARY ; en locale POSIX, ni symbole ni separateur de milliers ---------- */
static ssize_t montant(char *d, size_t cap, const char *f, va_list a)
{
    size_t n = 0;
#define MET(c) do { if (n + 1 >= cap) goto plein; d[n++] = (c); } while (0)
    if (!cap) goto plein;
    while (*f) {
        if (*f != '%') { MET(*f); f++; continue; }
        if (*++f == '%') { MET('%'); f++; continue; }
        int gauche = 0, parentheses = 0, sans_groupe = 0, sans_symbole = 0;
        const struct lconv *lc = __loc_cat[LC_MONETARY] ? localeconv() : NULL;
        for (;; f++) {
            if (*f == '=') { if (!f[1]) goto faux; f++; }
            else if (*f == '^') sans_groupe = 1; else if (*f == '!') sans_symbole = 1;
            else if (*f == '+') { }
            else if (*f == '(') parentheses = 1;
            else if (*f == '-') gauche = 1;
            else break;
        }
        int largeur = 0, entier = -1, prec = -1;
        while (isdigit((unsigned char)*f)) largeur = largeur * 10 + *f++ - '0';
        if (*f == '#') { f++; entier = 0; while (isdigit((unsigned char)*f)) entier = entier * 10 + *f++ - '0'; }
        if (*f == '.') { f++; prec = 0; while (isdigit((unsigned char)*f)) prec = prec * 10 + *f++ - '0'; }
        if (*f != 'n' && *f != 'i') goto faux;
        int inter = *f == 'i';
        f++;
        if (prec < 0) { int d = lc ? inter ? lc->int_frac_digits : lc->frac_digits : 127; prec = d == 127 ? 2 : d; }
        double v = va_arg(a, double);
        int moins = v < 0;
        if (moins) v = -v;
        if (prec > 40 || entier > 100 || largeur > 500) goto plein;
        char t[400], c[600];
        int l = snprintf(t, sizeof t, "%.*f", prec, v), point = 0, k = 0;
        while (t[point] && t[point] != __radix) point++;
        if (lc && *lc->mon_decimal_point && t[point]) t[point] = *lc->mon_decimal_point;
        if (lc && !sans_groupe && *lc->mon_thousands_sep && lc->mon_grouping[0] > 0 && lc->mon_grouping[0] < 127) {
            /* groupes a partir de la virgule ; la derniere taille donnee se repete */
            const char *g = lc->mon_grouping; int taille = *g, pos = point;
            while (pos > taille && l < (int)sizeof t - 2) {
                pos -= taille;
                memmove(t + pos + 1, t + pos, l - pos + 1); t[pos] = *lc->mon_thousands_sep; l++; point++;
                if (g[1]) taille = *++g;
                if (taille <= 0 || taille == 127) break;
            }
        }
        /* symbole monetaire, avant ou apres selon la locale */
        const char *sym = lc && !sans_symbole ? inter ? lc->int_curr_symbol : lc->currency_symbol : "";
        int avant = lc && (moins ? lc->n_cs_precedes : lc->p_cs_precedes) != 0, espace = lc && !inter && (moins ? lc->n_sep_by_space : lc->p_sep_by_space) == 1;
        const char *signe = lc && *lc->negative_sign ? lc->negative_sign : "-";
        if (moins) { if (parentheses) c[k++] = '('; else while (*signe && k < 16) c[k++] = *signe++; }
        else if (entier >= 0) c[k++] = ' ';
        if (*sym && avant) { while (*sym && k < 64) c[k++] = *sym++; if (espace) c[k++] = ' '; }
        for (int i = point; i < entier; i++) c[k++] = ' ';
        memcpy(c + k, t, l); k += l;
        if (*sym && !avant) { if (espace) c[k++] = ' '; while (*sym && k < 590) c[k++] = *sym++; }
        if (parentheses) c[k++] = moins ? ')' : ' ';
        for (int i = k; !gauche && i < largeur; i++) MET(' ');
        for (int i = 0; i < k; i++) MET(c[i]);
        for (int i = k; gauche && i < largeur; i++) MET(' ');
    }
    d[n] = 0;
    return n;
plein:
    errno = E2BIG;
    return -1;
faux:
    errno = EINVAL;
    return -1;
#undef MET
}
