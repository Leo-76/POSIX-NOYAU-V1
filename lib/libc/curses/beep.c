int beep(void) { envoie(cap("bel") ? "bel" : "flash"); vide_sortie(); return OK; }
