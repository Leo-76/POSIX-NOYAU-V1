/* lecture des dispositions /usr/share/claviers/<nom>.kbd */
#define DOSSIER "/usr/share/claviers"
#define NTOUCHES 0x59
struct disposition { unsigned char normal[NTOUCHES], majuscule[NTOUCHES], altgr[NTOUCHES]; };

/* un caractere seul, ou #N pour le code N */
static int caractere(const char *s)
{
    if (s[0] == '#' && s[1]) {
        char *f; long v = strtol(s + 1, &f, 10);
        return !*f && v >= 0 && v < 256 ? (int)v : -1;
    }
    return s[0] && !s[1] ? (unsigned char)s[0] : -1;
}

/* lit la disposition nom, et d'abord sa base ; 0, ou -1 avec un message */
static int charge(const char *nom, struct disposition *d, int profondeur)
{
    char chemin[PATH_MAX], l[160];
    if (strchr(nom, '/') || profondeur > 2) return -1;
    snprintf(chemin, sizeof chemin, DOSSIER "/%s.kbd", nom);
    FILE *f = fopen(chemin, "r");
    if (!f) { dprintf(2, "kbdmap: disposition inconnue : %s\n", nom); return -1; }
    int n = 0, r = 0;
    while (!r && fgets(l, sizeof l, f)) {
        char *mot[5]; int k = 0;
        n++;
        if (!strncmp(l, "//", 2)) continue;
        for (char *m = strtok(l, " \t\n"); m && k < 5; m = strtok(NULL, " \t\n")) mot[k++] = m;
        if (!k) continue;
        if (k == 2 && !strcmp(mot[0], "base")) { r = charge(mot[1], d, profondeur + 1); continue; }
        char *fin; long code = strtol(mot[0], &fin, 10);
        int a = k == 4 ? caractere(mot[1]) : -1, b = k == 4 ? caractere(mot[2]) : -1, c = k == 4 ? caractere(mot[3]) : -1;
        if (*fin || code <= 0 || code >= NTOUCHES || a < 0 || b < 0 || c < 0) {
            dprintf(2, "kbdmap: %s : ligne %d incorrecte\n", nom, n);
            r = -1;
            continue;
        }
        d->normal[code] = a; d->majuscule[code] = b; d->altgr[code] = c;
    }
    fclose(f);
    return r;
}
