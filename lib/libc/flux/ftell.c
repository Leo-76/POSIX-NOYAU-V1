long ftell(FILE *f)
{
    long p = es_deplace(f, 0, SEEK_CUR);
    if (p < 0) return -1;
    return f->ecriture ? p + (long)f->n : p - (long)(f->n - f->pos) - (f->retour != EOF);
}
