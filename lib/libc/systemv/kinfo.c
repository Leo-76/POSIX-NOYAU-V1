/* kinfo_getproc et ses voisines (<sys/user.h>) */
#include <sys/user.h>
static int kinfo(int quoi, int pid, void *t, int max)
{
    return (int)S3(kinfo, (unsigned long)(unsigned)pid << 8 | (unsigned)quoi, t, max);
}
int kinfo_getproc(int pid, struct kinfo_proc *p) { return kinfo(KINFO_PROC, pid, p, 1) < 0 ? -1 : 0; }
int kinfo_getthreads(int pid, struct kinfo_thread *t, int max) { return kinfo(KINFO_THREADS, pid, t, max); }
int kinfo_getvmmap(int pid, struct kinfo_vmentry *v, int max) { return kinfo(KINFO_VMMAP, pid, v, max); }
int kinfo_getfile(int pid, struct kinfo_file *f, int max) { return kinfo(KINFO_FILES, pid, f, max); }
int kinfo_getsigacts(int pid, struct kinfo_sigact *s, int max) { return kinfo(KINFO_SIGS, pid, s, max); }
