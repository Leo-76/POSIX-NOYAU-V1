pthread_t pthread_self(void) { struct __fil *f; __asm__("mov %%fs:0,%0" : "=r"(f)); return (pthread_t)f; }
