#define S1(n, a) syscall(SYS_##n, (long)(a), 0, 0)
#define S3(n, a, b, c) syscall(SYS_##n, (long)(a), (long)(b), (long)(c))
int sigaltstack(const stack_t *n, stack_t *a) { return S2(sigaltstack, n, a); }
