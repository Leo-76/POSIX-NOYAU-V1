struct file *file_alloue(void)
{
    for (int i = 0; i < NFILE; i++) if (!fichiers[i].refs) { memset(&fichiers[i], 0, sizeof *fichiers); fichiers[i].refs = 1; return &fichiers[i]; }
    return NULL;
}
