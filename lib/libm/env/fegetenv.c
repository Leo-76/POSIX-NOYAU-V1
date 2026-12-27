int fegetenv(fenv_t *e) { env_x87(e->x87); e->mxcsr = mxcsr(); return 0; }
