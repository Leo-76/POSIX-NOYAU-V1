static int jours_dans(int an) { return an % 4 == 0 && (an % 100 || an % 400 == 0) ? 366 : 365; }
size_t strftime(char *d, size_t cap, const char *f, const struct tm *t)
{
    size_t n = 0;
    for (; *f; f++) {
        char b[64]; const char *s = b;
        if (*f != '%') b[0] = *f, b[1] = 0;
        else {
            if (f[1] == 'E' || f[1] == 'O') f++;                /* locale C : les modificateurs sont sans effet */
            switch (*++f) {
            case 'a': snprintf(b, 4, "%s", jours[t->tm_wday]); break;
            case 'A': s = jours[t->tm_wday]; break;
            case 'b': snprintf(b, 4, "%s", mois[t->tm_mon]); break;
            case 'B': s = mois[t->tm_mon]; break;
            case 'c': { char j[4], m[4]; snprintf(j, 4, "%s", jours[t->tm_wday]); snprintf(m, 4, "%s", mois[t->tm_mon]);
                        int k = t->tm_mday;
                        snprintf(b, sizeof b, k < 10 ? "%s %s  %d %02d:%02d:%02d %d" : "%s %s %d %02d:%02d:%02d %d", j, m, k, t->tm_hour, t->tm_min, t->tm_sec, t->tm_year + 1900); break; }
            case 'd': snprintf(b, sizeof b, "%02d", t->tm_mday); break;
            case 'e': snprintf(b, sizeof b, "%2d", t->tm_mday); break;
            case 'H': snprintf(b, sizeof b, "%02d", t->tm_hour); break;
            case 'I': snprintf(b, sizeof b, "%02d", (t->tm_hour + 11) % 12 + 1); break;
            case 'j': snprintf(b, sizeof b, "%03d", t->tm_yday + 1); break;
            case 'm': snprintf(b, sizeof b, "%02d", t->tm_mon + 1); break;
            case 'M': snprintf(b, sizeof b, "%02d", t->tm_min); break;
            case 'p': s = t->tm_hour < 12 ? "AM" : "PM"; break;
            case 'S': snprintf(b, sizeof b, "%02d", t->tm_sec); break;
            case 'U': snprintf(b, sizeof b, "%02d", (t->tm_yday + 7 - t->tm_wday) / 7); break;
            case 'W': snprintf(b, sizeof b, "%02d", (t->tm_yday + 7 - (t->tm_wday + 6) % 7) / 7); break;
            case 'w': snprintf(b, sizeof b, "%d", t->tm_wday); break;
            case 'x': snprintf(b, sizeof b, "%02d/%02d/%02d", t->tm_mon + 1, t->tm_mday, t->tm_year % 100); break;
            case 'X': snprintf(b, sizeof b, "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec); break;
            case 'y': snprintf(b, sizeof b, "%02d", t->tm_year % 100); break;
            case 'Y': snprintf(b, sizeof b, "%d", t->tm_year + 1900); break;
            case 'Z': tzset(); s = tzname[0]; break;
            case '%': s = "%"; break;
            case 'C': snprintf(b, sizeof b, "%02d", (t->tm_year + 1900) / 100); break;
            case 'h': snprintf(b, 4, "%s", mois[t->tm_mon]); break;
            case 'n': s = "\n"; break;
            case 't': s = "\t"; break;
            case 'u': snprintf(b, sizeof b, "%d", t->tm_wday ? t->tm_wday : 7); break;
            case 'D': strftime(b, sizeof b, "%m/%d/%y", t); break;
            case 'F': strftime(b, sizeof b, "%Y-%m-%d", t); break;
            case 'r': strftime(b, sizeof b, "%I:%M:%S %p", t); break;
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
