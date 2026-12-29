/* Mach : taches, fils et memoire */
#include <mach/vm.h>
#include <sys/mman.h>
static kern_return_t tache(int op, mach_port_t nom, const void *adresse)
{
    int avant = errno;
    return mach_code(S3(mach_task, op, nom, adresse), avant);
}
thread_t mach_thread_self(void) { return MACH_THREAD_TID | (unsigned)syscall(SYS_gettid, 0, 0, 0); }
kern_return_t task_for_pid(mach_port_t target, int pid, task_t *task)
{
    if (target != MACH_TASK_SOI || pid <= 0 || !task) return KERN_INVALID_ARGUMENT;
    struct task_basic_info b = { 0 };
    task_t t = MACH_TASK_PID | (unsigned)pid;
    kern_return_t r = tache(TACHE_INFO, t, &b);
    if (r == KERN_SUCCESS) *task = t;
    return r;
}
kern_return_t pid_for_task(task_t task, int *pid)
{
    if (!pid || (task != MACH_TASK_SOI && !(task & MACH_TASK_PID))) return KERN_INVALID_ARGUMENT;
    *pid = task == MACH_TASK_SOI ? getpid() : (int)(task & ~MACH_TASK_PID);
    return KERN_SUCCESS;
}
/* la structure entiere ou rien : *count dit la place offerte, en entiers */
static kern_return_t copie_info(int op, mach_port_t nom, void *info, mach_msg_type_number_t *count, unsigned taille)
{
    if (!info || !count || *count < taille / sizeof(int)) return KERN_INVALID_ARGUMENT;
    kern_return_t r = tache(op, nom, info);
    if (r == KERN_SUCCESS) *count = taille / sizeof(int);
    return r;
}
kern_return_t task_info(task_t task, task_flavor_t flavor, task_info_t info, mach_msg_type_number_t *count)
{
    if (flavor != TASK_BASIC_INFO) return KERN_INVALID_ARGUMENT;
    return copie_info(TACHE_INFO, task, info, count, sizeof(struct task_basic_info));
}
kern_return_t thread_info(thread_t thread, thread_flavor_t flavor, thread_info_t info, mach_msg_type_number_t *count)
{
    if (flavor != THREAD_BASIC_INFO) return KERN_INVALID_ARGUMENT;
    return copie_info(FIL_INFO, thread, info, count, sizeof(struct thread_basic_info));
}
kern_return_t host_page_size(host_t host, vm_size_t *size)
{
    if (host != 1 || !size) return KERN_INVALID_ARGUMENT;
    *size = sysconf(_SC_PAGESIZE);
    return KERN_SUCCESS;
}
kern_return_t vm_allocate(task_t task, vm_address_t *address, vm_size_t size, int flags)
{
    if (task != MACH_TASK_SOI || !address) return KERN_INVALID_ARGUMENT;
    if (!size) { *address = 0; return KERN_SUCCESS; }
    int avant = errno, fixe = !(flags & VM_FLAGS_ANYWHERE);
    void *voulu = fixe ? (void *)*address : 0;
    /* a adresse fixe, rien n'est ecrase : la place doit etre libre */
    void *p = mmap(voulu, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p != MAP_FAILED && fixe && p != voulu) { munmap(p, size); p = MAP_FAILED; }
    errno = avant;
    if (p == MAP_FAILED) return KERN_NO_SPACE;
    *address = (vm_address_t)p;
    return KERN_SUCCESS;
}
kern_return_t vm_deallocate(task_t task, vm_address_t address, vm_size_t size)
{
    if (task != MACH_TASK_SOI) return KERN_INVALID_ARGUMENT;
    if (!size) return KERN_SUCCESS;
    int avant = errno, r = munmap((void *)address, size);
    errno = avant;
    return r ? KERN_INVALID_ADDRESS : KERN_SUCCESS;
}
kern_return_t vm_protect(task_t task, vm_address_t address, vm_size_t size, int set_maximum, vm_prot_t protection)
{
    if (task != MACH_TASK_SOI || set_maximum) return KERN_INVALID_ARGUMENT;
    int avant = errno, r = mprotect((void *)address, size, protection), e = errno;
    errno = avant;
    return !r ? KERN_SUCCESS : e == EACCES ? KERN_PROTECTION_FAILURE : KERN_INVALID_ADDRESS;
}
kern_return_t task_threads(task_t task, thread_act_array_t *list, mach_msg_type_number_t *count)
{
    if (!list || !count) return KERN_INVALID_ARGUMENT;
    struct liste_fils l = { 0 };
    kern_return_t r = tache(TACHE_FILS, task, &l);
    if (r != KERN_SUCCESS) return r;
    vm_address_t a;
    r = vm_allocate(MACH_TASK_SOI, &a, l.n * sizeof(thread_t), VM_FLAGS_ANYWHERE);
    if (r != KERN_SUCCESS) return r;
    memcpy((void *)a, l.noms, l.n * sizeof(thread_t));
    *list = (thread_t *)a;
    *count = l.n;
    return KERN_SUCCESS;
}
kern_return_t mach_vm_region(task_t task, mach_vm_address_t *address, mach_vm_size_t *size, int flavor,
                             vm_region_info_t info, mach_msg_type_number_t *count, mach_port_t *object_name)
{
    if (!address || !size || flavor != VM_REGION_BASIC_INFO || !info || !count || *count < VM_REGION_BASIC_INFO_COUNT)
        return KERN_INVALID_ARGUMENT;
    struct region_appel a = { *address, 0, { 0 } };
    kern_return_t r = tache(TACHE_REGION, task, &a);
    if (r != KERN_SUCCESS) return r;
    *address = a.adresse;
    *size = a.taille;
    *(struct vm_region_basic_info *)info = a.info;
    *count = VM_REGION_BASIC_INFO_COUNT;
    if (object_name) *object_name = MACH_PORT_NULL;
    return KERN_SUCCESS;
}
