int fegetexceptflag(fexcept_t *f, int x) { *f = (fexcept_t)fetestexcept(x); return 0; }
