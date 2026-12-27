void (*__avant_close)(int);      /* aio : finir les demandes en cours avant de fermer */
int close(int f) { if (__avant_close) __avant_close(f); __point_annulation(); return S1(close, f); }
