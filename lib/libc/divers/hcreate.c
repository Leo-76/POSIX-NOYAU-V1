/* ---------- recherche ---------- */
static ENTRY *table; static size_t places, occupees;
int hcreate(size_t n)
{
    if (table) return 0;
    places = n < 8 ? 11 : n + n / 2 + 1; occupees = 0;
    table = calloc(places, sizeof *table);
    return table != NULL;
}
