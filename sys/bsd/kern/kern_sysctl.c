/* valeurs du noyau designees par un nom (« kern.hostname »), lues ou changees par l'appel sysctl */
#include "k.h"

char nom_machine[64] = "noyau";
static char nom_domaine[64];          /* domaine NIS : vide tant qu'on ne le pose pas */

enum { KERN_OSTYPE, KERN_OSRELEASE, KERN_VERSION, KERN_HOSTNAME, KERN_BOOTTIME, KERN_MAXPROC, KERN_OPENFILES,
       HW_MACHINE, HW_NCPU, HW_PAGESIZE, HW_PHYSMEM, HW_MEMSIZE, VM_PAGE_COUNT, VM_PAGE_FREE_COUNT, VFS_NUMVNODES, KERN_DOMAINNAME, N };
static const char *const noms[N] = {
    "kern.ostype", "kern.osrelease", "kern.version", "kern.hostname", "kern.boottime", "kern.maxproc", "kern.openfiles",
    "hw.machine", "hw.ncpu", "hw.pagesize", "hw.physmem", "hw.memsize", "vm.page_count", "vm.page_free_count", "vfs.numvnodes",
    "kern.domainname" };

static void texte(struct sysctl_val *v, const char *t) { strlcpy(v->val, t, sizeof v->val); }
static void nombre(struct sysctl_val *v, u64 n)
{
    char t[24]; int i = 23;
    t[i] = 0;
    do t[--i] = '0' + n % 10; while (n /= 10);
    texte(v, t + i);
}
static void lit(int k, struct sysctl_val *v)
{
    strlcpy(v->nom, noms[k], sizeof v->nom);
    v->modifiable = k == KERN_HOSTNAME || k == KERN_DOMAINNAME;
    switch (k) {
    case KERN_OSTYPE: texte(v, "POSIX-NOYAU"); break;
    case KERN_OSRELEASE: texte(v, "0.1"); break;
    case KERN_VERSION: texte(v, "pedagogique"); break;
    case KERN_HOSTNAME: texte(v, nom_machine); break;
    case KERN_DOMAINNAME: texte(v, nom_domaine); break;
    case KERN_BOOTTIME: nombre(v, heure_boot); break;
    case KERN_MAXPROC: nombre(v, NPROC); break;
    case KERN_OPENFILES: nombre(v, nb_fichiers()); break;
    case HW_MACHINE: texte(v, "x86_64"); break;
    case HW_NCPU: nombre(v, 1); break;
    case HW_PAGESIZE: nombre(v, PAGE); break;
    case HW_PHYSMEM: case HW_MEMSIZE: nombre(v, pages_totales() * PAGE); break;
    case VM_PAGE_COUNT: nombre(v, pages_totales()); break;
    case VM_PAGE_FREE_COUNT: nombre(v, pages_libres()); break;
    case VFS_NUMVNODES: nombre(v, fs_nb_inodes()); break;
    }
}

/* adresse : un struct sysctl_val ; rang >= 0 le choisit, -1 son champ nom ; neuf : nouvelle valeur ou 0 */
long sys_sysctl(u64 adresse, long rang, u64 neuf)
{
    struct sysctl_val v;
    if (rang < -1) return -EINVAL;
    if (rang == -1) {
        if (copyin(&v, adresse, sizeof v)) return -EFAULT;
        v.nom[sizeof v.nom - 1] = 0;
        for (rang = 0; rang < N && strcmp(noms[rang], v.nom); rang++) { }
    }
    if (rang >= N) return -ENOENT;
    if (neuf) {
        if (rang != KERN_HOSTNAME && rang != KERN_DOMAINNAME) return -EPERM;
        if (cur->euid) return -EPERM;
        char t[sizeof nom_machine];
        for (u64 i = 0; ; i++) {
            if (i == sizeof t) return -ENAMETOOLONG;
            if (copyin(t + i, neuf + i, 1)) return -EFAULT;
            if (!t[i]) break;
        }
        if (rang == KERN_DOMAINNAME) strlcpy(nom_domaine, t, sizeof nom_domaine);   /* vide : efface */
        else if (!t[0]) return -EINVAL;
        else strlcpy(nom_machine, t, sizeof nom_machine);
    }
    memset(&v, 0, sizeof v);
    lit(rang, &v);
    return copyout(adresse, &v, sizeof v) ? -EFAULT : 0;
}
