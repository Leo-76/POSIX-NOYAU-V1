/* vmmap pid : les regions de la memoire d'un processus */
#include "libc.h"
#include <mach/vm.h>

int main(int ac, char **av)
{
    char *fin = "";
    long pid = ac == 2 ? strtol(av[1], &fin, 10) : 0;
    if (ac != 2 || *fin || pid <= 0) { dprintf(2, "usage: vmmap pid\n"); return 1; }
    task_t t;
    if (task_for_pid(mach_task_self(), pid, &t) != KERN_SUCCESS) {
        dprintf(2, "vmmap: %ld: processus absent ou d'un autre utilisateur\n", pid);
        return 1;
    }
    static const char *const genres[] = { "?", "programme", "tas", "projection", "pile" };
    printf("%-11s %-21s %8s %8s %s\n", "genre", "adresses", "Ko", "presents", "droits");
    mach_vm_address_t a = 0;
    mach_vm_size_t taille, total = 0, present = 0;
    for (;;) {
        struct vm_region_basic_info r;
        mach_msg_type_number_t n = VM_REGION_BASIC_INFO_COUNT;
        mach_port_t objet;
        if (mach_vm_region(t, &a, &taille, VM_REGION_BASIC_INFO, (vm_region_info_t)&r, &n, &objet) != KERN_SUCCESS) break;
        printf("%-11s %010lx-%010lx %8lu %8u %c%c%c %s", genres[r.genre], a, a + taille, taille >> 10, r.resident_pages * 4,
               r.protection & VM_PROT_READ ? 'r' : '-', r.protection & VM_PROT_WRITE ? 'w' : '-',
               r.protection & VM_PROT_EXECUTE ? 'x' : '-', r.shared ? "partagee" : "privee");
        if (r.inode) printf(" inode %u", r.inode);
        printf("\n");
        total += taille;
        present += r.resident_pages * 4096UL;
        a += taille;
    }
    if (!total) { dprintf(2, "vmmap: %ld: le processus a disparu\n", pid); return 1; }
    printf("total : %lu Ko, presents : %lu Ko\n", total >> 10, present >> 10);
    return fflush(stdout) != 0;
}
