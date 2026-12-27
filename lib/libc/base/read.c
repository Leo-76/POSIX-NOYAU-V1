#define S0(n) syscall(SYS_##n, 0, 0, 0)
#define S1(n, a) syscall(SYS_##n, (long)(a), 0, 0)
#define S2(n, a, b) syscall(SYS_##n, (long)(a), (long)(b), 0)
#define S3(n, a, b, c) syscall(SYS_##n, (long)(a), (long)(b), (long)(c))

#define BLOQUANT(type, appel) __entre_point(); type r_ = (appel); __sort_point(); return r_
ssize_t read(int f, void *b, size_t n) { BLOQUANT(ssize_t, S3(read, f, b, n)); }
