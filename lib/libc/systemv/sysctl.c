/* sysctl : les noms de sys/bsd puis ceux ajoutes par sys/xnu/bsd */
#include <sys/sysctl.h>
static const struct { const char *nom; int mib[2]; char texte; } sysctl_noms[] = {
    { "kern.ostype", { CTL_KERN, KERN_OSTYPE }, 1 }, { "kern.osrelease", { CTL_KERN, KERN_OSRELEASE }, 1 },
    { "kern.version", { CTL_KERN, KERN_VERSION }, 1 }, { "kern.hostname", { CTL_KERN, KERN_HOSTNAME }, 1 },
    { "kern.domainname", { CTL_KERN, KERN_DOMAINNAME }, 1 }, { "kern.boottime", { CTL_KERN, KERN_BOOTTIME }, 0 },
    { "kern.maxproc", { CTL_KERN, KERN_MAXPROC }, 0 }, { "kern.argmax", { CTL_KERN, KERN_ARGMAX }, 0 },
    { "kern.ngroups", { CTL_KERN, KERN_NGROUPS }, 0 }, { "vfs.numvnodes", { CTL_VFS, KERN_MAXVNODES }, 0 },
    { "hw.machine", { CTL_HW, HW_MACHINE }, 1 }, { "hw.ncpu", { CTL_HW, HW_NCPU }, 0 },
    { "hw.byteorder", { CTL_HW, HW_BYTEORDER }, 0 }, { "hw.physmem", { CTL_HW, HW_PHYSMEM }, 0 },
    { "hw.pagesize", { CTL_HW, HW_PAGESIZE }, 0 }, { "hw.memsize", { CTL_HW, HW_MEMSIZE }, 0 },
    { "machdep.cpu.vendor", { CTL_MACHDEP, 1 }, 1 }, { "machdep.cpu.brand_string", { CTL_MACHDEP, 2 }, 1 },
    { "vm.loadavg", { CTL_VM, 2 }, 1 },
};
#define SYSCTL_NOMS (sizeof sysctl_noms / sizeof *sysctl_noms)

int sysctlbyname(const char *name, void *oldp, size_t *oldlenp, const void *newp, size_t newlen)
{
    struct sysctl_val v, neuf;
    memset(&v, 0, sizeof v);
    if (!name || strlen(name) >= sizeof v.nom) { errno = ENOENT; return -1; }
    if (newp && newlen >= sizeof neuf.val) { errno = ENAMETOOLONG; return -1; }
    strcpy(v.nom, name);
    if (newp) { memcpy(neuf.val, newp, newlen); neuf.val[newlen] = 0; }
    int texte = -1;
    for (unsigned i = 0; i < SYSCTL_NOMS; i++) if (!strcmp(sysctl_noms[i].nom, name)) texte = sysctl_noms[i].texte;
    int avant = errno;
    long r = S3(sysctl, &v, -1L, newp ? neuf.val : 0);
    if (r < 0 && errno == ENOENT) {
        errno = avant;
        r = S2(mib, &v, -1L);
        if (r >= 0 && newp) { errno = EPERM; return -1; }
    }
    if (r < 0) return -1;
    if (!oldlenp) return 0;
    if (texte < 0) {                    /* un nom hors de la table : nombre s'il n'a que des chiffres */
        texte = !v.val[0];
        for (char *p = v.val; *p; p++) texte |= *p < '0' || *p > '9';
    }
    unsigned long n = texte ? 0 : strtoul(v.val, 0, 10);
    int court = !texte && oldp && *oldlenp == sizeof(int);
    size_t taille = texte ? strlen(v.val) + 1 : court ? sizeof(int) : sizeof n;
    if (!oldp) { *oldlenp = taille; return 0; }
    if (court && n > 0x7fffffffUL) { errno = ERANGE; return -1; }
    if (*oldlenp < taille) { errno = ENOMEM; return -1; }
    int petit = (int)n;
    memcpy(oldp, texte ? (const void *)v.val : court ? (const void *)&petit : (const void *)&n, taille);
    *oldlenp = taille;
    return 0;
}
int sysctlnametomib(const char *name, int *mibp, size_t *sizep)
{
    if (!name || !mibp || !sizep) { errno = EINVAL; return -1; }
    for (unsigned i = 0; i < SYSCTL_NOMS; i++) if (!strcmp(sysctl_noms[i].nom, name)) {
        if (*sizep < CTL_MAXNAME) { errno = ENOMEM; return -1; }
        mibp[0] = sysctl_noms[i].mib[0], mibp[1] = sysctl_noms[i].mib[1];
        *sizep = CTL_MAXNAME;
        return 0;
    }
    errno = ENOENT;
    return -1;
}
int sysctl(const int *name, unsigned int namelen, void *oldp, size_t *oldlenp, const void *newp, size_t newlen)
{
    for (unsigned i = 0; name && namelen == CTL_MAXNAME && i < SYSCTL_NOMS; i++)
        if (sysctl_noms[i].mib[0] == name[0] && sysctl_noms[i].mib[1] == name[1])
            return sysctlbyname(sysctl_noms[i].nom, oldp, oldlenp, newp, newlen);
    errno = ENOENT;
    return -1;
}
