/* sw_vers [-productName | -productVersion | -buildVersion] : nom et version du systeme */
#include "libc.h"

int main(int ac, char **av)
{
    static const char *noms[] = { "ProductName", "ProductVersion", "BuildVersion" };
    static const char *options[] = { "-productName", "-productVersion", "-buildVersion" };
    struct utsname u;
    if (uname(&u)) { perror("sw_vers"); return 1; }
    const char *v[] = { u.sysname, u.release, u.version };
    if (ac == 1) {
        for (int i = 0; i < 3; i++) printf("%s:\t%s\n", noms[i], v[i]);
        return 0;
    }
    for (int i = 0; ac == 2 && i < 3; i++)
        if (!strcmp(av[1], options[i])) { puts(v[i]); return 0; }
    dprintf(2, "usage: sw_vers [-productName | -productVersion | -buildVersion]\n");
    return 1;
}
