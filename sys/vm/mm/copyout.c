int copyout(u64 d, const void *s, u64 n) { if (!user_ok(d, n, 1)) return -EFAULT; memcpy((void *)d, s, n); return 0; }
