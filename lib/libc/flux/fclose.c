int fclose(FILE *f)
{
    int r = vide(f);
    if (es_ferme(f)) r = EOF;
    f->ouvert = 0;
    return r;
}
