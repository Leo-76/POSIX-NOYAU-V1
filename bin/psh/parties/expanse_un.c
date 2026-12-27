/* developpe UNE substitution commencant en $ ou ` ; renvoie le texte et le nombre de caracteres consommes */
char *expanse_un(const char *p, size_t *used)
{
    char tmp[32];
    if (*p == '`') {
        const char *e = p + 1; while (*e && *e != '`') { if (*e == '\\' && e[1]) e++; e++; }
        char *cmd = strndup(p + 1, (size_t)(e - p - 1)); char *r = capture(cmd); free(cmd); *used = (size_t)(e - p) + (*e ? 1 : 0); return r;
    }
    if (p[1] == '(' && p[2] == '(') {
        int prof = 0; const char *e = p + 1;
        do { if (*e == '(') prof++; else if (*e == ')') prof--; e++; } while (*e && prof > 0);
        char *ex = strndup(p + 3, (size_t)(e - p - 5)); const char *q = ex; long v = arith(&q); free(ex);
        char *r = malloc(32); snprintf(r, 32, "%ld", v); *used = (size_t)(e - p); return r;
    }
    if (p[1] == '(') {
        int prof = 0; const char *e = p + 1;
        do { if (*e == '(') prof++; else if (*e == ')') prof--; e++; } while (*e && prof > 0);
        char *cmd = strndup(p + 2, (size_t)(e - p - 3)); char *r = capture(cmd); free(cmd); *used = (size_t)(e - p); return r;
    }
    if (p[1] == '{') {
        const char *e = strchr(p, '}'); if (!e) { *used = 0; return NULL; }
        char *corps = strndup(p + 2, (size_t)(e - p - 2)); *used = (size_t)(e - p) + 1;
        char *res = NULL;
        if (corps[0] == '#' && corps[1]) { const char *v = valeur_special(corps + 1, tmp); res = malloc(32); snprintf(res, 32, "%d", v ? (int)strlen(v) : 0); }
        else {
            size_t ln = strcspn(corps, ":-=+?"); char *nom = strndup(corps, ln); const char *v = valeur_special(nom, tmp);
            const char *op = corps + ln; int deux = *op == ':'; if (deux) op++;
            int vide = !v || (deux && !*v);
            if (*op == '-') res = strdup(vide ? op + 1 : v);
            else if (*op == '=') { if (vide) { set_var(nom, op + 1); res = strdup(op + 1); } else res = strdup(v); }
            else if (*op == '+') res = strdup(vide ? "" : op + 1);
            else res = strdup(v ? v : "");
            free(nom);
        }
        free(corps); return res;
    }
    const char *q = p + 1; char nom[64]; int i = 0;
    if (strchr("?$!#0123456789", *q) && *q) nom[i++] = *q++;
    else while ((isalnum((unsigned char)*q) || *q == '_') && i < 63) nom[i++] = *q++;
    if (i == 0) { *used = 0; return NULL; }
    nom[i] = 0; *used = (size_t)(q - p); const char *v = valeur_special(nom, tmp); return strdup(v ? v : "");
}
