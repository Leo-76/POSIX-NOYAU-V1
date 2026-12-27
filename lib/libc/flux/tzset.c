/* ---------- temps : TZ de la forme NOM[+|-]h, sans heure d'ete ---------- */
char *tzname[2] = { "UTC", "UTC" };
static long decalage;                        /* secondes a l'est de Greenwich */
long timezone;
int daylight;
void tzset(void)
{
    static char nom[8];
    const char *z = getenv("TZ"); int n = 0;
    decalage = 0; timezone = 0; tzname[0] = tzname[1] = "UTC";
    if (!z) return;
    while (isalpha(*z) && n < 7) nom[n++] = *z++;
    nom[n] = 0;
    if (!n) return;
    decalage = -strtol(z, NULL, 10) * 3600;
    tzname[0] = tzname[1] = nom;
    timezone = -decalage;
}
