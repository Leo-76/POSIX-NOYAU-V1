/* ---------- nombres et chaines ---------- */
static const char chiffres64[] = "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
long a64l(const char *s)
{
    unsigned v = 0;
    for (int i = 0; i < 6 && s[i]; i++) { const char *p = strchr(chiffres64, s[i]); if (!p) break; v |= (unsigned)(p - chiffres64) << (6 * i); }
    return (int)v;
}
