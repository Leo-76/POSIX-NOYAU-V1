/* les parametres sont des entiers ou des pointeurs vers des chaines (%s, %l) */
static char *instancie(const char *s, const long *donnes)
{
    static char r[1024];
    static long fixes[26];
    long p[9], pile[32], dyn[26] = { 0 };
    int n = 0, sp = 0;
    memcpy(p, donnes, sizeof p);
#define EMPILE(x) do { long x_ = (x); if (sp < 32) pile[sp++] = x_; } while (0)
#define DEPILE() (sp ? pile[--sp] : 0)
    if (!s) return NULL;
    while (*s && n < (int)sizeof r - 1) {
        if (*s != '%') { r[n++] = *s++; continue; }
        s++;
        char f[16] = "%"; int nf = 1;
        if (*s == ':') s++;                                              /* drapeaux - + */
        else if (*s == '+' || *s == '-') goto operateur;
        while (*s && strchr("-+# 0123456789.", *s) && nf < 10) f[nf++] = *s++;
        if (*s && strchr("doxXs", *s)) {
            if (*s != 's') f[nf++] = 'l';
            f[nf++] = *s; f[nf] = 0;
            long v = DEPILE();
            int k = *s == 's' ? snprintf(r + n, sizeof r - n, f, v ? (char *)v : "") : snprintf(r + n, sizeof r - n, f, v);
            n += k < (int)sizeof r - n ? k : (int)sizeof r - n - 1;
            s++;
            continue;
        }
    operateur:;
        int c = *s ? *s++ : 0;
        long a, b;
        switch (c) {
        case '%': r[n++] = '%'; break;
        case 'c': r[n++] = (char)DEPILE(); break;
        case 'p': if (*s >= '1' && *s <= '9') EMPILE(p[*s++ - '1']); break;
        case 'P': if (islower(*s)) dyn[*s - 'a'] = DEPILE(); else if (isupper(*s)) fixes[*s - 'A'] = DEPILE(); if (*s) s++; break;
        case 'g': if (islower(*s)) EMPILE(dyn[*s - 'a']); else if (isupper(*s)) EMPILE(fixes[*s - 'A']); if (*s) s++; break;
        case '\'': if (*s) EMPILE((unsigned char)*s++); if (*s == '\'') s++; break;
        case '{': a = 0; while (isdigit(*s)) a = a * 10 + *s++ - '0'; if (*s == '}') s++; EMPILE(a); break;
        case 'l': a = DEPILE(); EMPILE(a ? (long)strlen((char *)a) : 0); break;
        case 'i': p[0]++; p[1]++; break;
        case '!': EMPILE(!DEPILE()); break;
        case '~': EMPILE(~DEPILE()); break;
        case '+': case '-': case '*': case '/': case 'm': case '&': case '|': case '^': case '=': case '<': case '>': case 'A': case 'O':
            b = DEPILE(); a = DEPILE();
            EMPILE(c == '+' ? a + b : c == '-' ? a - b : c == '*' ? a * b : c == '/' ? (b ? a / b : 0) : c == 'm' ? (b ? a % b : 0)
                : c == '&' ? a & b : c == '|' ? a | b : c == '^' ? a ^ b : c == '=' ? a == b : c == '<' ? a < b : c == '>' ? a > b
                : c == 'A' ? a && b : a || b);
            break;
        case 't': case 'e':
            if (c == 't' && DEPILE()) break;
            /* sauter jusqu'au %e ou %; du meme niveau (apres un %e, seulement jusqu'au %;) */
            for (int prof = 0; *s; s++) {
                if (*s != '%' || !s[1]) continue;
                s++;
                if (*s == '?') prof++;
                else if (*s == ';') { if (!prof) { s++; break; } prof--; }
                else if (*s == 'e' && !prof && c == 't') { s++; break; }
            }
            break;
        }
    }
    r[n] = 0;
    return r;
}
