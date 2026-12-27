void __deverrou(u32 *m) { if (__atomic_exchange_n(m, 0, __ATOMIC_SEQ_CST) == 2) reveille(m, 1); }
