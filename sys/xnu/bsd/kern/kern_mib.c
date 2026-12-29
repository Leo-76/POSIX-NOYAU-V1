/* noms de sysctl ajoutes a ceux de sys/bsd, a la maniere du MIB de XNU : lecture seule */
#include "k.h"
#include "mach/mach_host.h"
#include "mach/message.h"
#include "mach/semaphore.h"

enum { MIB_VENDEUR, MIB_MARQUE, MIB_FAMILLE, MIB_MODELE, MIB_BOUTISME, MIB_TBFREQ, MIB_HZ, MIB_CHARGE,
       MIB_ARGMAX, MIB_NGROUPS, MIB_FICHIERS, MIB_FICHIERS_PROC, MIB_PORTS, MIB_SEMAPHORES, N };
static const char *const noms[N] = {
    "machdep.cpu.vendor", "machdep.cpu.brand_string", "machdep.cpu.family", "machdep.cpu.model",
    "hw.byteorder", "hw.tbfrequency", "kern.hz", "vm.loadavg", "kern.argmax", "kern.ngroups",
    "kern.maxfiles", "kern.maxfilesperproc", "kern.ipc.mach_ports", "kern.ipc.mach_semaphores" };

static void cpuid(u32 feuille, u32 r[4])
{
    __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(feuille), "c"(0));
}
static void nombre(char *t, u64 n)
{
    char c[24]; int i = 23;
    c[i] = 0;
    do c[--i] = '0' + n % 10; while (n /= 10);
    strlcpy(t, c + i, 24);
}
/* milliemes ecrits avec deux decimales, a la suite ; rend la fin */
static char *charge(char *t, unsigned n)
{
    nombre(t, n / 1000);
    t += strlen(t);
    *t++ = '.'; *t++ = '0' + n % 1000 / 100; *t++ = '0' + n % 100 / 10;
    return t;
}
static void lit(int k, struct sysctl_val *v)
{
    u32 r[4];
    strlcpy(v->nom, noms[k], sizeof v->nom);
    switch (k) {
    case MIB_VENDEUR:
        cpuid(0, r);
        memcpy(v->val, &r[1], 4); memcpy(v->val + 4, &r[3], 4); memcpy(v->val + 8, &r[2], 4);
        break;
    case MIB_MARQUE:
        cpuid(0x80000000u, r);
        if (r[0] < 0x80000004u) { strlcpy(v->val, "inconnu", sizeof v->val); break; }
        for (int i = 0; i < 3; i++) { cpuid(0x80000002u + i, r); memcpy(v->val + 16 * i, r, 16); }
        break;
    case MIB_FAMILLE: case MIB_MODELE: {
        cpuid(1, r);
        u32 fam = r[0] >> 8 & 15, mod = r[0] >> 4 & 15;
        if (fam == 6 || fam == 15) mod |= (r[0] >> 16 & 15) << 4;
        if (fam == 15) fam += r[0] >> 20 & 255;
        nombre(v->val, k == MIB_FAMILLE ? fam : mod);
        break;
    }
    case MIB_BOUTISME: nombre(v->val, 1234); break;
    case MIB_TBFREQ: nombre(v->val, NSEC_PER_SEC); break;       /* mach_absolute_time compte des nanosecondes */
    case MIB_HZ: nombre(v->val, HZ); break;
    case MIB_CHARGE: {
        struct host_load_info h;
        charge_lit(&h);
        char *t = v->val;
        for (int i = 0; i < 3; i++) { if (i) *t++ = ' '; t = charge(t, h.avenrun[i]); }
        *t = 0;
        break;
    }
    case MIB_ARGMAX: nombre(v->val, ARG_MAX); break;
    case MIB_NGROUPS: nombre(v->val, NGROUPS_MAX); break;
    case MIB_FICHIERS: nombre(v->val, NFILE); break;
    case MIB_FICHIERS_PROC: nombre(v->val, OPEN_MAX); break;
    case MIB_PORTS: nombre(v->val, 32); break;
    case MIB_SEMAPHORES: nombre(v->val, SEMAPHORE_MAX); break;
    }
}
/* memes arguments que sys_sysctl : rang >= 0 le choisit, -1 le champ nom */
long sys_mib(u64 adresse, long rang)
{
    struct sysctl_val v;
    if (rang < -1) return -EINVAL;
    if (rang == -1) {
        if (copyin(&v, adresse, sizeof v)) return -EFAULT;
        v.nom[sizeof v.nom - 1] = 0;
        for (rang = 0; rang < N && strcmp(noms[rang], v.nom); rang++) { }
    }
    if (rang >= N) return -ENOENT;
    memset(&v, 0, sizeof v);
    lit(rang, &v);
    return copyout(adresse, &v, sizeof v) ? -EFAULT : 0;
}
