static int jour_semaine(int a, int m, int j)     /* 0 = dimanche */
{
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3) a--;
    if (a + (m < 3) > 1752 || (a + (m < 3) == 1752 && (m > 9 || (m == 9 && j >= 14))))
        return (a + a / 4 - a / 100 + a / 400 + t[m - 1] + j) % 7;
    return (a + a / 4 + t[m - 1] + j + 5) % 7;                /* calendrier julien */
}
/* les 8 lignes d'un mois, 20 colonnes ; septembre 1752 saute du 2 au 14 */
static void un_mois(int a, int m, int an, char s[8][24])
{
    static const char *noms[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
    static const int nb[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    char titre[24];
    if (an) snprintf(titre, sizeof titre, "%s %d", noms[m - 1], a); else snprintf(titre, sizeof titre, "%s", noms[m - 1]);
    for (int k = 0; k < 8; k++) { memset(s[k], ' ', 20); s[k][20] = 0; }
    memcpy(s[0] + (20 - strlen(titre)) / 2, titre, strlen(titre));
    memcpy(s[1], "Su Mo Tu We Th Fr Sa", 20);
    int bis = a % 4 == 0 && (a < 1752 || a % 100 || a % 400 == 0);
    int dernier = nb[m - 1] + (m == 2 && bis), col = jour_semaine(a, m, 1), lig = 2;
    for (int j = 1; j <= dernier; j++) {
        if (a == 1752 && m == 9 && j == 3) j = 14;
        if (j >= 10) s[lig][col * 3] = '0' + j / 10;
        s[lig][col * 3 + 1] = '0' + j % 10;
        if (++col == 7) col = 0, lig++;
    }
}
static void sans_fin(char *s) { int n = strlen(s); while (n && s[n - 1] == ' ') s[--n] = 0; }
static int fait_cal(int ac, char **av)
{
    int m = 0, a; char s[3][8][24];
    if (ac == 1) { time_t t = time(0); struct tm *x = localtime(&t); m = x->tm_mon + 1; a = x->tm_year + 1900; }
    else if (ac == 2) a = atoi(av[1]);
    else if (ac == 3) { m = atoi(av[1]); a = atoi(av[2]); if (m < 1) m = -1; }
    else m = -1, a = 0;
    if (a < 1 || a > 9999 || m < 0 || m > 12) { dprintf(2, "usage: cal [[mois] annee]\n"); return 2; }
    if (m) {
        un_mois(a, m, 1, s[0]);
        for (int k = 0; k < 8; k++) { sans_fin(s[0][k]); puts(s[0][k]); }
        return 0;
    }
    printf("%34d\n\n", a);
    for (int t = 1; t <= 12; t += 3) {
        for (int c = 0; c < 3; c++) un_mois(a, t + c, 0, s[c]);
        for (int k = 0; k < 8; k++) { char l[80]; snprintf(l, sizeof l, "%s  %s  %s", s[0][k], s[1][k], s[2][k]); sans_fin(l); puts(l); }
    }
    return 0;
}
