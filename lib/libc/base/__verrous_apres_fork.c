void __verrous_apres_fork(void) { verrou_tas = 0; __flux_apres_fork(); }
