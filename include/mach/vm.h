/* memoire a la maniere de Mach ; non compatible binaire. vm_allocate,
   vm_deallocate et vm_protect n'agissent que sur la tache appelante. */
#ifndef MACH_VM_H
#define MACH_VM_H
#include "task.h"

#define KERN_INVALID_ADDRESS 1
#define KERN_PROTECTION_FAILURE 2

typedef unsigned long vm_address_t, vm_size_t, mach_vm_address_t, mach_vm_size_t;
typedef int vm_prot_t;
#define VM_PROT_NONE 0
#define VM_PROT_READ 1
#define VM_PROT_WRITE 2
#define VM_PROT_EXECUTE 4
#define VM_FLAGS_FIXED 0
#define VM_FLAGS_ANYWHERE 1

#define VM_REGION_BASIC_INFO 9
#define VM_GENRE_PROGRAMME 1
#define VM_GENRE_TAS 2
#define VM_GENRE_PROJECTION 3
#define VM_GENRE_PILE 4
struct vm_region_basic_info {
    vm_prot_t protection, max_protection;
    int shared, genre;                  /* VM_GENRE_ */
    unsigned int resident_pages;
    unsigned int inode;                 /* fichier projete, 0 sinon */
};
typedef int *vm_region_info_t;
#define VM_REGION_BASIC_INFO_COUNT ((mach_msg_type_number_t)(sizeof(struct vm_region_basic_info) / sizeof(int)))

struct region_appel { unsigned long adresse, taille; struct vm_region_basic_info info; };

kern_return_t host_page_size(host_t host, vm_size_t *size);
kern_return_t vm_allocate(task_t task, vm_address_t *address, vm_size_t size, int flags);
kern_return_t vm_deallocate(task_t task, vm_address_t address, vm_size_t size);
kern_return_t vm_protect(task_t task, vm_address_t address, vm_size_t size, int set_maximum, vm_prot_t protection);
/* la premiere region qui finit apres *address ; KERN_INVALID_ADDRESS s'il n'y en a plus */
kern_return_t mach_vm_region(task_t task, mach_vm_address_t *address, mach_vm_size_t *size, int flavor,
                             vm_region_info_t info, mach_msg_type_number_t *count, mach_port_t *object_name);
#endif
