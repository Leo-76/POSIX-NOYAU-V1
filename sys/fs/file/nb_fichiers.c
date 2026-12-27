static struct file fichiers[NFILE];
static struct pipe pipes[NFILE / 2];

u32 nb_fichiers(void) { u32 n = 0; for (int i = 0; i < NFILE; i++) n += fichiers[i].refs > 0; return n; }
