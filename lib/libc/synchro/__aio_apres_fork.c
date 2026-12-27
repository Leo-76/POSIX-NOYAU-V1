void __aio_apres_fork(void) { memset(demandes, 0, sizeof demandes); verrou_aio = 0; travailleur = 0; }
