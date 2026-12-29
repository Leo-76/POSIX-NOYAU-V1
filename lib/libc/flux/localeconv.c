struct lconv *localeconv(void)
{
    static struct lconv l;
    static char *vide = "", *pointe = ".";
#define TEXTE(cat, champ, d) do { const char *v = __loc_mot(cat, #champ); l.champ = v ? (char *)v : (d); } while (0)
#define NOMBRE(champ) do { const char *v = __loc_mot(LC_MONETARY, #champ); l.champ = v && *v != '-' ? (char)atoi(v) : 127; } while (0)
    TEXTE(LC_NUMERIC, decimal_point, pointe); TEXTE(LC_NUMERIC, thousands_sep, vide); TEXTE(LC_NUMERIC, grouping, vide);
    TEXTE(LC_MONETARY, int_curr_symbol, vide); TEXTE(LC_MONETARY, currency_symbol, vide); TEXTE(LC_MONETARY, mon_decimal_point, vide);
    TEXTE(LC_MONETARY, mon_thousands_sep, vide); TEXTE(LC_MONETARY, mon_grouping, vide); TEXTE(LC_MONETARY, positive_sign, vide);
    TEXTE(LC_MONETARY, negative_sign, vide);
    NOMBRE(int_frac_digits); NOMBRE(frac_digits); NOMBRE(p_cs_precedes); NOMBRE(p_sep_by_space); NOMBRE(n_cs_precedes);
    NOMBRE(n_sep_by_space); NOMBRE(p_sign_posn); NOMBRE(n_sign_posn); NOMBRE(int_p_cs_precedes); NOMBRE(int_p_sep_by_space);
    NOMBRE(int_n_cs_precedes); NOMBRE(int_n_sep_by_space); NOMBRE(int_p_sign_posn); NOMBRE(int_n_sign_posn);
#undef TEXTE
#undef NOMBRE
    return &l;
}
