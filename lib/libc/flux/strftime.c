static int jours_dans(int an) { return an % 4 == 0 && (an % 100 || an % 400 == 0) ? 366 : 365; }
size_t strftime(char *d, size_t cap, const char *f, const struct tm *t)
{
    size_t n = 0;
    for (; *f; f++) {
        char b[128]; const char *s = b;
        if (*f != '%') b[0] = *f, b[1] = 0;
        else {
            if (f[1] == 'E' || f[1] == 'O') f++;                /* les formes alternatives ne sont pas gerees */
            switch (*++f) {
            case 'a': s = __loc_element(LC_TIME, "abday", t->tm_wday, NULL); if (!s) { snprintf(b, 4, "%s", jours[t->tm_wday]); s = b; } break;
            case 'A': s = __loc_element(LC_TIME, "day", t->tm_wday, jours[t->tm_wday]); break;
            case 'b': case 'h': s = __loc_element(LC_TIME, "abmon", t->tm_mon, NULL); if (!s) { snprintf(b, 4, "%s", mois[t->tm_mon]); s = b; } break;
            case 'B': s = __loc_element(LC_TIME, "mon", t->tm_mon, mois[t->tm_mon]); break;
            case 'c': if (__loc_mot(LC_TIME, "d_t_fmt")) { strftime(b, sizeof b, __loc_mot(LC_TIME, "d_t_fmt"), t); break; } { char j[4], m[4]; snprintf(j, 4, "%s", jours[t->tm_wday]); snprintf(m, 4, "%s", mois[t->tm_mon]);
                        int k = t->tm_mday;
                        snprintf(b, sizeof b, k < 10 ? "%s %s  %d %02d:%02d:%02d %d" : "%s %s %d %02d:%02d:%02d %d", j, m, k, t->tm_hour, t->tm_min, t->tm_sec, t->tm_year + 1900); break; }
            case 'd': snprintf(b, sizeof b, "%02d", t->tm_mday); break;
            case 'e': snprintf(b, sizeof b, "%2d", t->tm_mday); break;
            case 'H': snprintf(b, sizeof b, "%02d", t->tm_hour); break;
            case 'I': snprintf(b, sizeof b, "%02d", (t->tm_hour + 11) % 12 + 1); break;
            case 'j': snprintf(b, sizeof b, "%03d", t->tm_yday + 1); break;
            case 'm': snprintf(b, sizeof b, "%02d", t->tm_mon + 1); break;
            case 'M': snprintf(b, sizeof b, "%02d", t->tm_min); break;
            case 'p': s = __loc_element(LC_TIME, "am_pm", t->tm_hour >= 12, t->tm_hour < 12 ? "AM" : "PM"); break;
            case 'S': snprintf(b, sizeof b, "%02d", t->tm_sec); break;
            case 'U': snprintf(b, sizeof b, "%02d", (t->tm_yday + 7 - t->tm_wday) / 7); break;
            case 'W': snprintf(b, sizeof b, "%02d", (t->tm_yday + 7 - (t->tm_wday + 6) % 7) / 7); break;
            case 'w': snprintf(b, sizeof b, "%d", t->tm_wday); break;
            case 'x': if (__loc_mot(LC_TIME, "d_fmt")) { strftime(b, sizeof b, __loc_mot(LC_TIME, "d_fmt"), t); break; } snprintf(b, sizeof b, "%02d/%02d/%02d", t->tm_mon + 1, t->tm_mday, t->tm_year % 100); break;
            case 'X': if (__loc_mot(LC_TIME, "t_fmt")) { strftime(b, sizeof b, __loc_mot(LC_TIME, "t_fmt"), t); break; } snprintf(b, sizeof b, "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec); break;
            case 'y': snprintf(b, sizeof b, "%02d", t->tm_year % 100); break;
            case 'Y': snprintf(b, sizeof b, "%d", t->tm_year + 1900); break;
            case 'Z': tzset(); s = tzname[0]; break;
            case '%': s = "%"; break;
            case 'C': snprintf(b, sizeof b, "%02d", (t->tm_year + 1900) / 100); break;
            case 'n': s = "\n"; break;
            case 't': s = "\t"; break;
            case 'u': snprintf(b, sizeof b, "%d", t->tm_wday ? t->tm_wday : 7); break;
            case 'D': strftime(b, sizeof b, "%m/%d/%y", t); break;
            case 'F': strftime(b, sizeof b, "%Y-%m-%d", t); break;
            case 'r': { const char *m = __loc_mot(LC_TIME, "t_fmt_ampm"); strftime(b, sizeof b, m && *m ? m : "%I:%M:%S %p", t); break; }
            case 'R': strftime(b, sizeof b, "%H:%M", t); break;
            case 'T': strftime(b, sizeof b, "%H:%M:%S", t); break;
            case 'g': case 'G': case 'V': {      /* semaine ISO 8601 : elle appartient a l'annee de son jeudi */
                int an = t->tm_year + 1900, jeudi = t->tm_yday - (t->tm_wday + 6) % 7 + 3;
                if (jeudi < 0) an--, jeudi += jours_dans(an);
                else if (jeudi >= jours_dans(an)) jeudi -= jours_dans(an), an++;
                snprintf(b, sizeof b, *f == 'G' ? "%d" : "%02d", *f == 'V' ? jeudi / 7 + 1 : *f == 'g' ? an % 100 : an); break; }
            case 'z': { tzset(); long e = decalage, m = (e < 0 ? -e : e) / 60;
                        snprintf(b, sizeof b, "%c%02ld%02ld", e < 0 ? '-' : '+', m / 60, m % 60); break; }
            default: return 0;
            }
        }
        while (*s) { if (n + 1 >= cap) return 0; d[n++] = *s++; }
    }
    if (!cap) return 0;
    d[n] = 0;
    return n;
}
