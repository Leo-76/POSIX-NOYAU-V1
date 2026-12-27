/* fldenv lit seulement, mais QEMU exige la page ecrivable : passer par une copie (FE_DFL_ENV est constant) */
int fesetenv(const fenv_t *e) { fenv_t c = *e; pose_x87(c.x87); pose_mxcsr(c.mxcsr); return 0; }
