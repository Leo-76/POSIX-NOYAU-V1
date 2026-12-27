/* ---------- nombres pseudo-aleatoires (aucun n'est propre au chiffrement) ---------- */
static unsigned long graine_r = 1, *etat_r = &graine_r;
long random(void) { *etat_r = *etat_r * 6364136223846793005UL + 1442695040888963407UL; return (long)(*etat_r >> 33); }
