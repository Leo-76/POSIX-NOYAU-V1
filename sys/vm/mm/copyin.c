int copyin(void *d, u64 s, u64 n) { if (!user_ok(s, n, 0)) return -EFAULT; memcpy(d, (void *)s, n); return 0; }
