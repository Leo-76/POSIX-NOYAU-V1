/* /etc/shadow : une ligne "nom:empreinte" par compte, lisible par root seul */
#include <libc.h>
#include <auth.h>

int shadow_lit(const char *nom, char e[AUTH_EMPREINTE])
{
    FILE *f = fopen("/etc/shadow", "r");
    if (!f) return -1;
    char l[256]; int r = -1; size_t n = strlen(nom);
    while (r && fgets(l, sizeof l, f)) {
        l[strcspn(l, "\n")] = 0;
        if (!strncmp(l, nom, n) && l[n] == ':' && strlen(l + n + 1) < AUTH_EMPREINTE) { strcpy(e, l + n + 1); r = 0; }
    }
    fclose(f);
    return r;
}
