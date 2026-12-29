/* ---------- langinfo : locale C ---------- */
char *nl_langinfo(nl_item i)
{
    static const struct { nl_item de, a; int categorie; const char *mot; } m[] = {
        { CODESET, CODESET, LC_CTYPE, "charmap" }, { D_T_FMT, D_T_FMT, LC_TIME, "d_t_fmt" }, { D_FMT, D_FMT, LC_TIME, "d_fmt" },
        { T_FMT, T_FMT, LC_TIME, "t_fmt" }, { T_FMT_AMPM, T_FMT_AMPM, LC_TIME, "t_fmt_ampm" }, { AM_STR, PM_STR, LC_TIME, "am_pm" },
        { DAY_1, DAY_7, LC_TIME, "day" }, { ABDAY_1, ABDAY_7, LC_TIME, "abday" }, { MON_1, MON_12, LC_TIME, "mon" },
        { ABMON_1, ABMON_12, LC_TIME, "abmon" }, { RADIXCHAR, RADIXCHAR, LC_NUMERIC, "decimal_point" },
        { THOUSEP, THOUSEP, LC_NUMERIC, "thousands_sep" }, { YESEXPR, YESEXPR, LC_MESSAGES, "yesexpr" },
        { NOEXPR, NOEXPR, LC_MESSAGES, "noexpr" }, { CRNCYSTR, CRNCYSTR, LC_MONETARY, "currency_symbol" } };
    for (size_t k = 0; k < sizeof m / sizeof *m; k++)
        if (i >= m[k].de && i <= m[k].a && __loc_cat[m[k].categorie] && __loc_mot(m[k].categorie, m[k].mot)) {
            const char *v = __loc_element(m[k].categorie, m[k].mot, i - m[k].de, "");
            if (i == CRNCYSTR && *v) {                  /* precede de - avant, + apres */
                static char c[32]; const char *p = __loc_mot(LC_MONETARY, "p_cs_precedes");
                snprintf(c, sizeof c, "%c%s", p && *p == '0' ? '+' : '-', v); return c;
            }
            return (char *)v;
        }
    static char *const v[] = {
        [CODESET] = "ANSI_X3.4-1968", [D_T_FMT] = "%a %b %e %H:%M:%S %Y", [D_FMT] = "%m/%d/%y", [T_FMT] = "%H:%M:%S",
        [T_FMT_AMPM] = "%I:%M:%S %p", [AM_STR] = "AM", [PM_STR] = "PM",
        [DAY_1] = "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday",
        [ABDAY_1] = "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat",
        [MON_1] = "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December",
        [ABMON_1] = "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
        [RADIXCHAR] = ".", [YESEXPR] = "^[yY]", [NOEXPR] = "^[nN]" };
    return (unsigned)i < sizeof v / sizeof *v && v[i] ? v[i] : "";
}
