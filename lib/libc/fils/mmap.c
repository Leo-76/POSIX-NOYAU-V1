/* ---------- projections ---------- */
void *mmap(void *a, size_t n, int prot, int drapeaux, int fd, off_t off)
{
    struct mmap_args m = { (u64)a, n, prot, drapeaux, fd, off };
    return (void *)syscall(SYS_mmap, (long)&m, 0, 0);
}
